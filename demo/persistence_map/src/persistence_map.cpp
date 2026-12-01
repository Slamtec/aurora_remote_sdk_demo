/*
 * Copyright 2013-2026 SLAMTEC Co., Ltd.
 * Aurora Remote SDK - Persistence Map Demo (SDK 2.2)
 *
 * This demo shows how to manage the on-device persistence maps using the
 * PersistenceMapManager C++ API. Maps can be saved to, loaded from, deleted,
 * renamed on the device storage (TF card or built-in), and one map can be
 * configured to be automatically loaded at device boot.
 *
 * The boot auto-load is configured through two calls that write disjoint fields and never
 * clear each other's work:
 *   - setAutoLoad        owns WHETHER auto-load runs and WHICH file it loads
 *   - setAutoLoadOptions owns only the startup pose: which mode, the POI name, the pose
 * getStatus() returns all of it together, so the combination actually in effect can always
 * be inspected.
 *
 * Loading a map replaces the map underneath the tracker, so loadMap() also accepts a resume
 * pose telling the tracker where it is once the new map is in place.
 *
 * The availability of the feature is gated by the device software feature
 * bitmap (RemoteDeviceBasicInfo::isSupportPersistenceMap()).
 *
 * Features an interactive console with auto-refresh display.
 */

#include "aurora_pubsdk_inc.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <string>
#include <sstream>
#include <vector>
#include <cstring>
#include <ctime>

using namespace rp::standalone::aurora;

// Platform-specific headers
#ifdef _WIN32
    #include <conio.h>
#else
    #include <termios.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <sys/select.h>
#endif

// Simple color enum
enum class Color {
    RESET = 0,
    RED,
    GREEN,
    YELLOW,
    BLUE,
    MAGENTA,
    CYAN,
    WHITE,
    BOLD
};

#ifdef _WIN32
// Windows - simple implementation without colors

void setColor(Color color) {
    (void)color;
}

void clearScreen() {
    system("cls");
}

void hideCursor() {
}

void showCursor() {
}

struct TerminalMode {
    TerminalMode() {}
    ~TerminalMode() {}
    void setRawMode() {}
    void setNormalMode() {}
};

char getKeyPress() {
    if (_kbhit()) {
        return _getch();
    }
    return 0;
}

#else
// Linux terminal control and color support

void setColor(Color color) {
    switch (color) {
        case Color::RESET:   std::cout << "\033[0m"; break;
        case Color::RED:     std::cout << "\033[31m"; break;
        case Color::GREEN:   std::cout << "\033[32m"; break;
        case Color::YELLOW:  std::cout << "\033[33m"; break;
        case Color::BLUE:    std::cout << "\033[34m"; break;
        case Color::MAGENTA: std::cout << "\033[35m"; break;
        case Color::CYAN:    std::cout << "\033[36m"; break;
        case Color::WHITE:   std::cout << "\033[37m"; break;
        case Color::BOLD:    std::cout << "\033[1m"; break;
        default:             std::cout << "\033[0m"; break;
    }
}

void clearScreen() {
    std::cout << "\033[2J\033[H";
}

void hideCursor() {
    std::cout << "\033[?25l";
}

void showCursor() {
    std::cout << "\033[?25h";
}

struct TerminalMode {
    struct termios original;
    bool saved = false;

    TerminalMode() {
        tcgetattr(STDIN_FILENO, &original);
        saved = true;
        setRawMode();
    }

    ~TerminalMode() {
        if (saved) {
            tcsetattr(STDIN_FILENO, TCSANOW, &original);
        }
    }

    void setRawMode() {
        struct termios raw = original;
        raw.c_lflag &= ~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    }

    void setNormalMode() {
        if (saved) {
            tcsetattr(STDIN_FILENO, TCSANOW, &original);
        }
    }
};

