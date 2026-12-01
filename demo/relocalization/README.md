# Aurora Relocalization Demo

This demo demonstrates how to trigger relocalization on an Aurora device using the Aurora Remote SDK and how to build a robust localization-mode workflow around it. Relocalization allows the device to re-establish its position within a previously mapped environment.

## Features

- **Device Discovery**: Auto-discovers Aurora devices on the network or connects to a specific device
- **Relocalization Trigger**: Initiates the relocalization process on the connected device
- **Pose Update Policy** *(SDK 2.2)*: Optionally sets the `ON_TRACK_ONLY` pose update policy so that poses are only delivered while tracking on the previously defined (fixed/loaded) map — poses of the temporary recovery map are filtered out
- **Device Status Events** *(SDK 2.2)*: Prints relocalization progress events and the new `MAPPING_MODE_ENTERED` / `LOCALIZATION_MODE_ENTERED` / `TRACKING_ON_TRACKED_MAP` events via `RemoteSDKListener::onDeviceStatusChanged()`
- **Tracking State Monitoring** *(SDK 2.2)*: Prints the current pose together with the tracking working state (`ON_TRACK` / `RECOVERING` / `TRACKING_LOST` / `TRACKING_PAUSED`) and the current tracking map ID
- **Stream vs Snapshot** *(SDK 2.2)*: Prints the state carried by the per-frame tracking stream next to the on-demand status snapshot, which also reports the pose recovery progress and keeps answering while the device is paused

## Requirements

- Aurora device with an existing map loaded
- Aurora Remote SDK
- Network connection between host and Aurora device
- Pre-existing map data on the device (relocalization requires a reference map)

## Usage

### Basic Usage

```bash
# Auto-discover and connect to first available device
./relocalization

# Connect to specific device
./relocalization tcp://192.168.1.100:8090

# Filter out recovery-map poses while relocalizing (recommended in localization mode)
./relocalization --on-track-only

# Monitor the pose/tracking state for 60 seconds after triggering relocalization
./relocalization --monitor-sec 60
```

### Command Line Arguments

- No arguments: Auto-discovers Aurora devices and connects to the first one found
- `<connection_string>`: Direct connection to specific device (e.g., `tcp://192.168.1.100:8090`)
- `--on-track-only`: Set the pose update policy to `ON_TRACK_ONLY` before triggering relocalization
- `--monitor-sec <n>`: Monitor the pose and tracking state for `n` seconds afterwards (default: 30)

## Example Output

```
Aurora SDK Version: 2.2.0
Connected to the selected device
Current pose update policy: ALWAYS
Pose update policy set to ON_TRACK_ONLY
[event] Relocalization started
Relocalization success
[event] Relocalization succeeded

Monitoring pose and tracking state for 30 seconds (Ctrl-C to stop)...
pose: [0.512, -0.203, 0.008] | stream state: RECOVERING | map id: 251 | snapshot state: RECOVERING | pose recovery: NONE
[event] Tracking is now on the tracked (fixed) map
pose: [0.514, -0.201, 0.008] | stream state: ON_TRACK | map id: 0 | snapshot state: ON_TRACK | pose recovery: NONE
pose: [0.518, -0.199, 0.009] | stream state: ON_TRACK | map id: 0 | snapshot state: ON_TRACK | pose recovery: NONE
```

## Key Concepts

### Relocalization

Relocalization is the process by which the Aurora device re-establishes its position within a known map when:
- The device is placed in a previously mapped environment
- Tracking has been lost due to environmental changes
- The device needs to recover from a positioning failure
- The device is restarted in a known location

### Pose Update Policy (SDK 2.2)

While the device is recovering in localization mode (before relocalization succeeds), it tracks on a temporary map whose poses are **not** in the coordinate frame of the loaded map. The pose update policy controls what the SDK delivers in this phase:

- `SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ALWAYS` (default): every pose is delivered, including recovery-map poses
- `SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ON_TRACK_ONLY`: poses are only delivered while tracking on the fixed/loaded map — ideal for navigation applications that must never consume poses in the wrong coordinate frame

Use `RemoteDataProvider::setPoseUpdatePolicy()` / `getPoseUpdatePolicy()` to control it. The policy is a client-side setting of the SDK session.

