/*
 *  SLAMTEC AURORA DEMO
 *  Localization pause/resume and force pose set (SDK 2.2)
 *
 *  Two capabilities built on one mechanism:
 *
 *  - Localization pause (freeze) stops the device without shutting it down and without
 *    losing the map. While paused, incoming sensor data is dropped, the pose output is
 *    held at its last value and the map is left untouched. The device reports the working
 *    state TRACKING_PAUSED.
 *  - Force pose set tells the device where it is, so tracking continues from that pose
 *    instead of having to relocalize from scratch.
 *
 *  A force pose IS a resume carrying the force-pose recovery, so both go through the same
 *  device state machine and expose the same status fields.
 *
 *  IMPORTANT: force pose ASSERTS, it does not verify. The device adopts the supplied pose
 *  unconditionally and only then checks it against the frames that follow. A wrong pose is
 *  accepted first and rejected a few frames later, after which the device falls through to
 *  relocalization, so the pose output during that window is not trustworthy. The SDK performs
 *  no plausibility check on the caller's pose.
 *
 *  This demo drives every entry point of the feature through subcommands:
 *    status        - the on-demand tracking status snapshot
 *    pause-resume  - pause in place and come back at the same pose        (the "docking" story)
 *    force-pose    - pause, get moved to a known spot, resume asserting it (the "carried to a POI" story)
 *    relocalize    - pause, get moved anywhere, resume by relocalizing     (the "no idea where it is" story)
 *    set-pose      - force the pose while tracking keeps running (no pause at all)
 *    startup-pose  - where the device comes up after an auto-load at boot
 */

#include <iostream>

#include "aurora_pubsdk_inc.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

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
    std::cout << "Selected first device: " << std::endl;
    return true;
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
        // new error codes in SDK 2.2
        case SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND: return "NOT_FOUND";
        case SLAMTEC_AURORA_SDK_ERRORCODE_ALREADY_EXIST: return "ALREADY_EXIST";
        default: return "UNKNOWN";
    }
}

static const char* workingStateToString(slamtec_aurora_sdk_working_state_t state) {
    switch (state) {
        case SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_LOST: return "TRACKING_LOST";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK: return "ON_TRACK";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_RECOVERING: return "RECOVERING";
        // new in SDK 2.2: reported while localization is frozen or a map load holds sensor ingress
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

static const char* trackingStatusToString(uint32_t status) {
    switch (status) {
        case SLAMTEC_AURORA_TRACKING_STATUS_UNKNOWN: return "UNKNOWN";
        case SLAMTEC_AURORA_TRACKING_STATUS_SYS_NOT_READY: return "SYS_NOT_READY";
        case SLAMTEC_AURORA_TRACKING_STATUS_NOT_INIT: return "NOT_INIT";
        case SLAMTEC_AURORA_TRACKING_STATUS_NO_IMG: return "NO_IMG";
        case SLAMTEC_AURORA_TRACKING_STATUS_OK: return "OK";
        case SLAMTEC_AURORA_TRACKING_STATUS_LOST: return "LOST";
        case SLAMTEC_AURORA_TRACKING_STATUS_LOST_RECOVERED: return "LOST_RECOVERED";
        default: return "UNKNOWN";
    }
}

// The mapping flags are the streamed view of the same state machine. The three LOCALIZATION_*
// flags are new in SDK 2.2: FREEZING and RESUMING are transitional and usually too short-lived
// to catch, FROZEN is held for as long as the device is paused.
static std::string mappingFlagsToString(slamtec_aurora_sdk_mapping_flag_t flags) {
    static const struct {
        uint32_t bit;
        const char* name;
    } names[] = {
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOC_MODE, "LOC_MODE" },
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_LC_DISABLED, "LC_DISABLED" },
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_GBA_RUNNING, "GBA_RUNNING" },
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOCALIZATION_FREEZING, "FREEZING" },
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOCALIZATION_FROZEN, "FROZEN" },
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOCALIZATION_RESUMING, "RESUMING" },
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOSTED, "LOST" },
        { SLAMTEC_AURORA_SDK_MAPPING_FLAG_STORAGE_IN_PROGRESS, "STORAGE_IN_PROGRESS" },
    };

    std::string text;
    for (const auto& entry : names) {
        if (flags & entry.bit) {
            if (!text.empty()) text += "|";
            text += entry.name;
        }
    }
    return text.empty() ? "NONE" : text;
}

static const char* autoLoadPoseModeToString(slamtec_aurora_sdk_map_auto_load_pose_mode_t mode) {
    switch (mode) {
        case SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_NONE: return "NONE";
        case SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POI: return "POI";
        case SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POSE: return "POSE";
        default: return "UNKNOWN";
    }
}

// -- Pose helpers ----------------------------------------------------------------------------

static std::string poseToString(const slamtec_aurora_sdk_pose_se3_t& pose) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3)
        << "t[" << pose.translation.x << ", " << pose.translation.y << ", " << pose.translation.z << "]"
        << " q[" << pose.quaternion.x << ", " << pose.quaternion.y << ", "
        << pose.quaternion.z << ", " << pose.quaternion.w << "]";
    return oss.str();
}