char getKeyPress() {
    // Use select() to check if input is available (non-blocking)
    fd_set readfds;
    struct timeval tv;

    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    tv.tv_sec = 0;
    tv.tv_usec = 0;  // No wait - return immediately

    if (select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv) > 0) {
        char c = 0;
        if (read(STDIN_FILENO, &c, 1) == 1) {
            return c;
        }
    }
    return 0;
}
#endif

void printColored(const std::string& text, Color color) {
    setColor(color);
    std::cout << text;
    setColor(Color::RESET);
}

std::string workingStateToString(slamtec_aurora_sdk_persistence_map_working_state_t state) {
    switch (state) {
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_UNKNOWN: return "UNKNOWN";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_INITIALIZING: return "INITIALIZING";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_READY: return "READY";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_BUSY: return "BUSY";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_ERROR_STORAGE: return "ERROR_STORAGE";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_ERROR_IO: return "ERROR_IO";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_ERROR_INIT: return "ERROR_INIT";
        default: return "UNKNOWN";
    }
}

Color getWorkingStateColor(slamtec_aurora_sdk_persistence_map_working_state_t state) {
    switch (state) {
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_READY: return Color::GREEN;
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_BUSY: return Color::YELLOW;
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_INITIALIZING: return Color::CYAN;
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_ERROR_STORAGE:
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_ERROR_IO:
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_STATE_ERROR_INIT: return Color::RED;
        default: return Color::WHITE;
    }
}

std::string operationToString(slamtec_aurora_sdk_persistence_map_operation_state_t op) {
    switch (op) {
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_OP_IDLE: return "IDLE";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_OP_SAVING: return "SAVING";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_OP_LOADING: return "LOADING";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_OP_DELETING: return "DELETING";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_OP_RENAMING: return "RENAMING";
        default: return "UNKNOWN";
    }
}

std::string opResultToString(slamtec_aurora_sdk_persistence_map_op_result_t result) {
    switch (result) {
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_RESULT_NONE: return "NONE";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_RESULT_SUCCESS: return "SUCCESS";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_RESULT_FAILED: return "FAILED";
        case SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_RESULT_ABORTED: return "ABORTED";
        default: return "UNKNOWN";
    }
}

std::string autoLoadPoseModeToString(slamtec_aurora_sdk_map_auto_load_pose_mode_t mode) {
    switch (mode) {
        case SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_NONE: return "NONE";
        case SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POI: return "POI";
        case SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POSE: return "POSE";
        default: return "UNKNOWN";
    }
}

std::string poseToString(const slamtec_aurora_sdk_pose_se3_t& pose) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3)
        << "t[" << pose.translation.x << ", " << pose.translation.y << ", " << pose.translation.z << "]"
        << " q[" << pose.quaternion.x << ", " << pose.quaternion.y << ", "
        << pose.quaternion.z << ", " << pose.quaternion.w << "]";
    return oss.str();
}

std::string formatBytes(uint64_t bytes) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);

    if (bytes >= 1024ULL * 1024ULL * 1024ULL) {
        oss << (bytes / (1024.0 * 1024.0 * 1024.0)) << " GB";
    } else if (bytes >= 1024ULL * 1024ULL) {
        oss << (bytes / (1024.0 * 1024.0)) << " MB";
    } else if (bytes >= 1024ULL) {
        oss << (bytes / 1024.0) << " KB";
    } else {
        oss << bytes << " B";
    }
    return oss.str();
}

std::string formatUnixTime(int64_t unixSeconds) {
    if (unixSeconds <= 0) {
        return "N/A";
    }
    time_t seconds = (time_t)unixSeconds;
    struct tm timeinfo_storage;
#ifdef _WIN32
    localtime_s(&timeinfo_storage, &seconds);
#else
    localtime_r(&seconds, &timeinfo_storage);
#endif
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo_storage);
    return std::string(buffer);
}

