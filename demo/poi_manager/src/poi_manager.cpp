/*
 * Copyright 2013-2026 SLAMTEC Co., Ltd.
 * Aurora Remote SDK - POI (Point Of Interest) Manager Demo (SDK 2.2)
 *
 * A POI marks a meaningful location of the map. The device anchors each POI to a keyframe,
 * so the POI pose keeps following the map while the map is being optimized.
 *
 * This demo drives the POIManager API from an interactive console:
 *   - add a POI at the device's current pose, or at a pose typed in
 *   - enumerate every POI, look one up by id or by name, or look several up in one batch
 *   - rename a POI, move it, change its user defined property, or update several in one batch
 *   - remove one POI, remove several in one batch, or clear them all
 *   - control the client side cache (lifetime, forced refresh)
 *   - follow POI changes without polling, through a POI update monitor watching every POI or
 *     only one of them
 *
 * Two things are worth watching while using it:
 *   - Query results are served from a client side cache whenever possible, so a query normally
 *     costs no network round trip. The cache is fed by the map syncing stream, so this demo
 *     enables map data syncing at startup.
 *   - The monitor reports every change, whoever made it: this client, another client, or the
 *     device itself when map optimization moves a POI. Move the device around with a POI in
 *     view and the monitor will report pose updates nobody asked for.
 */

#include "aurora_pubsdk_inc.h"

#include <chrono>
#include <cstring>
#include <ctime>
#include <deque>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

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

// -- Enum to string helpers ------------------------------------------------------------------

static const char* errorCodeToString(slamtec_aurora_sdk_errorcode_t code) {
    switch (code) {
        case SLAMTEC_AURORA_SDK_ERRORCODE_OK: return "OK";
        case SLAMTEC_AURORA_SDK_ERRORCODE_INVALID_ARGUMENT: return "INVALID_ARGUMENT";
        case SLAMTEC_AURORA_SDK_ERRORCODE_NOT_SUPPORTED: return "NOT_SUPPORTED";
        case SLAMTEC_AURORA_SDK_ERRORCODE_NOT_IMPLEMENTED: return "NOT_IMPLEMENTED";
        case SLAMTEC_AURORA_SDK_ERRORCODE_TIMEOUT: return "TIMEOUT";
        case SLAMTEC_AURORA_SDK_ERRORCODE_OP_FAILED: return "OP_FAILED";
        case SLAMTEC_AURORA_SDK_ERRORCODE_IO_ERROR: return "IO_ERROR";
        case SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY: return "NOT_READY";
        case SLAMTEC_AURORA_SDK_ERRORCODE_INSUFFICIENT_BUFFER: return "INSUFFICIENT_BUFFER";
        // new error codes in SDK 2.2, both raised by the POI operations
        case SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND: return "NOT_FOUND";
        case SLAMTEC_AURORA_SDK_ERRORCODE_ALREADY_EXIST: return "ALREADY_EXIST";
        default: return "UNKNOWN";
    }
}

// The generic error code maps several reasons onto the same value, so this is what to look at
// when the exact reason matters
static const char* poiStatusToString(slamtec_aurora_sdk_poi_status_t status) {
    switch (status) {
        case SLAMTEC_AURORA_SDK_POI_STATUS_OK: return "OK";
        case SLAMTEC_AURORA_SDK_POI_STATUS_NOT_FOUND: return "NOT_FOUND";
        case SLAMTEC_AURORA_SDK_POI_STATUS_NAME_ALREADY_EXISTS: return "NAME_ALREADY_EXISTS";
        case SLAMTEC_AURORA_SDK_POI_STATUS_NO_ANCHOR_KEYFRAME: return "NO_ANCHOR_KEYFRAME";
        case SLAMTEC_AURORA_SDK_POI_STATUS_MAP_SAVING: return "MAP_SAVING";
        case SLAMTEC_AURORA_SDK_POI_STATUS_INVALID_REQUEST: return "INVALID_REQUEST";
        case SLAMTEC_AURORA_SDK_POI_STATUS_NOT_READY: return "NOT_READY";
        case SLAMTEC_AURORA_SDK_POI_STATUS_INTERNAL_ERROR: return "INTERNAL_ERROR";
        case SLAMTEC_AURORA_SDK_POI_STATUS_POSE_UNAVAILABLE: return "POSE_UNAVAILABLE";
        case SLAMTEC_AURORA_SDK_POI_STATUS_TIMEOUT: return "TIMEOUT";
        case SLAMTEC_AURORA_SDK_POI_STATUS_NOT_CONNECTED: return "NOT_CONNECTED";
        case SLAMTEC_AURORA_SDK_POI_STATUS_NOT_SUPPORTED: return "NOT_SUPPORTED";
        case SLAMTEC_AURORA_SDK_POI_STATUS_FAILED: return "FAILED";
        default: return "UNKNOWN";
    }
}