static double poseDistance(const slamtec_aurora_sdk_pose_se3_t& a, const slamtec_aurora_sdk_pose_se3_t& b) {
    double dx = a.translation.x - b.translation.x;
    double dy = a.translation.y - b.translation.y;
    double dz = a.translation.z - b.translation.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// parse a comma separated list of floats, e.g. "1.0,2.0,3.0,0,0,0,1"
static bool parseFloatList(const std::string& text, std::vector<double>& valuesOut, size_t expectedCount) {
    valuesOut.clear();
    std::istringstream iss(text);
    std::string token;
    while (std::getline(iss, token, ',')) {
        try {
            valuesOut.push_back(std::stod(token));
        } catch (...) {
            return false;
        }
    }
    return valuesOut.size() == expectedCount;
}

// -- Command line ----------------------------------------------------------------------------

struct Options {
    std::string command;
    std::string serverLocator;
    bool autoSelectDevice = true;

    // pose selection
    std::string poiName;
    bool hasLiteralPose = false;
    slamtec_aurora_sdk_pose_se3_t literalPose;
    bool hasOffset = false;
    double offset[3] = { 0, 0, 0 };

    // timings
    int holdSeconds = 10;
    int timeoutSeconds = 30;

    // recovery tuning; 0 means "use the device default"
    float searchRadius = 0.0f;
    uint32_t maxCandidates = 0;
    int32_t mapId = -1;

    bool noHint = false;         // relocalize: send no pose hint at all
    bool assumeYes = false;      // do not wait for the operator to press ENTER
    bool watch = false;          // status: keep polling

    // startup-pose
    std::string autoLoadMapFile;
    bool setAutoLoadFile = false;
    bool disableAutoLoad = false;
    bool setPoseModeNone = false;
};

static void showHelp() {
    std::cout <<
        "Usage: localization_control [options] <command>\n"
        "\n"
        "Commands:\n"
        "  status         Print the on-demand tracking status snapshot (add --watch to keep polling)\n"
        "  pause-resume   Pause localization in place, hold, then resume with LAST_POSE\n"
        "  force-pose     Pause, let the operator move the device, then resume asserting a known pose\n"
        "  relocalize     Pause, let the operator move the device, then resume by relocalizing\n"
        "  set-pose       Force the pose while tracking keeps running (no pause)\n"
        "  startup-pose   Show, or configure, where the device comes up after the boot auto-load\n"
        "\n"
        "Pose selection (force-pose / relocalize / set-pose / startup-pose):\n"
        "  --poi <name>                 Use the recorded pose of this POI\n"
        "  --pose x,y,z,qx,qy,qz,qw     Use this literal pose (Twb, base in world)\n"
        "  --offset dx,dy,dz            Shift the selected pose - use it to demo a deliberately WRONG pose\n"
        "\n"
        "Options:\n"
        "  -s, --server <locator>       Device locator, e.g. 192.168.11.1 (default: auto discover)\n"
        "  --hold-sec <n>               How long pause-resume holds the pause (default: 10)\n"
        "  --timeout-sec <n>            How long to watch the recovery settle (default: 30)\n"
        "  --search-radius <meters>     Candidate search radius, 0 uses the device default\n"
        "  --max-candidates <n>         Candidate keyframes to score, 0 uses the device default\n"
        "  --map-id <n>                 Target map id, negative selects automatically\n"
        "  --no-hint                    relocalize: send no pose hint, search the whole map\n"
        "  --watch                      status: keep polling until Ctrl-C\n"
        "  -y, --yes                    Do not wait for the operator to press ENTER (scripted runs)\n"
        "  -h, --help                   Show this help message\n"
        "\n"
        "startup-pose options:\n"
        "  --map <filename>             Enable auto-load of this map file at boot\n"
        "  --disable                    Disable auto-load\n"
        "  --pose-mode-none             Clear the startup pose (the map loads, the device relocalizes as usual)\n"
        "\n"
        "Examples:\n"
        "  localization_control -s 192.168.11.1 status --watch\n"
        "  localization_control -s 192.168.11.1 pause-resume --hold-sec 15\n"
        "  localization_control -s 192.168.11.1 force-pose --poi DOCK\n"
        "  localization_control -s 192.168.11.1 force-pose --poi DOCK --offset 3,3,0   # the wrong-pose case\n"
        "  localization_control -s 192.168.11.1 relocalize --poi DOCK\n"
        "  localization_control -s 192.168.11.1 relocalize --no-hint\n"
        "  localization_control -s 192.168.11.1 startup-pose --map auroramap.stcm --poi DOCK\n"
        << std::endl;
}

static bool parseOptions(int argc, const char** argv, Options& options) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto needValue = [&](const char* name) -> const char* {
            if (i + 1 >= argc) {
                std::cerr << "Error: " << name << " requires a value" << std::endl;
                return nullptr;
            }
            return argv[++i];
        };

        if (arg == "-h" || arg == "--help") {
            showHelp();
            return false;
        } else if (arg == "-s" || arg == "--server") {
            const char* value = needValue("--server");
            if (!value) return false;
            options.serverLocator = value;
            options.autoSelectDevice = false;
        } else if (arg == "--poi") {
            const char* value = needValue("--poi");
            if (!value) return false;
            options.poiName = value;
        } else if (arg == "--pose") {
            const char* value = needValue("--pose");
            if (!value) return false;
            std::vector<double> parts;
            if (!parseFloatList(value, parts, 7)) {
                std::cerr << "Error: --pose expects x,y,z,qx,qy,qz,qw" << std::endl;
                return false;
            }
            memset(&options.literalPose, 0, sizeof(options.literalPose));
            options.literalPose.translation.x = parts[0];
            options.literalPose.translation.y = parts[1];
            options.literalPose.translation.z = parts[2];
            options.literalPose.quaternion.x = parts[3];
            options.literalPose.quaternion.y = parts[4];
            options.literalPose.quaternion.z = parts[5];
            options.literalPose.quaternion.w = parts[6];
            options.hasLiteralPose = true;
        } else if (arg == "--offset") {
            const char* value = needValue("--offset");
            if (!value) return false;
            std::vector<double> parts;
            if (!parseFloatList(value, parts, 3)) {
                std::cerr << "Error: --offset expects dx,dy,dz" << std::endl;
                return false;
            }
            options.offset[0] = parts[0];
            options.offset[1] = parts[1];
            options.offset[2] = parts[2];
            options.hasOffset = true;
        } else if (arg == "--hold-sec") {
            const char* value = needValue("--hold-sec");
            if (!value) return false;
            options.holdSeconds = atoi(value);
        } else if (arg == "--timeout-sec") {
            const char* value = needValue("--timeout-sec");
            if (!value) return false;
            options.timeoutSeconds = atoi(value);
        } else if (arg == "--search-radius") {
            const char* value = needValue("--search-radius");
            if (!value) return false;
            options.searchRadius = (float)atof(value);
        } else if (arg == "--max-candidates") {
            const char* value = needValue("--max-candidates");
            if (!value) return false;
            options.maxCandidates = (uint32_t)atoi(value);
        } else if (arg == "--map-id") {
            const char* value = needValue("--map-id");
            if (!value) return false;
            options.mapId = (int32_t)atoi(value);
        } else if (arg == "--map") {
            const char* value = needValue("--map");
            if (!value) return false;
            options.autoLoadMapFile = value;
            options.setAutoLoadFile = true;
        } else if (arg == "--disable") {
            options.disableAutoLoad = true;
        } else if (arg == "--pose-mode-none") {
            options.setPoseModeNone = true;
        } else if (arg == "--no-hint") {
            options.noHint = true;
        } else if (arg == "--watch") {
            options.watch = true;
        } else if (arg == "-y" || arg == "--yes") {
            options.assumeYes = true;
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Error: unknown option '" << arg << "'" << std::endl;
            return false;
        } else if (options.command.empty()) {
            options.command = arg;
        } else {
            std::cerr << "Error: unexpected argument '" << arg << "'" << std::endl;
            return false;
        }
    }

    if (options.command.empty()) {
        std::cerr << "Error: no command given" << std::endl;
        showHelp();
        return false;
    }
    return true;
}

