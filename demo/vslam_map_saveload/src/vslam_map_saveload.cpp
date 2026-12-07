/*
 *  SLAMTEC AURORA DEMO
 *  This demo shows how to download or upload the vslam map from the aurora device
 *
 *  Uploading a map replaces the whole map underneath the tracker, so an upload (device map
 *  load) session accepts per-session options (SDK 2.2):
 *    - freeze localization for the duration of the load, resuming automatically at the end
 *    - hand the tracker the pose to recover at once the new map is in place, which is what the
 *      saved pre-load pose cannot be: it belongs to the map that was just replaced
 */

#include <iostream>
#include "aurora_pubsdk_inc.h"

#include <thread>
#include <csignal>
#include <cstring>
#include <cstdlib>
#include <future>
#include <iomanip>
#include <sstream>
#include <vector>
using namespace rp::standalone::aurora;
static int isCtrlC = 0;

static void onCtrlC(int sig) {
    std::cout << "Ctrl-C pressed, exiting..." << std::endl;
    isCtrlC = 1;
}

bool discoverAndSelectAuroraDevice(RemoteSDK * sdk, SDKServerConnectionDesc & selectedDeviceDesc)
{
    std::vector<SDKServerConnectionDesc> serverList;
    size_t count = sdk->getDiscoveredServers(serverList, 32);
    if (count == 0) {
        std::cerr << "No aurora devices found" << std::endl;
        return false;
    }

    // print the server list
    std::cout << "Found " << count << " aurora devices" << std::endl;
    for (size_t i = 0; i < count; i++) {
        std::cout << "Device " << i << std::endl;
        for (size_t j = 0; j < serverList[i].size(); ++j)
        {
            auto & connectionOption = serverList[i][j];
            std::cout << "  option " << j << ": " << connectionOption.toLocatorString() << std::endl;
        }
    }

    // select the first device
    selectedDeviceDesc = serverList[0];
    std::cout << "Selected first device: " << std::endl;
    return true;
}


void showHelp() {
    std::cout << "Usage: vslam_map_saveload [options] [-s <server_locator>] [map_file]" << std::endl;
    std::cout << "  -h, --help            Show this help message" << std::endl;
    std::cout << "  -s, --server          The server locator of the aurora device" << std::endl;
    std::cout << "                        If not specified, the demo will try to discover and select the aurora device automatically" << std::endl;
    std::cout << "  -d, --download        Download the vslam map from the aurora device" << std::endl;
    std::cout << "  -u, --upload          Upload the vslam map to the aurora device" << std::endl;
    std::cout << "  [map_file]            The map file to be downloaded or uploaded" << std::endl;
    std::cout << "                        Default: auroramap.stcm" << std::endl;
    std::cout << std::endl;
    std::cout << "Upload (device map load) session options, SDK 2.2:" << std::endl;
    std::cout << "  --pause-during-load   Freeze localization while the map is loaded" << std::endl;
    std::cout << "                        Tracking resumes automatically when the session ends" << std::endl;
    std::cout << "  --resume-pose x,y,z,qx,qy,qz,qw" << std::endl;
    std::cout << "                        Recover tracking at this pose (Twb) after a successful load" << std::endl;
    std::cout << "                        Without it the tracker resumes at the pose it held before the" << std::endl;
    std::cout << "                        load, which belongs to the map that was just replaced" << std::endl;
}


struct Options {
    std::string serverLocator;
    bool download = false;
    bool upload = false;
    bool autoSelectDevice = true;
    std::string mapFile = "auroramap.stcm";

    // upload (device map load) session options, SDK 2.2
    bool pauseDuringLoading = false;
    bool hasResumePose = false;
    slamtec_aurora_sdk_pose_se3_t resumePose;
};


bool downloadVSLAMMap(RemoteSDK * sdk, const std::string & mapFile) {
    std::cout << "Downloading vslam map to " << mapFile << std::endl;

    std::promise<bool> resultPromise;
    auto resultFuture = resultPromise.get_future();

    auto resultCallBack = [](void* userData, int isOK) {
        auto promise = reinterpret_cast<std::promise<bool>*>(userData);
        promise->set_value(isOK != 0);
    };

    if (!sdk->mapManager.startDownloadSession(mapFile.c_str(), resultCallBack, &resultPromise)) {
        std::cerr << "Failed to start download session" << std::endl;
        return false;
    }

    
    while (sdk->mapManager.isSessionActive()) {
        slamtec_aurora_sdk_mapstorage_session_status_t status;
        if (!sdk->mapManager.querySessionStatus(status)) {
            std::cerr << "Failed to query session status" << std::endl;
            return false;
        }
        std::cout << "Downloading vslam map " << std::fixed << std::setprecision(2) << status.progress << "%\r" << std::flush;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        if (isCtrlC) {
            std::cout << "Aborting download session..." << std::endl;

            sdk->mapManager.abortSession();
            return false;
        }
    }

    bool result = resultFuture.get();

    std::cout << "Downloading vslam map " << (result ? "succeeded" : "failed") << std::endl;

    return result;
}

