# Aurora VSLAM 地图保存/加载演示

本演示展示如何使用 Aurora Remote SDK 从 Aurora 设备保存（下载）和加载（上传）VSLAM 地图。此功能允许您备份地图、在设备间共享地图或恢复先前创建的地图。

## 功能特性

- **地图下载**: 从 Aurora 设备下载 VSLAM 地图到本地文件
- **地图上传**: 将本地 VSLAM 地图文件上传到 Aurora 设备
- **进度监控**: 传输操作期间的实时进度显示
- **设备发现**: 自动发现 Aurora 设备或连接到指定设备
- **灵活的文件命名**: 指定自定义地图文件名或使用默认值
- **会话管理**: 具有中止能力的适当会话处理
- **上传会话选项** *(SDK 2.2)*: 在加载期间冻结定位，并/或在新地图就位后告知跟踪器应在何处恢复

## 系统要求

- 具有 VSLAM 映射功能的 Aurora 设备
- Aurora Remote SDK
- 主机与 Aurora 设备之间的网络连接
- 地图文件的充足存储空间（地图可能为几 MB 到 GB）

## 使用方法

### 基本用法

```bash
# 从设备下载地图（默认行为）
./vslam_map_saveload

# 使用自定义文件名下载地图
./vslam_map_saveload -d my_map.stcm

# 上传地图到设备
./vslam_map_saveload -u existing_map.stcm

# 连接到特定设备
./vslam_map_saveload -s tcp://192.168.1.100:8090 -d office_map.stcm

# 上传地图，并在加载期间暂停定位（SDK 2.2）
./vslam_map_saveload -u office_map.stcm --pause-during-load

# 上传地图，并告知跟踪器它在**新**地图中的位置（SDK 2.2）
./vslam_map_saveload -u office_map.stcm --pause-during-load --resume-pose 1.2,3.4,0,0,0,0,1
```

### 命令行选项

- `-h, --help`: 显示帮助信息和使用说明
- `-s, --server <locator>`: 连接到特定设备 (例如 `tcp://192.168.1.100:8090`)
- `-d, --download`: 从设备下载地图（如果未指定操作则为默认）
- `-u, --upload`: 上传地图到设备
- `[map_file]`: 指定地图文件名（默认: `auroramap.stcm`）

上传（设备端地图加载）会话选项，SDK 2.2:

- `--pause-during-load`: 加载地图期间冻结定位；会话结束时自动恢复跟踪
- `--resume-pose x,y,z,qx,qy,qz,qw`: 加载成功后在该位姿（Twb）处恢复跟踪

这两个选项仅对上传生效。下载时会被忽略，演示程序会明确提示，而不会假装它们已生效。

## 输出示例

### 下载地图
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

### 上传地图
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

## 关键概念

### VSLAM 地图

VSLAM（视觉同时定位与地图构建）地图包含:
- **3D 点云**: 密集或稀疏的 3D 环境特征
- **关键帧**: 重要的相机姿态和相关的视觉特征
- **地图结构**: 特征和姿态之间的空间关系
- **元数据**: 地图创建时间戳、设备信息等

### 地图文件格式

- **扩展名**: `.stcm`（SLAMTEC 地图格式）
- **内容**: 包含完整地图数据的二进制格式
- **大小**: 根据环境复杂性变化（通常 10MB - 1GB+）
- **兼容性**: 地图在同一产品系列内设备兼容

### 上传会话选项（SDK 2.2）

上传会整体替换跟踪器下方的地图，由此带来两个问题，SDK 2.2 的会话选项正是为它们而设：

- **设备在整个过程中处于忙碌状态。** 与保存不同，加载会暂停设备，因为跟踪器所依赖的那张地图正在被换掉。`--pause-during-load` 把这一点显式化：加载期间冻结定位，会话结束时自动恢复，于是设备上报 `TRACKING_PAUSED`，而不是在一张替换到一半的地图上继续跟踪。
- **加载前的位姿事后不再有意义。** 它指向的是刚被替换掉的那张地图。`--resume-pose` 提供的是*新*地图中的位姿，加载成功后跟踪器会在该位姿处恢复。

选项以结构体形式传递，整体清零后只设置需要的字段就是全部约定：

```cpp
slamtec_aurora_sdk_mapstorage_session_options_t options = {};
options.load.flags |= SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_OPTION_PAUSE_DURING_LOADING;
options.load.flags |= SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_OPTION_HAS_RESUME_POSE;
options.load.resume_pose_twb = pose;   // 仅在设置了 HAS_RESUME_POSE 时才会被读取

sdk->mapManager.startSession(mapFile, SLAMTEC_AURORA_SDK_MAPSTORAGE_SESSION_TYPE_UPLOAD,
                             options, callback, userData);
```

`startSession()` 是 `startUploadSession()` / `startDownloadSession()` 的带选项形式。每种会话只读取属于自己的那一半——上传读取 `load`，下载读取 `save`——因此调用方无需关心另一种会话会看哪些字段。不具备 `map_load_session_options` 特性的固件会静默忽略这些选项，行为与不带选项的调用一致。

注意 `save` 目前是空的。它的存在是为了将来真的出现保存类选项时，可以作为新字段加入保存路径，而不必再次改动函数签名。

### 传输操作

1. **下载（设备 → 本地）**:
   - 从设备内存检索活动地图
   - 保存到指定的本地文件
   - 用于备份和存档

2. **上传（本地 → 设备）**:
   - 从本地存储加载地图文件
   - 传输到设备内存
   - 替换当前设备地图

## 技术细节

### 会话管理

- **异步操作**: 地图传输使用异步回调进行非阻塞操作
- **进度监控**: 传输期间的实时进度更新
- **中止能力**: 可以使用 Ctrl+C 中断传输
- **状态查询**: 活动会话期间的连续状态监控

### 错误处理

- 开始传输前的连接验证
- 带有错误检测的进度监控
- 中断时的优雅会话中止
- 全面的错误报告

## 集成示例

在应用程序中进行基本地图保存/加载:

```cpp
#include "aurora_pubsdk_inc.h"

using namespace rp::standalone::aurora;

// 从设备下载地图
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
    
    // 监控进度
    while (sdk->mapManager.isSessionActive()) {
        slamtec_aurora_sdk_mapstorage_session_status_t status;
        if (sdk->mapManager.querySessionStatus(status)) {
            std::cout << "Progress: " << status.progress << "%" << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    return resultFuture.get();
}

// 上传地图到设备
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
    
    // 监控进度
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

### 存储考虑因素

- **磁盘空间**: 确保地图文件有足够的存储空间
- **网络带宽**: 大地图需要稳定的网络连接
- **传输时间**: 在部署规划中考虑传输时间
- **版本控制**: 考虑地图管理的版本控制方案

## 故障排除

### 常见问题

1. **大文件传输**: 确保大地图有稳定的网络连接
2. **存储空间**: 下载前验证足够的磁盘空间
3. **设备内存**: 确保设备有足够的内存存储上传的地图
4. **文件权限**: 检查地图文件的读/写权限

### 最佳实践

- 首先使用小地图测试地图传输
- 监控传输进度并优雅处理中断
- 为失败的传输实现重试机制
- 传输后验证地图完整性
- 保留重要地图的备份副本