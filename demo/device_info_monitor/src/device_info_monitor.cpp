/*
 *  SLAMTEC AURORA DEMO
 *  This demo shows how to continuously monitor device basic information
 *  Features include:
 *  - Retrieve device name, serial number, firmware/hardware versions
 *  - Monitor device model, feature set, and uptime
 *  - Decode the device feature bitmaps into human readable capability list
 *  - Monitor device status events (loop closure, tracking, mapping/localization mode changes, ...)
 *  - Continuous real-time updates in console
 *  - Clean formatted output with timestamps
 */

#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <signal.h>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>

#include "aurora_pubsdk_inc.h"

using namespace rp::standalone::aurora;

static int isCtrlC = 0;

static void onCtrlC(int) {
    std::cout << "\nCtrl-C pressed, exiting..." << std::endl;
    isCtrlC = 1;
}

static bool discoverAndSelectAuroraDevice(RemoteSDK * sdk, SDKServerConnectionDesc & selectedDeviceDesc)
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
    std::cout << "Selected first device: " << selectedDeviceDesc[0].toLocatorString() << std::endl;
    return true;
}

static std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << "." << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

static std::string deviceStatusToString(slamtec_aurora_sdk_device_status_t status) {
    switch (status) {
        case SLAMTEC_AURORA_SDK_DEVICE_INITED: return "DEVICE_INITED";
        case SLAMTEC_AURORA_SDK_DEVICE_INIT_FAILED: return "DEVICE_INIT_FAILED";
        case SLAMTEC_AURORA_SDK_DEVICE_LOOP_CLOSURE: return "LOOP_CLOSURE";
        case SLAMTEC_AURORA_SDK_DEVICE_OPTIMIZATION_COMPLETED: return "OPTIMIZATION_COMPLETED";
        case SLAMTEC_AURORA_SDK_DEVICE_TRACKING_LOST: return "TRACKING_LOST";
        case SLAMTEC_AURORA_SDK_DEVICE_TRACKING_RECOVERED: return "TRACKING_RECOVERED";
        case SLAMTEC_AURORA_SDK_DEVICE_MAP_UPDATED: return "MAP_UPDATED";
        case SLAMTEC_AURORA_SDK_DEVICE_MAP_CLEARED: return "MAP_CLEARED";
        case SLAMTEC_AURORA_SDK_DEVICE_MAP_SWITCHED: return "MAP_SWITCHED";
        case SLAMTEC_AURORA_SDK_DEVICE_MAP_LOADING_STARTED: return "MAP_LOADING_STARTED";
        case SLAMTEC_AURORA_SDK_DEVICE_MAP_SAVING_STARTED: return "MAP_SAVING_STARTED";
        case SLAMTEC_AURORA_SDK_DEVICE_MAP_LOADING_COMPLETED: return "MAP_LOADING_COMPLETED";
        case SLAMTEC_AURORA_SDK_DEVICE_MAP_SAVING_COMPLETED: return "MAP_SAVING_COMPLETED";
        case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_SUCCESS: return "RELOCALIZATION_SUCCESS";
        case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_FAILED: return "RELOCALIZATION_FAILED";
        case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_CANCELLED: return "RELOCALIZATION_CANCELLED";
        case SLAMTEC_AURORA_SDK_DEVICE_RELOCALIZATION_STARTED: return "RELOCALIZATION_STARTED";
        // new device status events since SDK 2.2
        case SLAMTEC_AURORA_SDK_DEVICE_TRACKING_ON_TRACKED_MAP: return "TRACKING_ON_TRACKED_MAP";
        case SLAMTEC_AURORA_SDK_DEVICE_MAPPING_MODE_ENTERED: return "MAPPING_MODE_ENTERED";
        case SLAMTEC_AURORA_SDK_DEVICE_LOCALIZATION_MODE_ENTERED: return "LOCALIZATION_MODE_ENTERED";
        // the POI set changed on the device: clients caching POI data should refresh
        case SLAMTEC_AURORA_SDK_DEVICE_POI_UPDATED: return "POI_UPDATED";
        // the device brought a newly optimized configuration online: clients caching the
        // device configuration should re-read it
        case SLAMTEC_AURORA_SDK_DEVICE_CONFIGURATION_OPTIMIZED: return "CONFIGURATION_OPTIMIZED";
        default: return "UNKNOWN(" + std::to_string(status) + ")";
    }
}

// Recent device status events reported via the listener callback
struct DeviceStatusEvent {
    std::string wallTime;
    slamtec_aurora_sdk_device_status_t status;
};

static std::mutex gEventMutex;
static std::deque<DeviceStatusEvent> gRecentEvents;
static const size_t MAX_RECENT_EVENTS = 8;

