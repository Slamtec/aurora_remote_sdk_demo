/*
 *  SLAMTEC AURORA DEMO
 *  This demo shows how to work with the high-resolution (full sensor resolution) camera
 *  image stream introduced with Aurora SDK 2.2:
 *  - Check whether the connected device supports the high-resolution image stream
 *  - Query the high-res <-> standard image transform parameters
 *  - Subscribe to the full resolution stream and display both camera images side by side
 *  - Map the tracking keypoints (reported in the standard/preview image space) onto
 *    the full resolution images of both cameras
 *  - Scale the full resolution images back down to the standard/preview resolution
 *  A stable connection to the Aurora device is required (Ethernet recommended,
 *  the full resolution stream consumes considerable bandwidth)
 */

#include <iostream>

#include "aurora_pubsdk_inc.h"

#include <chrono>
#include <thread>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

#include <opencv2/opencv.hpp>

#include <signal.h>
using namespace rp::standalone::aurora;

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

static void printHighresTransform(const slamtec_aurora_sdk_highres_transform_t& transform) {
    std::cout << "High-res <-> standard image transform:" << std::endl;
    std::cout << "  Valid: " << (transform.valid ? "yes" : "no") << std::endl;
    std::cout << "  Mapping: " << (transform.force_scale ? "plain resize" : "crop + resize") << std::endl;
    std::cout << "  Scale: " << transform.scale_x << " x " << transform.scale_y << std::endl;
    std::cout << "  Offset: (" << transform.offset_x << ", " << transform.offset_y << ")" << std::endl;
    std::cout << "  Standard image size: " << transform.standard_width << "x" << transform.standard_height << std::endl;
    std::cout << "  High-res image size: " << transform.highres_width << "x" << transform.highres_height << std::endl;
}

