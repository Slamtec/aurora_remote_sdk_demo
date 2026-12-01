# Aurora Device Info Monitor Demo

This demo demonstrates how to continuously monitor and display Aurora device basic information using the Aurora SDK 2.0.

## Features

- **Real-time Device Monitoring**: Continuously fetches and displays device information with 1-second intervals

- **Comprehensive Device Info**: Displays the following device information:
  - Device Name
  - Device Serial Number
  - Device Model
  - Firmware Version
  - Hardware Version
  - Feature Set
  - Device Uptime (formatted as days, hours, minutes, seconds)

- **Feature Bitmap Decoding** *(updated for SDK 2.2)*: The HW/Sensing/SW feature bitmaps are decoded into a human readable capability list, including the capabilities introduced with SDK 2.2:
  - High-Resolution Camera Stream (`slamtec_aurora_sdk_device_is_high_resolution_supported()`)
  - Persistence Map (`RemoteDeviceBasicInfo::isSupportPersistenceMap()`)
  - DashCam (`RemoteDeviceBasicInfo::isSupportDashCam()`)

- **Device Status Event Log** *(SDK 2.2)*: A `RemoteSDKListener::onDeviceStatusChanged()` listener records the most recent device status events (loop closure, tracking lost/recovered, relocalization progress, and the new `MAPPING_MODE_ENTERED` / `LOCALIZATION_MODE_ENTERED` / `TRACKING_ON_TRACKED_MAP` / `POI_UPDATED` / `CONFIGURATION_OPTIMIZED` events) and shows them in the dashboard

- **Clean Console Interface**: Clear, formatted output with timestamps and update counters

## Requirements

- Aurora device with firmware supporting Aurora SDK 2.0
- Aurora Remote SDK 2.0
- Terminal or console with ANSI escape code support (for screen clearing)

## Usage

### Basic Usage

```bash
# Auto-discover device and start monitoring
./device_info_monitor

# Connect to specific device
./device_info_monitor tcp://192.168.1.100:8090

# Show help
./device_info_monitor --help
```

### Command Line Options

- `-h, --help`: Show help message and usage examples

## Example Output

```
==================== AURORA DEVICE MONITOR ====================
Timestamp: 2026-07-18 12:07:17.055 | Update #33
=================================================================
Device Name:        Aurora
Serial Number:      156F806B5F93F596AD4775291B6583C7
Device Model:       A1M1
Firmware Version:   2.2.0
Firmware Build:     2026-07-01 10:28:38
HW Features:        0x60011 (2D LIDAR, IMU, Color Camera, High-Res Camera Stream)
Sensing Features:   0x3001f (VIO, Sparse Mapping, Loop Closure, Localization, Global Localization, Depth Camera, Semantic Segmentation)
SW Features:        0x180001 (Camera Preview Stream, Persistence Map, DashCam)
Device Uptime:      7d 21h 52m 58s
=================================================================
Recent Device Status Events:
  [2026-07-18 12:06:59.102] MAPPING_MODE_ENTERED
  [2026-07-18 12:07:03.585] LOOP_CLOSURE
  [2026-07-18 12:07:03.641] OPTIMIZATION_COMPLETED
  [2026-07-18 12:07:10.017] LOCALIZATION_MODE_ENTERED
  [2026-07-18 12:07:12.243] TRACKING_ON_TRACKED_MAP
  [2026-07-18 12:07:24.881] POI_UPDATED
  [2026-07-18 12:07:41.507] CONFIGURATION_OPTIMIZED
=================================================================
Press Ctrl+C to exit...
```

## Technical Notes

- The feature checks use the helper methods of `RemoteDeviceBasicInfo` (`isSupportDepthCamera()`, `isSupportSemanticSegmentation()`, `isSupportCameraPreviewStream()`, `isSupportPersistenceMap()`, `isSupportDashCam()`) and the C helper `slamtec_aurora_sdk_device_is_high_resolution_supported()`; application code should gate optional features (persistence map, dashcam, high-res streaming, ...) on these bits instead of assuming device capabilities
- Device status events are pushed by the device; the demo registers a listener when creating the SDK session (`RemoteSDK::CreateSession(&listener)`) and buffers the last few events for display
- The new mode events allow applications to track when the device switches between mapping mode and pure localization mode, and when tracking re-enters the loaded (fixed) map in localization mode