class DeviceEventListener : public RemoteSDKListener {
public:
    virtual void onDeviceStatusChanged(uint64_t timestamp_ns, slamtec_aurora_sdk_device_status_t status) override {
        std::lock_guard<std::mutex> lock(gEventMutex);
        gRecentEvents.push_back(DeviceStatusEvent{ getCurrentTimestamp(), status });
        while (gRecentEvents.size() > MAX_RECENT_EVENTS) {
            gRecentEvents.pop_front();
        }
    }
};

static std::string formatUptime(uint64_t uptimeUs) {
    uint64_t seconds = uptimeUs / 1000000;  // Convert microseconds to seconds
    uint64_t minutes = seconds / 60;
    uint64_t hours = minutes / 60;
    uint64_t days = hours / 24;
    
    seconds %= 60;
    minutes %= 60;
    hours %= 24;
    
    std::stringstream ss;
    if (days > 0) {
        ss << days << "d ";
    }
    if (hours > 0 || days > 0) {
        ss << hours << "h ";
    }
    if (minutes > 0 || hours > 0 || days > 0) {
        ss << minutes << "m ";
    }
    ss << seconds << "s";
    
    return ss.str();
}




static std::string joinFeatureNames(const std::vector<std::string>& names) {
    if (names.empty()) {
        return "(none)";
    }
    std::string result;
    for (size_t i = 0; i < names.size(); ++i) {
        if (i) result += ", ";
        result += names[i];
    }
    return result;
}

static std::string formatBitmap(uint64_t bitmap, const std::vector<std::string>& names) {
    std::stringstream ss;
    ss << "0x" << std::hex << bitmap << std::dec << " (" << joinFeatureNames(names) << ")";
    return ss.str();
}

static void printDeviceInfo(const rp::standalone::aurora::RemoteDeviceBasicInfo& deviceInfo, int updateCount) {
    // Clear screen for clean output (works on most terminals)
    std::cout << "\033[2J\033[H";

    std::cout << "==================== AURORA DEVICE MONITOR ====================" << std::endl;
    std::cout << "Timestamp: " << getCurrentTimestamp() << " | Update #" << updateCount << std::endl;
    std::cout << "=================================================================" << std::endl;

    std::cout << std::left << std::setw(20) << "Device Name:"
              << std::string(deviceInfo.device_name) << std::endl;

    std::cout << std::left << std::setw(20) << "Serial Number:"
              << deviceInfo.getDeviceSerialNumberString() << std::endl;

    std::cout << std::left << std::setw(20) << "Device Model:"
              << deviceInfo.getDeviceModelString() << std::endl;

    std::cout << std::left << std::setw(20) << "Firmware Version:"
              << std::string(deviceInfo.firmware_version_string) << std::endl;

    std::cout << std::left << std::setw(20) << "Firmware Build:"
              << std::string(deviceInfo.firmware_build_date) << " " << std::string(deviceInfo.firmware_build_time) << std::endl;

    // Decode the feature bitmaps into human readable capability names
    std::vector<std::string> hwFeatures;
    if (deviceInfo.hwfeature_bitmaps & SLAMTEC_AURORA_SDK_HW_FEATURE_BIT_2D_LIDAR) hwFeatures.push_back("2D LIDAR");
    if (deviceInfo.hwfeature_bitmaps & SLAMTEC_AURORA_SDK_HW_FEATURE_BIT_IMU) hwFeatures.push_back("IMU");
    if (deviceInfo.hwfeature_bitmaps & SLAMTEC_AURORA_SDK_HW_FEATURE_BIT_CAMERA_COLOR_MODE) hwFeatures.push_back("Color Camera");
    if (slamtec_aurora_sdk_device_is_high_resolution_supported(&deviceInfo)) hwFeatures.push_back("High-Res Camera Stream");

    std::vector<std::string> sensingFeatures;
    if (deviceInfo.sensing_feature_bitmaps & SLAMTEC_AURORA_SDK_SENSING_FEATURE_BIT_VSLAM_VIO) sensingFeatures.push_back("VIO");
    if (deviceInfo.sensing_feature_bitmaps & SLAMTEC_AURORA_SDK_SENSING_FEATURE_BIT_VSLAM_SPARSE_MAPPING) sensingFeatures.push_back("Sparse Mapping");
    if (deviceInfo.sensing_feature_bitmaps & SLAMTEC_AURORA_SDK_SENSING_FEATURE_BIT_VSLAM_LOOP_CLOSURE) sensingFeatures.push_back("Loop Closure");
    if (deviceInfo.sensing_feature_bitmaps & SLAMTEC_AURORA_SDK_SENSING_FEATURE_BIT_VSLAM_LOCALIZATION) sensingFeatures.push_back("Localization");
    if (deviceInfo.sensing_feature_bitmaps & SLAMTEC_AURORA_SDK_SENSING_FEATURE_BIT_VSLAM_GLOBAL_LOCALIZATION) sensingFeatures.push_back("Global Localization");
    if (deviceInfo.isSupportDepthCamera()) sensingFeatures.push_back("Depth Camera");
    if (deviceInfo.isSupportSemanticSegmentation()) sensingFeatures.push_back("Semantic Segmentation");

    std::vector<std::string> swFeatures;
    if (deviceInfo.isSupportCameraPreviewStream()) swFeatures.push_back("Camera Preview Stream");
    if (deviceInfo.isSupportPersistenceMap()) swFeatures.push_back("Persistence Map");
    if (deviceInfo.isSupportDashCam()) swFeatures.push_back("DashCam");

    std::cout << std::left << std::setw(20) << "HW Features:"
              << formatBitmap(deviceInfo.hwfeature_bitmaps, hwFeatures) << std::endl;

    std::cout << std::left << std::setw(20) << "Sensing Features:"
              << formatBitmap(deviceInfo.sensing_feature_bitmaps, sensingFeatures) << std::endl;

    std::cout << std::left << std::setw(20) << "SW Features:"
              << formatBitmap(deviceInfo.swfeature_bitmaps, swFeatures) << std::endl;

    std::cout << std::left << std::setw(20) << "Device Uptime:"
              << formatUptime(deviceInfo.device_uptime_us) << std::endl;

    // Show recent device status events received via the listener callback
    std::cout << "=================================================================" << std::endl;
    std::cout << "Recent Device Status Events:" << std::endl;
    {
        std::lock_guard<std::mutex> lock(gEventMutex);
        if (gRecentEvents.empty()) {
            std::cout << "  (no events received yet)" << std::endl;
        } else {
            for (const auto& event : gRecentEvents) {
                std::cout << "  [" << event.wallTime << "] " << deviceStatusToString(event.status) << std::endl;
            }
        }
    }

    std::cout << "=================================================================" << std::endl;
    std::cout << "Press Ctrl+C to exit..." << std::endl;
}

