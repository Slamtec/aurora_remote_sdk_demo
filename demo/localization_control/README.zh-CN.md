# Aurora 定位暂停/恢复与位姿强制设置演示（SDK 2.2）

本演示展示 Aurora SDK 2.2 引入的**定位暂停/恢复**与**位姿强制设置**功能。

这实际上是构建在同一套机制之上的两项能力：

- **定位暂停（冻结）**：让设备在不关机、不丢失地图的前提下停下来。暂停期间传入的传感器数据被丢弃，位姿输出保持在最后的数值，地图本身完全不受影响。设备上报的工作状态为 `TRACKING_PAUSED`。
- **位姿强制设置**：告诉设备它在哪里，于是跟踪从该位姿继续，而不必从头进行重定位。

强制位姿本质上*就是*一次携带 force-pose 恢复选项的 resume，因此两者走的是同一个设备状态机，暴露的也是同一组状态字段。

> **强制位姿是"断言"，不是"验证"。** 设备会无条件采纳所给的位姿，之后才用后续帧去检验它。错误的位姿会先被接受，几帧之后才被否决，随后设备转入重定位，因此该时间窗内的位姿输出是不可信的。设备不会针对地图对位姿做任何合理性检查——位姿的质量完全取决于调用方。

## 功能特性

- **按需查询跟踪状态**：一次查询即可返回跟踪状态、工作状态、位姿恢复进度和当前地图 ID，并且在**设备暂停期间依然可用**——此时逐帧跟踪数据流中什么都没有
- **建图标志位**：每一行状态旁都会显示新增的 `FREEZING` / `FROZEN` / `RESUMING` 标志——它是同一状态机经数据流推送的视图，也是判断一次 resume 是否真正结束的唯一依据
- **原地暂停与恢复**："回充/停靠"场景，并说明帧流静默是设计使然
- **在已知位姿处恢复**：`FORCE_POSE`，位姿可取自 POI 或命令行，并完整跟踪整个恢复过程直至结束
- **通过重定位恢复**：`RELOCALIZE`，可带或不带位姿提示，并统计各自耗时
- **运行中强制设置位姿**：`requireForcePose()`，完全不需要暂停
- **开机启动位姿**：开机自动加载地图之后，设备认为自己在哪里——不设置、某个 POI，或一个字面位姿

## 系统要求

- 固件 2.2 或更高版本的 Aurora 设备
- Aurora Remote SDK 2.2+

旧固件的设备调用 `getTrackingStatus()` 会返回 `NOT_SUPPORTED`，演示会如实报告并退出，而不会去猜测。

## 编译

```bash
cd build
cmake ..
make localization_control
```

## 使用方法

```
localization_control [选项] <命令>
```

### 命令

| 命令 | 作用 |
|---|---|
| `status` | 打印一次跟踪状态快照；加 `--watch` 可持续轮询 |
| `pause-resume` | 原地暂停定位，保持一段时间，然后以 `LAST_POSE` 恢复 |
| `force-pose` | 暂停，等待操作员搬动设备，然后断言一个已知位姿并恢复 |
| `relocalize` | 暂停，等待操作员搬动设备，然后通过重定位恢复 |
| `set-pose` | 在跟踪持续运行的状态下强制设置位姿（完全不暂停） |
| `startup-pose` | 查看或配置开机自动加载后设备所处的位姿 |

### 位姿来源

供 `force-pose`、`relocalize`、`set-pose` 和 `startup-pose` 使用：

| 选项 | 含义 |
|---|---|
| `--poi <名称>` | 使用该 POI 记录的位姿。POI API 返回的正是 resume 请求所需的 Twb 约定，可直接透传 |
| `--pose x,y,z,qx,qy,qz,qw` | 使用该字面位姿（Twb，base 在 world 下） |
| `--offset dx,dy,dz` | 对所选位姿施加偏移——用于演示**故意给错**的位姿 |

### 其他选项

