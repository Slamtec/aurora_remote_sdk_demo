/*
 *  SLAMTEC AURORA DEMO
 *  This demo shows how to capture the depth camera frames using Enhanced Imaging API
 *  and display them using OpenCV with color mapping for better visualization
 *  It also shows how to switch the stereo depth precision (high-accuracy) mode at runtime (SDK 2.2)
 *  and how to work with the per-pixel stereo confidence map (SDK 2.2):
 *    - detect whether the device's stereo model publishes a confidence map
 *    - stream the confidence plane and fetch it atomically with the depth frame
 *    - move the device-side confidence threshold and watch the depth map get masked
 *  A stable connection to the Aurora device with depth camera support is required
 */

#include <iostream>

#include "aurora_pubsdk_inc.h"

#include <chrono>
#include <thread>

#include <opencv2/opencv.hpp>

#include <signal.h>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <sstream>
using namespace rp::standalone::aurora;

static int isCtrlC = 0;

// Structure to hold 3D point data
struct Point3D {
    float x, y, z;
    uint8_t r, g, b;
};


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

// Generate 3D point cloud from SDK point cloud data and texture image
std::vector<Point3D> generatePointCloud(const RemoteEnhancedImagingFrame& point3dFrame, const cv::Mat& textureMat) {
    std::vector<Point3D> pointCloud;
#if 0
    // using non-opencv implementation to retrieve the point cloud data
    
    // Get the 3D points directly from the SDK
    const auto* points3d = point3dFrame.image.toPoint3D();
    if (!points3d) {
        std::cerr << "Failed to get 3D points from frame" << std::endl;
        return pointCloud;
    }
    
    size_t pointCount = point3dFrame.image.getPointCount();
    int width = point3dFrame.desc.image_desc.width;
    int height = point3dFrame.desc.image_desc.height;
    
    // Reserve space for efficiency
    pointCloud.reserve(pointCount);
    
    for (size_t i = 0; i < pointCount; i++) {
        const auto& point = points3d[i];
        
        // Skip invalid points (NaN or points too far away)
        if (std::isnan(point[0]) || std::isnan(point[1]) || std::isnan(point[2]) || 
            point[2] <= 0.0f) {
            continue;
        }
        
        Point3D cloudPoint;
        cloudPoint.x = point[0];
        cloudPoint.y = point[1];
        cloudPoint.z = point[2];
        
        // Calculate pixel coordinates for texture mapping
        int u = i % width;
        int v = i / width;
        
        // Get color from texture image
        if (!textureMat.empty() && u < textureMat.cols && v < textureMat.rows) {
            cv::Vec3b color = textureMat.at<cv::Vec3b>(v, u);
            cloudPoint.b = color[0];  // BGR to RGB
            cloudPoint.g = color[1];
            cloudPoint.r = color[2];
        } else {
            // Default gray color if texture is not available
            cloudPoint.r = cloudPoint.g = cloudPoint.b = 128;
        }
        
        pointCloud.push_back(cloudPoint);
    }
#else
    // using opencv implementation to retrieve the point cloud data
    cv::Mat pointCloudMat;
    point3dFrame.image.toMat(pointCloudMat);
    
    for (int y = 0; y < pointCloudMat.rows; y++) {
        for (int x = 0; x < pointCloudMat.cols; x++) {
            const auto& point = pointCloudMat.at<cv::Vec3f>(y, x);
            if (std::isnan(point[0]) || std::isnan(point[1]) || std::isnan(point[2]) || 
                std::isinf(point[0]) || std::isinf(point[1]) || std::isinf(point[2]) ||
                point[2] <= 0.0f) {
                continue;
            }
        
            Point3D cloudPoint;
            cloudPoint.x = point[0];
            cloudPoint.y = point[1];
            cloudPoint.z = point[2];

            if (textureMat.channels() == 1) {
                cloudPoint.b = cloudPoint.g = cloudPoint.r = textureMat.at<uint8_t>(y, x);
            } else {
                const auto& color = textureMat.at<cv::Vec3b>(y, x);
                cloudPoint.b = color[0];
                cloudPoint.g = color[1];
                cloudPoint.r = color[2];
            }

            pointCloud.push_back(cloudPoint);
        }
    }


#endif

    return pointCloud;
}

