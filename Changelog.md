# SLAMTEC Aurora Remote SDK and Demo
Demos and SDK for SLAMTEC Aurora

### V1.1.0-rc1: Beta version, 23th Oct 2024
Initial release. 

The SDK supports the following platforms and architectures:
- Windows 10/11 (x86_64)
- Ubuntu 20.04 and higher versions with glibc 2.31 and above (aarch64, x86_64)
- Any Linux system with glibc 2.31 and above (aarch64, x86_64)

### V1.1.0-rc2: Beta version, 26th Oct 2024
- Refined some APIs
- Added API reference documentation


### V1.2.0-rc2:
- Added LIDAR Scan Data Retrieval and Rendering Demo
- Added LIDAR 2D Map Rendering Demo
- Fixed the issue of drifting when stationary

### V1.2.0-rc4:
- Support loading maps in asb format
- Added the API to enable and disable loop closure detection

### V1.2.0-rc5:

- Resolve the issue of map upload failure

### V1.2.0-rc6:

- Added support for neo pure localization mode

### V2.0.0-alpha:

- Added support for FW 2.0 features
  - Depth Camera
  - Semantic Segmentation
  - Camera Calibration Exporting
  - Basic Device Info Monitor

### V2.0.0-beta1:

- Added Timestamp enabled get pose API

### V2.0.1-beta1:

- Added depth camera post filtering support
- Added Keyframe/Map point fetching control APIs- Added support for neo pure localization mode

### V2.0.1-rc2:

- Refined some APIs
- added reloc status retriving interface


### V2.1.0-rc1:

- updated the demo code to support RGB image
- Refined local relocalization API
- Merged with the enhanced imaging demo code

### V2.1.0-rtm

- improved  the vslam map saving and loading operation speed by about ~2x
- minor bug fixes

### V2.1.1

**New Features (SDK 2.1):**

- **Time Synchronization**: Software-based time synchronization feature for accurate timestamp translation between Aurora device and client system
  - Sub-millisecond accuracy under normal network conditions
  - New demo: `time_sync` - demonstrates time sync setup and usage
  - Tutorial: `tutorials/TimeSync_Tutorial_EN.md`

- **Pose Augmentation**: High-frequency pose output using IMU data integration
  - Increases pose update rate from 10-15 Hz to 200+ Hz
  - IMU-Vision mixed mode for smooth, high-frequency pose estimates
  - New demo: `pose_augmentation` - demonstrates high-frequency pose output
  - Tutorial: `tutorials/PoseAugmentation_Tutorial_EN.md`

- **Pose Covariance**: Retrieve pose uncertainty estimates for position and orientation
  - 95% confidence ellipsoid for position uncertainty
  - 1-sigma uncertainty for rotation (roll, pitch, yaw)
  - Both polling and callback APIs supported
  - New demo: `pose_covariance` - demonstrates covariance retrieval and interpretation
  - Tutorial: `tutorials/PoseCovariance_Tutorial_EN.md`

**Documentation:**
- Added comprehensive tutorials for all three new features
- Updated main README with Advanced Features (SDK 2.1) section
- Added detailed READMEs for each new demo

### V2.2.0

Updated the bundled SDK to 2.2.0 and refreshed the demos for the new firmware/SDK features:
the POI module, localization pause/resume with force pose set, the per-pixel stereo depth
confidence map, in-device persistent maps, high-resolution camera streaming, and per-instance
segmentation bounding boxes.

**New Demos:**

- **localization_control**: localization pause/resume and force pose set
  - `pause-resume` — pause in place and come back at the same pose, showing that the per-frame
    tracking stream going silent while paused is by design
  - `force-pose` — pause, get moved to a known spot, resume asserting that pose
    (`RESUME_RECOVERY_FORCE_POSE`). A correct pose verifies in well under a second; `--offset`
    demonstrates the wrong-pose path: the pose is rejected within a few frames, then the resume
    falls through to relocalization, and `pose_recovery_status` turns from `FAILED` to `SUCCEED`
    if that recovers the device. The demo only reports an outcome once the `RESUMING` flag has
    cleared
  - `relocalize` — resume by relocalizing (`RESUME_RECOVERY_RELOCALIZE`), with or without a
    pose hint, timing both. Note a hint is only worth sending if it is roughly right: the
    device searches near it first, so a stale hint is slower than sending none at all
  - `set-pose` — `requireForcePose()` with no pause at all
  - `startup-pose` — configure and read back where the device comes up after the boot auto-load
    (`setAutoLoad` + `setAutoLoadOptions`, which write disjoint fields)
  - `status` — the on-demand `getTrackingStatus()` snapshot, which stays answerable while the
    device is paused
  - Every status line carries the new `LOCALIZATION_FREEZING` / `FROZEN` / `RESUMING` mapping
    flags; the pose update policy is set to `ON_TRACK_ONLY` so placeholder poses from lost frames
    never become the current pose