| 选项 | 默认值 | 含义 |
|---|---|---|
| `-s, --server <定位符>` | 自动发现 | 设备定位符，例如 `192.168.11.1` |
| `--hold-sec <n>` | 10 | `pause-resume` 保持暂停的时长 |
| `--timeout-sec <n>` | 30 | 观察恢复过程收敛的时长 |
| `--search-radius <米>` | 0 | 候选搜索半径，0 表示使用设备默认值（8 米） |
| `--max-candidates <n>` | 0 | 参与打分的候选关键帧数量，0 表示使用设备默认值（10） |
| `--map-id <n>` | -1 | 目标地图 ID，负值表示自动选择 |
| `--no-hint` | 关闭 | `relocalize`：不发送位姿提示，直接全图搜索 |
| `--watch` | 关闭 | `status`：持续轮询直到 Ctrl-C |
| `-y, --yes` | 关闭 | 不等待操作员回车（用于脚本化运行） |

### startup-pose 专用选项

| 选项 | 含义 |
|---|---|
| `--map <文件名>` | 启用开机自动加载该地图文件 |
| `--disable` | 关闭自动加载 |
| `--pose-mode-none` | 清除启动位姿：地图照常加载，设备按常规重定位 |

不带任何修改性选项时，`startup-pose` 只回读并打印当前配置。

## 场景演练

### 1. 原地暂停与恢复——"停靠"场景

最简单也最完整的一条故事线，也是绝大多数应用会直接照搬的用法。

```bash
./localization_control -s 192.168.11.1 pause-resume --hold-sec 4
```

```
[1/5] Waiting for the device to be ON_TRACK...
  [t+0.00s] working_state=ON_TRACK tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE
      pose before the pause: t[6.664, 4.698, 0.034] q[0.012, -0.032, -0.228, -0.973]

[2/5] Freezing localization...
  [t+0.00s] working_state=TRACKING_PAUSED tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE
  [t+0.20s] working_state=TRACKING_PAUSED tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE|FROZEN

[3/5] Holding the pause for 4s. DO NOT MOVE THE DEVICE.
      The per-frame tracking stream is silent while paused - BY DESIGN, no frames flow.
      The status snapshot below keeps answering throughout, which is why it is what to poll.
      tracking frames delivered by the stream during the pause: 0

[4/5] Resuming with an all-zero options structure (recovery = LAST_POSE)...

[5/5] Waiting for the device to be ON_TRACK again...
  [t+0.00s] working_state=ON_TRACK tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE|FROZEN
  [t+0.20s] working_state=RECOVERING tracking_status=OK pose_recovery=SUCCEED map_id=8 flags=LOC_MODE
  [t+0.41s] working_state=ON_TRACK tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE
      pose after the resume:  t[9.069, 6.565, 0.042] q[0.018, 0.001, -0.232, -0.973]
      translation difference: 3.045 m  (how far the device moved while paused - a dataset replay keeps moving)
```

（以上输出采自数据集回放：设备暂停期间回放数据仍在移动——若设备真的保持不动，这个差值应接近于零。）

**关键教学点在第 3 步。** `tracking frames delivered by the stream during the pause: 0` 是预期结果，而不是卡死。只盯着逐帧数据流的应用会以为设备挂了；正确做法是轮询 `getTrackingStatus()`。

第 5 步展示了演示刻意绕开的两个陷阱：

- **resume 之后的第一个 `ON_TRACK` 可能是过时的。** 上例中快照仍显示 `ON_TRACK`，而标志位仍为 `FROZEN`；0.2 秒后设备实际处于 `RECOVERING`，位于一张新的实时子图（map 8）上，之后才回到 map 1。演示只在 `FROZEN` / `RESUMING` 清除之后才接受 `ON_TRACK`。
- **刚到 `ON_TRACK` 时的当前位姿仍是暂停期间保持的那一个。** 在第一帧新的跟踪数据到达之前，`getCurrentPoseSE3()` 返回的是暂停期间保持的位姿，拿它和暂停前的位姿比较永远是 `0.000 m`。演示会先等到一帧新的、处于 on-track 状态的帧再进行测量。

如果设备在暂停期间确实被移动过，`LAST_POSE` 不做任何断言，跟踪会无法通过自身校验，随后由常规的"跟踪丢失 → 重定位"路径恢复。这是正确行为，不是缺陷。

### 2. 在已知位姿处恢复——"被搬到某个 POI"场景

```bash
# 设备被搬起，又放回充电座上
./localization_control -s 192.168.11.1 force-pose --poi DOCK
```