static void printUsage(const char* programName) {
    std::cout << "\nUsage: " << programName << " [device_connection_string]" << std::endl;
    std::cout << "\nThis demo continuously monitors Aurora device basic information." << std::endl;
    std::cout << "If no connection string is provided, it will auto-discover devices." << std::endl;
    std::cout << "\nExamples:" << std::endl;
    std::cout << "  " << programName << "                    # Auto-discover device" << std::endl;
    std::cout << "  " << programName << " tcp://192.168.11.1  # Connect to specific device" << std::endl;
    std::cout << std::endl;
}

int main(int argc, const char* argv[]) {
    // register the ctrl-c signal handler
    signal(SIGINT, onCtrlC);

    const char* connectionString = nullptr;
    
    // Parse command line arguments
    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } 
        else
        {
            int tag = arg.find("://");
            if(tag != std::string::npos)
            {
                connectionString = &argv[1][tag+3];
            }
            else {
                std::cerr << "Error: Invalid argument '" << arg << "'" << std::endl;
                printUsage(argv[0]);
                return 1;
            }
        }       
    }

    std::cout << "Aurora Device Info Monitor" << std::endl;
    std::cout << "==========================" << std::endl;

    // Create the session with a listener to receive device status events
    DeviceEventListener listener;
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
            sdk->release();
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
        sdk->release();
        return 1;
    }
    std::cout << "Connected to the selected device" << std::endl;
    std::cout << "Starting device info monitoring..." << std::endl;
    
    // Give the device a moment to initialize
    std::this_thread::sleep_for(std::chrono::seconds(2));

    int updateCount = 0;
    uint64_t timestamp_ns;
    
    // Main monitoring loop
    while (!isCtrlC) {
        // Retrieve current device basic info using the C++ wrapper
        rp::standalone::aurora::RemoteDeviceBasicInfo deviceInfoWrapper;
        if (sdk->dataProvider.getLastDeviceBasicInfo(deviceInfoWrapper, timestamp_ns)) {
            updateCount++;
            
            // The wrapper actually contains the same structure, so we can use it directly
            printDeviceInfo(deviceInfoWrapper, updateCount);
        } else {
            std::cerr << "Failed to retrieve device basic info (update #" << updateCount + 1 << ")" << std::endl;
        }
        
        // Wait for 1 second before next update
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "\nStopping device info monitoring..." << std::endl;
    sdk->disconnect();
    sdk->release();

    std::cout << "Device info monitor completed. Total updates: " << updateCount << std::endl;
    return 0;
}