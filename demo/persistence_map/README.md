# Aurora Persistence Map Demo (SDK 2.2)

This demo demonstrates the **in-device persistent map** feature introduced with Aurora SDK 2.2: VSLAM maps can be saved to, loaded from, deleted and renamed on the device's own storage (TF card or built-in), and one map can be configured to be **automatically loaded at device boot** — all managed remotely by name, without transferring map files to the host.

It provides an interactive console dashboard similar to the `dashcam_recorder` demo.

## Features

- **Manager Status Dashboard**: Working state, current/last operation with progress and result, auto-load configuration, storage path and free space (auto-refreshed every 2 seconds)
- **Map List**: Table of the maps stored on the device (filename, size, modification time)
- **Save**: Save the current VSLAM map to device storage, with an explicit or auto-generated filename
- **Load**: Load a stored map into the running VSLAM system (replaces the current map)
- **Delete / Rename**: Manage the stored map files
- **Auto-Load**: Choose a map to be loaded automatically at device boot, or disable auto-load
- **Startup Pose** *(SDK 2.2)*: Decide where the device considers itself once the auto-loaded map is back — nowhere in particular, at a named POI, or at a literal pose
- **Load With A Resume Pose** *(SDK 2.2)*: Tell the tracker where it is in the map being loaded, since the pose it held before the load belongs to the map that was just replaced
- **Feature Gating**: Availability is checked via the device software feature bitmap before starting

## Requirements

- Aurora device with firmware 2.2 or later supporting the persistence map feature
- Aurora Remote SDK 2.2+
- Network connection between host and Aurora device

## Usage

```bash
# Auto-discover and connect to the first available device
./persistence_map

# Connect to specific device
./persistence_map tcp://192.168.1.100:7447
```

### Interactive Controls

| Key | Action |
|-----|--------|
| `S` | Save the current VSLAM map to device storage (prompts for a filename; empty = auto-generated name) |
| `L` | Load a stored map (prompts for the filename, then optionally for a resume pose) |
| `D` | Delete a stored map file (with confirmation) |
| `N` | Rename a stored map file |
| `A` | Enable/disable auto-load at boot and choose the auto-load map |
| `T` | Configure the startup pose: `NONE`, a POI name, or a literal pose |
| `R` | Refresh the dashboard immediately |
| `Q` | Quit |

## Example Dashboard

```
================================================================================
        AURORA SDK - PERSISTENCE MAP MANAGER                [14:32:10]
================================================================================

# MANAGER STATUS
-------------------------------------------------------------------------------
  Working State:     READY
  Current Operation: IDLE
  Last Operation:    SAVING 'office_floor1.stcm' -> SUCCESS (progress: 100%)
  Auto Load:         ENABLED -> 'office_floor1.stcm'
  Startup Pose:      POI -> POI 'DOCK'
  Storage Path:      /mnt/tfcard/maps (external storage)
  Storage Space:     23.15 GB free of 29.71 GB (77.9% free)

# STORED MAPS
-------------------------------------------------------------------------------
  Map Count: 2
  +----+----------------------------------+-----------+---------------------+
  | #  | Filename                         | Size      | Modified            |
  +----+----------------------------------+-----------+---------------------+
  |  0 | office_floor1.stcm               | 152.43 MB | 2026-07-18 14:20:31 |
  |  1 | warehouse.stcm                   | 310.02 MB | 2026-07-15 09:12:05 |
  +----+----------------------------------+-----------+---------------------+

# CONTROLS
-------------------------------------------------------------------------------
  [S] Save Current Map   [L] Load Map           [D] Delete Map
  [N] Rename Map         [A] Configure Auto-Load
  [T] Startup Pose       [R] Refresh            [Q] Quit
```

## Key APIs

All operations are exposed through the `PersistenceMapManager` singleton on the `RemoteSDK` object (`sdk->persistenceMap`, declared in `cxx/persistence_map.hxx`), which wraps the C API of `aurora_pubsdk_persistence_map.h`:

| C++ API | C API | Purpose |
|---------|-------|---------|
| `getStatus()` | `slamtec_aurora_sdk_persistence_map_get_status` | Manager/storage status and operation progress |
| `getMapList()` | `slamtec_aurora_sdk_persistence_map_get_map_list` | List stored maps (RAII wrapper `RemotePersistenceMapList`) |
| `saveMap()` | `slamtec_aurora_sdk_persistence_map_save` | Save the current map to device storage |
| `loadMap()` | `slamtec_aurora_sdk_persistence_map_load` | Load a stored map into the VSLAM system |
| `loadMap(file, resumePose)` | `slamtec_aurora_sdk_persistence_map_load_with_pose` | Load a stored map and recover tracking at the given pose *(SDK 2.2)* |
| `deleteMap()` | `slamtec_aurora_sdk_persistence_map_delete` | Delete a stored map file |
| `renameMap()` | `slamtec_aurora_sdk_persistence_map_rename` | Rename a stored map file |
| `setAutoLoad()` | `slamtec_aurora_sdk_persistence_map_set_auto_load` | Whether auto-load runs, and which file it loads |
| `setAutoLoadOptions()` | `slamtec_aurora_sdk_persistence_map_set_auto_load_options` | The startup pose only *(SDK 2.2)* |

Feature availability should be checked first via `RemoteDeviceBasicInfo::isSupportPersistenceMap()` (C: `slamtec_aurora_sdk_device_is_persistence_map_supported()`).

## Technical Notes

- **Asynchronous operations**: `saveMap()` / `loadMap()` queue the operation on the device and return once it is accepted; the actual progress and the final result are reported through the status (`operation_state`, `last_op_progress`, `last_op_result`)
- **Empty maps are pruned**: the device automatically prunes empty maps during save/load
- **Storage selection**: the device prefers the external TF card when present; the currently used storage is reported in the status
- **The two auto-load calls write disjoint fields** *(SDK 2.2)*: `setAutoLoad()` owns *whether* auto-load runs and *which file* it loads; `setAutoLoadOptions()` owns only the startup pose — the mode, the POI name and the pose. Neither clears the other's work, and `getStatus()` returns all five fields together so the combination actually in effect can always be inspected. Configuring a startup pose while auto-load is off is allowed; it sits dormant until auto-load is enabled
- **POI startup mode degrades rather than failing** *(SDK 2.2)*: the POI name is resolved against the map that was just loaded. If no POI carries it, **the map still comes up** — only the pose is skipped, and the reason is reported in the status. That is deliberate: a POI later renamed or deleted leads to a normal startup rather than to no map at all
- **Loading pauses the device, saving does not**: a load replaces the entire map underneath the tracker, so the device reports `TRACKING_PAUSED` for its duration. A save runs with tracking untouched
- **Relation to `vslam_map_saveload`**: that demo transfers the map file between the device and the **host**; this demo keeps the maps **on the device** and manages them by name — ideal for standalone robots that need to reload their map after reboot (especially combined with auto-load and localization mode)

## Use Cases

- **Standalone robots**: persist the map on the device and auto-load it at boot, no host involvement needed
- **Multi-map deployments**: keep several site maps on the TF card and switch by name
- **Fleet provisioning**: prepare the map once, then rename/organize the stored maps remotely