bool uploadVSLAMMap(RemoteSDK * sdk, const Options & options) {
    const std::string & mapFile = options.mapFile;
    std::cout << "Uploading vslam map to " << mapFile << std::endl;

    std::promise<bool> resultPromise;
    auto resultFuture = resultPromise.get_future();

    auto resultCallBack = [](void* userData, int isOK) {
        auto promise = reinterpret_cast<std::promise<bool>*>(userData);
        promise->set_value(isOK != 0);
    };

    // Zero the whole structure before filling in the half this session reads: all-zero is the
    // documented default, and an UPLOAD session only ever looks at the load options
    slamtec_aurora_sdk_mapstorage_session_options_t sessionOptions = {};
    if (options.pauseDuringLoading) {
        sessionOptions.load.flags |= SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_OPTION_PAUSE_DURING_LOADING;
        std::cout << "  option: localization is frozen while the map loads" << std::endl;
    }
    if (options.hasResumePose) {
        // the pose is only read when the flag says it is there
        sessionOptions.load.flags |= SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_OPTION_HAS_RESUME_POSE;
        sessionOptions.load.resume_pose_twb = options.resumePose;
        std::cout << std::fixed << std::setprecision(3)
                  << "  option: recover tracking at ["
                  << options.resumePose.translation.x << ", "
                  << options.resumePose.translation.y << ", "
                  << options.resumePose.translation.z << "] after the load" << std::endl;
    }

    // startSession() is the options-carrying form of startUploadSession(); firmware without the
    // map_load_session_options feature silently ignores the options
    if (!sdk->mapManager.startSession(mapFile.c_str(), SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_TYPE_UPLOAD,
                                      sessionOptions, resultCallBack, &resultPromise)) {
        std::cerr << "Failed to start upload session" << std::endl;
        return false;
    }

    while (sdk->mapManager.isSessionActive()) {
        slamtec_aurora_sdk_mapstorage_session_status_t status;
        if (!sdk->mapManager.querySessionStatus(status)) {
            std::cerr << "Failed to query session status" << std::endl;
            return false;
        }

        std::cout << "Uploading vslam map " << std::fixed << std::setprecision(2) << status.progress << "%\r" << std::flush;
        
        std::this_thread::sleep_for(std::chrono::seconds(1));

        if (isCtrlC) {
            std::cout << "Aborting upload session..." << std::endl;
            sdk->mapManager.abortSession();
            return false;
        }
    }

    bool result = resultFuture.get();

    std::cout << "Uploading vslam map " << (result ? "succeeded" : "failed") << std::endl;

    return result;
}

bool parseOptions(int argc, char** argv, Options & options) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            showHelp();
            return false;
        } else if (arg == "-s" || arg == "--server") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --server option requires a server locator" << std::endl;
                return false;
            }
            options.autoSelectDevice = false;
            options.serverLocator = argv[++i];
        } else if (arg == "-d" || arg == "--download") {
            options.download = true;
        } else if (arg == "-u" || arg == "--upload") {
            options.upload = true;
        } else if (arg == "--pause-during-load") {
            options.pauseDuringLoading = true;
        } else if (arg == "--resume-pose") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --resume-pose requires x,y,z,qx,qy,qz,qw" << std::endl;
                return false;
            }
            memset(&options.resumePose, 0, sizeof(options.resumePose));
            if (sscanf(argv[++i], "%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                       &options.resumePose.translation.x,
                       &options.resumePose.translation.y,
                       &options.resumePose.translation.z,
                       &options.resumePose.quaternion.x,
                       &options.resumePose.quaternion.y,
                       &options.resumePose.quaternion.z,
                       &options.resumePose.quaternion.w) != 7) {
                std::cerr << "Error: --resume-pose expects x,y,z,qx,qy,qz,qw" << std::endl;
                return false;
            }
            options.hasResumePose = true;
        }  else {
            options.mapFile = arg;
        }
    }
    return true;
}

int main(int argc, char** argv) {


    signal(SIGINT, onCtrlC);

    Options options;
    if (!parseOptions(argc, argv, options)) {
        showHelp();
        return -1;
    }

    auto sdk = RemoteSDK::CreateSession();
    if (!sdk) {
        std::cerr << "Failed to create SDK session" << std::endl;
        return -1;
    }

    if (options.download && options.upload) {
        std::cerr << "Error: --download and --upload cannot be specified at the same time" << std::endl;
        return -1;
    }

    if (!options.download && !options.upload) {
        // default to download
        options.download = true;
        std::cout << "Defaulting to download" << std::endl;
    }

    if (options.autoSelectDevice) {
        SDKServerConnectionDesc selectedDeviceDesc;
        std::cout << "Trying to discover and select aurora device..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(5));

        if (!discoverAndSelectAuroraDevice(sdk, selectedDeviceDesc)) {
            std::cerr << "Failed to discover and select aurora device" << std::endl;
            return -1;
        }

        if (!sdk->connect(selectedDeviceDesc)) {
            std::cerr << "Failed to connect to aurora device" << std::endl;
            return -1;
        }
    } else {
        std::cout << "Connecting to aurora device: " << options.serverLocator << std::endl;
        if (!sdk->connect(SDKServerConnectionDesc(options.serverLocator.c_str()))) {
            std::cerr << "Failed to connect to aurora device" << std::endl;
            return -1;
        }
    }


    if (options.download) {
        if (options.pauseDuringLoading || options.hasResumePose) {
            std::cout << "NOTICE: the session options only apply to an upload (device map load), ignoring them"
                      << std::endl;
        }
        downloadVSLAMMap(sdk, options.mapFile);
    } else if (options.upload) {
        uploadVSLAMMap(sdk, options);
    }

    sdk->disconnect();
    sdk->release();

    std::cout << "Done" << std::endl;
    return 0;
}