int main(int argc, const char* argv[]) {
    // register the ctrl-c signal handler
    signal(SIGINT, onCtrlC);

    const char* connectionString = nullptr;
    if (argc > 1) {
        connectionString = argv[1];
    }

    RemoteSDK * sdk = RemoteSDK::CreateSession();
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

    // Check whether the device supports the high-resolution camera image stream (hw feature bitmap)
    {
        RemoteDeviceBasicInfo deviceInfo;
        uint64_t infoTimestamp = 0;
        bool infoOK = false;
        for (int retry = 0; retry < 10 && !isCtrlC; ++retry) {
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

        if (!slamtec_aurora_sdk_device_is_high_resolution_supported(&deviceInfo)) {
            std::cerr << "The high-resolution camera image stream is not supported by this device" << std::endl;
            sdk->disconnect();
            sdk->release();
            return 1;
        }
    }
    std::cout << "High-resolution camera image stream is supported" << std::endl;

    // Query the high-res <-> standard image transform parameters
    // (highres = standard * scale + offset)
    slamtec_aurora_sdk_highres_transform_t highresTransform;
    memset(&highresTransform, 0, sizeof(highresTransform));
    for (int retry = 0; retry < 10 && !isCtrlC; ++retry) {
        if (sdk->dataProvider.getHighresTransform(highresTransform)) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    if (highresTransform.valid) {
        printHighresTransform(highresTransform);
    } else {
        std::cerr << "Failed to get a valid high-res transform from the device" << std::endl;
        sdk->disconnect();
        sdk->release();
        return 1;
    }

    // Subscribe to the full resolution camera image stream
    // NOTICE: the full resolution stream consumes considerable network bandwidth
    sdk->dataProvider.setFullresImageSubscription(true);
    std::cout << "Full resolution image subscription enabled" << std::endl;

    cv::namedWindow("Full Resolution Preview", cv::WINDOW_AUTOSIZE);

    std::cout << "\nControls:" << std::endl;
    std::cout << "  ESC - Exit" << std::endl;
    std::cout << "  'k' - Toggle tracking keypoint overlay (mapped to full-res coordinates)" << std::endl;
    std::cout << "  'd' - Toggle the scale-to-standard demo window" << std::endl;
    std::cout << "  's' - Save the current full resolution image as PNG" << std::endl;

    bool showKeypoints = true;
    bool showScaleToStandard = false;

    uint64_t lastTimestamp = 0;
    size_t frameCount = 0;
    auto startTime = std::chrono::steady_clock::now();

    int key;
    while ((key = cv::waitKey(30)) != 27) {  // ESC key to exit
        if (isCtrlC) {
            break;
        }

        if (key == 'k' || key == 'K') {
            showKeypoints = !showKeypoints;
            std::cout << "Keypoint overlay: " << (showKeypoints ? "ON" : "OFF") << std::endl;
        }
        if (key == 'd' || key == 'D') {
            showScaleToStandard = !showScaleToStandard;
            if (!showScaleToStandard) {
                cv::destroyWindow("Scaled To Standard Resolution");
            }
            std::cout << "Scale-to-standard demo: " << (showScaleToStandard ? "ON" : "OFF") << std::endl;
        }

        // Peek the most recent full resolution image (timestamp 0 = latest)
        RemoteStereoImagePair fullresPair;
        slamtec_aurora_sdk_errorcode_t errorCode;
        if (!sdk->dataProvider.peekCameraFullresImage(fullresPair, 0, true, &errorCode)) {
            if (errorCode != SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY) {
                std::cerr << "Failed to peek full resolution image, error code: " << errorCode << std::endl;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        // Skip if we already displayed this frame
        if (fullresPair.desc.timestamp_ns == lastTimestamp) {
            continue;
        }
        lastTimestamp = fullresPair.desc.timestamp_ns;
        frameCount++;

        // Convert both camera images; the right image may be absent on mono devices
        cv::Mat fullresLeft, fullresRight;
        fullresPair.leftImage.toMat(fullresLeft);
        fullresPair.rightImage.toMat(fullresRight);
        if (fullresLeft.empty()) {
            continue;
        }
        if (fullresLeft.channels() == 1) {
            cv::cvtColor(fullresLeft, fullresLeft, cv::COLOR_GRAY2BGR);
        } else {
            fullresLeft = fullresLeft.clone(); // detach from the SDK owned buffer before drawing
        }
        if (!fullresRight.empty()) {
            if (fullresRight.channels() == 1) {
                cv::cvtColor(fullresRight, fullresRight, cv::COLOR_GRAY2BGR);
            } else {
                fullresRight = fullresRight.clone();
            }
        }

        uint32_t fullresWidth = fullresPair.desc.left_image_desc.width;
        uint32_t fullresHeight = fullresPair.desc.left_image_desc.height;

        // Map the tracking keypoints (reported in the standard/preview image space)
        // onto the full resolution images of both cameras and draw them
        size_t mappedKeypointCountLeft = 0, mappedKeypointCountRight = 0;
        if (showKeypoints) {
            RemoteTrackingFrameInfo trackingFrame;
            if (sdk->dataProvider.peekTrackingData(trackingFrame)) {
                // NOTICE: the most recent tracking frame is used here; its timestamp may differ
                // slightly from the full resolution frame, which is fine for visualization
                auto drawMappedKeypoints = [&](const slamtec_aurora_sdk_keypoint_t* kpBuffer, size_t kpCount,
                                               uint32_t width, uint32_t height, cv::Mat& canvas) -> size_t {
                    if (kpCount == 0) return 0;
                    std::vector<slamtec_aurora_sdk_keypoint_t> previewKeypoints(kpBuffer, kpBuffer + kpCount);
                    std::vector<slamtec_aurora_sdk_keypoint_t> fullresKeypoints;
                    if (!sdk->dataProvider.transformKeypointsToFullres(previewKeypoints, fullresKeypoints, width, height)) {
                        return 0;
                    }
                    size_t drawn = 0;
                    for (const auto& kp : fullresKeypoints) {
                        if (kp.flags) { // draw the matched keypoints only
                            cv::circle(canvas, cv::Point((int)kp.x, (int)kp.y), 4, cv::Scalar(0, 255, 0), 2);
                            ++drawn;
                        }
                    }
                    return drawn;
                };

                mappedKeypointCountLeft = drawMappedKeypoints(
                    trackingFrame.getKeypointsLeftBuffer(), trackingFrame.getKeypointsLeftCount(),
                    fullresWidth, fullresHeight, fullresLeft);

                if (!fullresRight.empty()) {
                    mappedKeypointCountRight = drawMappedKeypoints(
                        trackingFrame.getKeypointsRightBuffer(), trackingFrame.getKeypointsRightCount(),
                        fullresPair.desc.right_image_desc.width, fullresPair.desc.right_image_desc.height, fullresRight);
                }
            }
        }

        // Demonstrate scaling the full resolution images back to the standard/preview resolution
        if (showScaleToStandard) {
            auto scaleToStandardMat = [&](const RemoteImageRef& src, cv::Mat& matOut) -> bool {
                std::vector<uint8_t> standardBuffer;
                slamtec_aurora_sdk_image_desc_t standardDesc;
                if (!sdk->dataProvider.scaleFullresImageToStandard(src, standardBuffer, standardDesc)) {
                    return false;
                }
                RemoteImageRef standardImage(standardDesc, standardBuffer.data());
                cv::Mat standardMat;
                if (!standardImage.toMat(standardMat)) {
                    return false;
                }
                matOut = standardMat.clone(); // detach from the temporary buffer
                if (matOut.channels() == 1) {
                    cv::cvtColor(matOut, matOut, cv::COLOR_GRAY2BGR);
                }
                return true;
            };

            cv::Mat standardLeft, standardRight, standardDisplay;
            if (scaleToStandardMat(fullresPair.leftImage, standardLeft)) {
                if (!fullresRight.empty() && scaleToStandardMat(fullresPair.rightImage, standardRight)) {
                    cv::hconcat(standardLeft, standardRight, standardDisplay);
                } else {
                    standardDisplay = standardLeft;
                }
                std::string caption = "scaled to standard: " + std::to_string(standardLeft.cols) + "x" + std::to_string(standardLeft.rows);
                cv::putText(standardDisplay, caption, cv::Point(10, 20), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
                cv::imshow("Scaled To Standard Resolution", standardDisplay);
            }
        }

        // Place the left/right camera images side-by-side; the merged image is
        // typically too large for the screen, scale it down for display
        cv::Mat merged;
        if (!fullresRight.empty()) {
            cv::hconcat(fullresLeft, fullresRight, merged);
        } else {
            merged = fullresLeft;
        }

        cv::Mat display;
        const int displayWidth = 1600;
        if (merged.cols > displayWidth) {
            double scale = (double)displayWidth / merged.cols;
            cv::resize(merged, display, cv::Size(), scale, scale, cv::INTER_AREA);
        } else {
            display = merged;
        }

        std::ostringstream info;
        info << "HD " << fullresWidth << "x" << fullresHeight << (fullresRight.empty() ? "" : " x2")
             << " | keypoints mapped to full-res: L:" << mappedKeypointCountLeft << " R:" << mappedKeypointCountRight
             << " | 'k' keypoints, 'd' downscale, 's' snapshot, ESC exit";
        cv::putText(display, info.str(), cv::Point(10, 20), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
        cv::imshow("Full Resolution Preview", display);

        // Save the full resolution images of both cameras on demand
        if (key == 's' || key == 'S') {
            std::ostringstream filenameLeft;
            filenameLeft << "fullres_" << fullresPair.desc.timestamp_ns << "_left.png";
            if (cv::imwrite(filenameLeft.str(), fullresLeft)) {
                std::cout << "Full resolution left image saved to " << filenameLeft.str()
                          << " (" << fullresWidth << "x" << fullresHeight << ")" << std::endl;
            } else {
                std::cerr << "Failed to save " << filenameLeft.str() << std::endl;
            }

            if (!fullresRight.empty()) {
                std::ostringstream filenameRight;
                filenameRight << "fullres_" << fullresPair.desc.timestamp_ns << "_right.png";
                if (cv::imwrite(filenameRight.str(), fullresRight)) {
                    std::cout << "Full resolution right image saved to " << filenameRight.str()
                              << " (" << fullresPair.desc.right_image_desc.width << "x" << fullresPair.desc.right_image_desc.height << ")" << std::endl;
                } else {
                    std::cerr << "Failed to save " << filenameRight.str() << std::endl;
                }
            }
        }

        // Calculate and display FPS every 30 frames
        if (frameCount % 30 == 0) {
            auto currentTime = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime);
            double fps = 30000.0 / duration.count();
            std::cout << "Full resolution stream FPS: " << fps << " | Frame: " << frameCount << std::endl;
            startTime = currentTime;
        }
    }

    // Unsubscribe before leaving to stop the bandwidth consuming stream
    sdk->dataProvider.setFullresImageSubscription(false);

    cv::destroyAllWindows();
    sdk->disconnect();
    sdk->release();

    std::cout << "Full resolution preview demo completed. Total frames processed: " << frameCount << std::endl;
    return 0;
}
