# Aurora Remote SDK - 位姿协方差教程

## 概述

Aurora Remote SDK 提供位姿协方差数据，用于表示设备当前定位结果的不确定性。对于需要评估位姿可靠性、根据定位置信度调整策略，或者与其他传感器进行融合的应用，这些信息非常关键。

## 什么是位姿协方差？

### 数学定义

位姿协方差是一个 6×6 的对称半正定矩阵，用于描述 6 自由度位姿估计中的不确定性及其相关性：
- 3 个位置自由度：x、y、z
- 3 个姿态自由度：通常内部表示为轴角或四元数对应的旋转误差

协方差矩阵包含：
1. **方差（Variance）**：对角线元素表示各维度的不确定性大小
2. **相关性（Correlation）**：非对角线元素表示不同维度误差之间的相关关系

### 工程上的解释

SDK 提供了便捷函数，可将原始协方差矩阵转换为更容易理解的指标：

#### 位置不确定性
- **95% 置信椭球**：真实位置有 95% 的概率落在该三维椭球内
- **XY 平面半径**：95% 置信区域投影到水平面的圆半径
- **半轴长度**：不确定性椭球的三个主轴长度

#### 旋转不确定性
- **1-Sigma RPY**：滚转、俯仰、偏航三个方向上的 1 标准差（约 68% 置信区间）

## 快速入门指南

### 步骤 1：包含头文件

对于 C++ 应用：
```cpp
#include "aurora_pubsdk_inc.h"
using namespace rp::standalone::aurora;
```

对于 C 应用：
```c
#include "aurora_pubsdk_inc.h"
```

### 步骤 2：获取位姿协方差

#### 使用轮询 API（C++）

```cpp
// 获取最近一次位姿协方差
PoseCovariance covariance;
uint64_t timestamp = 0;

if (sdk->dataProvider.getRecentPoseCovariance(covariance, &timestamp)) {
    std::cout << "已获取协方差，时间戳: " << timestamp << " ns" << std::endl;
    // 处理协方差...
} else {
    std::cerr << "协方差暂不可用" << std::endl;
}
```

#### 使用回调 API（C++）

```cpp
class MyListener : public RemoteSDKListener {
public:
    void onPoseCovariance(uint64_t timestamp_ns,
                         const PoseCovariance& covariance) override {
        // 每当新的协方差到达时都会调用该回调
        std::cout << "新的协方差，时间戳 " << timestamp_ns << " ns" << std::endl;
        processCovariance(covariance);
    }
};

// 创建带监听器的 SDK 会话
MyListener listener;
auto sdk = RemoteSDK::CreateSession(&listener);
```

#### 使用 C API

```c
slamtec_aurora_sdk_pose_covariance_t covariance;
uint64_t timestamp = 0;

slamtec_aurora_sdk_errorcode_t result =
    slamtec_aurora_sdk_get_recent_pose_covariance(
        sdkSession,
        &covariance,
        &timestamp
    );

if (result == SLAMTEC_AURORA_SDK_ERRORCODE_OK) {
    printf("已获取协方差，时间戳: %llu ns\n", timestamp);
} else {
    printf("协方差暂不可用\n");
}
```

### 步骤 3：转换为可读格式

#### C++ API

```cpp
PoseCovariance covariance;
uint64_t timestamp;

if (sdk->dataProvider.getRecentPoseCovariance(covariance, &timestamp)) {
    // 转换为可读格式
    PoseCovarianceReadable readable;
    if (covariance.toHumanReadable(readable)) {
        // 获取位置不确定性（95% 置信）
        auto ellipsoid = readable.getPositionEllipsoid95();
        std::cout << "位置 95% 置信椭球 (m): ["
                  << ellipsoid[0] << ", "
                  << ellipsoid[1] << ", "
                  << ellipsoid[2] << "]" << std::endl;

        // 获取 XY 平面半径
        double radius_xy = readable.getPositionRadius95XY();
        std::cout << "XY 半径 (m): " << radius_xy << std::endl;

        // 获取姿态不确定性（1-sigma）
        auto rpy = readable.getRotation1SigmaRPY();
        std::cout << "旋转 1-sigma RPY (deg): ["
                  << rpy[0] << ", "
                  << rpy[1] << ", "
                  << rpy[2] << "]" << std::endl;
    }
}
```