### Tracking Working State (SDK 2.2)

Every tracking frame carries the working state and the current tracking map ID (`RemoteTrackingFrameInfo::getWorkingState()` / `getCurrentMapId()`):

- `ON_TRACK`: tracking on the known (fixed/loaded) map — poses are anchored to the loaded map
- `RECOVERING`: tracking on a temporary map during recovery; the map ID shows the temporary map
- `TRACKING_LOST`: tracking is lost
- `TRACKING_PAUSED`: localization is frozen, or a map load is holding sensor ingress

The device additionally pushes `TRACKING_ON_TRACKED_MAP` as a status event at the moment tracking re-enters the fixed map, and `MAPPING_MODE_ENTERED` / `LOCALIZATION_MODE_ENTERED` when the SLAM mode changes.

### Two Sources Of The Same State (SDK 2.2)

The demo prints the working state twice, from two different sources, because they are not interchangeable:

| Source | API | Behaviour |
|---|---|---|
| The per-frame stream | `RemoteTrackingFrameInfo::getWorkingState()` | Carried by every tracking frame, so it stops updating when no frames flow |
| The on-demand snapshot | `RemoteController::getTrackingStatus()` | One query, always answerable — including while the device is paused, when no frames flow at all. It additionally carries `pose_recovery_status` |

`TRACKING_PAUSED` is precisely the case where the difference matters: an application watching only the stream sees it go quiet and cannot tell a paused device from a hung one. See the [localization_control](../localization_control/README.md) demo for the pause/resume and force-pose features that produce that state.

### When to Use Relocalization

- **Map Loading**: After loading a previously saved map
- **Position Recovery**: When the device loses tracking and needs to recover
- **Startup**: When placing the device in a known mapped environment

## Technical Details

### Relocalization Process

1. **Request Initiation**: The demo calls `requireRelocalization()` on the controller
2. **Environment Analysis**: The device analyzes current sensor data against the loaded map
3. **Position Estimation**: Attempts to match current observations with map features
4. **Success/Failure**: Returns whether relocalization was successful

### Prerequisites for Success

- **Existing Map**: A valid map must be loaded on the device
- **Feature Rich Environment**: Sufficient visual or geometric features for matching
- **Proper Positioning**: Device should be placed within the mapped area
- **Environmental Consistency**: Environment should be reasonably similar to when the map was created

## Integration Example

Robust localization-mode pose consumption in your application:

```cpp
#include "aurora_pubsdk_inc.h"

using namespace rp::standalone::aurora;

// Create SDK session and connect to device
RemoteSDK* sdk = RemoteSDK::CreateSession();
SDKServerConnectionDesc deviceDesc("tcp://192.168.1.100:8090");

if (sdk->connect(deviceDesc)) {
    // Only accept poses while tracking on the loaded (fixed) map
    sdk->dataProvider.setPoseUpdatePolicy(SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ON_TRACK_ONLY);

    // Trigger relocalization
    if (sdk->controller.requireRelocalization()) {
        std::cout << "Relocalization successful" << std::endl;

        // Now you can safely get current pose
        slamtec_aurora_sdk_pose_t pose;
        sdk->dataProvider.getCurrentPose(pose);
        // Use pose data...

    } else {
        std::cout << "Relocalization failed" << std::endl;
        // Handle failure case
    }
}

sdk->disconnect();
sdk->release();
```

### Best Practices

- Load the appropriate map before attempting relocalization
- Place the device in a feature-rich area of the mapped environment
- Allow sufficient time for the relocalization process to complete
- Consider multiple relocalization attempts if the first attempt fails
- In localization mode, use the `ON_TRACK_ONLY` pose update policy (or check the tracking working state) so your application never consumes recovery-map poses
- Poll `getTrackingStatus()` rather than the per-frame stream whenever the device may be paused

## Use Cases

- **Autonomous Navigation**: Establishing initial position for navigation tasks
- **Mapping Continuation**: Resuming mapping operations in a known environment  
- **Position Recovery**: Recovering from tracking failures during operation
- **System Initialization**: Setting up the device position at startup
