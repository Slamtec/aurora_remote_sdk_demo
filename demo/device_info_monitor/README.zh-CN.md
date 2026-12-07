# Aurora 设备信息监控演示

本演示展示如何使用 Aurora SDK 2.0 连续监控和显示 Aurora 设备基本信息。

## 功能特性

- **实时设备监控**: 以 1 秒间隔连续获取和显示设备信息

- **全面的设备信息**: 显示以下设备信息：
  - 设备名称
  - 设备序列号
  - 设备型号
  - 固件版本
  - 硬件版本
  - 功能集
  - 设备运行时间（格式化为天、小时、分钟、秒）

- **功能位图解码** *(SDK 2.2 更新)*: 将 HW/Sensing/SW 功能位图解码为可读的能力列表，包括 SDK 2.2 引入的能力：
  - 高分辨率相机图像流（`slamtec_aurora_sdk_device_is_high_resolution_supported()`）
  - 设备端持久化地图（`RemoteDeviceBasicInfo::isSupportPersistenceMap()`）
  - 行车记录仪 DashCam（`RemoteDeviceBasicInfo::isSupportDashCam()`）

- **设备状态事件日志** *(SDK 2.2)*: 通过 `RemoteSDKListener::onDeviceStatusChanged()` 监听器记录最近的设备状态事件（回环、跟踪丢失/恢复、重定位进度，以及新增的 `MAPPING_MODE_ENTERED` / `LOCALIZATION_MODE_ENTERED` / `TRACKING_ON_TRACKED_MAP` / `POI_UPDATED` / `CONFIGURATION_OPTIMIZED` 事件），并在仪表盘中显示

- **清晰的控制台界面**: 清晰、格式化的输出，带有时间戳和更新计数器

## 系统要求

- 支持 Aurora SDK 2.0 的 Aurora 设备
- Aurora Remote SDK 2.0
- 支持 ANSI 转义码的终端或控制台（用于屏幕清除）

## 使用方法

### 基本用法

```bash
# 自动发现设备并开始监控
./device_info_monitor

# 连接到指定设备
./device_info_monitor tcp://192.168.1.100:8090

# 显示帮助
./device_info_monitor --help
```

### 命令行选项

- `-h, --help`: 显示帮助信息和使用示例

## 输出示例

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

## 技术说明

- 功能检查使用 `RemoteDeviceBasicInfo` 的辅助方法（`isSupportDepthCamera()`、`isSupportSemanticSegmentation()`、`isSupportCameraPreviewStream()`、`isSupportPersistenceMap()`、`isSupportDashCam()`）以及 C 辅助函数 `slamtec_aurora_sdk_device_is_high_resolution_supported()`；应用程序应根据这些功能位判断可选功能（持久化地图、行车记录仪、高分辨率图像流等）是否可用，而不是假设设备一定支持
- 设备状态事件由设备主动推送；演示程序在创建 SDK 会话时注册监听器（`RemoteSDK::CreateSession(&listener)`），并缓存最近的若干条事件用于显示
- 新增的模式事件可以让应用程序感知设备在建图模式与纯定位模式之间的切换，以及纯定位模式下跟踪重新回到已加载（固定）地图的时刻