#### C API

```c
slamtec_aurora_sdk_pose_covariance_t covariance;
slamtec_aurora_sdk_pose_covariance_readable_t readable;
uint64_t timestamp;

if (slamtec_aurora_sdk_get_recent_pose_covariance(session, &covariance, &timestamp)
    == SLAMTEC_AURORA_SDK_ERRORCODE_OK) {

    // 转换为可读格式
    if (slamtec_aurora_sdk_pose_covariance_to_readable(&covariance, &readable)
        == SLAMTEC_AURORA_SDK_ERRORCODE_OK) {

        printf("位置 95%% 置信椭球 (m): [%.4f, %.4f, %.4f]\n",
               readable.position_ellipsoid_95[0],
               readable.position_ellipsoid_95[1],
               readable.position_ellipsoid_95[2]);

        printf("XY 半径 (m): %.4f\n", readable.position_radius_95_xy);

        printf("旋转 1-sigma RPY (deg): [%.2f, %.2f, %.2f]\n",
               readable.rotation_1sigma_rpy[0],
               readable.rotation_1sigma_rpy[1],
               readable.rotation_1sigma_rpy[2]);
    }
}
```

## 如何理解这些指标

### 位置指标

#### 95% 置信椭球
这三个半轴定义了三维空间中的一个不确定性椭球：

```
示例: [0.0234, 0.0198, 0.0456] 米

解释:
- 半轴 1: ±2.34 cm（95% 置信）
- 半轴 2: ±1.98 cm（95% 置信）
- 半轴 3: ±4.56 cm（95% 置信）
```

该椭球沿不确定性的主方向排列，通常不一定与 X、Y、Z 坐标轴完全对齐。

#### XY 平面半径（95%）
对于很多机器人应用，水平位置精度最关键：

```
示例: 0.0298 米

解释:
- 以 95% 的置信度，真实位置落在半径 3 cm 的圆内
- 经验阈值：< 5 cm 为优秀，< 10 cm 为良好，> 30 cm 为较差
```

### 旋转指标

#### 1-Sigma RPY（Roll-Pitch-Yaw）
每个旋转轴方向上的一个标准差：

```
示例: [0.45, 0.52, 1.23] 度

解释:
- 对滚转误差在 ±0.45° 内有约 68% 的置信度
- 对俯仰误差在 ±0.52° 内有约 68% 的置信度
- 对偏航误差在 ±1.23° 内有约 68% 的置信度
```

注意：偏航（航向）方向的不确定性通常会高于滚转和俯仰。

## 常见使用场景

### 场景 1：机器人行为自适应

根据定位置信度动态调整机器人速度和行为：

```cpp
void adaptRobotBehavior(const PoseCovariance& covariance) {
    PoseCovarianceReadable readable;
    covariance.toHumanReadable(readable);

    double pos_uncertainty = readable.getPositionRadius95XY();

    if (pos_uncertainty > 0.30) {
        // 不确定性高，采取修正动作
        robot.slowDown();
        robot.increaseMapObservation();

        // 如果持续高不确定性，考虑触发重定位
        if (consecutiveHighUncertainty > 50) {
            robot.triggerRelocalization();
        }
    } else if (pos_uncertainty > 0.10) {
        // 中等不确定性，谨慎前进
        robot.normalSpeed();
    } else {
        // 不确定性低，可全速运行
        robot.fullSpeed();
    }
}
```

### 场景 2：到达目标点判定

根据不确定性动态决定机器人是否到达导航目标：

```cpp
bool hasReachedGoal(const RemotePoseSE3& current_pose,
                   const RemotePoseSE3& goal_pose,
                   const PoseCovariance& covariance) {
    // 计算到目标点的距离
    double distance = calculateDistance(current_pose, goal_pose);

    // 获取位置不确定性
    PoseCovarianceReadable readable;
    covariance.toHumanReadable(readable);
    double uncertainty = readable.getPositionRadius95XY();

    // 目标阈值应考虑不确定性
    double threshold = 0.10 + 2.0 * uncertainty;  // 10cm + 2 倍不确定性

    return distance < threshold;
}
```

### 场景 3：数据质量监控

随时间记录并监控定位质量：