void printDashboard(RemoteSDK* sdk) {
    clearScreen();

    // Get current time for header
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    struct tm timeinfo_storage;
#ifdef _WIN32
    localtime_s(&timeinfo_storage, &time_t_now);
#else
    localtime_r(&time_t_now, &timeinfo_storage);
#endif
    char timeBuffer[32];
    strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", &timeinfo_storage);

    // Header
    setColor(Color::BOLD);
    setColor(Color::CYAN);
    std::cout << "================================================================================\n";
    std::cout << "        AURORA SDK - PERSISTENCE MAP MANAGER                [" << timeBuffer << "]\n";
    std::cout << "================================================================================\n";
    setColor(Color::RESET);
    std::cout << "\n";

    // Status Section
    slamtec_aurora_sdk_persistence_map_status_t status;
    memset(&status, 0, sizeof(status));
    bool statusOK = sdk->persistenceMap.getStatus(status, 2000);

    setColor(Color::BOLD);
    std::cout << "# MANAGER STATUS";
    setColor(Color::RESET);
    std::cout << "\n";
    std::cout << "-------------------------------------------------------------------------------\n";

    if (statusOK) {
        std::cout << "  Working State:     ";
        setColor(getWorkingStateColor(status.working_state));
        setColor(Color::BOLD);
        std::cout << workingStateToString(status.working_state);
        setColor(Color::RESET);
        std::cout << "\n";

        std::cout << "  Current Operation: " << operationToString(status.operation_state) << "\n";

        std::cout << "  Last Operation:    " << operationToString(status.last_op_type)
                  << " '" << status.last_op_filename << "'"
                  << " -> ";
        printColored(opResultToString(status.last_op_result),
                     status.last_op_result == SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_RESULT_SUCCESS ? Color::GREEN :
                     (status.last_op_result == SLAMTEC_AURORA_SDK_PERSISTENCE_MAP_RESULT_FAILED ? Color::RED : Color::WHITE));
        std::cout << " (progress: " << status.last_op_progress << "%)\n";

        std::cout << "  Auto Load:         ";
        printColored(status.auto_load_enabled ? "ENABLED" : "DISABLED",
                     status.auto_load_enabled ? Color::GREEN : Color::YELLOW);
        if (status.auto_load_enabled) {
            std::cout << " -> '" << status.auto_load_filename << "'";
        }
        std::cout << "\n";

        // where the device places itself once the auto-loaded map is back
        std::cout << "  Startup Pose:      " << autoLoadPoseModeToString(status.auto_load_pose_mode);
        if (status.auto_load_pose_mode == SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POI) {
            std::cout << " -> POI '" << status.auto_load_poi_name << "'";
        } else if (status.auto_load_pose_mode == SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POSE) {
            std::cout << " -> " << poseToString(status.auto_load_pose);
        } else {
            std::cout << " (the map loads, the device relocalizes as usual)";
        }
        std::cout << "\n";

        std::cout << "  Storage Path:      " << status.storage_path
                  << (status.using_external_storage ? " (external storage)" : " (built-in storage)") << "\n";
        std::cout << "  Storage Space:     " << formatBytes(status.storage_free_bytes)
                  << " free of " << formatBytes(status.storage_total_bytes);
        if (status.storage_total_bytes > 0) {
            float freePercent = (status.storage_free_bytes * 100.0f) / status.storage_total_bytes;
            std::cout << " (" << std::fixed << std::setprecision(1) << freePercent << "% free)";
        }
        std::cout << "\n";
    } else {
        std::cout << "  ";
        printColored("[Failed to get status]", Color::RED);
        std::cout << "\n";
    }

    std::cout << "\n";

    // Map List Section
    setColor(Color::BOLD);
    std::cout << "# STORED MAPS";
    setColor(Color::RESET);
    std::cout << "\n";
    std::cout << "-------------------------------------------------------------------------------\n";

    auto mapList = sdk->persistenceMap.getMapList(2000);
    if (mapList.isValid()) {
        int count = mapList.getCount();
        std::cout << "  Map Count: " << count << "\n";

        if (count > 0) {
            std::cout << "  +----+----------------------------------+-----------+---------------------+\n";
            std::cout << "  | #  | Filename                         | Size      | Modified            |\n";
            std::cout << "  +----+----------------------------------+-----------+---------------------+\n";

            for (int i = 0; i < count; i++) {
                slamtec_aurora_sdk_persistence_map_file_info_t info;
                memset(&info, 0, sizeof(info));
                if (mapList.getMap(i, info)) {
                    std::cout << "  | " << std::setw(2) << i << " | "
                              << std::left << std::setw(32) << std::string(info.filename).substr(0, 32) << std::right << " | "
                              << std::setw(9) << formatBytes(info.size_bytes) << " | "
                              << std::setw(19) << formatUnixTime(info.modified_time) << " |\n";
                }
            }
            std::cout << "  +----+----------------------------------+-----------+---------------------+\n";
        }
    } else {
        std::cout << "  ";
        printColored("[Failed to get map list]", Color::RED);
        std::cout << "\n";
    }

    std::cout << "\n";

    // Controls
    setColor(Color::BOLD);
    std::cout << "# CONTROLS";
    setColor(Color::RESET);
    std::cout << "\n";
    std::cout << "-------------------------------------------------------------------------------\n";
    std::cout << "  ";
    printColored("[S]", Color::CYAN);
    std::cout << " Save Current Map   ";
    printColored("[L]", Color::CYAN);
    std::cout << " Load Map           ";
    printColored("[D]", Color::CYAN);
    std::cout << " Delete Map\n";
    std::cout << "  ";
    printColored("[N]", Color::CYAN);
    std::cout << " Rename Map         ";
    printColored("[A]", Color::CYAN);
    std::cout << " Configure Auto-Load\n";
    std::cout << "  ";
    printColored("[T]", Color::CYAN);
    std::cout << " Startup Pose       ";
    printColored("[R]", Color::CYAN);
    std::cout << " Refresh            ";
    printColored("[Q]", Color::CYAN);
    std::cout << " Quit\n";
    std::cout << "\n";

    std::cout.flush();
}

