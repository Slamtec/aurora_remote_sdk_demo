/*
 *  SLAMTEC AURORA DEMO
 *  This demo shows how to trigger relocalization and monitor the localization workflow:
 *  - Trigger the relocalization on the aurora device
 *  - Configure the pose update policy (SDK 2.2): deliver poses always, or only while
 *    tracking on the previously defined (fixed/loaded) map
 *  - Receive device status events (relocalization progress, mapping/localization mode
 *    changes, tracking on tracked map) via the SDK listener (SDK 2.2)
 *  - Monitor the tracking working state and the current tracking map ID (SDK 2.2)
 *  - Compare the state carried by the per-frame tracking stream with the on-demand tracking
 *    status snapshot (SDK 2.2), which also stays answerable while the device is paused
 *
 *  To pause/resume localization or to assert a pose directly, see the localization_control demo.
 */

#include <iostream>
#include "aurora_pubsdk_inc.h"

#include <atomic>
#include <thread>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iomanip>
#include <string>
using namespace rp::standalone::aurora;

static int isCtrlC = 0;

static void onCtrlC(int) {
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

static const char* workingStateToString(slamtec_aurora_sdk_working_state_t state) {
    switch (state) {
        case SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_LOST: return "TRACKING_LOST";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK: return "ON_TRACK";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_RECOVERING: return "RECOVERING";
        // new in SDK 2.2: localization is frozen, or a map load holds sensor ingress
        case SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_PAUSED: return "TRACKING_PAUSED";
        default: return "UNKNOWN";
    }
}

static const char* poseRecoveryStatusToString(slamtec_aurora_sdk_pose_recovery_status_t status) {
    switch (status) {
        case SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_NONE: return "NONE";
        case SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_IN_PROGRESS: return "IN_PROGRESS";
        case SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_SUCCEED: return "SUCCEED";
        case SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_FAILED: return "FAILED";
        default: return "UNKNOWN";
    }
}

// Listener to receive device status events and the tracking state carried by the tracking data
class RelocalizationListener : public RemoteSDKListener {
public:
    std::atomic<uint32_t> workingState{ SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_LOST };
    std::atomic<uint32_t> currentMapId{ 0 };

    virtual void onTrackingData(const RemoteTrackingFrameInfo& info) override {
        // the tracking data carries the working state and the current tracking map ID (SDK 2.2)
        workingState = info.getWorkingState();
        currentMapId = info.getCurrentMapId();
    }

    virtual void onDeviceStatusChanged(uint64_t timestamp_ns, slamtec_aurora_sdk_device_status_t status) override {
        switch (status) {
            case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_STARTED:
                std::cout << "[event] Relocalization started" << std::endl;
                break;
            case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_SUCCESS:
                std::cout << "[event] Relocalization succeeded" << std::endl;
                break;
            case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_FAILED:
                std::cout << "[event] Relocalization failed" << std::endl;
                break;
            case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_CANCELLED:
                std::cout << "[event] Relocalization cancelled" << std::endl;
                break;
            case SLAMTEC_AURORA_SDK_DEVICE_TRACKING_LOST:
                std::cout << "[event] Tracking lost" << std::endl;
                break;
            case SLAMTEC_AURORA_SDK_DEVICE_TRACKING_RECOVERED:
                std::cout << "[event] Tracking recovered" << std::endl;
                break;
            // new device status events since SDK 2.2:
            case SLAMTEC_AURORA_SDK_DEVICE_MAPPING_MODE_ENTERED:
                std::cout << "[event] Device entered mapping mode" << std::endl;
                break;
            case SLAMTEC_AURORA_SDK_DEVICE_LOCALIZATION_MODE_ENTERED:
                std::cout << "[event] Device entered pure localization mode" << std::endl;
                break;
            case SLAMTEC_AURORA_SDK_DEVICE_TRACKING_ON_TRACKED_MAP:
                std::cout << "[event] Tracking is now on the tracked (fixed) map" << std::endl;
                break;
            default:
                break;
        }
    }
};

static void showHelp(const char* programName) {
    std::cout << "Usage: " << programName << " [options] [connection_string]" << std::endl;
    std::cout << "  -h, --help            Show this help message" << std::endl;
    std::cout << "  --on-track-only       Set the pose update policy to ON_TRACK_ONLY before relocalization" << std::endl;
    std::cout << "                        (poses are only delivered while tracking on the fixed/loaded map;" << std::endl;
    std::cout << "                        poses of the temporary recovery map are filtered out)" << std::endl;
    std::cout << "  --monitor-sec <n>     Monitor the pose and tracking state for n seconds (default: 30)" << std::endl;
}

int main(int argc, char** argv) {

    // register the ctrl-c signal handler
    signal(SIGINT, onCtrlC);

    // print the version info
    slamtec_aurora_sdk_version_info_t versionInfo;
    RemoteSDK::GetSDKInfo(versionInfo);
    std::cout << "Aurora SDK Version: " << versionInfo.sdk_version_string << std::endl;

    const char* connectionString = nullptr;
    bool useOnTrackOnlyPolicy = false;
    int monitorSeconds = 30;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            showHelp(argv[0]);
            return 0;
        } else if (arg == "--on-track-only") {
            useOnTrackOnlyPolicy = true;
        } else if (arg == "--monitor-sec") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --monitor-sec requires an argument" << std::endl;
                return 1;
            }
            monitorSeconds = atoi(argv[++i]);
        } else {
            connectionString = argv[i];
        }
    }

    RelocalizationListener listener;
    RemoteSDK * sdk = RemoteSDK::CreateSession(&listener);
    if (sdk == nullptr) {
        std::cerr << "Failed to create session" << std::endl;
        return 1;
    }

    // wait for the sdk to detect aurora devices
    SDKServerConnectionDesc selectedDeviceDesc;
    if (connectionString == nullptr) {
        std::cout << "Device connection string not provided, try to discover aurora devices..." << std::endl;
        std::cout << "Waiting for aurora devices..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(5));


        if (!discoverAndSelectAuroraDevice(sdk, selectedDeviceDesc)) {
            std::cerr << "Failed to discover aurora devices" << std::endl;
            return 1;
        }
    } else {
        selectedDeviceDesc = SDKServerConnectionDesc(connectionString);
        std::cout << "Selected device: " << selectedDeviceDesc[0].toLocatorString() << std::endl;
    }

    // connect to the selected device
    std::cout << "Connecting to the selected device..." << std::endl;
    if (!sdk->connect(selectedDeviceDesc)) {
        std::cerr << "Failed to connect to the selected device" << std::endl;
        return 1;
    }
    std::cout << "Connected to the selected device" << std::endl;


    // if you want to access the map data, you can start the background map data syncing
    // sdk->startBackgroundMapDataSyncing();

    // -- Pose update policy (SDK 2.2) --
    // ALWAYS (default): every pose estimated by the device is delivered, including poses computed
    //                   on the temporary recovery map while relocalization has not succeeded yet
    // ON_TRACK_ONLY:    poses are only delivered while tracking on the previously defined
    //                   (fixed/loaded) map, i.e. recovery poses in localization mode are filtered
    slamtec_aurora_sdk_pose_update_policy_t policy;
    if (sdk->dataProvider.getPoseUpdatePolicy(policy)) {
        std::cout << "Current pose update policy: "
                  << (policy == SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ON_TRACK_ONLY ? "ON_TRACK_ONLY" : "ALWAYS") << std::endl;
    }

    if (useOnTrackOnlyPolicy) {
        if (sdk->dataProvider.setPoseUpdatePolicy(SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ON_TRACK_ONLY)) {
            std::cout << "Pose update policy set to ON_TRACK_ONLY" << std::endl;
        } else {
            std::cerr << "Failed to set the pose update policy" << std::endl;
        }
    }

    // -- Trigger the relocalization --
    if (!sdk->controller.requireRelocalization()) {
        std::cout << "Failed to relocalization" << std::endl;
    } else {
        std::cout << "Relocalization success" << std::endl;
    }

    // -- Monitor the pose along with the tracking working state and the current map ID --
    // Two sources of the same state are printed side by side:
    //   stream:   carried by every tracking frame, so it stops updating when no frames flow
    //   snapshot: the on-demand status query (SDK 2.2), which stays answerable even while the
    //             device is paused, and additionally carries the pose recovery (force pose) progress
    std::cout << "\nMonitoring pose and tracking state for " << monitorSeconds << " seconds (Ctrl-C to stop)..." << std::endl;
    auto monitorEnd = std::chrono::steady_clock::now() + std::chrono::seconds(monitorSeconds);
    while (!isCtrlC && std::chrono::steady_clock::now() < monitorEnd) {
        slamtec_aurora_sdk_pose_se3_t pose;
        uint64_t poseTimestamp = 0;
        // a zero timestamp means the device has not produced a pose yet; the call still
        // succeeds and hands back an all-zero pose, which would read as a confident fix at
        // the map origin
        if (sdk->dataProvider.getCurrentPoseSE3WithTimestamp(pose, poseTimestamp) && poseTimestamp != 0) {
            std::cout << std::fixed << std::setprecision(3)
                      << "pose: [" << pose.translation.x << ", " << pose.translation.y << ", " << pose.translation.z << "]"
                      << " | stream state: " << workingStateToString(listener.workingState.load())
                      << " | map id: " << listener.currentMapId.load();

            slamtec_aurora_sdk_tracking_status_desc_t trackingStatus;
            if (sdk->controller.getTrackingStatus(trackingStatus, 2000)) {
                std::cout << " | snapshot state: " << workingStateToString(trackingStatus.working_state)
                          << " | pose recovery: " << poseRecoveryStatusToString(trackingStatus.pose_recovery_status);
            }
            std::cout << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    sdk->disconnect();
    sdk->release(); // alternatively, you can release the sdk using RemoteSDK::ReleaseSession()
    return 0;
}