```cpp
class QualityMonitor : public RemoteSDKListener {
private:
    std::ofstream log_file;

public:
    void onPoseCovariance(uint64_t timestamp_ns,
                         const PoseCovariance& covariance) override {
        PoseCovarianceReadable readable;
        covariance.toHumanReadable(readable);

        // 记录关键指标用于分析
        log_file << timestamp_ns << ","
                << readable.getPositionRadius95XY() << ","
                << readable.getRotation1SigmaRPY()[2] << std::endl;  // Yaw

        // 如果质量下降则告警
        if (readable.getPositionRadius95XY() > 0.50) {
            alertOperator("Warning: High position uncertainty detected!");
        }
    }
};
```

### 场景 4：多传感器融合

根据协方差为 Aurora 位姿分配融合权重：

```cpp
void fuseWithOtherSensors(const RemotePoseSE3& aurora_pose,
                         const PoseCovariance& aurora_cov,
                         const Pose& wheel_odom_pose,
                         double wheel_odom_variance) {
    PoseCovarianceReadable readable;
    aurora_cov.toHumanReadable(readable);

    // 根据不确定性计算权重
    double aurora_uncertainty = readable.getPositionRadius95XY();
    double aurora_weight = 1.0 / (aurora_uncertainty * aurora_uncertainty);
    double wheel_weight = 1.0 / wheel_odom_variance;

    // 加权平均（简化示例）
    double total_weight = aurora_weight + wheel_weight;
    Pose fused_pose;
    fused_pose.x = (aurora_pose.translation.x * aurora_weight +
                    wheel_odom_pose.x * wheel_weight) / total_weight;
    // ... 其他维度类似
}
```

## 影响协方差的因素

### 环境因素

1. **视觉特征**
   - 纹理丰富 → 不确定性更低
   - 纯色墙面、缺少纹理 → 不确定性更高
   - 重复纹理 → 可能增大不确定性

2. **光照条件**
   - 光照良好 → 不确定性更低
   - 光照不足 → 不确定性更高
   - 光照快速变化 → 可能导致短时不确定性升高

3. **场景几何**
   - 丰富的三维结构 → 不确定性更低
   - 平面场景 → 垂直于平面的方向不确定性更高

### 运动因素

1. **速度**
   - 低速运动 → 不确定性更低
   - 高速运动 → 不确定性更高
   - 突然加减速或急停急转 → 可能短时升高

2. **旋转方式**
   - 纯平移 → 位置精度较好，但姿态可能存在不确定性
   - 纯旋转 → 可能短时增加位置不确定性
   - 平移与旋转结合 → 不确定性较平衡

### 系统状态

1. **跟踪持续时间**
   - 刚开始跟踪 → 不确定性通常较高
   - 长时间稳定跟踪 → 不确定性通常较低
   - 刚完成重定位 → 初始较高，随后逐渐改善

2. **地图质量**
   - 已充分建图区域 → 不确定性较低
   - 未探索区域 → 不确定性较高
   - 刚建好的区域 → 不确定性中等

## 质量评估建议

### 位置质量分级

| XY 半径（95%） | 质量等级 | 适用场景 |
|----------------|----------|----------|
| < 0.05 m (5 cm) | 优秀 | 精确停靠、操作臂任务 |
| 0.05 - 0.10 m | 良好 | 通用导航、门洞通行 |
| 0.10 - 0.30 m | 一般 | 粗略导航 |
| > 0.30 m (30 cm) | 较差 | 建议考虑重定位 |

### 旋转质量分级

| 最大 RPY（1σ） | 质量等级 | 适用场景 |
|----------------|----------|----------|
| < 1° | 优秀 | 高精度姿态相关任务 |
| 1° - 3° | 良好 | 通用导航 |
| 3° - 5° | 一般 | 粗略定位 |
| > 5° | 较差 | 可能需要重定位 |

## 高级主题

### 转换为 Eigen 矩阵（C++ + Eigen）

如果您的应用使用 Eigen：

