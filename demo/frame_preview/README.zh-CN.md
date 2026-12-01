# Aurora 帧预览演示

![Frame Preview Demo](../../res/demo_tracking_prev_full.png)

本演示展示如何使用 OpenCV 可视化从 Aurora 设备捕获和显示跟踪帧和原始相机帧。

## 功能特性

- **实时帧显示**: 显示跟踪帧和原始立体相机图像
- **双相机支持**: 显示左右相机数据流
- **跟踪可视化**: 渲染跟踪特征和关键点
- **跟踪状态叠加显示** *(SDK 2.2)*: 显示每个跟踪帧携带的跟踪工作状态（`ON_TRACK` / `RECOVERING` / `TRACKING_LOST` / `TRACKING_PAUSED`）和当前跟踪地图 ID
- **事件驱动处理**: 使用 SDK 监听器进行高效帧处理

## 系统要求

- 带有相机系统的 Aurora 设备
- Aurora Remote SDK
- OpenCV 4.2 或更高版本
- 主机与 Aurora 设备之间的网络连接——原始图像需要**有线**连接（见下文）

## 使用方法

```bash
# 自动发现并连接
./frame_preview

# 连接到特定设备
./frame_preview tcp://192.168.1.100:8090
```

## 关键功能

- **跟踪帧可视化**: 显示用于 SLAM 的视觉特征
- **原始相机帧**: 显示未处理的立体相机图像
- **实时更新**: 最小延迟的帧率可视化
- **线程安全处理**: 使用互斥锁保护并发数据访问

## 跟踪工作状态与地图 ID（SDK 2.2）

每个跟踪帧现在携带跟踪工作状态和设备当前跟踪的地图 ID，可通过 `RemoteTrackingFrameInfo::getWorkingState()` 和 `RemoteTrackingFrameInfo::getCurrentMapId()` 获取：

- **ON_TRACK**：在已知地图上正常跟踪 — 在纯定位模式下表示位姿锚定在已加载（固定）地图上
- **RECOVERING**：跟踪丢失后在新的/未合并的临时地图上恢复跟踪（例如尚未重定位回已加载地图）
- **TRACKING_LOST**：跟踪丢失
- **TRACKING_PAUSED**：定位已冻结，或地图加载正在占用传感器输入

该信息可用于在纯定位模式下实现更健壮的应用逻辑，例如仅在 `ON_TRACK` 状态下使用位姿（另见 `relocalization` 演示中展示的位姿更新策略 API）。

需要注意的是，本窗口很少会显示 `TRACKING_PAUSED`：设备暂停期间没有帧流动，叠加信息只会停止更新。要观察处于暂停状态的设备，请改为轮询 `RemoteController::getTrackingStatus()`——参见 `localization_control` 演示。

## 原始图像需要高速有线连接

本演示分两个阶段。第一阶段（"callback test"）订阅原始双目图像，并在跟踪帧之外的 **Raw Frame** 窗口中显示；按 ESC 进入第二阶段（"peek test"），此时会关闭原始图像订阅。

原始图像以**未压缩**形式传输。在较慢的链路上——典型情况是通过 Wi-Fi 连接设备自身的热点——它们可能永远无法完整到达，还可能把跟踪帧一起挤掉。在一台 A2M2（彩色相机）上通过 72 Mbps 的 Wi-Fi 链路实测：

| 原始图像订阅 | 链路流量 | 跟踪帧 | 原始帧 |
|---|---|---|---|
| 关闭 | 约 14 Mbps | 15 Hz | — |
| 开启 | 40–52 Mbps（链路饱和） | **0 Hz** | **没有一帧完整到达** |

因此通过 Wi-Fi 连接时，第一阶段可能什么都显示不出来。演示不会让窗口空白，而是直接说明原因：Raw Frame 窗口会说明为何尚未收到原始帧，Tracking Frame 窗口会提示其帧已停滞。通过有线连接时两路数据都能正常到达。若需要在 Wi-Fi 下也能工作的相机画面，请使用 [fullres_preview](../fullres_preview/README.zh-CN.md) 演示所展示的压缩高分辨率图像流。

## 集成示例

```cpp
#include "aurora_pubsdk_inc.h"
#include <opencv2/opencv.hpp>
#include <mutex>

using namespace rp::standalone::aurora;

// SDK 在其自身的工作线程上调用监听器。OpenCV 窗口只能由创建它的线程操作，
// 因此回调只负责把图像交接出去。
class FrameListener : public RemoteSDKListener {
public:
    void onRawCamImageData(uint64_t timestamp_ns,
                          const RemoteImageRef& left,
                          const RemoteImageRef& right) override {
        // toMat() 只是包装了 SDK 的缓冲区，该缓冲区仅在本次调用期间有效：必须 clone
        cv::Mat leftImage, rightImage;
        left.toMat(leftImage);
        right.toMat(rightImage);

        std::lock_guard<std::mutex> lock(mutex);
        latestLeft = leftImage.clone();
        latestRight = rightImage.clone();
    }

    std::mutex mutex;
    cv::Mat latestLeft, latestRight;
};

// 运行在应用自己的线程上，也就是拥有这些窗口的线程
void showRawFrames(RemoteSDK* sdk, FrameListener& listener) {
    sdk->controller.setRawDataSubscription(true);
    while (cv::waitKey(30) != 27) {        // waitKey() 同时负责处理窗口事件
        cv::Mat left, right;
        {
            std::lock_guard<std::mutex> lock(listener.mutex);
            left = listener.latestLeft;
            right = listener.latestRight;
        }
        if (!left.empty() && !right.empty()) {
            cv::imshow("Left Camera", left);
            cv::imshow("Right Camera", right);
        }
    }
    sdk->controller.setRawDataSubscription(false);
}
```

本示例遵循两条很容易出错的规则：不要在 SDK 回调中调用 `cv::imshow()`（或任何其他 OpenCV 窗口函数），因为回调运行在 SDK 的工作线程上；并且要在回调中把图像拷贝出来，因为 `toMat()` 不会拷贝数据。

## 使用场景

- **相机校准**: 相机对齐的视觉验证
- **系统调试**: 跟踪性能的实时监控
- **开发**: SLAM 算法开发期间的视觉反馈
- **质量保证**: 相机功能的验证