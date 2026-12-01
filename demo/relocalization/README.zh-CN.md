# Aurora 重定位演示

本演示展示如何使用 Aurora Remote SDK 在 Aurora 设备上触发重定位，并围绕它构建健壮的纯定位模式工作流。重定位允许设备在先前映射的环境中重新建立其位置。

## 功能特性

- **设备发现**: 自动发现网络上的 Aurora 设备或连接到指定设备
- **重定位触发**: 在连接的设备上启动重定位过程
- **位姿更新策略** *(SDK 2.2)*: 可选设置 `ON_TRACK_ONLY` 位姿更新策略，使位姿仅在跟踪于先前定义（固定/已加载）地图上时才被推送 — 临时恢复地图上的位姿会被过滤掉
- **设备状态事件** *(SDK 2.2)*: 通过 `RemoteSDKListener::onDeviceStatusChanged()` 打印重定位进度事件以及新增的 `MAPPING_MODE_ENTERED` / `LOCALIZATION_MODE_ENTERED` / `TRACKING_ON_TRACKED_MAP` 事件
- **跟踪状态监控** *(SDK 2.2)*: 打印当前位姿以及跟踪工作状态（`ON_TRACK` / `RECOVERING` / `TRACKING_LOST` / `TRACKING_PAUSED`）和当前跟踪地图 ID
- **数据流 vs 状态快照** *(SDK 2.2)*: 将逐帧跟踪数据流携带的状态与按需状态快照并排打印；后者还会报告位姿恢复进度，并且在设备暂停期间依然可用

## 系统要求

- 已加载现有地图的 Aurora 设备
- Aurora Remote SDK
- 主机与 Aurora 设备之间的网络连接
- 设备上的预先存在的地图数据（重定位需要参考地图）

## 使用方法

### 基本用法

```bash
# 自动发现并连接到第一个可用设备
./relocalization

# 连接到特定设备
./relocalization tcp://192.168.1.100:8090

# 重定位期间过滤恢复地图上的位姿（纯定位模式推荐）
./relocalization --on-track-only

# 触发重定位后监控位姿/跟踪状态 60 秒
./relocalization --monitor-sec 60
```

### 命令行参数

- 无参数: 自动发现 Aurora 设备并连接到发现的第一个设备
- `<connection_string>`: 直接连接到特定设备 (例如 `tcp://192.168.1.100:8090`)
- `--on-track-only`: 在触发重定位前将位姿更新策略设置为 `ON_TRACK_ONLY`
- `--monitor-sec <n>`: 触发重定位后监控位姿和跟踪状态 `n` 秒（默认：30）

## 输出示例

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

## 关键概念

### 重定位

重定位是 Aurora 设备在以下情况下重新建立其在已知地图中位置的过程:
- 设备被放置在先前映射的环境中
- 由于环境变化导致跟踪丢失
- 设备需要从定位故障中恢复
- 设备在已知位置重新启动

### 位姿更新策略（SDK 2.2）

在纯定位模式下恢复跟踪期间（重定位成功之前），设备会在一个临时地图上跟踪，其位姿**不在**已加载地图的坐标系中。位姿更新策略控制 SDK 在此阶段推送的内容：

- `SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ALWAYS`（默认）：推送所有位姿，包括恢复地图上的位姿
- `SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ON_TRACK_ONLY`：仅在跟踪于固定/已加载地图上时推送位姿 — 适合绝不能使用错误坐标系位姿的导航应用

使用 `RemoteDataProvider::setPoseUpdatePolicy()` / `getPoseUpdatePolicy()` 进行控制。该策略是 SDK 会话的客户端设置。

### 跟踪工作状态（SDK 2.2）

每个跟踪帧携带工作状态和当前跟踪地图 ID（`RemoteTrackingFrameInfo::getWorkingState()` / `getCurrentMapId()`）：

- `ON_TRACK`：在已知（固定/已加载）地图上跟踪 — 位姿锚定于已加载地图
- `RECOVERING`：恢复期间在临时地图上跟踪；地图 ID 显示的是临时地图
- `TRACKING_LOST`：跟踪丢失
- `TRACKING_PAUSED`：定位已冻结，或地图加载正在占用传感器输入