static const char* workingStateToString(slamtec_aurora_sdk_working_state_t state) {
    switch (state) {
        case SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_LOST: return "TRACKING_LOST";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK: return "ON_TRACK";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_RECOVERING: return "RECOVERING";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_PAUSED: return "TRACKING_PAUSED";
        default: return "UNKNOWN";
    }
}

static std::string poiFlagsToString(slamtec_aurora_sdk_poi_flags_t flags) {
    if (flags & SLAMTEC_AURORA_SDK_POI_FLAG_POSE_STALE) {
        return "STALE";
    }
    return "-";
}

static std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto timeValue = std::chrono::system_clock::to_time_t(now);
    struct tm timeinfo;
#ifdef _WIN32
    localtime_s(&timeinfo, &timeValue);
#else
    localtime_r(&timeValue, &timeinfo);
#endif
    char buffer[16];
    strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
    return std::string(buffer);
}

// -- Event log shared between the SDK worker threads and the console -------------------------

struct LogEntry {
    std::string wallTime;
    std::string text;
};

static std::mutex gLogMutex;
static std::deque<LogEntry> gRecentEvents;
static const size_t MAX_RECENT_EVENTS = 8;
static size_t gMonitorEventCount = 0;
static size_t gDeviceEventCount = 0;

static void pushEvent(const std::string& text) {
    std::lock_guard<std::mutex> lock(gLogMutex);
    gRecentEvents.push_back(LogEntry{ getCurrentTimestamp(), text });
    while (gRecentEvents.size() > MAX_RECENT_EVENTS) {
        gRecentEvents.pop_front();
    }
}

// What the registered POI update monitor watches; only touched by the console thread
static std::string gMonitorScope = "every POI";

// The device pushes POI_UPDATED whenever the POI set changes. Clients caching POI data should
// refresh upon it; a POI update monitor (see below) reports the changes themselves instead.
class POIDeviceListener : public RemoteSDKListener {
public:
    virtual void onDeviceStatusChanged(uint64_t timestamp_ns, slamtec_aurora_sdk_device_status_t status) override {
        (void)timestamp_ns;
        if (status == SLAMTEC_AURORA_SDK_DEVICE_POI_UPDATED) {
            {
                std::lock_guard<std::mutex> lock(gLogMutex);
                gDeviceEventCount++;
            }
            pushEvent("[device] POI_UPDATED - the POI set changed on the device");
        }
    }
};

// -- Formatting ------------------------------------------------------------------------------

static std::string poseToString(const slamtec_aurora_sdk_pose_se3_t& pose) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3)
        << "t[" << pose.translation.x << ", " << pose.translation.y << ", " << pose.translation.z << "]"
        << " q[" << pose.quaternion.x << ", " << pose.quaternion.y << ", "
        << pose.quaternion.z << ", " << pose.quaternion.w << "]";
    return oss.str();
}

static std::string positionToString(const slamtec_aurora_sdk_pose_se3_t& pose) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << pose.translation.x << ", " << pose.translation.y << ", " << pose.translation.z;
    return oss.str();
}

static void printPOIDetail(const slamtec_aurora_sdk_poi_info_t& poi) {
    std::cout << "  id:          " << poi.poi_id << "\n";
    std::cout << "  name:        '" << poi.name << "'\n";
    std::cout << "  pose:        " << poseToString(poi.pose) << "\n";
    std::cout << "  property:    " << poi.property << "\n";
    std::cout << "  map id:      " << poi.map_id << "\n";
    std::cout << "  keyframe id: " << poi.keyframe_id << "\n";
    std::cout << "  flags:       " << poiFlagsToString(poi.flags);
    if (poi.flags & SLAMTEC_AURORA_SDK_POI_FLAG_POSE_STALE) {
        std::cout << " (the anchor keyframe is gone, the pose is the last known one)";
    }
    std::cout << "\n";
}

// The POI update monitor callback. It runs on an SDK worker thread: it must never block and
// must never call a POI operation, so it only appends to the event log.
static void onPOIMonitorEvent(slamtec_aurora_sdk_poi_monitor_event_t event, const slamtec_aurora_sdk_poi_info_t& poi) {
    {
        std::lock_guard<std::mutex> lock(gLogMutex);
        gMonitorEventCount++;
    }
    std::ostringstream oss;
    oss << "[monitor] "
        << (event == SLAMTEC_AURORA_SDK_POI_MONITOR_EVENT_REMOVED ? "REMOVED " : "UPDATED ")
        << "id=" << poi.poi_id << " name='" << poi.name << "' "
        << positionToString(poi.pose);
    pushEvent(oss.str());
}