// -- Tracking status watching ----------------------------------------------------------------

// Counts the tracking frames delivered by the per-frame stream, so the demo can show that the
// stream really is silent while the device is paused - a demo watching only the stream would
// look like a hang
class TrackingStreamListener : public RemoteSDKListener {
public:
    volatile uint64_t frameCount = 0;
    volatile uint64_t onTrackFrameCount = 0;
    volatile bool mappingFlagsReceived = false;

    virtual void onTrackingData(const RemoteTrackingFrameInfo& info) override {
        frameCount++;
        if (info.trackingInfo.working_state == SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK) {
            onTrackFrameCount++;
        }
    }

    // until the first push arrives, getMappingFlags() reads back an all-zero value that looks
    // like a real answer
    virtual void onNewMappingFlags(slamtec_aurora_sdk_mapping_flag_t flags) override {
        (void)flags;
        mappingFlagsReceived = true;
    }
};

static bool fetchTrackingStatus(RemoteSDK* sdk, slamtec_aurora_sdk_tracking_status_desc_t& statusOut) {
    memset(&statusOut, 0, sizeof(statusOut));
    slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    if (!sdk->controller.getTrackingStatus(statusOut, 5000, &errcode)) {
        std::cerr << "Failed to get the tracking status: " << errorCodeToString(errcode) << std::endl;
        return false;
    }
    return true;
}

// The device keeps pushing the mapping flags while it is paused - unlike the per-frame tracking
// stream - so the cached value read here stays current throughout
static slamtec_aurora_sdk_mapping_flag_t fetchMappingFlags(RemoteSDK* sdk) {
    slamtec_aurora_sdk_mapping_flag_t flags = SLAMTEC_AURORA_SDK_MAPPING_FLAG_NONE;
    sdk->dataProvider.getMappingFlags(flags);
    return flags;
}

static std::string trackingStatusLine(const slamtec_aurora_sdk_tracking_status_desc_t& status,
                                      slamtec_aurora_sdk_mapping_flag_t mappingFlags) {
    std::ostringstream oss;
    oss << "working_state=" << workingStateToString(status.working_state)
        << " tracking_status=" << trackingStatusToString(status.tracking_status)
        << " pose_recovery=" << poseRecoveryStatusToString(status.pose_recovery_status)
        << " map_id=" << status.current_map_id
        << " flags=" << mappingFlagsToString(mappingFlags);
    return oss.str();
}

