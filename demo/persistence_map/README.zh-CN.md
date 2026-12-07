# Aurora 设备端持久化地图演示（SDK 2.2）

本演示展示 Aurora SDK 2.2 引入的**设备端持久化地图**功能：VSLAM 地图可以保存到设备自身的存储（TF 卡或内置存储）、从中加载、删除和重命名，并且可以配置某个地图在**设备开机时自动加载** — 全部通过地图名称远程管理，无需将地图文件传输到主机。

演示提供与 `dashcam_recorder` 演示类似的交互式控制台仪表盘。

## 功能特性

- **管理器状态仪表盘**：工作状态、当前/上次操作及其进度和结果、自动加载配置、存储路径和剩余空间（每 2 秒自动刷新）
- **地图列表**：显示设备上存储的地图（文件名、大小、修改时间）
- **保存**：将当前 VSLAM 地图保存到设备存储，可指定文件名或自动生成
- **加载**：将存储的地图加载到运行中的 VSLAM 系统（替换当前地图）
- **删除 / 重命名**：管理存储的地图文件
- **自动加载**：选择开机时自动加载的地图，或关闭自动加载
- **启动位姿** *(SDK 2.2)*：决定自动加载的地图恢复之后，设备认为自己在哪里——不作设置、某个具名 POI，或一个字面位姿
- **带恢复位姿的加载** *(SDK 2.2)*：告诉跟踪器它在新加载的地图中位于何处；加载前设备持有的位姿属于刚刚被替换掉的那张地图
- **功能门控**：启动前通过设备软件功能位图检查功能可用性

## 系统要求

- 固件 2.2 或更高版本、支持持久化地图功能的 Aurora 设备
- Aurora Remote SDK 2.2+
- 主机与 Aurora 设备之间的网络连接

## 使用方法

```bash
# 自动发现并连接到第一个可用设备
./persistence_map

# 连接到指定设备
./persistence_map tcp://192.168.1.100:7447
```

### 交互控制

| 按键 | 操作 |
|-----|--------|
| `S` | 将当前 VSLAM 地图保存到设备存储（提示输入文件名；留空 = 自动生成） |
| `L` | 加载存储的地图（先提示输入文件名，再可选地提示输入恢复位姿） |
| `D` | 删除存储的地图文件（需确认） |
| `N` | 重命名存储的地图文件 |
| `A` | 启用/禁用开机自动加载并选择自动加载的地图 |
| `T` | 配置启动位姿：`NONE`、某个 POI 名称，或一个字面位姿 |
| `R` | 立即刷新仪表盘 |
| `Q` | 退出 |

## 仪表盘示例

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

## 关键 API

所有操作通过 `RemoteSDK` 对象上的 `PersistenceMapManager` 单例（`sdk->persistenceMap`，声明于 `cxx/persistence_map.hxx`）访问，它封装了 `aurora_pubsdk_persistence_map.h` 中的 C API：

| C++ API | C API | 用途 |
|---------|-------|---------|
| `getStatus()` | `slamtec_aurora_sdk_persistence_map_get_status` | 管理器/存储状态及操作进度 |
| `getMapList()` | `slamtec_aurora_sdk_persistence_map_get_map_list` | 列出存储的地图（RAII 封装 `RemotePersistenceMapList`） |
| `saveMap()` | `slamtec_aurora_sdk_persistence_map_save` | 将当前地图保存到设备存储 |
| `loadMap()` | `slamtec_aurora_sdk_persistence_map_load` | 将存储的地图加载到 VSLAM 系统 |
| `loadMap(文件, 恢复位姿)` | `slamtec_aurora_sdk_persistence_map_load_with_pose` | 加载地图并在给定位姿处恢复跟踪 *(SDK 2.2)* |
| `deleteMap()` | `slamtec_aurora_sdk_persistence_map_delete` | 删除存储的地图文件 |
| `renameMap()` | `slamtec_aurora_sdk_persistence_map_rename` | 重命名存储的地图文件 |
| `setAutoLoad()` | `slamtec_aurora_sdk_persistence_map_set_auto_load` | 是否自动加载，以及加载哪个文件 |
| `setAutoLoadOptions()` | `slamtec_aurora_sdk_persistence_map_set_auto_load_options` | 仅配置启动位姿 *(SDK 2.2)* |

使用前应先通过 `RemoteDeviceBasicInfo::isSupportPersistenceMap()`（C：`slamtec_aurora_sdk_device_is_persistence_map_supported()`）检查功能可用性。

## 技术说明

- **异步操作**：`saveMap()` / `loadMap()` 在设备上排队执行，接受请求后即返回；实际进度和最终结果通过状态（`operation_state`、`last_op_progress`、`last_op_result`）反映
- **空地图自动清理**：设备在保存/加载时会自动清理空地图
- **存储选择**：设备优先使用外部 TF 卡（如果存在）；当前使用的存储会在状态中报告
- **两个自动加载调用写入互不重叠的字段** *(SDK 2.2)*：`setAutoLoad()` 负责*是否*自动加载以及加载*哪个文件*；`setAutoLoadOptions()` 只负责启动位姿——模式、POI 名称和位姿。二者互不清除对方的设置，且 `getStatus()` 会把五个字段一并返回，因此实际生效的组合随时可查。在自动加载关闭时配置启动位姿也是允许的，该设置会休眠到自动加载被启用为止
- **POI 启动模式是降级而非失败** *(SDK 2.2)*：POI 名称会在刚加载的那张地图中解析。若没有 POI 使用该名称，**地图依然会加载**——只是跳过位姿，并在状态中报告原因。这是有意为之：POI 后来被改名或删除时，设备会退化为普通启动，而不是彻底没有地图
- **加载会暂停设备，保存不会**：加载会整体替换跟踪器下方的地图，因此在其执行期间设备上报 `TRACKING_PAUSED`；保存则完全不影响跟踪
- **与 `vslam_map_saveload` 的关系**：那个演示在设备与**主机**之间传输地图文件；本演示将地图保留在**设备端**并按名称管理 — 特别适合需要重启后重新加载地图的独立运行机器人（尤其是配合自动加载和纯定位模式使用）

## 使用场景

- **独立运行机器人**：地图持久化在设备端并开机自动加载，无需主机参与
- **多地图部署**：在 TF 卡上保存多个场地地图，按名称切换
- **批量部署**：一次建图后远程重命名/管理存储的地图
