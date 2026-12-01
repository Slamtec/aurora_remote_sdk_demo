# Aurora VSLAM Map Save/Load Demo

This demo demonstrates how to save (download) and load (upload) VSLAM maps from Aurora devices using the Aurora Remote SDK. This functionality allows you to backup maps, share maps between devices, or restore previously created maps.

## Features

- **Map Download**: Download VSLAM maps from Aurora device to local files
- **Map Upload**: Upload local VSLAM map files to Aurora device
- **Progress Monitoring**: Real-time progress display during transfer operations
- **Device Discovery**: Auto-discovers Aurora devices or connects to specific device
- **Flexible File Naming**: Specify custom map file names or use defaults
- **Session Management**: Proper session handling with abort capabilities
- **Upload Session Options** *(SDK 2.2)*: Freeze localization for the duration of the load, and/or hand the tracker the pose to recover at once the new map is in place

## Requirements

- Aurora device with VSLAM mapping capability
- Aurora Remote SDK
- Network connection between host and Aurora device
- Sufficient storage space for map files (maps can be several MB to GB)

## Usage

### Basic Usage

```bash
# Download map from device (default behavior)
./vslam_map_saveload

# Download map with custom filename
./vslam_map_saveload -d my_map.stcm

# Upload map to device
./vslam_map_saveload -u existing_map.stcm

# Connect to specific device
./vslam_map_saveload -s tcp://192.168.1.100:8090 -d office_map.stcm

# Upload a map, pausing localization while it loads (SDK 2.2)
./vslam_map_saveload -u office_map.stcm --pause-during-load

# Upload a map and tell the tracker where it is in the NEW map (SDK 2.2)
./vslam_map_saveload -u office_map.stcm --pause-during-load --resume-pose 1.2,3.4,0,0,0,0,1
```

### Command Line Options

- `-h, --help`: Show help message and usage information
- `-s, --server <locator>`: Connect to specific device (e.g., `tcp://192.168.1.100:8090`)
- `-d, --download`: Download map from device (default if no operation specified)
- `-u, --upload`: Upload map to device
- `[map_file]`: Specify map filename (default: `auroramap.stcm`)

Upload (device map load) session options, SDK 2.2:

- `--pause-during-load`: Freeze localization while the map is loaded; tracking resumes automatically when the session ends
- `--resume-pose x,y,z,qx,qy,qz,qw`: Recover tracking at this pose (Twb) after a successful load

Both options only apply to an upload. They are ignored for a download, and the demo says so rather than pretending they took effect.

## Example Output

### Downloading a Map
```
Found 1 aurora devices
Device 0
  option 0: tcp://192.168.1.100:8090
Selected first device: 
Connecting to the selected device...
Connected to the selected device
Downloading vslam map to office_map.stcm
Downloading vslam map 25.67%
Downloading vslam map 50.33%
Downloading vslam map 75.89%
Downloading vslam map 100.00%
Downloading vslam map succeeded
```

### Uploading a Map
```
Connecting to device tcp://192.168.1.100:8090
Connected to the selected device
Uploading vslam map to backup_map.stcm
Uploading vslam map 15.23%
Uploading vslam map 45.67%
Uploading vslam map 78.91%
Uploading vslam map 100.00%
Uploading vslam map succeeded
```

## Key Concepts

### VSLAM Maps

VSLAM (Visual Simultaneous Localization and Mapping) maps contain:
- **3D Point Cloud**: Dense or sparse 3D environmental features
- **Keyframes**: Important camera poses and associated visual features
- **Map Structure**: Spatial relationships between features and poses
- **Metadata**: Map creation timestamps, device information, etc.

### Map File Format

- **Extension**: `.stcm` (SLAMTEC Map format)
- **Content**: Binary format containing complete map data
- **Size**: Varies based on environment complexity (typically 10MB - 1GB+)
- **Compatibility**: Maps are device-compatible within the same product family

### Upload Session Options (SDK 2.2)

An upload replaces the entire map underneath the tracker, which has two consequences the SDK 2.2 session options address:

- **The device is busy for the duration.** Loading — unlike saving — pauses the device, because the map the tracker is standing on is being swapped out. `--pause-during-load` makes that explicit: localization is frozen for the load and resumes automatically when the session ends, so the device reports `TRACKING_PAUSED` rather than tracking against a half-replaced map.
- **The pre-load pose is meaningless afterwards.** It refers to the map that was just replaced. `--resume-pose` supplies the pose in the *new* map, which the tracker recovers at once the load succeeds.

