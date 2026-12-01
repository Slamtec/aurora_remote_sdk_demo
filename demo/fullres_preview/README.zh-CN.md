# Aurora 全分辨率预览演示（SDK 2.2）

本演示展示 Aurora SDK 2.2 引入的**高分辨率相机图像流**功能。支持该功能的设备可以在驱动 SLAM 的标准/预览图像流之外，同时输出完整传感器分辨率的相机图像（传输时经 JPEG 压缩）。

## 功能特性

- **支持性检测**：订阅前通过设备硬件功能位图检查高分辨率图像流支持
- **变换参数查询**：获取并打印高分辨率图像与标准图像之间的变换参数（`getHighresTransform`）
- **全分辨率双目图像流**：订阅全分辨率相机图像流并**并排显示左右两路相机图像**（缩放以适配屏幕显示；单目设备显示单幅图像）
- **关键点映射**：将跟踪关键点（以标准/预览图像坐标上报）映射到左右两路全分辨率图像坐标（`transformKeypointsToFullres`）并叠加显示
- **缩放回标准分辨率**：使用设备的映射参数将全分辨率图像缩放回标准/预览分辨率（`scaleFullresImageToStandard`），同样并排显示左右图像
- **快照**：将当前左右两路全分辨率图像保存为 PNG

## 系统要求

- 固件 2.2 或更高版本、支持高分辨率相机图像流的 Aurora 设备
- OpenCV 4.2 或更高版本
- Aurora Remote SDK 2.2+
- 稳定的网络连接（强烈推荐以太网 — 全分辨率图像流占用较大带宽）

## 编译

当 OpenCV 可用时，演示程序会自动编译：

```bash
cd build
cmake ..
make fullres_preview
```

## 使用方法

```bash
# 自动发现并连接到第一个可用设备
./fullres_preview

# 连接到指定设备
./fullres_preview tcp://192.168.1.100:7447
```

### 控制方式

- **ESC**：退出应用程序
- **'k'**：切换跟踪关键点叠加显示（关键点已映射到全分辨率坐标）
- **'d'**：切换缩放回标准分辨率的演示窗口
- **'s'**：将当前左右两路全分辨率图像保存为 `fullres_<时间戳>_left.png` / `fullres_<时间戳>_right.png`
- **Ctrl+C**：优雅关闭

## 输出示例

```
Connected to the selected device
High-resolution camera image stream is supported
High-res <-> standard image transform:
  Valid: yes
  Mapping: crop + resize
  Scale: 2 x 2
  Offset: (0, 0)
  Standard image size: 640x480
  High-res image size: 1280x960
Full resolution image subscription enabled

Controls:
  ESC - Exit
  'k' - Toggle tracking keypoint overlay (mapped to full-res coordinates)
  'd' - Toggle the scale-to-standard demo window
  's' - Save the current full resolution image as PNG
Full resolution stream FPS: 9.85 | Frame: 30
Full resolution left image saved to fullres_1752831415000000000_left.png (1280x960)
Full resolution right image saved to fullres_1752831415000000000_right.png (1280x960)
```

## 关键 API（均位于 `RemoteDataProvider`）

| API | 用途 |
|-----|---------|
| `setFullresImageSubscription()` | 启用/禁用全分辨率图像流 |
| `peekCameraFullresImage()` | 获取全分辨率双目图像对（可按时间戳获取或获取最新帧） |
| `getHighresTransform()` | 查询标准图像与全分辨率图像的几何关系（`highres = standard * scale + offset`） |
| `transformKeypointsToFullres()` | 将关键点从标准/预览图像空间映射到全分辨率图像空间 |
| `scaleFullresImageToStandard()` | 根据设备映射（裁剪 + 缩放）由全分辨率图像生成标准/预览尺寸图像 |

支持性检测：对设备基本信息调用 `slamtec_aurora_sdk_device_is_high_resolution_supported()`（硬件功能位 `SLAMTEC_AURORA_SDK_HW_FEATURE_BIT_CAMERA_HIGH_RESOLUTION`）。

## 技术说明

- **坐标系**：SLAM 关键点、跟踪帧和预览图像流均位于*标准*图像空间。全分辨率图像与其通过裁剪 + 缩放关联（当 `force_scale` 置位时为纯缩放）。在全分辨率图像上叠加 SLAM 数据时，务必使用 `transformKeypointsToFullres()`（或变换参数）
- **带宽**：全分辨率图像流虽然在传输时经 JPEG 压缩，但仍远大于预览流；演示程序退出时会取消订阅
- **时间戳关联**：`peekCameraFullresImage()` 接受时间戳参数以获取与其他数据匹配的帧（传 `0` 获取最新帧；`allowNearest` 返回最接近的可用帧）
- **NOT_READY**：当连接的设备没有有效的高分辨率映射时，`getHighresTransform()` / `transformKeypointsToFullres()` / `scaleFullresImageToStandard()` 会返回 `NOT_READY` 错误码

## 使用场景

- **高清视觉巡检**：在 SLAM 预览流之外获得高细节图像
- **数据集采集**：与 SLAM 位姿和关键点关联的全分辨率快照
- **文档/AR 叠加**：在最高质量图像上渲染 SLAM 特征
