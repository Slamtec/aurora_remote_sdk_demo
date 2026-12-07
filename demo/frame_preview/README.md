# Aurora Frame Preview Demo

![Frame Preview Demo](../../res/demo_tracking_prev_full.png)

This demo shows how to capture and display tracking frames and raw camera frames from Aurora devices using OpenCV visualization.

## Features

- **Real-time Frame Display**: Shows tracking frames and raw stereo camera images
- **Dual Camera Support**: Displays both left and right camera feeds
- **Tracking Visualization**: Renders tracking features and keypoints
- **Tracking State Overlay** *(SDK 2.2)*: Shows the tracking working state (`ON_TRACK` / `RECOVERING` / `TRACKING_LOST` / `TRACKING_PAUSED`) and the current tracking map ID reported with every tracking frame
- **Event-driven Processing**: Uses SDK listeners for efficient frame handling

## Requirements

- Aurora device with camera system
- Aurora Remote SDK
- OpenCV 4.2 or higher
- Network connection between host and Aurora device — a **wired** link for the raw frames (see below)

## Usage

```bash
# Auto-discover and connect
./frame_preview

# Connect to specific device
./frame_preview tcp://192.168.1.100:8090
```

## Key Features

- **Tracking Frame Visualization**: Displays visual features used for SLAM
- **Raw Camera Frames**: Shows unprocessed stereo camera images
- **Real-time Updates**: Frame-rate visualization with minimal latency
- **Thread-safe Processing**: Uses mutex protection for concurrent data access

## Tracking Working State and Map ID (SDK 2.2)

Every tracking frame now carries the tracking working state and the ID of the map the device is currently tracking on, retrievable via `RemoteTrackingFrameInfo::getWorkingState()` and `RemoteTrackingFrameInfo::getCurrentMapId()`:

- **ON_TRACK**: tracking normally on a known map — in localization mode this means the pose is anchored to the loaded (fixed) map
- **RECOVERING**: tracking on a new/unmerged temporary map during recovery (e.g. after tracking was lost, before relocalizing into the loaded map)
- **TRACKING_LOST**: tracking is lost
- **TRACKING_PAUSED**: localization is frozen, or a map load is holding sensor ingress

This information enables robust client logic in localization mode, e.g. only consuming poses while `ON_TRACK` (see also the pose update policy API demonstrated by the `relocalization` demo).

Note that `TRACKING_PAUSED` is a state this window will rarely show: no frames flow while the device is paused, so the overlay simply stops updating. To observe a paused device, poll `RemoteController::getTrackingStatus()` instead — see the `localization_control` demo.

## Raw Frames Need a Fast Wired Link

The demo runs in two stages. The first ("callback test") subscribes to the raw stereo images and shows them in the **Raw Frame** window next to the tracking frames; press ESC to move on to the second stage ("peek test"), which turns the raw subscription off.

Raw frames are sent **uncompressed**. Over a slow link — typically a Wi-Fi connection to the device's own access point — they may never arrive complete, and they can starve the tracking frames as well. Measured on an A2M2 (color cameras) over a 72 Mbps Wi-Fi link:

| Raw subscription | Link traffic | Tracking frames | Raw frames |
|---|---|---|---|
| off | ~14 Mbps | 15 Hz | — |
| on | 40–52 Mbps (link saturated) | **0 Hz** | **none complete** |

So over Wi-Fi the first stage can show nothing at all. Rather than leave the windows blank, the demo then says so: the Raw Frame window shows why no raw frame has arrived, and the Tracking Frame window flags that its frames have stalled. Over a wired connection both streams arrive normally. For a camera stream that does work over Wi-Fi, use the compressed high-resolution stream shown by the [fullres_preview](../fullres_preview/README.md) demo.

## Integration Example

```cpp
#include "aurora_pubsdk_inc.h"
#include <opencv2/opencv.hpp>
#include <mutex>

using namespace rp::standalone::aurora;

// The SDK calls the listener on its own worker thread. OpenCV windows must only be touched
// from the thread that created them, so the callback just hands the images over.
class FrameListener : public RemoteSDKListener {
public:
    void onRawCamImageData(uint64_t timestamp_ns,
                          const RemoteImageRef& left,
                          const RemoteImageRef& right) override {
        // toMat() only wraps the SDK's buffer, which is valid for this call only: clone it
        cv::Mat leftImage, rightImage;
        left.toMat(leftImage);
        right.toMat(rightImage);

        std::lock_guard<std::mutex> lock(mutex);
        latestLeft = leftImage.clone();
        latestRight = rightImage.clone();
    }

    std::mutex mutex;
    cv::Mat latestLeft, latestRight;
};

// Runs on the application's own thread, the one that owns the windows
void showRawFrames(RemoteSDK* sdk, FrameListener& listener) {
    sdk->controller.setRawDataSubscription(true);
    while (cv::waitKey(30) != 27) {        // waitKey() also pumps the window events
        cv::Mat left, right;
        {
            std::lock_guard<std::mutex> lock(listener.mutex);
            left = listener.latestLeft;
            right = listener.latestRight;
        }
        if (!left.empty() && !right.empty()) {
            cv::imshow("Left Camera", left);
            cv::imshow("Right Camera", right);
        }
    }
    sdk->controller.setRawDataSubscription(false);
}
```

Two rules this example follows, both easy to get wrong: never call `cv::imshow()` (or any other OpenCV window function) from an SDK callback, since the callbacks run on SDK worker threads; and copy the image out of the callback, since `toMat()` does not copy.

## Use Cases

- **Camera Calibration**: Visual verification of camera alignment
- **System Debugging**: Real-time monitoring of tracking performance
- **Development**: Visual feedback during SLAM algorithm development
- **Quality Assurance**: Verification of camera functionality