演示会先冻结定位，等待你实际搬动设备（完成后按回车——这里不用固定 sleep，操作员需要真实时间），随后以 `FORCE_POSE` 恢复，并打印每一次状态跃迁，直到 resume 真正结束。

位姿正确时，验证很快就能完成——台架回放实测：

```
[4/4] Watching the pose recovery until the resume has finished...
  [t+0.00s] working_state=RECOVERING tracking_status=OK pose_recovery=IN_PROGRESS map_id=1 flags=LOC_MODE|FROZEN
  [t+0.20s] working_state=RECOVERING tracking_status=OK pose_recovery=IN_PROGRESS map_id=1 flags=LOC_MODE|RESUMING
  [t+0.60s] working_state=RECOVERING tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE|RESUMING
  [t+0.80s] working_state=ON_TRACK tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE

Outcome: pose recovery SUCCEED, working state ON_TRACK
The asserted pose was verified against the frames that followed.
```

**两种情况都要跑一遍。** 给错位姿的情形反而是更有价值的演示，因为它展示了应用必须据以设计的行为：

```bash
./localization_control -s 192.168.11.1 force-pose --poi DOCK --offset 3,3,0
```

```
[4/4] Watching the pose recovery until the resume has finished...
  [t+0.00s] working_state=RECOVERING tracking_status=OK pose_recovery=IN_PROGRESS map_id=1 flags=LOC_MODE|FROZEN
  [t+0.20s] working_state=RECOVERING tracking_status=OK pose_recovery=IN_PROGRESS map_id=1 flags=LOC_MODE|RESUMING
  [t+0.61s] working_state=RECOVERING tracking_status=OK pose_recovery=FAILED map_id=1 flags=LOC_MODE|RESUMING
  [t+0.81s] working_state=TRACKING_LOST tracking_status=LOST_RECOVERED pose_recovery=FAILED map_id=1 flags=LOC_MODE|RESUMING
  [t+1.02s] working_state=ON_TRACK tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE|RESUMING
  [t+1.22s] working_state=ON_TRACK tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE

Outcome: pose recovery SUCCEED, working state ON_TRACK
The asserted pose did NOT verify. The resume fell through to relocalization, which
recovered the device - the pose now comes from relocalization, not from the assertion.
```

