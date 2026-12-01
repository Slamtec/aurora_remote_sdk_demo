/*
 *  SLAMTEC AURORA DEMO
 *  This demo shows how to capture the tracking frame and raw frame and display them using OpenCV
 *  The tracking working state and the current tracking map ID (SDK 2.2) are shown as overlay
 *  A stable connection to the Aurora device is required if you want to see the raw frame data
 */

#include <iostream>

#include "aurora_pubsdk_inc.h"

#include <chrono>
#include <thread>

#include <opencv2/opencv.hpp>
#include <mutex>
#include <string>
#include <vector>

#include <signal.h>
using namespace rp::standalone::aurora;


static std::mutex gMutex;
static size_t gFramecount = 0;
static RemoteTrackingFrameInfo gTrackingFrame;
static cv::Mat rawFrameL, rawFrameR;
static size_t gRawFramecount = 0;
static std::chrono::steady_clock::time_point gLastTrackingTime, gLastRawTime;

static int isCtrlC = 0;

static void onCtrlC(int) {
    std::cout << "Ctrl-C pressed, exiting..." << std::endl;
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


// Convert the tracking working state (SDK 2.2) to a human readable string
// In localization mode with a loaded map, ON_TRACK means the pose is anchored to the loaded (fixed) map,
// while RECOVERING means the device is tracking on a temporary map until it relocalizes
static const char* workingStateToString(slamtec_aurora_sdk_working_state_t state) {
    switch (state) {
        case SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_LOST: return "TRACKING_LOST";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_ON_TRACK: return "ON_TRACK";
        case SLAMTEC_AURORA_SDK_WORKING_STATE_RECOVERING: return "RECOVERING";
        // localization is frozen, or a map load is holding sensor ingress. No frames flow while
        // paused, so this state is reported by the on-demand status snapshot rather than here
        case SLAMTEC_AURORA_SDK_WORKING_STATE_TRACKING_PAUSED: return "TRACKING_PAUSED";
        default: return "UNKNOWN";
    }
}

class SDKListener : public RemoteSDKListener {
public:
    virtual void onTrackingData(const RemoteTrackingFrameInfo& info) {
        std::lock_guard <std::mutex> lock(gMutex);
        gTrackingFrame = info;
        ++gFramecount;
        gLastTrackingTime = std::chrono::steady_clock::now();

    }

    virtual void onRawCamImageData(uint64_t timestamp_ns, const RemoteImageRef& left, const RemoteImageRef& right) {
        std::lock_guard <std::mutex> lock(gMutex);
        left.toMat(rawFrameL);
        right.toMat(rawFrameR);

        rawFrameL = rawFrameL.clone();
        rawFrameR = rawFrameR.clone();
        ++gRawFramecount;
        gLastRawTime = std::chrono::steady_clock::now();
    }

};


// A window with nothing to show would otherwise sit blank, which looks like a broken demo. Draw
// the reason instead, on a canvas the size of the frames it stands in for.
static cv::Mat makePlaceholder(const std::vector<std::string>& lines, cv::Size size) {
    cv::Mat canvas(size, CV_8UC3, cv::Scalar(40, 40, 40));
    int y = 40;
    for (const auto& line : lines) {
        cv::putText(canvas, line, cv::Point(20, y), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 200, 255), 1);
        y += 30;
    }
    return canvas;
}

// A warning drawn over a live image, on a dark band so it stays readable on a bright scene
static void putWarning(cv::Mat& image, const std::string& text, cv::Point origin) {
    int baseline = 0;
    cv::Size textSize = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseline);
    cv::rectangle(image, cv::Point(origin.x - 4, origin.y - textSize.height - 4),
                  cv::Point(origin.x + textSize.width + 4, origin.y + baseline + 2), cv::Scalar(0, 0, 0), cv::FILLED);
    cv::putText(image, text, origin, cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 255), 1);
}

static double secondsSince(const std::chrono::steady_clock::time_point& t) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
}