The options travel as a struct, so zeroing it and setting only what you need is the whole convention:

```cpp
slamtec_aurora_sdk_mapstorage_session_options_t options = {};
options.load.flags |= SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_OPTION_PAUSE_DURING_LOADING;
options.load.flags |= SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_OPTION_HAS_RESUME_POSE;
options.load.resume_pose_twb = pose;   // only read when HAS_RESUME_POSE is set

sdk->mapManager.startSession(mapFile, SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_TYPE_UPLOAD,
                             options, callback, userData);
```

`startSession()` is the options-carrying form of `startUploadSession()` / `startDownloadSession()`. A session reads only its own half of the structure — an upload reads `load`, a download reads `save` — so a caller never has to know what the other kind would have looked at. Firmware without the `map_load_session_options` feature silently ignores the options and behaves like the plain call.

Note that `save` is empty today. It exists so that when a save option does arrive, it reaches the save path as a new field rather than as another signature change.

### Transfer Operations

1. **Download (Device → Local)**:
   - Retrieves active map from device memory
   - Saves to specified local file
   - Useful for backup and archival

2. **Upload (Local → Device)**:
   - Loads map file from local storage
   - Transfers to device memory
   - Replaces current device map

## Technical Details

### Session Management

- **Asynchronous Operations**: Map transfers use async callbacks for non-blocking operation
- **Progress Monitoring**: Real-time progress updates during transfer
- **Abort Capability**: Transfers can be interrupted with Ctrl+C
- **Status Queries**: Continuous status monitoring during active sessions

### Error Handling

- Connection validation before starting transfers
- Progress monitoring with error detection
- Graceful session abort on interruption
- Comprehensive error reporting

## Integration Example

Basic map save/load in your application:

```cpp
#include "aurora_pubsdk_inc.h"

using namespace rp::standalone::aurora;

// Download map from device
bool downloadMap(RemoteSDK* sdk, const std::string& filename) {
    std::promise<bool> resultPromise;
    auto resultFuture = resultPromise.get_future();
    
    auto callback = [](void* userData, int isOK) {
        auto promise = reinterpret_cast<std::promise<bool>*>(userData);
        promise->set_value(isOK != 0);
    };
    
    if (!sdk->mapManager.startDownloadSession(filename.c_str(), callback, &resultPromise)) {
        return false;
    }
    
    // Monitor progress
    while (sdk->mapManager.isSessionActive()) {
        slamtec_aurora_sdk_mapstorage_session_status_t status;
        if (sdk->mapManager.querySessionStatus(status)) {
            std::cout << "Progress: " << status.progress << "%" << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    return resultFuture.get();
}

// Upload map to device
bool uploadMap(RemoteSDK* sdk, const std::string& filename) {
    std::promise<bool> resultPromise;
    auto resultFuture = resultPromise.get_future();
    
    auto callback = [](void* userData, int isOK) {
        auto promise = reinterpret_cast<std::promise<bool>*>(userData);
        promise->set_value(isOK != 0);
    };
    
    if (!sdk->mapManager.startUploadSession(filename.c_str(), callback, &resultPromise)) {
        return false;
    }
    
    // Monitor progress
    while (sdk->mapManager.isSessionActive()) {
        slamtec_aurora_sdk_mapstorage_session_status_t status;
        if (sdk->mapManager.querySessionStatus(status)) {
            std::cout << "Progress: " << status.progress << "%" << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    return resultFuture.get();
}
```



### Storage Considerations

- **Disk Space**: Ensure adequate storage for map files
- **Network Bandwidth**: Large maps require stable network connections
- **Transfer Time**: Factor in transfer time for deployment planning
- **Version Control**: Consider versioning schemes for map management

## Troubleshooting

### Common Issues

1. **Large File Transfers**: Ensure stable network connection for large maps
2. **Storage Space**: Verify sufficient disk space before download
3. **Device Memory**: Ensure device has adequate memory for uploaded maps
4. **File Permissions**: Check read/write permissions for map files

### Best Practices

- Test map transfers with small maps first
- Monitor transfer progress and handle interruptions gracefully
- Implement retry mechanisms for failed transfers
- Validate map integrity after transfers
- Keep backup copies of important maps