请仔细看这一段，因为 **`FAILED` 并不是故事的结局**。设备最多用四帧来探测所断言的位姿；如果没有一帧能验证它，`pose_recovery_status` 会变为 `FAILED`，跟踪在这个未经验证的位姿处丢失——而 resume 会继续沿着[恢复阶梯](#恢复阶梯)往下走。一旦后续某一级把设备恢复回来，状态就会变为 `SUCCEED`：它报告的是整个恢复过程的结果，而不是提示位姿本身的结果。只有当 `RESUMING` 标志清除后它才是最终值，演示等待的正是这一点。在第一个 `FAILED` 处就停下的应用，会为一台半秒之后就已恢复的设备报告失败。

另外两种结局也值得认识。当所有级别都失败时，resume 会在走完整个阶梯之后放弃（台架上约 16 秒），`FAILED` 即为最终结果。而当重定位失败到设备重置其活动地图时，这次重置会把恢复过程本身清除：流程结束时 `pose_recovery_status` 回到 `NONE`，根本没有结论。演示会如实报告这两种情况，然后再跟踪设备几秒，观察其常规的跟踪丢失处理流程接手后的状态。

`set-pose` 发送的是同样的断言，只是事先不暂停。它外面没有 resume 流程，因此其 `FAILED` 立即就是最终值；随后设备在被否决的位姿处丢失，并由常规的跟踪丢失处理流程完成重定位。演示会再跟踪几秒，并说明设备最终的状态：

```
  [t+0.60s] working_state=TRACKING_LOST tracking_status=LOST_RECOVERED pose_recovery=FAILED map_id=12 flags=LOC_MODE
      The asserted pose was rejected; following the device for 5s...
  [t+0.81s] working_state=ON_TRACK tracking_status=OK pose_recovery=FAILED map_id=1 flags=LOC_MODE

Outcome: pose recovery FAILED, working state ON_TRACK
The asserted pose did NOT verify and the device went lost at it; ordinary relocalization
then recovered it. pose_recovery_status stays FAILED: it reports the fate of the request,
not where the device ended up.
```

### 3. 通过重定位恢复——"完全不知道在哪"场景

```bash
./localization_control -s 192.168.11.1 relocalize --poi DOCK    # 带提示
./localization_control -s 192.168.11.1 relocalize --no-hint     # 不带提示
```

`RELOCALIZE` 从不断言位姿——所给位姿只决定第一轮搜索的中心；若第一轮失败，搜索范围会扩大到整张地图。演示会打印到达 `ON_TRACK` 的耗时，便于对比两种方式。

**只有在提示大致正确时才值得发送。** 在一次台架回放（室内小地图）上的实测：

| 提示 | 到达 `ON_TRACK` 耗时（各 4 次） |
|---|---|
| 新鲜且正确 | 0.41 – 0.81 秒 |
| 不带提示 | 0.40 – 2.02 秒 |
| 过期——偏差约 11 米 | 1.00 – 7.66 秒 |

设备会先在提示位姿数米范围内搜索，因此错误的提示会先耗尽这部分预算（恢复阶梯中约 5 秒的局部重定位一级），然后才扩大到整张地图，结果**比完全不给提示还要慢**。在小地图上，全图搜索本身就足够快，正确的提示收益有限；地图越大，提示的价值越高。请在确有理由相信该位姿时才发送提示，而不要默认发送。

### 4. 开机启动位姿——"开机就在充电座上"场景

需要两次调用，中间重启设备。

```bash
# 配置
./localization_control -s 192.168.11.1 startup-pose --map auroramap.stcm --poi DOCK

# ...重启设备应用...

# 验证
./localization_control -s 192.168.11.1 status
```

```
Effective auto-load configuration:
  auto_load_enabled:    yes
  auto_load_filename:   'auroramap.stcm'
  auto_load_pose_mode:  POI
  auto_load_poi_name:   'DOCK'
  auto_load_pose:       t[0.000, 0.000, 0.000] q[0.000, 0.000, 0.000, 0.000]  (only read in POSE mode)
```

该配置由两个调用分担，二者写入的字段**互不重叠**，谁也不会清掉对方的设置：

- `setAutoLoad()` 负责*是否*自动加载以及加载*哪个文件*
- `setAutoLoadOptions()` 只负责启动位姿：模式、POI 名称和位姿

`getStatus()` 会把这五项一并返回，因此实际生效的组合随时可查。在自动加载关闭的情况下配置启动位姿也是允许的——该设置会一直休眠，直到自动加载被启用。

失败路径同样值得演示：配置一个并不存在的 POI 名称再重启。**地图依然会加载**，只是位姿被跳过，原因记录在状态里。这是有意为之：POI 后来被改名或删除时，设备会退化为普通启动，而不是变成开不了机。

## 关键 API

| API | 用途 |
|---|---|
| `controller.getTrackingStatus()` | 按需状态快照；暂停期间依然可用 |
| `controller.requestFreezeLocalization(true)` | 冻结定位 |
| `controller.resumeLocalization(options)` | 恢复，并选择位姿的重建方式 |
| `controller.requireForcePose(request)` | 不经暂停直接断言一个位姿 |
| `persistenceMap.setAutoLoad()` | 是否自动加载，以及加载哪个文件 |
| `persistenceMap.setAutoLoadOptions()` | 仅设置启动位姿 |
| `poi.getByName()` | 读取某个 POI 的位姿作为目标 |
| `dataProvider.getMappingFlags()` | `FREEZING` / `FROZEN` / `RESUMING` 标志位 |
| `dataProvider.setPoseUpdatePolicy(ON_TRACK_ONLY)` | 不让丢失帧中的占位位姿进入当前位姿 |

## 容易踩的坑

- **填写请求结构体前先整体清零。** 每个结构体都以"全零"作为文档化的默认行为：`slamtec_aurora_sdk_resume_options_t opt = {};`，然后只设置真正需要的字段。
- **`FORCE_POSE` 需要的是标志位，而不只是位姿。** 只设置 `opt.pose` 而不设置 `opt.flags |= SLAMTEC_AURORA_SDK_RESUME_OPTION_HAS_POSE`，位姿会被忽略，你会悄无声息地拿到自动保存的冻结前位姿。这是最容易犯的一个错误。
- **`requestFreezeLocalization(false)` 不是通用的 resume。** 它始终使用 `LAST_POSE`，并忽略与 `freeze == true` 一起传入的任何选项。当恢复方式重要时，请使用 `resumeLocalization(options)`。
- **轮询状态，而不是盯着数据流。** 暂停期间没有帧流动，任何依赖逐帧回调的逻辑都会停滞；`getTrackingStatus()` 全程可用。
- **返回 `true` 不代表"设备真的在那儿"。** 它只表示请求被接受。请持续观察，直到 `pose_recovery_status` 离开 `IN_PROGRESS`，**并且** `RESUMING` 建图标志已清除：resume 过程中的 `FAILED` 只表示所断言的位姿被否决，若随后的重定位把设备恢复回来，它会变为 `SUCCEED`。请给足超时——完整的恢复阶梯可能远超 20 秒才放弃。
- **状态快照与建图标志位是分开到达的**，每次跃迁前后相差约 100 毫秒。请等两者一致——`TRACKING_PAUSED` 配 `FROZEN`，`ON_TRACK` 配无 `FREEZING` / `FROZEN` / `RESUMING`——再据此行动。
- **跟踪丢失时下发的帧可能带有一个靠近地图原点的占位位姿**，而默认情况下 `getCurrentPoseSE3()` 会采纳它。暂停、恢复和强制位姿前后恰恰是跟踪可能短暂丢失的时刻，因此本演示把位姿更新策略设为 `ON_TRACK_ONLY`，让当前位姿保持为最后一个 on-track 位姿。
- **当另一次 resume 仍在进行中时，强制位姿请求会被拒绝**，返回 `NOT_READY`。
- **位姿是 Twb**——base 在 world 下，由平移加四元数表示。POI API 使用同一约定。

## 恢复阶梯

resume 之后，设备会依次尝试以下各级，并在第一个能产生"已验证跟踪"的级别停下。表中的预算是最坏情况：只要有帧在流动，错误的位姿会在 seed 的四帧之内失败——在台架回放上约半秒——此时 `pose_recovery_status` 立即报告 `FAILED`，而下面各级会在 `RESUMING` 标志下继续进行：

| 级别 | 时间预算 | 行为 |
|---|---|---|
| Seed | 最多 4 帧，总计 15 秒 | 将断言的位姿与邻近关键帧进行匹配 |
| Verify | 10 秒 | 需要连续两帧合格，每帧至少 15 个地图内点 |
| 局部重定位 | 5 秒 | 仅在提示位姿 8 米范围内搜索 |
| 全图重定位 | 12 秒 | 将搜索范围扩大到整张地图 |
| 最终复探 | 4 秒 | 再次尝试最初的提示位姿——resume 后最初几帧往往质量较差，到这时通常已恢复正常 |
| 保持丢失 | — | 上报 `LOST` 并保持。地图**不会**被重置，因此之后再次尝试恢复仍有机会成功 |

## 值得轮询的状态字段

| 字段 | 取值 |
|---|---|
| `working_state` | `TRACKING_LOST`、`ON_TRACK`、`RECOVERING`、`TRACKING_PAUSED` |
| `pose_recovery_status` | `NONE`、`IN_PROGRESS`、`SUCCEED`、`FAILED` |
| `current_map_id` | 当前正在跟踪的地图 |
| 建图标志位（`getMappingFlags()`） | 暂停期间为 `FREEZING` → `FROZEN`，之后为 `RESUMING`，直到 resume（含恢复过程）完全结束 |

## 使用场景

- **回充/停靠**：停在充电座上暂停，不丢地图，回来时仍在原处
- **搬运迁移**：遮住相机把设备搬走，再放到一个已测绘的点位上
- **断电重启**：借助启动位姿，开机即处于已知泊位
- **绑架机器人问题**：完全不知道设备在哪，交给 `RELOCALIZE` 去解决

## 相关演示

- [relocalization](../relocalization/README.zh-CN.md) —— 触发重定位与位姿更新策略
- [poi_manager](../poi_manager/README.zh-CN.md) —— 创建本演示所指向的 POI
- [persistence_map](../persistence_map/README.zh-CN.md) —— 开机自动加载所恢复的地图