int main(int argc, const char* argv[]) {
    // register the ctrl-c signal handler
    signal(SIGINT, onCtrlC);


    const char* connectionString = nullptr;
    if (argc > 1) {
        connectionString = argv[1];
    }
    SDKListener listener;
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
    

    cv::namedWindow("Tracking Frame", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Raw Frame", cv::WINDOW_AUTOSIZE);


    // Start Raw Image Subscription
    // The raw stereo images are sent uncompressed, which costs tens of Mbps on top of the
    // tracking frames. Over a slow link - a Wi-Fi connection to the device's access point, say -
    // they may never arrive complete, and they can starve the tracking frames as well.
    sdk->controller.setRawDataSubscription(true);
    std::cout << "Raw image subscription enabled. Raw stereo frames are uncompressed and need a fast wired\n"
                 "link; over Wi-Fi they may never arrive and can stall the tracking frames too.\n"
                 "Press ESC in a window to continue with the peek test, which turns the raw subscription off." << std::endl;
    auto rawSubscribedTime = std::chrono::steady_clock::now();
    cv::Size frameSize(1280, 480);   // updated from the first real frame


    // Method 1: using callback to get the tracking frame and raw frame
    while (cv::waitKey(30) != 27) {
        if (isCtrlC) {
            break;
        }

        // take a deep copy under the lock: toMat() only wraps the frame's buffers, which the
        // callback replaces on every new frame
        RemoteTrackingFrameInfo trackingFrame;
        size_t trackingFrameCount;
        double trackingAge;
        cv::Mat rawMerged;
        size_t rawFrameCount;
        double rawAge;
        {
            std::lock_guard <std::mutex> lock(gMutex);
            trackingFrame = gTrackingFrame;
            trackingFrameCount = gFramecount;
            trackingAge = trackingFrameCount ? secondsSince(gLastTrackingTime) : secondsSince(rawSubscribedTime);
            if (!rawFrameL.empty() && !rawFrameR.empty()) {
                cv::hconcat(rawFrameL, rawFrameR, rawMerged);
            }
            rawFrameCount = gRawFramecount;
            rawAge = rawFrameCount ? secondsSince(gLastRawTime) : secondsSince(rawSubscribedTime);
        }

        cv::Mat left, right;
        trackingFrame.leftImage.toMat(left);
        trackingFrame.rightImage.toMat(right);

        cv::Mat trackingMerged;
        if (!(left.empty() || right.empty())) {
           
            if (left.channels() == 1) {
                // convert to BGR
                cv::cvtColor(left, left, cv::COLOR_GRAY2BGR);
            }
            if (right.channels() == 1) {
                cv::cvtColor(right, right, cv::COLOR_GRAY2BGR);
            }

            // draw keypoints
            for (size_t i = 0; i < trackingFrame.getKeypointsLeftCount(); i++) {
                auto& kp = trackingFrame.getKeypointsLeftBuffer()[i];
                if (kp.flags)
                    cv::circle(left, cv::Point(kp.x, kp.y), 2, cv::Scalar(0, 255, 0), 2);
            }
            for (size_t i = 0; i < trackingFrame.getKeypointsRightCount(); i++) {
                auto& kp = trackingFrame.getKeypointsRightBuffer()[i];
                if (kp.flags)
                    cv::circle(right, cv::Point(kp.x, kp.y), 2, cv::Scalar(0, 255, 0), 2);
            }

            // place image side-by-side
            
            cv::hconcat(left, right, trackingMerged);
            frameSize = trackingMerged.size();


            cv::putText(trackingMerged, "callback test, ESC to next test. Frame: " + std::to_string(trackingFrameCount), cv::Point(10, 20), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 1);

            // show the tracking working state and the current tracking map ID (SDK 2.2)
            std::string stateInfo = std::string("Working State: ") + workingStateToString(trackingFrame.getWorkingState())
                                  + " | Map ID: " + std::to_string(trackingFrame.getCurrentMapId());
            cv::putText(trackingMerged, stateInfo, cv::Point(10, 40), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);

            if (trackingAge > 2.0) {
                putWarning(trackingMerged, "No new tracking frame for " + std::to_string((int)trackingAge) + "s - the raw stream may be saturating the link",
                           cv::Point(10, 64));
            }
            cv::imshow("Tracking Frame", trackingMerged);
        } else {
            cv::imshow("Tracking Frame", makePlaceholder({
                "Waiting for tracking frames... none received in " + std::to_string((int)trackingAge) + "s",
                "If this persists, the raw stream may be saturating the link (see the Raw Frame window).",
                "Press ESC to continue with the peek test, which turns the raw subscription off.",
            }, frameSize));
        }

        if (!rawMerged.empty()) {
            if (rawAge > 2.0) {
                putWarning(rawMerged, "Raw stream stalled for " + std::to_string((int)rawAge) + "s", cv::Point(10, 20));
            }
            cv::imshow("Raw Frame", rawMerged);
        } else {
            cv::imshow("Raw Frame", makePlaceholder({
                "Waiting for raw frames... none received in " + std::to_string((int)rawAge) + "s",
                "Raw stereo frames are uncompressed and need a fast wired link to the device.",
                "Over Wi-Fi they may never arrive complete, and can stall the tracking frames too.",
                "For a compressed camera stream that works over Wi-Fi, see the fullres_preview demo.",
                "Press ESC to continue with the peek test, which turns the raw subscription off.",
            }, frameSize));
        }
    }
    sdk->controller.setRawDataSubscription(false);
    cv::destroyWindow("Raw Frame");


    // Method 2: using peek to get the tracking frame
    size_t peekedFrame = 0;
    while (cv::waitKey(30) != 27) {
        if (isCtrlC) {
            break;
        }

        RemoteTrackingFrameInfo trackingFrame;
        if (!sdk->dataProvider.peekTrackingData(trackingFrame)) {
            continue;
        }
        ++peekedFrame;
        cv::Mat left, right;

        trackingFrame.leftImage.toMat(left);
        trackingFrame.rightImage.toMat(right);

        // a peeked frame may carry no image; an empty Mat still reports one channel, and
        // converting it would throw
        if (left.empty() || right.empty()) {
            continue;
        }

        if (left.channels() == 1) {
            // convert to BGR
            cv::cvtColor(left, left, cv::COLOR_GRAY2BGR);
        }
        if (right.channels() == 1) {
            cv::cvtColor(right, right, cv::COLOR_GRAY2BGR);
        }

        // draw keypoints
        for (size_t i = 0; i < trackingFrame.getKeypointsLeftCount(); i++) {
            auto& kp = trackingFrame.getKeypointsLeftBuffer()[i];
            if (kp.flags)
                cv::circle(left, cv::Point(kp.x, kp.y), 2, cv::Scalar(0, 255, 0), 2);
        }
        for (size_t i = 0; i < trackingFrame.getKeypointsRightCount(); i++) {
            auto& kp = trackingFrame.getKeypointsRightBuffer()[i];
            if (kp.flags)
                cv::circle(right, cv::Point(kp.x, kp.y), 2, cv::Scalar(0, 255, 0), 2);
        }


        // place image side-by-side
        cv::Mat merged;
        cv::hconcat(left, right, merged);


        cv::putText(merged, "peek test, ESC to exit. Frame: " + std::to_string(peekedFrame), cv::Point(10, 20), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 1);

        // show the tracking working state and the current tracking map ID (SDK 2.2)
        std::string stateInfo = std::string("Working State: ") + workingStateToString(trackingFrame.getWorkingState())
                              + " | Map ID: " + std::to_string(trackingFrame.getCurrentMapId());
        cv::putText(merged, stateInfo, cv::Point(10, 40), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);

        cv::imshow("Tracking Frame", merged);
    }

    

    sdk->disconnect();
    sdk->release();

    return 0;

}