// Reads the current pose, treating "no pose yet" as a failure.
// getCurrentPoseSE3WithTimestamp() succeeds with an all-zero pose and a zero timestamp before
// the device has produced one - right after connecting, or while the device has no sensor
// input. Taking that at face value would silently anchor a POI at the map origin, so the zero
// timestamp is what tells the two apart. waitMs gives a fresh session a moment to receive its
// first pose sample.
static bool readCurrentPose(RemoteSDK* sdk, slamtec_aurora_sdk_pose_se3_t& poseOut, int waitMs = 2000) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
    for (;;) {
        uint64_t timestamp = 0;
        if (sdk->dataProvider.getCurrentPoseSE3WithTimestamp(poseOut, timestamp) && timestamp != 0) {
            return true;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

// -- Dashboard -------------------------------------------------------------------------------

static void printDashboard(RemoteSDK* sdk, bool monitorActive) {
    clearScreen();

    setColor(Color::BOLD);
    setColor(Color::CYAN);
    std::cout << "================================================================================\n";
    std::cout << "        AURORA SDK - POI MANAGER                            [" << getCurrentTimestamp() << "]\n";
    std::cout << "================================================================================\n";
    setColor(Color::RESET);
    std::cout << "\n";

    // -- Tracking section --
    setColor(Color::BOLD);
    std::cout << "# DEVICE";
    setColor(Color::RESET);
    std::cout << "\n";
    std::cout << "-------------------------------------------------------------------------------\n";

    slamtec_aurora_sdk_tracking_status_desc_t trackingStatus;
    memset(&trackingStatus, 0, sizeof(trackingStatus));
    if (sdk->controller.getTrackingStatus(trackingStatus, 2000)) {
        std::cout << "  Working State:      ";
        printColored(workingStateToString(trackingStatus.working_state),
                     trackingStatus.working_state == SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK
                        ? Color::GREEN : Color::YELLOW);
        std::cout << "   Map ID: " << trackingStatus.current_map_id << "\n";
    } else {
        std::cout << "  Working State:      ";
        printColored("[unavailable]", Color::RED);
        std::cout << "\n";
    }

    slamtec_aurora_sdk_pose_se3_t currentPose;
    if (readCurrentPose(sdk, currentPose, 0)) {
        std::cout << "  Current Pose:       " << poseToString(currentPose) << "\n";
    } else {
        std::cout << "  Current Pose:       <no pose reported yet>\n";
    }

    {
        std::lock_guard<std::mutex> lock(gLogMutex);
        std::cout << "  POI Cache Lifetime: " << sdk->poi.getCacheLifetime() << " ms"
                  << "   Monitor: ";
        setColor(monitorActive ? Color::GREEN : Color::YELLOW);
        std::cout << (monitorActive ? "ON, watching " + gMonitorScope : std::string("OFF"));
        setColor(Color::RESET);
        std::cout << " (" << gMonitorEventCount << " events, "
                  << gDeviceEventCount << " POI_UPDATED)\n";
    }

    std::cout << "\n";

    // -- POI list section --
    setColor(Color::BOLD);
    std::cout << "# POINTS OF INTEREST";
    setColor(Color::RESET);
    std::cout << "\n";
    std::cout << "-------------------------------------------------------------------------------\n";

    std::vector<slamtec_aurora_sdk_poi_info_t> pois;
    slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    // use_cached_value = true: the client side cache answers this without a round trip whenever
    // it can, which is what makes a 2-second dashboard refresh cheap
    if (sdk->poi.getAll(pois, true, 3000, &errcode)) {
        std::cout << "  POI Count: " << pois.size() << "\n";
        if (!pois.empty()) {
            std::cout << "  +----+------------+--------------------------+--------------------------+-------+\n";
            std::cout << "  | #  | ID         | Name                     | Position (x, y, z)       | Flags |\n";
            std::cout << "  +----+------------+--------------------------+--------------------------+-------+\n";
            for (size_t i = 0; i < pois.size(); i++) {
                const auto& poi = pois[i];
                std::cout << "  | " << std::setw(2) << i << " | "
                          << std::setw(10) << poi.poi_id << " | "
                          << std::left << std::setw(24) << std::string(poi.name).substr(0, 24) << std::right << " | "
                          << std::left << std::setw(24) << positionToString(poi.pose).substr(0, 24) << std::right << " | "
                          << std::left << std::setw(5) << poiFlagsToString(poi.flags) << std::right << " |\n";
            }
            std::cout << "  +----+------------+--------------------------+--------------------------+-------+\n";
        }
    } else {
        std::cout << "  ";
        printColored(std::string("[Failed to enumerate the POIs: ") + errorCodeToString(errcode) + "]", Color::RED);
        std::cout << "\n";
    }

    std::cout << "\n";

    // -- Event log section --
    setColor(Color::BOLD);
    std::cout << "# RECENT EVENTS";
    setColor(Color::RESET);
    std::cout << "\n";
    std::cout << "-------------------------------------------------------------------------------\n";
    {
        std::lock_guard<std::mutex> lock(gLogMutex);
        if (gRecentEvents.empty()) {
            std::cout << "  (none yet)\n";
        } else {
            for (const auto& entry : gRecentEvents) {
                std::cout << "  [" << entry.wallTime << "] " << entry.text << "\n";
            }
        }
    }

    std::cout << "\n";

    // -- Controls --
    setColor(Color::BOLD);
    std::cout << "# CONTROLS";
    setColor(Color::RESET);
    std::cout << "\n";
    std::cout << "-------------------------------------------------------------------------------\n";
    static const char* controls[][2] = {
        { "[A]", "Add at current pose " }, { "[X]", "Add at typed pose   " }, { "[G]", "Get POI(s)" },
        { "[N]", "Rename POI          " }, { "[M]", "Move to current pose" }, { "[P]", "Set property" },
        { "[U]", "Batch set property  " }, { "[D]", "Delete POI          " }, { "[B]", "Batch delete" },
        { "[C]", "Clear ALL POIs      " }, { "[F]", "Refresh cache       " }, { "[L]", "Cache lifetime" },
        { "[O]", "Toggle monitor      " }, { "[R]", "Refresh             " }, { "[Q]", "Quit" },
    };
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); i++) {
        std::cout << ((i % 3) == 0 ? "  " : " ");
        printColored(controls[i][0], Color::CYAN);
        std::cout << " " << controls[i][1] << ((i % 3) == 2 ? "\n" : "");
    }
    std::cout << "\n";

    std::cout.flush();
}