// Prompt for a text input line in normal (cooked) terminal mode
static std::string promptInput(TerminalMode& termMode, const std::string& prompt) {
    termMode.setNormalMode();
    showCursor();
    std::cout << prompt;
    std::cout.flush();

    std::string input;
    std::getline(std::cin, input);

    hideCursor();
    termMode.setRawMode();
    return input;
}

static void printOpResponse(bool opOK, const slamtec_aurora_sdk_persistence_map_op_response_t& response) {
    if (opOK && response.success) {
        printColored("SUCCESS", Color::GREEN);
        std::cout << ": " << response.message;
        if (response.filename[0]) {
            std::cout << " (file: " << response.filename << ")";
        }
        std::cout << "\n";
    } else {
        printColored("FAILED", Color::RED);
        std::cout << ": " << (response.message[0] ? response.message : "operation rejected") << "\n";
    }
}

static bool discoverAndSelectAuroraDevice(RemoteSDK* sdk, SDKServerConnectionDesc& selectedDeviceDesc)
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
            auto& connectionOption = serverList[i][j];
            std::cout << "  option " << j << ": " << connectionOption.toLocatorString() << std::endl;
        }
    }

    // select the first device
    selectedDeviceDesc = serverList[0];
    std::cout << "Selected first device: " << std::endl;
    return true;
}

