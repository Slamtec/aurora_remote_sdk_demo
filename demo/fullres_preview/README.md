# Aurora Full Resolution Preview Demo (SDK 2.2)

This demo demonstrates the **high-resolution camera streaming** feature introduced with Aurora SDK 2.2. Supporting devices can stream their full sensor resolution camera images (JPEG compressed on the wire) alongside the standard/preview stream that drives SLAM.

## Features

- **Support Detection**: Checks the device hardware feature bitmap for high-res stream support before subscribing
- **Transform Query**: Retrieves and prints the high-res ↔ standard image transform parameters (`getHighresTransform`)
- **Full-Res Stereo Streaming**: Subscribes to the full resolution camera stream and displays **both camera images side by side** (scaled down to fit the screen; mono devices show a single image)
- **Keypoint Mapping**: Maps the tracking keypoints — which are reported in the standard/preview image space — onto the full resolution images of both cameras (`transformKeypointsToFullres`) and overlays them
- **Scale To Standard**: Converts the full resolution images back down to the standard/preview resolution using the device's mapping (`scaleFullresImageToStandard`), shown side by side as well
- **Snapshot**: Saves the current full resolution images of both cameras as PNG

## Requirements

- Aurora device with firmware 2.2 or later and high-resolution camera stream support
- OpenCV 4.2 or later
- Aurora Remote SDK 2.2+
- Stable network connection (Ethernet strongly recommended — the full resolution stream consumes considerable bandwidth)

## Building

The demo is built automatically when OpenCV is available:

```bash
cd build
cmake ..
make fullres_preview
```

## Usage

```bash
# Auto-discover and connect to the first available device
./fullres_preview

# Connect to specific device
./fullres_preview tcp://192.168.1.100:7447
```

### Controls

- **ESC**: Exit the application
- **'k'**: Toggle the tracking keypoint overlay (keypoints mapped to full-res coordinates)
- **'d'**: Toggle the scale-to-standard demo window
- **'s'**: Save the current full resolution images as `fullres_<timestamp>_left.png` / `fullres_<timestamp>_right.png`
- **Ctrl+C**: Graceful shutdown

## Example Output

```
Connected to the selected device
High-resolution camera image stream is supported
High-res <-> standard image transform:
  Valid: yes
  Mapping: crop + resize
  Scale: 2 x 2
  Offset: (0, 0)
  Standard image size: 640x480
  High-res image size: 1280x960
Full resolution image subscription enabled

Controls:
  ESC - Exit
  'k' - Toggle tracking keypoint overlay (mapped to full-res coordinates)
  'd' - Toggle the scale-to-standard demo window
  's' - Save the current full resolution image as PNG
Full resolution stream FPS: 9.85 | Frame: 30
Full resolution left image saved to fullres_1752831415000000000_left.png (1280x960)
Full resolution right image saved to fullres_1752831415000000000_right.png (1280x960)
```

## Key APIs (all on `RemoteDataProvider`)

| API | Purpose |
|-----|---------|
| `setFullresImageSubscription()` | Enable/disable the full resolution image stream |
| `peekCameraFullresImage()` | Fetch a full resolution stereo pair (by timestamp, or the latest) |
| `getHighresTransform()` | Query the geometric relation between the standard and the full-res image (`highres = standard * scale + offset`) |
| `transformKeypointsToFullres()` | Map keypoints from the standard/preview space to the full-res image space |
| `scaleFullresImageToStandard()` | Produce the standard/preview-sized image from a full-res image (crop + resize per the device mapping) |

Support detection: `slamtec_aurora_sdk_device_is_high_resolution_supported()` on the device basic info (HW feature bit `SLAMTEC_AURORA_SDK_HW_FEATURE_BIT_CAMERA_HIGH_RESOLUTION`).

## Technical Notes

- **Coordinate frames**: SLAM keypoints, tracking frames and the preview stream all live in the *standard* image space. The full resolution image is related to it by a crop + resize (or a plain resize when `force_scale` is set). Use `transformKeypointsToFullres()` (or the transform parameters) whenever overlaying SLAM data onto the full-res image
- **Bandwidth**: the full resolution stream is JPEG compressed on the wire but still much larger than the preview stream; the demo unsubscribes on exit
- **Timestamp correlation**: `peekCameraFullresImage()` accepts a timestamp to fetch the frame matching other data (pass `0` for the latest frame; `allowNearest` returns the closest available frame)
- **NOT_READY**: `getHighresTransform()` / `transformKeypointsToFullres()` / `scaleFullresImageToStandard()` return the `NOT_READY` error code when the connected device has no valid high-resolution mapping

## Use Cases

- **HD visual inspection**: high-detail imagery on top of the SLAM preview stream
- **Dataset capture**: full-res snapshots correlated with SLAM poses and keypoints
- **Documentation/AR overlays**: rendering SLAM features on the highest-quality imagery available