此外，当跟踪重新回到固定地图时，设备会推送 `TRACKING_ON_TRACKED_MAP` 状态事件；当 SLAM 模式变化时会推送 `MAPPING_MODE_ENTERED` / `LOCALIZATION_MODE_ENTERED` 事件。

### 同一状态的两个来源（SDK 2.2）

演示会从两个不同来源分别打印工作状态，因为二者并不等价：

| 来源 | API | 行为 |
|---|---|---|
| 逐帧数据流 | `RemoteTrackingFrameInfo::getWorkingState()` | 由每一帧跟踪数据携带，因此没有帧流动时就不再更新 |
| 按需快照 | `RemoteController::getTrackingStatus()` | 单次查询，始终可用——包括设备暂停、完全没有帧流动的时候。它还额外携带 `pose_recovery_status` |

`TRACKING_PAUSED` 正是这一差异最关键的场景：只监听数据流的应用只会看到它安静下来，无法区分"设备已暂停"和"设备卡死"。产生该状态的暂停/恢复与强制位姿功能，请参见 [localization_control](../localization_control/README.zh-CN.md) 演示。

### 何时使用重定位

- **地图加载**: 加载先前保存的地图后
- **位置恢复**: 当设备失去跟踪并需要恢复时
- **启动**: 将设备放置在已知映射环境中时

## 技术细节

### 重定位过程

1. **请求启动**: 演示在控制器上调用 `requireRelocalization()`
2. **环境分析**: 设备根据加载的地图分析当前传感器数据
3. **位置估计**: 尝试将当前观察与地图特征匹配
4. **成功/失败**: 返回重定位是否成功

### 成功的先决条件

- **现有地图**: 设备上必须加载有效地图
- **特征丰富的环境**: 用于匹配的充足视觉或几何特征
- **正确定位**: 设备应放置在映射区域内
- **环境一致性**: 环境应与创建地图时合理相似

## 集成示例

在应用程序中实现健壮的纯定位模式位姿消费:

```cpp
#include "aurora_pubsdk_inc.h"

using namespace rp::standalone::aurora;

// 创建 SDK 会话并连接到设备
RemoteSDK* sdk = RemoteSDK::CreateSession();
SDKServerConnectionDesc deviceDesc("tcp://192.168.1.100:8090");

if (sdk->connect(deviceDesc)) {
    // 仅在跟踪于已加载（固定）地图上时接受位姿
    sdk->dataProvider.setPoseUpdatePolicy(SLAMTEC_AURORA_SDK_POSE_UPDATE_POLICY_ON_TRACK_ONLY);

    // 触发重定位
    if (sdk->controller.requireRelocalization()) {
        std::cout << "Relocalization successful" << std::endl;

        // 现在可以安全地获取当前姿态
        slamtec_aurora_sdk_pose_t pose;
        sdk->dataProvider.getCurrentPose(pose);
        // 使用姿态数据...

    } else {
        std::cout << "Relocalization failed" << std::endl;
        // 处理失败情况
    }
}

sdk->disconnect();
sdk->release();
```


## 故障排除

### 常见重定位失败

1. **未加载地图**: 确保在尝试重定位之前加载有效地图
2. **环境变化**: 环境的重大变化可能阻止成功重定位
3. **特征可见性差**: 确保设备能清楚看到独特的环境特征
4. **位置错误**: 设备可能在映射区域之外

### 最佳实践

- 在尝试重定位之前加载适当的地图
- 将设备放置在映射环境的特征丰富区域
- 为重定位过程留出充足的完成时间
- 如果第一次尝试失败，考虑多次重定位尝试
- 在纯定位模式下使用 `ON_TRACK_ONLY` 位姿更新策略（或检查跟踪工作状态），确保应用程序不会消费恢复地图上的位姿

## 使用场景

- **自主导航**: 为导航任务建立初始位置
- **地图继续**: 在已知环境中恢复地图操作
- **位置恢复**: 从操作期间的跟踪故障中恢复
- **系统初始化**: 在启动时设置设备位置