// -- Console input ---------------------------------------------------------------------------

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

// A POI is addressed by its id when the id is not 0, by its name otherwise
static bool parseSelector(const std::string& text, slamtec_aurora_sdk_poi_selector_t& selectorOut,
                          std::string& descriptionOut) {
    if (text.empty()) {
        return false;
    }

    bool allDigits = text.find_first_not_of("0123456789") == std::string::npos;
    if (allDigits) {
        uint64_t poiId = strtoull(text.c_str(), nullptr, 10);
        if (poiId == 0) {
            return false;   // id 0 addresses nothing, the selector would fall back to the name
        }
        selectorOut = POIManager::makeSelector(poiId);
        descriptionOut = "id " + text;
    } else {
        selectorOut = POIManager::makeSelector(text);
        descriptionOut = "name '" + text + "'";
    }
    return true;
}

static bool promptSelector(TerminalMode& termMode, slamtec_aurora_sdk_poi_selector_t& selectorOut,
                           std::string& descriptionOut) {
    std::string input = promptInput(termMode, "Enter the POI id (a number) or its name: ");
    return parseSelector(input, selectorOut, descriptionOut);
}

// Several POIs, comma separated, each one addressed by id or by name
static bool promptSelectorList(TerminalMode& termMode, const std::string& prompt,
                               std::vector<slamtec_aurora_sdk_poi_selector_t>& selectorsOut,
                               std::vector<std::string>& descriptionsOut) {
    selectorsOut.clear();
    descriptionsOut.clear();
    std::istringstream iss(promptInput(termMode, prompt));
    std::string token;
    while (std::getline(iss, token, ',')) {
        // trim the spaces around the entry
        size_t begin = token.find_first_not_of(" \t");
        size_t end = token.find_last_not_of(" \t");
        if (begin == std::string::npos) continue;

        slamtec_aurora_sdk_poi_selector_t selector;
        std::string description;
        if (parseSelector(token.substr(begin, end - begin + 1), selector, description)) {
            selectorsOut.push_back(selector);
            descriptionsOut.push_back(description);
        }
    }
    return !selectorsOut.empty();
}

// A batch can partially succeed, and the per-item results say exactly which entries did
static void printItemResults(const std::vector<slamtec_aurora_sdk_poi_item_result_t>& itemResults,
                             const std::vector<std::string>& descriptions) {
    for (size_t i = 0; i < itemResults.size(); i++) {
        std::cout << "  " << (i < descriptions.size() ? descriptions[i] : std::string("?"))
                  << " -> id " << itemResults[i].poi_id << ", ";
        printColored(poiStatusToString(itemResults[i].status),
                     itemResults[i].status == SLAMTEC_AURORA_SDK_POI_STATUS_OK ? Color::GREEN : Color::RED);
        std::cout << "\n";
    }
}