// Reads the current pose, treating "no pose yet" as a failure.
// getCurrentPoseSE3WithTimestamp() succeeds with an all-zero pose and a zero timestamp before
// the device has produced one - right after a resume, or on a device with no sensor input.
// Taking that at face value reports a confident pose at the map origin, which is worse than
// admitting there is none, so the zero timestamp is what distinguishes the two.
// A freshly connected session has not received a pose sample yet, so a query issued right
// after connect() legitimately has nothing to return. Give the stream a moment rather than
// reporting "no pose" for what is really "not yet".
static bool readCurrentPose(RemoteSDK* sdk, slamtec_aurora_sdk_pose_se3_t& poseOut,
                            int waitMs = 2000) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
    for (;;) {
        uint64_t timestamp = 0;
        if (sdk->dataProvider.getCurrentPoseSE3WithTimestamp(poseOut, timestamp) && timestamp != 0) {
            return true;
        }
        if (std::chrono::steady_clock::now() >= deadline || isCtrlC) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

static void printCurrentPose(RemoteSDK* sdk, const char* prefix) {
    slamtec_aurora_sdk_pose_se3_t pose;
    if (readCurrentPose(sdk, pose)) {
        std::cout << prefix << poseToString(pose) << std::endl;
    } else {
        std::cout << prefix << "<no pose reported yet>" << std::endl;
    }
}

// Polls the tracking status and prints every transition. Returns once the predicate accepts the
// status, or after timeoutSeconds. The status snapshot stays answerable while the device is
// paused, which is exactly why the demo polls it instead of watching the per-frame stream.
// Some callers watch for a fixed duration on purpose and have no state to wait for; they pass
// reportTimeout = false so the run does not end on a line that reads like a failure.
template <typename Predicate>
static bool watchTrackingStatus(RemoteSDK* sdk, int timeoutSeconds, Predicate accept,
                                slamtec_aurora_sdk_tracking_status_desc_t* finalStatusOut = nullptr,
                                bool reportTimeout = true) {
    auto startTime = std::chrono::steady_clock::now();
    auto deadline = startTime + std::chrono::seconds(timeoutSeconds);
    std::string lastLine;
    bool accepted = false;

    while (!isCtrlC) {
        slamtec_aurora_sdk_tracking_status_desc_t status;
        if (fetchTrackingStatus(sdk, status)) {
            slamtec_aurora_sdk_mapping_flag_t mappingFlags = fetchMappingFlags(sdk);
            std::string line = trackingStatusLine(status, mappingFlags);
            if (line != lastLine) {
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startTime).count();
                std::cout << "  [t+" << std::fixed << std::setprecision(2) << (elapsed / 1000.0) << "s] "
                          << line << std::endl;
                lastLine = line;
            }
            if (finalStatusOut) {
                *finalStatusOut = status;
            }
            if (accept(status, mappingFlags)) {
                accepted = true;
                break;
            }
        }

        if (std::chrono::steady_clock::now() >= deadline) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    if (!accepted && !isCtrlC && reportTimeout) {
        std::cout << "  (timed out after " << timeoutSeconds << "s)" << std::endl;
    }
    return accepted;
}

// The working state comes from the status snapshot, the mapping flags from the device's own
// push, so the two views can disagree for about 100 ms around every transition. Waiting for
// both keeps the demo from reporting ON_TRACK while the flags still say FROZEN.
static bool isPaused(const slamtec_aurora_sdk_tracking_status_desc_t& status,
                     slamtec_aurora_sdk_mapping_flag_t mappingFlags) {
    return status.working_state == SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_PAUSED
        && (mappingFlags & SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOCALIZATION_FROZEN);
}

// Set from the freeze request until the resume flow - recovery included - has finished
static const slamtec_aurora_sdk_mapping_flag_t kPauseFlags = SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOCALIZATION_FREEZING
    | SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOCALIZATION_FROZEN
    | SLAMTEC_AURORA_SDK_MAPPING_FLAG_LOCALIZATION_RESUMING;

static bool isBackOnTrack(const slamtec_aurora_sdk_tracking_status_desc_t& status,
                          slamtec_aurora_sdk_mapping_flag_t mappingFlags) {
    return status.working_state == SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK
        && !(mappingFlags & kPauseFlags);
}

// pose_recovery_status first reports the verdict on the asserted pose. After a pause, the resume
// flow then falls through to relocalization and the status reports the outcome of the whole
// recovery: FAILED within a few frames, turning SUCCEED if the fallback recovers the device - so
// FAILED is only final once the RESUMING flag has cleared. A force pose sent while running has
// no resume flow around it, so its FAILED is final at once. A map reset during the recovery
// clears it altogether: the flow then ends with the status back at NONE, and no verdict.
static bool isRecoveryConcluded(const slamtec_aurora_sdk_tracking_status_desc_t& status,
                                slamtec_aurora_sdk_mapping_flag_t mappingFlags) {
    return status.pose_recovery_status != SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_IN_PROGRESS
        && !(mappingFlags & kPauseFlags);
}

// Watches a force pose to its conclusion and explains the outcome
static void watchPoseRecovery(RemoteSDK* sdk, int timeoutSeconds) {
    slamtec_aurora_sdk_tracking_status_desc_t finalStatus;
    memset(&finalStatus, 0, sizeof(finalStatus));
    bool sawRejection = false;
    // the status still holds the previous request's verdict until the device takes this one, so
    // a verdict only counts once this request has been seen IN_PROGRESS
    bool sawInProgress = false;
    bool concluded = watchTrackingStatus(sdk, timeoutSeconds,
        [&sawRejection, &sawInProgress](const slamtec_aurora_sdk_tracking_status_desc_t& s,
                                        slamtec_aurora_sdk_mapping_flag_t flags) {
            if (s.pose_recovery_status == SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_IN_PROGRESS) {
                sawInProgress = true;
            } else if (s.pose_recovery_status == SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_FAILED && sawInProgress) {
                sawRejection = true;
            }
            return sawInProgress && isRecoveryConcluded(s, flags);
        }, &finalStatus);

    bool failed = concluded && finalStatus.pose_recovery_status == SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_FAILED;
    bool cleared = concluded && finalStatus.pose_recovery_status == SLAMTEC_AURORA_SDK_POSE_RECOVERY_STATUS_NONE;
    if (failed || cleared) {
        // the device is left lost, and its ordinary tracking-lost handling takes over from
        // there - follow it for a moment to see where it ends up
        std::cout << "      The recovery ended without a successful verdict; following the device for 5s..." << std::endl;
        watchTrackingStatus(sdk, 5,
            [](const slamtec_aurora_sdk_tracking_status_desc_t&, slamtec_aurora_sdk_mapping_flag_t) { return false; },
            &finalStatus, false);
    }

    printCurrentPose(sdk, "      current pose: ");
    std::cout << "\nOutcome: pose recovery " << poseRecoveryStatusToString(finalStatus.pose_recovery_status)
              << ", working state " << workingStateToString(finalStatus.working_state) << std::endl;
    if (!concluded) {
        std::cout << "The recovery was still running when the watch ended - follow it with 'status --watch'." << std::endl;
    } else if (cleared) {
        std::cout << "The recovery ended without a verdict: the device reset its active map while recovering,\n"
                     "which clears the recovery state. Its ordinary tracking-lost handling carries on from there\n"
                     "- the working state above says where that has got to." << std::endl;
    } else if (!failed && !sawRejection) {
        std::cout << "The asserted pose was verified against the frames that followed." << std::endl;
    } else if (!failed) {
        std::cout << "The asserted pose did NOT verify. The resume fell through to relocalization, which\n"
                     "recovered the device - the pose now comes from relocalization, not from the assertion." << std::endl;
    } else if (finalStatus.working_state == SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK) {
        std::cout << "The asserted pose did NOT verify and the device went lost at it; ordinary relocalization\n"
                     "then recovered it. pose_recovery_status stays FAILED: it reports the fate of the request,\n"
                     "not where the device ended up." << std::endl;
    } else {
        std::cout << "The asserted pose did NOT verify and the device has not recovered yet. The map is NOT\n"
                     "reset, so relocalization can still bring it back." << std::endl;
    }
}

static void waitForOperator(const Options& options, const std::string& message) {
    if (options.assumeYes) {
        std::cout << message << " [--yes given, continuing immediately]" << std::endl;
        return;
    }
    std::cout << message << std::endl;
    std::cout << ">>> Press ENTER when done..." << std::flush;
    std::string dummy;
    std::getline(std::cin, dummy);
}

// -- Pose resolution -------------------------------------------------------------------------

// Resolves the target pose from --poi or --pose, then applies --offset.
// The POI API hands back the same Twb convention the resume request expects, so a POI pose can
// be passed straight through.
static bool resolveTargetPose(RemoteSDK* sdk, const Options& options, slamtec_aurora_sdk_pose_se3_t& poseOut) {
    if (!options.poiName.empty()) {
        slamtec_aurora_sdk_poi_info_t poi;
        memset(&poi, 0, sizeof(poi));
        slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
        // use_cached_value = false: always ask the device, so the pose is the current one
        if (!sdk->poi.getByName(options.poiName, poi, false, 5000, &errcode)) {
            std::cerr << "Failed to read POI '" << options.poiName << "': "
                      << errorCodeToString(errcode) << std::endl;
            return false;
        }
        poseOut = poi.pose;
        std::cout << "POI '" << poi.name << "' (id " << poi.poi_id << ", map " << poi.map_id
                  << "): " << poseToString(poseOut) << std::endl;
        if (poi.flags & SLAMTEC_AURORA_SDK_POI_FLAG_POSE_STALE) {
            std::cout << "  NOTICE: the POI pose is stale, its anchor keyframe is gone" << std::endl;
        }
    } else if (options.hasLiteralPose) {
        poseOut = options.literalPose;
        std::cout << "Using the pose given on the command line: " << poseToString(poseOut) << std::endl;
    } else {
        std::cerr << "Error: this command needs a target pose, pass --poi <name> or --pose x,y,z,qx,qy,qz,qw"
                  << std::endl;
        return false;
    }

    if (options.hasOffset) {
        poseOut.translation.x += options.offset[0];
        poseOut.translation.y += options.offset[1];
        poseOut.translation.z += options.offset[2];
        std::cout << "Applied --offset, the pose sent to the device is: " << poseToString(poseOut) << std::endl;
        std::cout << "  NOTICE: an offset pose is meant to demonstrate the WRONG-pose path" << std::endl;
    }
    return true;
}

// -- Commands --------------------------------------------------------------------------------

static int cmdStatus(RemoteSDK* sdk, const Options& options) {
    if (!options.watch) {
        slamtec_aurora_sdk_tracking_status_desc_t status;
        if (!fetchTrackingStatus(sdk, status)) {
            return 1;
        }
        std::cout << "Tracking status snapshot:" << std::endl;
        std::cout << "  tracking_status:      " << trackingStatusToString(status.tracking_status) << std::endl;
        std::cout << "  working_state:        " << workingStateToString(status.working_state) << std::endl;
        std::cout << "  pose_recovery_status: " << poseRecoveryStatusToString(status.pose_recovery_status) << std::endl;
        std::cout << "  current_map_id:       " << status.current_map_id << std::endl;
        std::cout << "  mapping_flags:        " << mappingFlagsToString(fetchMappingFlags(sdk)) << std::endl;
        printCurrentPose(sdk, "  current pose:         ");
        return 0;
    }

    std::cout << "Watching the tracking status, press Ctrl-C to stop..." << std::endl;
    // never accept, so the watch runs until Ctrl-C or the (huge) timeout
    watchTrackingStatus(sdk, 24 * 3600,
        [](const slamtec_aurora_sdk_tracking_status_desc_t&, slamtec_aurora_sdk_mapping_flag_t) { return false; }, nullptr, false);
    return 0;
}

// The "docking" story: pause in place, hold, come back at the same pose.
static int cmdPauseResume(RemoteSDK* sdk, const Options& options, TrackingStreamListener& listener) {
    std::cout << "== Pause and resume in place ==" << std::endl;

    std::cout << "\n[1/5] Waiting for the device to be ON_TRACK..." << std::endl;
    if (!watchTrackingStatus(sdk, options.timeoutSeconds, [](const slamtec_aurora_sdk_tracking_status_desc_t& s, slamtec_aurora_sdk_mapping_flag_t) {
            return s.working_state == SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK;
        })) {
        std::cerr << "The device did not reach ON_TRACK, cannot demonstrate the pause" << std::endl;
        return 1;
    }

    slamtec_aurora_sdk_pose_se3_t poseBefore;
    bool hasPoseBefore = readCurrentPose(sdk, poseBefore);
    std::cout << "      pose before the pause: "
              << (hasPoseBefore ? poseToString(poseBefore) : "<no pose reported yet>") << std::endl;

    std::cout << "\n[2/5] Freezing localization..." << std::endl;
    slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    if (!sdk->controller.requestFreezeLocalization(true, slamtec_aurora_sdk_resume_options_t(), 5000, &errcode)) {
        std::cerr << "Failed to freeze localization: " << errorCodeToString(errcode) << std::endl;
        return 1;
    }
    watchTrackingStatus(sdk, 10, isPaused);

    std::cout << "\n[3/5] Holding the pause for " << options.holdSeconds << "s. DO NOT MOVE THE DEVICE." << std::endl;
    std::cout << "      The per-frame tracking stream is silent while paused - BY DESIGN, no frames flow." << std::endl;
    std::cout << "      The status snapshot below keeps answering throughout, which is why it is what to poll." << std::endl;
    uint64_t framesAtPauseStart = listener.frameCount;
    watchTrackingStatus(sdk, options.holdSeconds,
        [](const slamtec_aurora_sdk_tracking_status_desc_t&, slamtec_aurora_sdk_mapping_flag_t) { return false; }, nullptr, false);
    uint64_t framesDuringPause = listener.frameCount - framesAtPauseStart;
    std::cout << "      tracking frames delivered by the stream during the pause: " << framesDuringPause << std::endl;

    std::cout << "\n[4/5] Resuming with an all-zero options structure (recovery = LAST_POSE)..." << std::endl;
    // all-zero is the documented default: resume at the last pose and assert nothing
    slamtec_aurora_sdk_resume_options_t resumeOptions = {};
    uint64_t onTrackFramesAtResume = listener.onTrackFrameCount;
    if (!sdk->controller.resumeLocalization(resumeOptions, 5000, &errcode)) {
        std::cerr << "Failed to resume localization: " << errorCodeToString(errcode) << std::endl;
        return 1;
    }

    std::cout << "\n[5/5] Waiting for the device to be ON_TRACK again..." << std::endl;
    bool backOnTrack = watchTrackingStatus(sdk, options.timeoutSeconds, isBackOnTrack);

    // ON_TRACK arrives before the first new tracking frame, and until that frame the current pose
    // is still the one held through the pause - comparing it with poseBefore would always read
    // 0.000 m. Wait for the stream to deliver a fresh on-track frame first.
    auto freshDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (listener.onTrackFrameCount == onTrackFramesAtResume && !isCtrlC
           && std::chrono::steady_clock::now() < freshDeadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    slamtec_aurora_sdk_pose_se3_t poseAfter;
    if (listener.onTrackFrameCount == onTrackFramesAtResume) {
        std::cout << "      pose after the resume:  <no fresh on-track frame yet>" << std::endl;
    } else if (readCurrentPose(sdk, poseAfter)) {
        std::cout << "      pose after the resume:  " << poseToString(poseAfter) << std::endl;
        // only meaningful when both ends are real poses
        if (hasPoseBefore) {
            std::cout << std::fixed << std::setprecision(3)
                      << "      translation difference: " << poseDistance(poseBefore, poseAfter) << " m"
                      << "  (how far the device moved while paused - a dataset replay keeps moving)" << std::endl;
        }
    } else {
        std::cout << "      pose after the resume:  <no pose reported yet>" << std::endl;
    }

    if (!backOnTrack) {
        std::cout << "\nThe device did not return to ON_TRACK. If it was moved while paused this is the\n"
                     "expected LAST_POSE behaviour: nothing was asserted, so tracking fails its own checks\n"
                     "and the ordinary tracking-lost then relocalization path recovers it." << std::endl;
    }
    return 0;
}

// The "carried to a POI" story: pause, get moved to a known spot, resume asserting that pose.
static int cmdForcePose(RemoteSDK* sdk, const Options& options) {
    std::cout << "== Resume at a known pose (FORCE_POSE) ==" << std::endl;

    slamtec_aurora_sdk_pose_se3_t targetPose;
    if (!resolveTargetPose(sdk, options, targetPose)) {
        return 1;
    }

    std::cout << "\n[1/4] Freezing localization..." << std::endl;
    slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    if (!sdk->controller.requestFreezeLocalization(true, slamtec_aurora_sdk_resume_options_t(), 5000, &errcode)) {
        std::cerr << "Failed to freeze localization: " << errorCodeToString(errcode) << std::endl;
        return 1;
    }
    watchTrackingStatus(sdk, 10, isPaused);

    std::cout << std::endl;
    waitForOperator(options, "[2/4] Move the device to the target pose now. The device stays paused meanwhile.");

    std::cout << "\n[3/4] Resuming with recovery = FORCE_POSE..." << std::endl;
    slamtec_aurora_sdk_resume_options_t resumeOptions = {};
    resumeOptions.recovery = SLAMTEC_AURORA_SDK_RESUME_RECOVERY_FORCE_POSE;
    // the pose alone is not enough: without HAS_POSE the pose field is ignored and the device
    // silently falls back to the auto-saved pre-freeze pose
    resumeOptions.flags = SLAMTEC_AURORA_SDK_RESUME_OPTION_HAS_POSE;
    resumeOptions.pose = targetPose;
    resumeOptions.search_radius = options.searchRadius;
    resumeOptions.max_candidates = options.maxCandidates;
    resumeOptions.map_id = options.mapId;

    if (!sdk->controller.resumeLocalization(resumeOptions, 5000, &errcode)) {
        std::cerr << "Failed to resume localization: " << errorCodeToString(errcode) << std::endl;
        return 1;
    }
    std::cout << "      Request ACCEPTED. Accepted is not the same as verified: the device asserts the\n"
                 "      pose first and only then checks it against the frames that follow." << std::endl;

    std::cout << "\n[4/4] Watching the pose recovery until the resume has finished..." << std::endl;
    watchPoseRecovery(sdk, options.timeoutSeconds);
    return 0;
}

// The "no idea where it is" story: pause, get moved anywhere, resume by relocalizing.
static int cmdRelocalize(RemoteSDK* sdk, const Options& options) {
    std::cout << "== Resume with relocalization (RELOCALIZE) ==" << std::endl;

    slamtec_aurora_sdk_pose_se3_t hintPose;
    memset(&hintPose, 0, sizeof(hintPose));
    bool hasHint = false;
    if (!options.noHint) {
        if (options.poiName.empty() && !options.hasLiteralPose) {
            std::cout << "No pose hint given, the first search stage will not be narrowed.\n"
                         "(pass --poi <name> or --pose ... for a hint, or --no-hint to state it explicitly)"
                      << std::endl;
        } else {
            if (!resolveTargetPose(sdk, options, hintPose)) {
                return 1;
            }
            hasHint = true;
        }
    } else {
        std::cout << "--no-hint given: the device searches the whole map from the start." << std::endl;
    }

    std::cout << "\n[1/4] Freezing localization..." << std::endl;
    slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    if (!sdk->controller.requestFreezeLocalization(true, slamtec_aurora_sdk_resume_options_t(), 5000, &errcode)) {
        std::cerr << "Failed to freeze localization: " << errorCodeToString(errcode) << std::endl;
        return 1;
    }
    watchTrackingStatus(sdk, 10, isPaused);

    std::cout << std::endl;
    waitForOperator(options, "[2/4] Move the device somewhere on the map now. The device stays paused meanwhile.");

    std::cout << "\n[3/4] Resuming with recovery = RELOCALIZE"
              << (hasHint ? " and a pose hint..." : " without a pose hint...") << std::endl;
    slamtec_aurora_sdk_resume_options_t resumeOptions = {};
    resumeOptions.recovery = SLAMTEC_AURORA_SDK_RESUME_RECOVERY_RELOCALIZE;
    if (hasHint) {
        // for RELOCALIZE the pose is never asserted, it only centres the first search stage
        resumeOptions.flags = SLAMTEC_AURORA_SDK_RESUME_OPTION_HAS_POSE;
        resumeOptions.pose = hintPose;
    }
    resumeOptions.search_radius = options.searchRadius;
    resumeOptions.max_candidates = options.maxCandidates;
    resumeOptions.map_id = options.mapId;

    auto resumeTime = std::chrono::steady_clock::now();
    if (!sdk->controller.resumeLocalization(resumeOptions, 5000, &errcode)) {
        std::cerr << "Failed to resume localization: " << errorCodeToString(errcode) << std::endl;
        return 1;
    }

    std::cout << "\n[4/4] Waiting for the device to be ON_TRACK..." << std::endl;
    bool onTrack = watchTrackingStatus(sdk, options.timeoutSeconds, isBackOnTrack);
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - resumeTime).count();

    printCurrentPose(sdk, "      current pose: ");
    if (onTrack) {
        std::cout << "\nRelocalized " << (hasHint ? "WITH" : "WITHOUT") << " a pose hint in "
                  << std::fixed << std::setprecision(2) << (elapsedMs / 1000.0) << "s." << std::endl;
        std::cout << "Run the command both ways to compare. Note that a hint is only worth\n"
                     "sending if it is roughly right: the device searches within a few metres of\n"
                     "it first, so a stale or wrong hint spends that budget before widening to the\n"
                     "whole map, and ends up SLOWER than sending no hint at all." << std::endl;
    } else {
        std::cout << "\nThe device did not reach ON_TRACK within " << options.timeoutSeconds
                  << "s. Relocalization may still be running - watch it with the 'status --watch' command."
                  << std::endl;
    }
    return 0;
}

// Force the pose while tracking keeps running: no pause at all.
static int cmdSetPose(RemoteSDK* sdk, const Options& options) {
    std::cout << "== Force pose while running ==" << std::endl;

    slamtec_aurora_sdk_pose_se3_t targetPose;
    if (!resolveTargetPose(sdk, options, targetPose)) {
        return 1;
    }

    printCurrentPose(sdk, "\nPose before the request: ");

    slamtec_aurora_sdk_force_pose_request_t request = {};
    request.pose = targetPose;
    request.search_radius = options.searchRadius;
    request.max_candidates = options.maxCandidates;
    request.map_id = options.mapId;

    std::cout << "Sending the force pose request..." << std::endl;
    slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    if (!sdk->controller.requireForcePose(request, 5000, &errcode)) {
        std::cerr << "Force pose request rejected: " << errorCodeToString(errcode) << std::endl;
        std::cerr << "A request is rejected when another resume is already in flight." << std::endl;
        return 1;
    }
    std::cout << "Request ACCEPTED - which means it was taken, not that the pose survived verification."
              << std::endl;

    std::cout << "\nWatching the pose recovery until the resume has finished..." << std::endl;
    watchPoseRecovery(sdk, options.timeoutSeconds);
    return 0;
}

static void printPersistenceMapAutoLoad(const slamtec_aurora_sdk_persistence_map_status_t& status) {
    std::cout << "Effective auto-load configuration:" << std::endl;
    std::cout << "  auto_load_enabled:    " << (status.auto_load_enabled ? "yes" : "no") << std::endl;
    std::cout << "  auto_load_filename:   '" << status.auto_load_filename << "'" << std::endl;
    std::cout << "  auto_load_pose_mode:  " << autoLoadPoseModeToString(status.auto_load_pose_mode) << std::endl;
    std::cout << "  auto_load_poi_name:   '" << status.auto_load_poi_name << "'"
              << (status.auto_load_pose_mode == SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POI
                    ? "" : "  (only read in POI mode)") << std::endl;
    std::cout << "  auto_load_pose:       " << poseToString(status.auto_load_pose)
              << (status.auto_load_pose_mode == SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POSE
                    ? "" : "  (only read in POSE mode)") << std::endl;
}

// Where the device comes up after the boot auto-load.
static int cmdStartupPose(RemoteSDK* sdk, const Options& options) {
    std::cout << "== Startup pose (boot auto-load) ==" << std::endl;

    RemoteDeviceBasicInfo deviceInfo;
    uint64_t infoTimestamp = 0;
    if (sdk->dataProvider.getLastDeviceBasicInfo(deviceInfo, infoTimestamp)
        && !deviceInfo.isSupportPersistenceMap()) {
        std::cerr << "The persistence map feature is not supported by this device" << std::endl;
        return 1;
    }

    bool changed = false;

    // setAutoLoad owns WHETHER auto-load runs and WHICH file it loads
    if (options.disableAutoLoad) {
        std::cout << "\nDisabling auto-load..." << std::endl;
        if (!sdk->persistenceMap.setAutoLoad(false, "", 10000)) {
            std::cerr << "Failed to disable auto-load" << std::endl;
            return 1;
        }
        changed = true;
    } else if (options.setAutoLoadFile) {
        std::cout << "\nEnabling auto-load of '" << options.autoLoadMapFile << "'..." << std::endl;
        if (!sdk->persistenceMap.setAutoLoad(true, options.autoLoadMapFile, 10000)) {
            std::cerr << "Failed to configure auto-load" << std::endl;
            return 1;
        }
        changed = true;
    }

    // setAutoLoadOptions owns only the startup pose, so the two calls never overwrite each other
    bool wantPoseOptions = options.setPoseModeNone || !options.poiName.empty() || options.hasLiteralPose;
    if (wantPoseOptions) {
        // all-zero is the documented default (no startup pose), so zero it and fill in only what is needed
        slamtec_aurora_sdk_persistence_map_auto_load_options_t autoLoadOptions = {};

        if (options.setPoseModeNone) {
            autoLoadOptions.pose_mode = SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_NONE;
            std::cout << "\nClearing the startup pose (mode NONE)..." << std::endl;
        } else if (!options.poiName.empty()) {
            autoLoadOptions.pose_mode = SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POI;
            snprintf(autoLoadOptions.poi_name, sizeof(autoLoadOptions.poi_name), "%s", options.poiName.c_str());
            std::cout << "\nSetting the startup pose to POI '" << options.poiName << "'..." << std::endl;
            std::cout << "  The name is resolved against the map that was just loaded. If no POI carries it,\n"
                         "  the map still comes up - only the pose is skipped, and the reason lands in the status."
                      << std::endl;
        } else {
            autoLoadOptions.pose_mode = SLAMTEC_AURORA_SDK_MAP_AUTO_LOAD_POSE_MODE_POSE;
            autoLoadOptions.pose = options.literalPose;
            if (options.hasOffset) {
                autoLoadOptions.pose.translation.x += options.offset[0];
                autoLoadOptions.pose.translation.y += options.offset[1];
                autoLoadOptions.pose.translation.z += options.offset[2];
            }
            std::cout << "\nSetting the startup pose to " << poseToString(autoLoadOptions.pose) << "..." << std::endl;
        }

        slamtec_aurora_sdk_errorcode_t errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
        if (!sdk->persistenceMap.setAutoLoadOptions(autoLoadOptions, 10000, &errcode)) {
            std::cerr << "Failed to set the auto-load options: " << errorCodeToString(errcode) << std::endl;
            return 1;
        }
        changed = true;
    }

    // read the whole combination back, so the operator sees what is actually in effect
    std::cout << std::endl;
    slamtec_aurora_sdk_persistence_map_status_t status;
    memset(&status, 0, sizeof(status));
    if (!sdk->persistenceMap.getStatus(status, 5000)) {
        std::cerr << "Failed to read the persistence map status" << std::endl;
        return 1;
    }
    printPersistenceMapAutoLoad(status);

    if (changed) {
        std::cout << "\nRestart the device application, then run:\n"
                     "  localization_control -s <device> status\n"
                     "The first pose reported after the restart should be the configured startup pose."
                  << std::endl;
    }
    return 0;
}

// -- main ------------------------------------------------------------------------------------

int main(int argc, const char** argv) {
    signal(SIGINT, onCtrlC);

    Options options;
    if (!parseOptions(argc, argv, options)) {
        return 1;
    }

    slamtec_aurora_sdk_version_info_t versionInfo;
    RemoteSDK::GetSDKInfo(versionInfo);
    std::cout << "Aurora SDK Version: " << versionInfo.sdk_version_string << std::endl;

    TrackingStreamListener listener;
    RemoteSDK* sdk = RemoteSDK::CreateSession(&listener);
    if (sdk == nullptr) {
        std::cerr << "Failed to create session" << std::endl;
        return 1;
    }

    SDKServerConnectionDesc selectedDeviceDesc;
    if (options.autoSelectDevice) {
        std::cout << "Device connection string not provided, try to discover aurora devices..." << std::endl;
        std::cout << "Waiting for aurora devices..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(5));

        if (!discoverAndSelectAuroraDevice(sdk, selectedDeviceDesc)) {
            std::cerr << "Failed to discover aurora devices" << std::endl;
            sdk->release();
            return 1;
        }
    } else {
        selectedDeviceDesc = SDKServerConnectionDesc(options.serverLocator.c_str());
        std::cout << "Selected device: " << selectedDeviceDesc[0].toLocatorString() << std::endl;
    }

    std::cout << "Connecting to the selected device..." << std::endl;
    if (!sdk->connect(selectedDeviceDesc)) {
        std::cerr << "Failed to connect to the selected device" << std::endl;
        sdk->release();
        return 1;
    }
    std::cout << "Connected to the selected device" << std::endl << std::endl;

    // Every command below reads the current pose around a pause, a resume or a forced pose -
    // exactly when tracking may briefly be lost. A frame delivered while lost can carry a
    // placeholder pose near the map origin, which would otherwise become the "current pose".
    // ON_TRACK_ONLY keeps the last on-track pose instead.
    sdk->dataProvider.setPoseUpdatePolicy(SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ON_TRACK_ONLY);

    // give the device a moment to push its mapping flags, so the first status line is real
    auto flagsDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!listener.mappingFlagsReceived && !isCtrlC && std::chrono::steady_clock::now() < flagsDeadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    int result = 0;
    if (options.command == "status") {
        result = cmdStatus(sdk, options);
    } else if (options.command == "pause-resume") {
        result = cmdPauseResume(sdk, options, listener);
    } else if (options.command == "force-pose") {
        result = cmdForcePose(sdk, options);
    } else if (options.command == "relocalize") {
        result = cmdRelocalize(sdk, options);
    } else if (options.command == "set-pose") {
        result = cmdSetPose(sdk, options);
    } else if (options.command == "startup-pose") {
        result = cmdStartupPose(sdk, options);
    } else {
        std::cerr << "Error: unknown command '" << options.command << "'" << std::endl;
        showHelp();
        result = 1;
    }

    sdk->disconnect();
    sdk->release();
    return result;
}