// Save point cloud to PLY format (simple text format)
bool savePointCloudToPLY(const std::vector<Point3D>& pointCloud, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return false;
    }
    
    // Write PLY header
    file << "ply\n";
    file << "format ascii 1.0\n";
    file << "element vertex " << pointCloud.size() << "\n";
    file << "property float x\n";
    file << "property float y\n";
    file << "property float z\n";
    file << "property uchar red\n";
    file << "property uchar green\n";
    file << "property uchar blue\n";
    file << "end_header\n";
    
    // Write point data
    for (const auto& point : pointCloud) {
        file << std::fixed << std::setprecision(6) 
             << point.x << " " << point.y << " " << point.z << " "
             << static_cast<int>(point.r) << " " 
             << static_cast<int>(point.g) << " " 
             << static_cast<int>(point.b) << "\n";
    }
    
    file.close();
    return true;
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

    // Check if depth camera is supported
    if (!sdk->enhancedImaging.isDepthCameraSupported()) {
        std::cerr << "Depth camera is not supported by this device" << std::endl;
        sdk->disconnect();
        sdk->release();
        return 1;
    }
    std::cout << "Depth camera is supported" << std::endl;

    // Retrieve the depth camera config, which tells whether the current depth model
    // supports the precision (high-accuracy) mode and the per-pixel confidence map (SDK 2.2)
    bool precisionModeSupported = false;
    bool confidenceMapSupported = false;
    slamtec_aurora_sdk_depthcam_config_info_t depthcamConfig;
    if (sdk->enhancedImaging.getDepthCameraConfig(depthcamConfig)) {
        precisionModeSupported = (depthcamConfig.support_precision_mode != 0);
        confidenceMapSupported = (depthcamConfig.support_confidence_map != 0);
        std::cout << "Depth Camera Config:" << std::endl;
        std::cout << "  FPS: " << depthcamConfig.fps << std::endl;
        std::cout << "  Frame Skip: " << depthcamConfig.frame_skip << std::endl;
        std::cout << "  Image Size: " << depthcamConfig.image_width << "x" << depthcamConfig.image_height << std::endl;
        std::cout << "  Precision (high-accuracy) mode supported: " << (precisionModeSupported ? "yes" : "no") << std::endl;
        std::cout << "  Confidence map supported: " << (confidenceMapSupported ? "yes" : "no") << std::endl;
        if (confidenceMapSupported) {
            std::cout << "  Confidence threshold currently applied by the device: "
                      << depthcamConfig.confidence_threshold << std::endl;
        }
    } else {
        std::cerr << "Failed to get depth camera config" << std::endl;
    }

    // the same capability is also exposed as a direct query, which stays correct even if the
    // config snapshot above could not be fetched
    if (sdk->enhancedImaging.isDepthCameraConfidenceMapSupported()) {
        confidenceMapSupported = true;
    }

    // subscribe to the depth camera frame first, otherwise the depth data won't be transferred to the client
    if (!sdk->controller.setEnhancedImagingSubscription(SLAMTEC_AURORA_SDK_ENHANCED_IMAGE_TYPE_DEPTH, true)) {
        std::cerr << "Failed to subscribe to depth camera frame" << std::endl;
        sdk->disconnect();
        sdk->release();
        return 1;
    }

    // The confidence plane travels inside the depth frames themselves, but the device only emits
    // it when asked to: the subscription costs wire bandwidth and device encode time, and it is
    // device-global (last-writer-wins across clients), so the demo restores it on the way out.
    bool confidenceStreamEnabled = false;
    int originalConfidenceThreshold = 1;
    int confidenceThreshold = 1;
    if (confidenceMapSupported) {
        originalConfidenceThreshold = sdk->enhancedImaging.getDepthCameraConfidenceThreshold();
        confidenceThreshold = originalConfidenceThreshold;
        if (sdk->controller.setEnhancedImagingSubscription(SLAMTEC_AURORA_SDK_ENHANCED_IMAGE_TYPE_DEPTH_CONFIDENCE, true)) {
            confidenceStreamEnabled = true;
            std::cout << "Confidence map streaming enabled" << std::endl;
        } else {
            std::cerr << "Failed to subscribe to the depth confidence map" << std::endl;
        }
    }

    cv::namedWindow("Depth Map", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Depth Map (Overlay)", cv::WINDOW_AUTOSIZE);
    if (confidenceStreamEnabled) {
        cv::namedWindow("Depth Confidence", cv::WINDOW_AUTOSIZE);
    }

    size_t frameCount = 0;
    auto startTime = std::chrono::steady_clock::now();

    // timestamps of the depth frames currently shown in each window
    uint64_t lastDepthTimestamp = 0;
    uint64_t lastOverlayTimestamp = 0;

    // the last successfully correlated point cloud + texture pair, used by the 's' key
    RemoteEnhancedImagingFrame lastPoint3dFrame;
    cv::Mat lastTextureMat;

    // Main loop: peek depth camera frames and display them
    std::cout << "Controls: ESC to exit, 's' to save current frame as point cloud, 'p' to toggle precision mode" << std::endl;
    if (confidenceMapSupported) {
        std::cout << "          'c' to toggle the confidence map stream," << std::endl;
        std::cout << "          '[' / ']' to move the confidence threshold by 1, '{' / '}' by 10" << std::endl;
    }

    while (true) {  //press ESC to quit
        // NOTICE: imshow() and waitKey() must be called from the thread that created the windows;
        // waitKey() also pumps the GUI events, so it is invoked on every loop iteration
        int key = cv::waitKey(1);
        if (isCtrlC || key == 27) {
            break;
        }

        // Handle 'p' key press to toggle the stereo depth precision (high-accuracy) mode
        // The switch is performed on the device; the depth stream may pause briefly while the DNN model is reloaded
        if (key == 'p' || key == 'P') {
            if (!precisionModeSupported) {
                std::cout << "The current depth model does not support the precision (high-accuracy) mode" << std::endl;
            } else {
                bool newMode = !sdk->enhancedImaging.isDepthCameraPrecisionModeEnabled();
                std::cout << "Switching stereo depth precision mode " << (newMode ? "ON" : "OFF") << "..." << std::endl;
                if (sdk->controller.setStereoDepthPrecisionMode(newMode)) {
                    std::cout << "Stereo depth precision mode is now "
                              << (sdk->enhancedImaging.isDepthCameraPrecisionModeEnabled() ? "ON" : "OFF") << std::endl;
                } else {
                    std::cerr << "Failed to switch the stereo depth precision mode" << std::endl;
                }
            }
        }

        // Handle 'c' key press to start/stop the confidence map stream. The plane is carried
        // inside the depth frames, so this only decides whether the device emits it at all.
        if ((key == 'c' || key == 'C') && confidenceMapSupported) {
            bool newState = !confidenceStreamEnabled;
            if (sdk->controller.setEnhancedImagingSubscription(SLAMTEC_AURORA_SDK_ENHANCED_IMAGE_TYPE_DEPTH_CONFIDENCE, newState)) {
                confidenceStreamEnabled = newState;
                std::cout << "Confidence map streaming is now " << (confidenceStreamEnabled ? "ON" : "OFF") << std::endl;
                if (confidenceStreamEnabled) {
                    cv::namedWindow("Depth Confidence", cv::WINDOW_AUTOSIZE);
                } else {
                    cv::destroyWindow("Depth Confidence");
                }
            } else {
                std::cerr << "Failed to change the confidence map subscription" << std::endl;
            }
        }

        // Handle the confidence threshold keys. The device masks disparity to 0 wherever the
        // per-pixel confidence is below the threshold: 1 masks only what the model itself
        // rejects (the historical behaviour), 0 disables masking, higher values keep only
        // confident matches. The new value takes effect on the next frame.
        if (confidenceMapSupported && (key == '[' || key == ']' || key == '{' || key == '}')) {
            int delta = (key == '[') ? -1 : (key == ']') ? 1 : (key == '{') ? -10 : 10;
            int newThreshold = confidenceThreshold + delta;
            if (newThreshold < 0) newThreshold = 0;
            if (newThreshold > 255) newThreshold = 255;

            if (newThreshold != confidenceThreshold) {
                if (sdk->controller.setStereoDepthConfidenceThreshold(newThreshold)) {
                    // read the value back: it reflects what the device confirmed, so it stays
                    // correct even when another client changes it
                    confidenceThreshold = sdk->enhancedImaging.getDepthCameraConfidenceThreshold();
                    std::cout << "Confidence threshold is now " << confidenceThreshold << std::endl;
                } else {
                    std::cerr << "Failed to set the confidence threshold" << std::endl;
                }
            }
        }

        // Handle 's' key press to save the point cloud of the most recent correlated frame set
        // (kept outside the fetch path so it stays responsive even while the stream is paused)
        if (key == 's' || key == 'S') {
            if (!lastTextureMat.empty()) {
                std::cout << "Generating point cloud..." << std::endl;
                auto pointCloud = generatePointCloud(lastPoint3dFrame, lastTextureMat);

                if (!pointCloud.empty()) {
                    // Generate filename with timestamp
                    auto now = std::chrono::system_clock::now();
                    auto time_t = std::chrono::system_clock::to_time_t(now);
                    std::stringstream ss;
                    ss << "pointcloud_" << std::put_time(std::localtime(&time_t), "%Y%m%d_%H%M%S") << ".ply";
                    std::string filename = ss.str();

                    if (savePointCloudToPLY(pointCloud, filename)) {
                        std::cout << "Point cloud saved to " << filename
                                  << " (" << pointCloud.size() << " points)" << std::endl;
                    } else {
                        std::cerr << "Failed to save point cloud to " << filename << std::endl;
                    }
                } else {
                    std::cout << "No valid points found in current frame" << std::endl;
                }
            } else {
                std::cout << "No valid frame data available for point cloud generation" << std::endl;
            }
        }

        // Wait for the next depth frame event. The return value is intentionally ignored:
        // even on a timeout the loop falls through to retry the pending frame, whose matching
        // texture image may have arrived in the meantime (see the overlay handling below)
        sdk->enhancedImaging.waitDepthCameraNextFrame(100);

        // Peek depth map frame (using DEPTH_MAP type for visualization).
        // When the confidence map is wanted, peek both in ONE call: the two are read under a
        // single lock on the SDK side, so they are guaranteed to describe the same capture.
        // Two separate peeks can straddle a frame arrival and pair an image with another
        // frame's confidence.
        RemoteEnhancedImagingFrame depthFrame;
        RemoteEnhancedImagingFrame confidenceFrame;
        slamtec_aurora_sdk_errorcode_t errorCode;
        bool peekOK;
        if (confidenceStreamEnabled) {
            peekOK = sdk->enhancedImaging.peekDepthCameraFrameWithConfidence(
                depthFrame, confidenceFrame, SLAMTEC_AURORA_SDK_DEPTHCAM_FRAME_TYPE_DEPTH_MAP, &errorCode);
        } else {
            peekOK = sdk->enhancedImaging.peekDepthCameraFrame(
                depthFrame, SLAMTEC_AURORA_SDK_DEPTHCAM_FRAME_TYPE_DEPTH_MAP, &errorCode);
        }
        if (!peekOK) {
            if (errorCode != SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY) {
                std::cerr << "Failed to peek depth camera frame, error code: " << errorCode << std::endl;
            }
            continue;
        }

        uint64_t depthTimestamp = depthFrame.desc.timestamp_ns;
        bool isNewDepthFrame = (depthTimestamp != lastDepthTimestamp);
        bool overlayPending = (depthTimestamp != lastOverlayTimestamp);
        if (!isNewDepthFrame && !overlayPending) {
            // this frame has been fully rendered already, wait for the next one
            continue;
        }

        // Convert to OpenCV Mat
        cv::Mat depthMat;
        depthFrame.image.toMat(depthMat);
        if (depthMat.empty()) {
            continue;
        }

        cv::Mat heatMap;
        depthMat.convertTo(heatMap, CV_8UC1, -255.0 / 5.0f, 255);

        cv::Mat imgColor;
        cv::applyColorMap(heatMap, imgColor, cv::COLORMAP_JET);

        // A pixel the device masked - because its stereo confidence fell below the threshold -
        // comes back as a non-finite depth, and the colormap above saturates that to the same
        // colour as "5 m or further". Painting the invalid pixels black instead keeps masking
        // distinguishable from distance, which is the whole point of the threshold keys.
        if (depthMat.type() == CV_32FC1) {
            cv::Mat isNan, isHuge, isZero, invalidMask;
            cv::compare(depthMat, depthMat, isNan, cv::CMP_NE);   // NaN is the only value != itself
            cv::Mat magnitude = cv::abs(depthMat);
            cv::compare(magnitude, 1e6, isHuge, cv::CMP_GT);      // +/-inf
            cv::compare(depthMat, 0.0, isZero, cv::CMP_EQ);
            cv::bitwise_or(isNan, isHuge, invalidMask);
            cv::bitwise_or(invalidMask, isZero, invalidMask);
            imgColor.setTo(cv::Scalar(0, 0, 0), invalidMask);
        }

        // Add frame information
        std::string frameInfo = "ESC to exit, 's' to save point cloud";
        if (precisionModeSupported) {
            frameInfo += std::string(" | 'p' precision mode: ")
                      + (sdk->enhancedImaging.isDepthCameraPrecisionModeEnabled() ? "ON" : "OFF");
        }
        cv::putText(imgColor, frameInfo, cv::Point(10, 20), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);

        if (confidenceMapSupported) {
            std::string confidenceInfo = std::string("'c' confidence stream: ")
                                       + (confidenceStreamEnabled ? "ON" : "OFF")
                                       + " | '[' ']' threshold: " + std::to_string(confidenceThreshold);
            cv::putText(imgColor, confidenceInfo, cv::Point(10, 40), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
        }

        // Update the depth map window for every new depth frame WITHOUT waiting for its
        // texture image, so no received depth frame is dropped from the display.
        // This matters especially in the high-accuracy (precision) mode, where the frame
        // rate is low and every frame counts.
        if (isNewDepthFrame) {
            lastDepthTimestamp = depthTimestamp;
            frameCount++;

            cv::imshow("Depth Map", imgColor);

            // Render the confidence map of the very same capture. It is one uint8 per pixel in
            // a gray image; a device/model that publishes no map for this frame still succeeds
            // above and simply hands back an empty frame.
            if (confidenceStreamEnabled && !confidenceFrame.image.isEmpty()) {
                cv::Mat confidenceMat;
                confidenceFrame.image.toMat(confidenceMat);

                // applyColorMap() only accepts CV_8UC1/CV_8UC3 and throws on anything else,
                // which would take the whole demo down. The confidence plane is documented as
                // one uint8 per pixel, so this normally does nothing; it is here so that a
                // device publishing the map in another format degrades to a message instead.
                if (!confidenceMat.empty() && confidenceMat.type() != CV_8UC1) {
                    if (confidenceMat.channels() == 1) {
                        cv::Mat asGray;
                        cv::normalize(confidenceMat, asGray, 0, 255, cv::NORM_MINMAX, CV_8UC1);
                        confidenceMat = asGray;
                    } else {
                        static bool warnedOnce = false;
                        if (!warnedOnce) {
                            std::cerr << "Unexpected confidence map format (OpenCV type "
                                      << confidenceMat.type() << "), skipping the confidence window"
                                      << std::endl;
                            warnedOnce = true;
                        }
                        confidenceMat.release();
                    }
                }

                if (!confidenceMat.empty()) {
                    cv::Mat confidenceColor;
                    cv::applyColorMap(confidenceMat, confidenceColor, cv::COLORMAP_VIRIDIS);
                    std::string legend = "confidence 0 (dark) .. 255 (bright) | masked below "
                                       + std::to_string(confidenceThreshold);
                    cv::putText(confidenceColor, legend, cv::Point(10, 20), cv::FONT_HERSHEY_SIMPLEX,
                                0.5, cv::Scalar(255, 255, 255), 1);
                    cv::imshow("Depth Confidence", confidenceColor);
                }
            }

            // Calculate and display FPS every 30 frames
            if (frameCount % 30 == 0) {
                auto currentTime = std::chrono::steady_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime);
                double fps = 30000.0 / duration.count();
                std::cout << "Depth camera FPS: " << fps << " | Frame: " << frameCount << std::endl;
                startTime = currentTime;
            }
        }

        // The overlay (and the point cloud texturing) needs the rectified camera image that
        // matches the depth frame. Especially in the high-accuracy mode the depth frame may
        // reach the client BEFORE its texture image, so a failed lookup must NOT discard the
        // depth frame: the lookup is simply retried on the next loop iterations until it
        // succeeds or a newer depth frame takes its place.
        if (overlayPending) {
            RemoteEnhancedImagingFrame textureFrame;
            if (sdk->enhancedImaging.peekDepthCameraRelatedRectifiedImage(textureFrame, depthTimestamp, &errorCode)) {
                cv::Mat textureMatBGR;
                textureFrame.image.toMat(textureMatBGR);

                if ((!textureMatBGR.empty()) && textureMatBGR.channels() == 1) {
                    cv::cvtColor(textureMatBGR, textureMatBGR, cv::COLOR_GRAY2BGR);
                }

                if (!textureMatBGR.empty()) {
                    cv::Mat overlay;
                    cv::addWeighted(imgColor, 0.5, textureMatBGR, 0.5, 0, overlay);
                    cv::imshow("Depth Map (Overlay)", overlay);
                    lastOverlayTimestamp = depthTimestamp;

                    // keep the correlated point cloud + texture pair for the 's' key
                    RemoteEnhancedImagingFrame point3dFrame;
                    if (sdk->enhancedImaging.peekDepthCameraFrame(point3dFrame, SLAMTEC_AURORA_SDK_DEPTHCAM_FRAME_TYPE_POINT3D, &errorCode)) {
                        lastPoint3dFrame = std::move(point3dFrame);
                        lastTextureMat = textureMatBGR.clone();
                    }
                }
            }
        }
    }

    // The confidence stream and the threshold are device-global settings shared by every client,
    // so put them back the way this demo found them
    if (confidenceMapSupported) {
        if (confidenceThreshold != originalConfidenceThreshold) {
            std::cout << "Restoring the confidence threshold to " << originalConfidenceThreshold << std::endl;
            sdk->controller.setStereoDepthConfidenceThreshold(originalConfidenceThreshold);
        }
        if (confidenceStreamEnabled) {
            sdk->controller.setEnhancedImagingSubscription(SLAMTEC_AURORA_SDK_ENHANCED_IMAGE_TYPE_DEPTH_CONFIDENCE, false);
        }
    }

    cv::destroyAllWindows();
    sdk->disconnect();
    sdk->release();

    std::cout << "Depth camera demo completed. Total frames processed: " << frameCount << std::endl;
    return 0;
}