static bool promptPose(TerminalMode& termMode, slamtec_aurora_sdk_pose_se3_t& poseOut) {
    memset(&poseOut, 0, sizeof(poseOut));
    poseOut.quaternion.w = 1.0;   // identity rotation by default

    std::string translation = promptInput(termMode, "Enter the position as x,y,z (in meters): ");
    if (translation.empty()) {
        return false;
    }
    if (sscanf(translation.c_str(), "%lf,%lf,%lf",
               &poseOut.translation.x, &poseOut.translation.y, &poseOut.translation.z) != 3) {
        printColored("Could not parse the position\n", Color::RED);
        return false;
    }

    std::string rotation = promptInput(termMode, "Enter the quaternion as qx,qy,qz,qw (empty for identity): ");
    if (!rotation.empty()) {
        if (sscanf(rotation.c_str(), "%lf,%lf,%lf,%lf",
                   &poseOut.quaternion.x, &poseOut.quaternion.y,
                   &poseOut.quaternion.z, &poseOut.quaternion.w) != 4) {
            printColored("Could not parse the quaternion\n", Color::RED);
            return false;
        }
    }
    return true;
}

static void reportResult(bool ok, slamtec_aurora_sdk_errorcode_t errcode, slamtec_aurora_sdk_poi_status_t status,
                         const std::string& successText) {
    if (ok) {
        printColored("SUCCESS", Color::GREEN);
        std::cout << ": " << successText << "\n";
    } else {
        printColored("FAILED", Color::RED);
        std::cout << ": error " << errorCodeToString(errcode)
                  << ", POI status " << poiStatusToString(status) << "\n";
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

    slamtec_aurora_sdk_version_info_t versionInfo;
    RemoteSDK::GetSDKInfo(versionInfo);
    std::cout << "Aurora SDK Version: " << versionInfo.sdk_version_string << std::endl;

    POIDeviceListener listener;
    RemoteSDK* sdk = RemoteSDK::CreateSession(&listener);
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

    // The POI cache is fed by the map syncing stream: without map data syncing every query is
    // sent to the device, and a registered monitor falls back to re-reading the POI set roughly
    // once per second instead of being event driven
    sdk->startBackgroundMapDataSyncing();
    std::cout << "Background map data syncing enabled (feeds the POI cache)" << std::endl;

    // Check whether the firmware knows about POIs at all
    {
        std::vector<slamtec_aurora_sdk_poi_info_t> pois;
        slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
        if (!sdk->poi.getAll(pois, false, 5000, &errcode)
            && errcode == SLAMTEC_AURORA_SDK_ERRORCODE_NOT_SUPPORTED) {
            std::cerr << "The POI feature is not supported by this device firmware" << std::endl;
            sdk->disconnect();
            sdk->release();
            return 1;
        }
        std::cout << "POI operations available, the device currently holds " << pois.size() << " POI(s)" << std::endl;
    }

    std::cout << "Starting interactive console...\n" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    TerminalMode termMode;
    hideCursor();

    // A POI update monitor reports every changed or removed POI through a callback, with no
    // application polling
    slamtec_aurora_sdk_errorcode_t monitorErrcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    RemotePOIMonitor monitor = sdk->poi.monitorUpdates(onPOIMonitorEvent, &monitorErrcode);

    if (monitor.isValid()) {
        // the monitor starts silent - it reports state as the SDK learns it. Refreshing the
        // cache right after registering delivers the current POI set as the initial population.
        sdk->poi.refreshCache(5000);
    } else {
        pushEvent(std::string("[monitor] registration failed: ") + errorCodeToString(monitorErrcode));
    }

    bool running = true;
    const auto refreshInterval = std::chrono::seconds(2);

    printDashboard(sdk, monitor.isValid());
    auto lastRefresh = std::chrono::steady_clock::now();

    while (running) {
        auto now = std::chrono::steady_clock::now();
        if (now - lastRefresh >= refreshInterval) {
            printDashboard(sdk, monitor.isValid());
            lastRefresh = std::chrono::steady_clock::now();
        }

        char key = getKeyPress();
        if (key != 0) {
            if (key >= 'A' && key <= 'Z') {
                key = key + ('a' - 'A');
            }

            slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
            slamtec_aurora_sdk_poi_status_t poiStatus = SLAMTEC_AURORA_SDK_POI_STATUS_OK;

            switch (key) {
                case 'a': {
                    // Add a POI at wherever the device currently is
                    clearScreen();
                    slamtec_aurora_sdk_pose_se3_t pose;
                    if (!readCurrentPose(sdk, pose)) {
                        printColored("FAILED: the device has not reported a pose yet\n", Color::RED);
                        break;
                    }
                    std::cout << "Current device pose: " << poseToString(pose) << "\n";
                    std::string name = promptInput(termMode, "Enter a name for the new POI (empty for an unnamed POI): ");
                    std::string propertyText = promptInput(termMode, "Enter the user defined property (empty for 0): ");
                    int32_t property = propertyText.empty() ? 0 : (int32_t)atoi(propertyText.c_str());

                    slamtec_aurora_sdk_poi_info_t created;
                    memset(&created, 0, sizeof(created));
                    bool ok = sdk->poi.add(name, pose, property, &created, 5000, &errcode, &poiStatus);
                    reportResult(ok, errcode, poiStatus,
                                 "POI created with id " + std::to_string(created.poi_id));
                    if (ok) {
                        printPOIDetail(created);
                    } else if (errcode == SLAMTEC_AURORA_SDK_ERRORCODE_ALREADY_EXIST) {
                        std::cout << "  A non empty POI name must be unique within the device.\n";
                    } else if (errcode == SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY) {
                        std::cout << "  The map has no keyframe to anchor the POI to yet.\n";
                    }
                    break;
                }

                case 'x': {
                    // Add a POI at a pose typed in
                    clearScreen();
                    slamtec_aurora_sdk_pose_se3_t pose;
                    if (!promptPose(termMode, pose)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    std::string name = promptInput(termMode, "Enter a name for the new POI (empty for an unnamed POI): ");

                    slamtec_aurora_sdk_poi_info_t created;
                    memset(&created, 0, sizeof(created));
                    bool ok = sdk->poi.add(name, pose, 0, &created, 5000, &errcode, &poiStatus);
                    reportResult(ok, errcode, poiStatus,
                                 "POI created with id " + std::to_string(created.poi_id));
                    if (ok) {
                        printPOIDetail(created);
                    }
                    break;
                }

                case 'g': {
                    // Look POIs up, going to the device rather than to the cache
                    clearScreen();
                    std::vector<slamtec_aurora_sdk_poi_selector_t> selectors;
                    std::vector<std::string> descriptions;
                    if (!promptSelectorList(termMode,
                            "Enter the POI id (a number) or name - several, comma separated, for a batch lookup: ",
                            selectors, descriptions)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }

                    if (selectors.size() == 1) {
                        slamtec_aurora_sdk_poi_info_t poi;
                        memset(&poi, 0, sizeof(poi));
                        // use_cached_value = false: always ask the device for the very latest pose
                        bool ok = sdk->poi.get(selectors[0], poi, false, 5000, &errcode, &poiStatus);
                        if (ok) {
                            std::cout << "POI found by " << descriptions[0] << ":\n";
                            printPOIDetail(poi);
                        } else {
                            reportResult(false, errcode, poiStatus, "");
                        }
                        break;
                    }

                    // One round trip for the whole batch. pois and itemResults line up with the
                    // selectors; a POI that did not resolve leaves a placeholder in pois
                    std::vector<slamtec_aurora_sdk_poi_info_t> pois;
                    std::vector<slamtec_aurora_sdk_poi_item_result_t> itemResults;
                    bool allOK = sdk->poi.getMulti(selectors, pois, false, 5000, &errcode, &itemResults);
                    std::cout << (allOK ? "Every POI was found" : "The batch did not fully succeed")
                              << " (error " << errorCodeToString(errcode) << ")\n";
                    printItemResults(itemResults, descriptions);
                    for (size_t i = 0; i < pois.size() && i < itemResults.size(); i++) {
                        if (itemResults[i].status == SLAMTEC_AURORA_SDK_POI_STATUS_OK) {
                            std::cout << "\n" << descriptions[i] << ":\n";
                            printPOIDetail(pois[i]);
                        }
                    }
                    break;
                }

                case 'n': {
                    // Rename a POI. An empty new name clears it, leaving the POI addressable by id only.
                    clearScreen();
                    slamtec_aurora_sdk_poi_selector_t selector;
                    std::string description;
                    if (!promptSelector(termMode, selector, description)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    std::string newName = promptInput(termMode, "Enter the new name (empty clears the name): ");

                    auto request = POIManager::makeUpdate(selector);
                    request.fields = SLAMTEC_AURORA_SDK_POI_FIELD_NAME;
                    snprintf(request.name, sizeof(request.name), "%s", newName.c_str());
                    bool ok = sdk->poi.update(request, nullptr, 5000, &errcode, &poiStatus);
                    reportResult(ok, errcode, poiStatus, "renamed the POI addressed by " + description);
                    break;
                }

                case 'm': {
                    // Move a POI to the device's current pose. The device re-anchors it to the
                    // keyframe closest to the new pose.
                    clearScreen();
                    slamtec_aurora_sdk_pose_se3_t pose;
                    if (!readCurrentPose(sdk, pose)) {
                        printColored("FAILED: the device has not reported a pose yet\n", Color::RED);
                        break;
                    }
                    std::cout << "Current device pose: " << poseToString(pose) << "\n";
                    slamtec_aurora_sdk_poi_selector_t selector;
                    std::string description;
                    if (!promptSelector(termMode, selector, description)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }

                    auto request = POIManager::makeUpdate(selector);
                    request.fields = SLAMTEC_AURORA_SDK_POI_FIELD_POSE;
                    request.pose = pose;
                    bool ok = sdk->poi.update(request, nullptr, 5000, &errcode, &poiStatus);
                    reportResult(ok, errcode, poiStatus, "moved the POI addressed by " + description);
                    break;
                }

                case 'p': {
                    // Change the user defined property of a POI
                    clearScreen();
                    slamtec_aurora_sdk_poi_selector_t selector;
                    std::string description;
                    if (!promptSelector(termMode, selector, description)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    std::string propertyText = promptInput(termMode, "Enter the new property value: ");
                    if (propertyText.empty()) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }

                    auto request = POIManager::makeUpdate(selector);
                    request.fields = SLAMTEC_AURORA_SDK_POI_FIELD_PROPERTY;
                    request.property = (int32_t)atoi(propertyText.c_str());
                    bool ok = sdk->poi.update(request, nullptr, 5000, &errcode, &poiStatus);
                    reportResult(ok, errcode, poiStatus, "updated the property of the POI addressed by " + description);
                    break;
                }

                case 'u': {
                    // Batch update: one request carrying an update per POI. Each update selects
                    // its own fields, so a batch may as well rename one POI and move another;
                    // here every entry sets the same property
                    clearScreen();
                    std::vector<slamtec_aurora_sdk_poi_selector_t> selectors;
                    std::vector<std::string> descriptions;
                    if (!promptSelectorList(termMode, "Enter the POIs to update (ids or names), comma separated: ",
                                            selectors, descriptions)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    std::string propertyText = promptInput(termMode, "Enter the new property value for all of them: ");
                    if (propertyText.empty()) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }

                    std::vector<slamtec_aurora_sdk_poi_update_t> updates;
                    for (const auto& selector : selectors) {
                        auto request = POIManager::makeUpdate(selector);
                        request.fields = SLAMTEC_AURORA_SDK_POI_FIELD_PROPERTY;
                        request.property = (int32_t)atoi(propertyText.c_str());
                        updates.push_back(request);
                    }

                    std::vector<slamtec_aurora_sdk_poi_item_result_t> itemResults;
                    bool allOK = sdk->poi.updateMulti(updates, &itemResults, 10000, &errcode);
                    std::cout << (allOK ? "Every POI was updated" : "The batch did not fully succeed")
                              << " (error " << errorCodeToString(errcode) << ")\n";
                    printItemResults(itemResults, descriptions);
                    break;
                }

                case 'd': {
                    // Remove one POI
                    clearScreen();
                    slamtec_aurora_sdk_poi_selector_t selector;
                    std::string description;
                    if (!promptSelector(termMode, selector, description)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    std::string confirm = promptInput(termMode, "Remove the POI addressed by " + description + "? (y/N): ");
                    if (confirm != "y" && confirm != "Y") {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    bool ok = sdk->poi.remove(selector, 5000, &errcode, &poiStatus);
                    reportResult(ok, errcode, poiStatus, "removed the POI addressed by " + description);
                    break;
                }

                case 'b': {
                    // Batch removal, which is where the per-item results matter: a batch can
                    // partially succeed, and item_results says exactly which entries did
                    clearScreen();
                    std::vector<slamtec_aurora_sdk_poi_selector_t> selectors;
                    std::vector<std::string> descriptions;
                    if (!promptSelectorList(termMode, "Enter the POIs to remove (ids or names), comma separated: ",
                                            selectors, descriptions)) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }

                    std::string confirm = promptInput(termMode,
                        "Remove " + std::to_string(selectors.size()) + " POI(s)? (y/N): ");
                    if (confirm != "y" && confirm != "Y") {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }

                    std::vector<slamtec_aurora_sdk_poi_item_result_t> itemResults;
                    bool allOK = sdk->poi.removeMulti(selectors, &itemResults, 10000, &errcode);
                    std::cout << (allOK ? "Every POI was removed" : "The batch did not fully succeed")
                              << " (error " << errorCodeToString(errcode) << ")\n";
                    printItemResults(itemResults, descriptions);
                    break;
                }

                case 'c': {
                    // Remove every POI stored by the device
                    clearScreen();
                    printColored("This removes EVERY POI stored by the device.\n", Color::YELLOW);
                    std::string confirm = promptInput(termMode, "Type 'clear' to confirm: ");
                    if (confirm != "clear") {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    bool ok = sdk->poi.clear(10000, &errcode, &poiStatus);
                    reportResult(ok, errcode, poiStatus, "every POI has been removed");
                    break;
                }

                case 'f': {
                    // Drop the cached POIs and re-read the set from the device
                    clearScreen();
                    std::cout << "Reloading the POI cache from the device..." << std::endl;
                    if (sdk->poi.refreshCache(5000)) {
                        printColored("SUCCESS: the cache now holds the device's current POI set\n", Color::GREEN);
                    } else {
                        printColored("FAILED: could not refresh the cache\n", Color::RED);
                    }
                    break;
                }

                case 'l': {
                    // The cache lifetime bounds how stale a cached POI may get. 0 disables the
                    // cache, i.e. makes every query reach the device.
                    clearScreen();
                    std::cout << "Current cache lifetime: " << sdk->poi.getCacheLifetime() << " ms\n";
                    std::string input = promptInput(termMode, "Enter the new lifetime in ms (0 disables the cache): ");
                    if (input.empty()) {
                        printColored("CANCELLED\n", Color::YELLOW);
                        break;
                    }
                    if (sdk->poi.setCacheLifetime(strtoull(input.c_str(), nullptr, 10))) {
                        printColored("SUCCESS", Color::GREEN);
                        std::cout << ": the cache lifetime is now " << sdk->poi.getCacheLifetime() << " ms\n";
                    } else {
                        printColored("FAILED: could not set the cache lifetime\n", Color::RED);
                    }
                    break;
                }

                case 'o': {
                    // Register / unregister the POI update monitor
                    clearScreen();
                    if (monitor.isValid()) {
                        // unregister() only returns once a callback in flight has finished, so
                        // whatever the callback captured is safe to destroy afterwards
                        monitor.unregister();
                        pushEvent("[monitor] unregistered");
                        printColored("The POI update monitor has been unregistered\n", Color::YELLOW);
                    } else {
                        // A monitor can watch every POI, or a single one addressed by id or by
                        // name. A name-addressed monitor follows its POI through a rename: the
                        // rename itself is still reported, later changes no longer match.
                        std::string input = promptInput(termMode,
                            "Enter a POI id or name to watch only that POI (empty watches every POI): ");
                        slamtec_aurora_sdk_poi_selector_t selector;
                        std::string description;
                        if (parseSelector(input, selector, description)) {
                            monitor = sdk->poi.monitorUpdates(selector, onPOIMonitorEvent, &errcode);
                            gMonitorScope = "the POI with " + description;
                        } else {
                            monitor = sdk->poi.monitorUpdates(onPOIMonitorEvent, &errcode);
                            gMonitorScope = "every POI";
                        }
                        if (monitor.isValid()) {
                            sdk->poi.refreshCache(5000);
                            printColored("The POI update monitor has been registered, watching " + gMonitorScope + "\n",
                                         Color::GREEN);
                        } else {
                            printColored(std::string("FAILED to register the monitor: ")
                                         + errorCodeToString(errcode) + "\n", Color::RED);
                        }
                    }
                    break;
                }

                case 'r': {
                    printDashboard(sdk, monitor.isValid());
                    lastRefresh = std::chrono::steady_clock::now();
                    continue;
                }

                case 'q': {
                    running = false;
                    continue;
                }

                default:
                    continue;
            }

            // give the operator a moment to read the result of the command
            std::cout << "\n(the dashboard refreshes in a moment)" << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(2));
            printDashboard(sdk, monitor.isValid());
            lastRefresh = std::chrono::steady_clock::now();
        }

        // Small sleep to avoid busy-waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // remove the monitor before the session goes away
    monitor.unregister();

    showCursor();
    clearScreen();

    std::cout << "Cleaning up...\n";
    sdk->stopBackgroundMapDataSyncing();
    sdk->disconnect();
    sdk->release();

    std::cout << "Goodbye!\n";
    return 0;
}