- **poi_manager**: interactive console for the new POI (point of interest) module
  - Add at the current pose or at a typed pose, look up by id or name, rename, move, set the
    user defined property, remove one, clear all
  - Batch lookup (`getMulti`), batch update (`updateMulti`) and batch removal (`removeMulti`)
  - Batch operations report per-item results, so a partial success is visible
  - Client side cache control (`setCacheLifetime` / `refreshCache`) and POI update monitors
    (`monitorUpdates`) that report changes without polling, for every POI or a single one
  - Logs the new `POI_UPDATED` device status event
- **persistence_map**: interactive console for the in-device persistent map feature
  - List, save, load, delete and rename maps stored on the device (TF card or built-in storage)
  - Configure a map to be automatically loaded at device boot, and the startup pose the device
    comes up at — `NONE`, a POI name, or a literal pose, via `setAutoLoadOptions()`
  - Load a map together with the pose the tracker should recover at, via the
    `loadMap(file, resumePose)` overload
  - Availability gated by the device feature bitmap (`isSupportPersistenceMap()`)
- **fullres_preview**: high-resolution (full sensor resolution) camera streaming
  - Subscribe to and display both full-res camera images side by side
  - Map tracking keypoints onto the full-res images (`transformKeypointsToFullres`)
  - Query the high-res <-> standard transform (`getHighresTransform`) and scale full-res images
    back to the standard resolution (`scaleFullresImageToStandard`)

**Updated Demos:**

- **depthcam_view**: stereo depth precision mode and the per-pixel confidence map
  - Runtime toggle of the precision (high-accuracy) mode (`setStereoDepthPrecisionMode` /
    `isDepthCameraPrecisionModeEnabled`)
  - Detects `support_confidence_map`, subscribes `ENHANCED_IMAGE_TYPE_DEPTH_CONFIDENCE`, and
    fetches the depth frame and its confidence map in one call with
    `peekDepthCameraFrameWithConfidence()` so both describe the same capture
  - `'['`/`']'`/`'{'`/`'}'` move the device-side confidence threshold live; the subscription and
    the threshold are device-global, so both are restored on exit
  - Pixels masked by the threshold arrive as non-finite (`+inf`) depth, not zero, and are now
    painted black so masking stays distinguishable from distance
- **semantic_segmentation**: per-instance detection bounding boxes with class label and
  confidence, fetched atomically with the class map
  (`peekSemanticSegmentationFrameWithBoundingBoxes`); the per-model bbox capability is
  re-queried after model switches
- **calibration_exporter**: exports the rectified stereo depth camera calibration (R1/P1/Q,
  disparity size, max disparity) via `getStereoDepthCalibration`
- **vslam_map_saveload**: upload (device map load) session options via `startSession()` —
  `--pause-during-load` and `--resume-pose`
- **relocalization**: demonstrates the pose update policy (`ALWAYS` / `ON_TRACK_ONLY`), prints
  the localization workflow status events, and prints the working state from the per-frame
  stream next to the on-demand `getTrackingStatus()` snapshot, which also carries
  `pose_recovery_status`; knows the new `TRACKING_PAUSED` working state
- **frame_preview**: shows the tracking working state (`ON_TRACK` / `RECOVERING` /
  `TRACKING_LOST` / `TRACKING_PAUSED`) and the current tracking map ID carried by every
  tracking frame. Fixed a crash in the peek test: a peeked frame carrying no image was passed
  to `cvtColor`. The raw-frame stage no longer shows a tracking image in the Raw Frame
  window when no raw frame has arrived, or a blank window when nothing arrives at all: it says
  why. Raw frames are uncompressed, and over Wi-Fi they can stall the tracking frames too. The README's
  integration example no longer calls `cv::imshow()` from the SDK callback, and clones the image
  that `toMat()` only wraps
- **device_info_monitor**: decodes the feature bitmaps (persistence map, dashcam, high-res
  camera, ...) and logs device status events including the new `MAPPING_MODE_ENTERED` /
  `LOCALIZATION_MODE_ENTERED` / `TRACKING_ON_TRACKED_MAP` / `POI_UPDATED` /
  `CONFIGURATION_OPTIMIZED` events

**SDK surface worth noting:**

- New error codes `NOT_FOUND` (-9) and `ALREADY_EXIST` (-10)
- New working state `TRACKING_PAUSED`
- `getCurrentPoseSE3WithTimestamp()` succeeds with an all-zero pose and a zero timestamp before
  the device has produced one; check the timestamp before trusting the pose
- New mapping flags `LOCALIZATION_FREEZING` / `LOCALIZATION_FROZEN` / `LOCALIZATION_RESUMING`.
  `pose_recovery_status` is only final once `RESUMING` has cleared
- `require_local_map_load` is no longer part of the public surface; load maps through a storage
  session, which carries both the pause and the startup-pose options