```cpp
#ifdef EIGEN_WORLD_VERSION
PoseCovariance covariance;
Eigen::Matrix<float, 6, 6> eigen_cov;

if (covariance.toEigenMatrix(eigen_cov)) {
    // 现在可以直接使用 Eigen 运算
    std::cout << "Covariance determinant: " << eigen_cov.determinant() << std::endl;
    std::cout << "Covariance trace: " << eigen_cov.trace() << std::endl;

    // 可用于卡尔曼滤波或其他估计算法
}
#endif
```

### 协方差更新频率

- 协方差更新频率与视觉跟踪频率一致（约 10-15 Hz）
- 每个视觉帧都会产生一次新的协方差估计
- 与位姿增强不同，协方差不会被高频插值输出

### 线程安全

轮询 API（`getRecentPoseCovariance`）是线程安全的，可以从任意线程调用。回调（`onPoseCovariance`）则由 SDK 内部线程触发。

## 故障排除

### 协方差不可用

**问题：** `getRecentPoseCovariance()` 返回错误码或 `false`

**解决方案：**
1. 检查固件版本（需要 2.1.1 或更高版本）
2. 确保设备当前处于有效跟踪状态，而不是 tracking lost
3. 刚连接后等待几秒，让数据积累起来
4. 确认设备固件支持该能力（旧版本固件可能没有）

### 不确定性过高

**问题：** 位置不确定性持续大于 0.30 m

**解决方案：**
1. 改善环境条件：
   - 增加视觉特征或人工标记
   - 改善照明
   - 避免高反光表面
2. 触发重定位：`sdk->controller.requireRelocalization()`
3. 检查设备标定状态
4. 评估地图质量

### 协方差突增

**问题：** 偶尔出现很高的不确定性峰值

**解决方案：**
1. 这类情况在以下场景中是可能出现的：
   - 快速运动
   - 快速旋转
   - 跟踪恢复阶段
2. 如果业务允许，可在时间窗口上对协方差做滤波
3. 考虑优化运动规划，避免过于激烈的动作

### 与实际误差不一致

**问题：** 报告的不确定性与实际定位误差不匹配

**可能原因：**
1. 真值测量本身存在误差
2. 坐标系使用不一致
3. 时间戳同步存在问题
4. 未正确考虑 map 到 world 的变换关系

## API 参考摘要

### C++ API

```cpp
// 轮询 API
bool getRecentPoseCovariance(PoseCovariance& covariance, uint64_t* timestamp);

// 回调 API
virtual void onPoseCovariance(uint64_t timestamp_ns, const PoseCovariance& covariance);

// 转换函数
bool toHumanReadable(PoseCovarianceReadable& readable) const;
bool toEigenMatrix(Eigen::Matrix<float, 6, 6>& matrix) const;  // 若已启用 Eigen

// 可读指标
std::array<double, 3> getPositionEllipsoid95() const;
double getPositionRadius95XY() const;
std::array<double, 3> getRotation1SigmaRPY() const;
```

### C API

```c
// 获取协方差
slamtec_aurora_sdk_errorcode_t slamtec_aurora_sdk_get_recent_pose_covariance(
    slamtec_aurora_sdk_session_handle_t session,
    slamtec_aurora_sdk_pose_covariance_t* covariance,
    uint64_t* timestamp
);

// 转换为可读格式
slamtec_aurora_sdk_errorcode_t slamtec_aurora_sdk_pose_covariance_to_readable(
    const slamtec_aurora_sdk_pose_covariance_t* covariance,
    slamtec_aurora_sdk_pose_covariance_readable_t* readable
);

// 回调设置（listener 结构体中的成员）
void (*on_pose_covariance)(
    void* user_data,
    uint64_t timestamp_ns,
    const slamtec_aurora_sdk_pose_covariance_t* covariance
);
```

## 相关功能

- **位姿获取**：结合协方差一起查看当前位姿结果
- **重定位**：当不确定性过高时主动触发重定位
- **时间同步**：确保协方差时间戳被正确解释和对齐
- **位姿增强**：获取高频位姿更新（但协方差仍保持视觉频率）

## 更多资源

- [演示代码](../demo/pose_covariance/README.zh-CN.md)
- [API 参考](../doc/html/index.html)
- [简单位姿示例](../demo/simple_pose/README.zh-CN.md)
- [重定位示例](../demo/relocalization/README.zh-CN.md)

---

**版权所有 © 2013-2025 思岚科技有限公司。保留所有权利。**