int main(int argc, const char* argv[]) {
    const char* connectionString = nullptr;
    if (argc > 1) {
        connectionString = argv[1];
    }

    RemoteSDK* sdk = RemoteSDK::CreateSession();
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

    // The persistence map feature is optional -- check the device software feature bitmap
    {
        RemoteDeviceBasicInfo deviceInfo;
        uint64_t infoTimestamp = 0;
        bool infoOK = false;
        for (int retry = 0; retry < 10; ++retry) {
            if (sdk->dataProvider.getLastDeviceBasicInfo(deviceInfo, infoTimestamp)) {
                infoOK = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        if (!infoOK) {
            std::cerr << "Failed to retrieve the device basic info" << std::endl;
            sdk->disconnect();
            sdk->release();
            return 1;
        }

        if (!deviceInfo.isSupportPersistenceMap()) {
            std::cerr << "The persistence map feature is not supported by this device" << std::endl;
            sdk->disconnect();
            sdk->release();
            return 1;
        }
    }
    std::cout << "Persistence map feature is supported" << std::endl;
    std::cout << "Starting interactive console...\n" << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(1));

    // Setup terminal mode
    TerminalMode termMode;
    hideCursor();

    bool running = true;
    const auto refreshInterval = std::chrono::seconds(2);

    // Initial display
    printDashboard(sdk);
    auto lastRefresh = std::chrono::steady_clock::now();

    while (running) {
        // Auto-refresh every 2 seconds
        auto now = std::chrono::steady_clock::now();
        if (now - lastRefresh >= refreshInterval) {
            printDashboard(sdk);
            lastRefresh = std::chrono::steady_clock::now();
        }

        // Check for key press
        char key = getKeyPress();
        if (key != 0) {
            // Convert to lowercase
            if (key >= 'A' && key <= 'Z') {
                key = key + ('a' - 'A');
            }

            switch (key) {
                case 's': {
                    // Save the current VSLAM map to the device storage
                    clearScreen();
                    std::string filename = promptInput(termMode, "Enter the filename to save the current map as (empty for auto-generated): ");

                    std::cout << "Requesting the device to save the current map..." << std::endl;
                    slamtec_aurora_sdk_persistence_map_op_response_t response;
                    memset(&response, 0, sizeof(response));
                    bool opOK = sdk->persistenceMap.saveMap(filename, &response, 10000);
                    printOpResponse(opOK, response);
                    std::cout << "The save operation runs asynchronously on the device, check the progress in the dashboard" << std::endl;

                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    printDashboard(sdk);
                    lastRefresh = std::chrono::steady_clock::now();
                    break;
                }

                case 'l': {
                    // Load a map from the device storage
                    clearScreen();
                    std::string filename = promptInput(termMode, "Enter the filename of the map to load: ");
                    if (filename.empty()) {
                        printColored("CANCELLED: no filename given\n", Color::YELLOW);
                    } else {
                        // Loading replaces the map underneath the tracker, so the pose the device
                        // held before the load belongs to a map that no longer exists. A resume
                        // pose says where the tracker should recover in the NEW map instead.
                        std::string poseInput = promptInput(termMode,
                            "Resume pose in the loaded map as x,y,z[,qx,qy,qz,qw] (empty for the legacy behaviour): ");

                        std::cout << "Requesting the device to load map '" << filename << "'..." << std::endl;
                        std::cout << "NOTICE: loading replaces the current VSLAM map on the device" << std::endl;
                        slamtec_aurora_sdk_persistence_map_op_response_t response;
                        memset(&response, 0, sizeof(response));

                        bool opOK;
                        if (poseInput.empty()) {
                            opOK = sdk->persistenceMap.loadMap(filename, &response, 10000);
                        } else {
                            slamtec_aurora_sdk_pose_se3_t resumePose;
                            memset(&resumePose, 0, sizeof(resumePose));
                            resumePose.quaternion.w = 1.0;   // identity rotation by default
                            int parsed = sscanf(poseInput.c_str(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                                                &resumePose.translation.x, &resumePose.translation.y,
                                                &resumePose.translation.z, &resumePose.quaternion.x,
                                                &resumePose.quaternion.y, &resumePose.quaternion.z,
                                                &resumePose.quaternion.w);
                            if (parsed != 3 && parsed != 7) {
                                printColored("CANCELLED: could not parse the resume pose\n", Color::YELLOW);
                                std::this_thread::sleep_for(std::chrono::seconds(2));
                                printDashboard(sdk);
                                lastRefresh = std::chrono::steady_clock::now();
                                break;
                            }
                            std::cout << "Resume pose: " << poseToString(resumePose) << std::endl;
                            opOK = sdk->persistenceMap.loadMap(filename, resumePose, &response, 10000);
                        }
                        printOpResponse(opOK, response);
                        std::cout << "The load operation runs asynchronously on the device, check the progress in the dashboard" << std::endl;
                    }

                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    printDashboard(sdk);
                    lastRefresh = std::chrono::steady_clock::now();
                    break;
                }

                case 'd': {
                    // Delete a map file from the device storage
                    clearScreen();
                    std::string filename = promptInput(termMode, "Enter the filename of the map to DELETE: ");
                    if (filename.empty()) {
                        printColored("CANCELLED: no filename given\n", Color::YELLOW);
                    } else {
                        std::string confirm = promptInput(termMode, "Delete '" + filename + "' from the device storage? (y/N): ");
                        if (confirm == "y" || confirm == "Y") {
                            slamtec_aurora_sdk_persistence_map_op_response_t response;
                            memset(&response, 0, sizeof(response));
                            bool opOK = sdk->persistenceMap.deleteMap(filename, &response, 10000);
                            printOpResponse(opOK, response);
                        } else {
                            printColored("CANCELLED\n", Color::YELLOW);
                        }
                    }

                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    printDashboard(sdk);
                    lastRefresh = std::chrono::steady_clock::now();
                    break;
                }

                case 'n': {
                    // Rename a map file on the device storage
                    clearScreen();
                    std::string filename = promptInput(termMode, "Enter the current filename of the map: ");
                    std::string newFilename = promptInput(termMode, "Enter the new filename: ");
                    if (filename.empty() || newFilename.empty()) {
                        printColored("CANCELLED: both filenames are required\n", Color::YELLOW);
                    } else {
                        slamtec_aurora_sdk_persistence_map_op_response_t response;
                        memset(&response, 0, sizeof(response));
                        bool opOK = sdk->persistenceMap.renameMap(filename, newFilename, &response, 10000);
                        printOpResponse(opOK, response);
                    }

                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    printDashboard(sdk);
                    lastRefresh = std::chrono::steady_clock::now();
                    break;
                }

                case 'a': {
                    // Configure the auto-load-at-boot map. This owns only WHETHER auto-load runs
                    // and WHICH file it loads; the startup pose is configured separately with 'T'.
                    clearScreen();
                    std::string enableInput = promptInput(termMode, "Enable auto-load at device boot? (y/n): ");
                    if (enableInput == "y" || enableInput == "Y") {
                        std::string filename = promptInput(termMode, "Enter the filename of the map to auto-load: ");
                        if (filename.empty()) {
                            printColored("CANCELLED: no filename given\n", Color::YELLOW);
                        } else if (sdk->persistenceMap.setAutoLoad(true, filename, 10000)) {
                            printColored("SUCCESS", Color::GREEN);
                            std::cout << ": '" << filename << "' will be loaded automatically at device boot\n";
                        } else {
                            printColored("FAILED: could not configure auto-load\n", Color::RED);
                        }
                    } else if (enableInput == "n" || enableInput == "N") {
                        if (sdk->persistenceMap.setAutoLoad(false, "", 10000)) {
                            printColored("SUCCESS: auto-load disabled\n", Color::GREEN);
                        } else {
                            printColored("FAILED: could not configure auto-load\n", Color::RED);
                        }
                    } else {
                        printColored("CANCELLED\n", Color::YELLOW);
                    }

                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    printDashboard(sdk);
                    lastRefresh = std::chrono::steady_clock::now();
                    break;
                }

                case 't': {
                    // Configure where the device considers itself once the auto-loaded map is back.
                    // Writes disjoint fields from setAutoLoad, so neither call clears the other's work.
                    clearScreen();
                    std::cout << "Startup pose modes:\n";
                    std::cout << "  [0] NONE - the map loads and the device relocalizes as usual (the original behaviour)\n";
                    std::cout << "  [1] POI  - look a POI up by name in the freshly loaded map and force the pose onto it\n";
                    std::cout << "  [2] POSE - force the pose to a literal value\n\n";
                    std::string modeInput = promptInput(termMode, "Select the mode (0/1/2): ");

                    // all-zero is the documented default (no startup pose), so zero it first and
                    // fill in only the fields the chosen mode reads
                    slamtec_aurora_sdk_persistence_map_auto_load_options_t autoLoadOptions;
                    memset(&autoLoadOptions, 0, sizeof(autoLoadOptions));
                    bool ready = false;

                    if (modeInput == "0") {
                        autoLoadOptions.pose_mode = SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_NONE;
                        ready = true;
                    } else if (modeInput == "1") {
                        std::string poiName = promptInput(termMode, "Enter the POI name in the auto-loaded map: ");
                        if (poiName.empty()) {
                            printColored("CANCELLED: no POI name given\n", Color::YELLOW);
                        } else {
                            autoLoadOptions.pose_mode = SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POI;
                            snprintf(autoLoadOptions.poi_name, sizeof(autoLoadOptions.poi_name), "%s", poiName.c_str());
                            ready = true;
                            std::cout << "\nNOTICE: the name is resolved against the map that was just loaded.\n"
                                         "        If no POI carries it the map still comes up, only the pose is\n"
                                         "        skipped, and the reason is reported in the status.\n";
                        }
                    } else if (modeInput == "2") {
                        std::string poseInput = promptInput(termMode,
                            "Enter the startup pose as x,y,z[,qx,qy,qz,qw]: ");
                        slamtec_aurora_sdk_pose_se3_t pose;
                        memset(&pose, 0, sizeof(pose));
                        pose.quaternion.w = 1.0;   // identity rotation by default
                        int parsed = sscanf(poseInput.c_str(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                                            &pose.translation.x, &pose.translation.y, &pose.translation.z,
                                            &pose.quaternion.x, &pose.quaternion.y,
                                            &pose.quaternion.z, &pose.quaternion.w);
                        if (parsed != 3 && parsed != 7) {
                            printColored("CANCELLED: could not parse the pose\n", Color::YELLOW);
                        } else {
                            autoLoadOptions.pose_mode = SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POSE;
                            autoLoadOptions.pose = pose;
                            ready = true;
                        }
                    } else {
                        printColored("CANCELLED\n", Color::YELLOW);
                    }

                    if (ready) {
                        if (sdk->persistenceMap.setAutoLoadOptions(autoLoadOptions, 10000)) {
                            printColored("SUCCESS", Color::GREEN);
                            std::cout << ": startup pose mode set to "
                                      << autoLoadPoseModeToString(autoLoadOptions.pose_mode) << "\n";
                            std::cout << "Restart the device to see it come up there. The effective combination is\n"
                                         "shown as 'Auto Load' + 'Startup Pose' in the dashboard.\n";
                        } else {
                            printColored("FAILED: could not set the auto-load options\n", Color::RED);
                        }
                    }

                    std::this_thread::sleep_for(std::chrono::seconds(3));
                    printDashboard(sdk);
                    lastRefresh = std::chrono::steady_clock::now();
                    break;
                }

                case 'r': {
                    // Manual refresh
                    printDashboard(sdk);
                    lastRefresh = std::chrono::steady_clock::now();
                    break;
                }

                case 'q': {
                    // Quit
                    running = false;
                    break;
                }
            }
        }

        // Small sleep to avoid busy-waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Cleanup
    showCursor();
    clearScreen();

    std::cout << "Cleaning up...\n";
    sdk->disconnect();
    sdk->release();

    std::cout << "Goodbye!\n";

    return 0;
}
