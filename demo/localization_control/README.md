# Aurora Localization Control Demo (SDK 2.2)

This demo covers the **localization pause/resume** and **force pose set** features introduced with Aurora SDK 2.2.

There are two capabilities here, built on one mechanism:

- **Localization pause** (freeze) stops the device without shutting it down and without losing its map. While paused, incoming sensor data is dropped, pose output is held at its last value and the map is left completely untouched. The device reports the working state `TRACKING_PAUSED`.
- **Force pose set** tells the device where it is, so tracking continues from that pose instead of having to relocalize from scratch.

A force pose *is* a resume carrying the force-pose recovery, so both go through the same device state machine and expose the same status fields.

> **Force pose asserts, it does not verify.** The device adopts the supplied pose unconditionally and only then checks it against the frames that follow. A wrong pose is accepted first and rejected a few frames later, after which the device falls through to relocalization, so pose output during that window is not trustworthy. No plausibility check is performed against the map — the pose is only ever as good as the one you supply.

## Features

- **On-demand tracking status**: one query returns the tracking state, the working state, the pose recovery progress and the current map id — and it keeps answering *while the device is paused*, when the per-frame tracking stream carries nothing
- **Mapping flags**: the new `FREEZING` / `FROZEN` / `RESUMING` flags shown next to every status line — the streamed view of the same state machine, and the only way to tell when a resume has truly finished
- **Pause and resume in place**: the "docking" story, showing that the frame stream going silent is by design
- **Resume at a known pose**: `FORCE_POSE`, taking the pose from a POI or from the command line, with the full recovery watched to its conclusion
- **Resume with relocalization**: `RELOCALIZE`, with or without a pose hint, timing how long each takes
- **Force pose while running**: `requireForcePose()` with no pause at all
- **Startup pose**: what the device does once the boot auto-load has brought a map back — nothing, a POI, or a literal pose

## Requirements

- Aurora device with firmware 2.2 or later
- Aurora Remote SDK 2.2+

Devices on older firmware answer `getTrackingStatus()` with `NOT_SUPPORTED`; the demo reports that and stops rather than guessing.

## Building

```bash
cd build
cmake ..
make localization_control
```

## Usage

```
localization_control [options] <command>
```

### Commands

| Command | What it does |
|---|---|
| `status` | Print the tracking status snapshot once, or keep polling with `--watch` |
| `pause-resume` | Pause localization in place, hold, then resume with `LAST_POSE` |
| `force-pose` | Pause, let the operator move the device, then resume asserting a known pose |
| `relocalize` | Pause, let the operator move the device, then resume by relocalizing |
| `set-pose` | Force the pose while tracking keeps running (no pause) |
| `startup-pose` | Show, or configure, where the device comes up after the boot auto-load |

### Pose selection

Used by `force-pose`, `relocalize`, `set-pose` and `startup-pose`:

| Option | Meaning |
|---|---|
| `--poi <name>` | Use the recorded pose of this POI. The POI API hands back the same Twb convention the resume request expects, so the pose passes straight through |
| `--pose x,y,z,qx,qy,qz,qw` | Use this literal pose (Twb, base in world) |
| `--offset dx,dy,dz` | Shift the selected pose — use it to demo a deliberately **wrong** pose |

### Other options

| Option | Default | Meaning |
|---|---|---|
| `-s, --server <locator>` | auto discover | Device locator, e.g. `192.168.11.1` |
| `--hold-sec <n>` | 10 | How long `pause-resume` holds the pause |
| `--timeout-sec <n>` | 30 | How long to watch the recovery settle |
| `--search-radius <meters>` | 0 | Candidate search radius; 0 uses the device default (8 m) |
| `--max-candidates <n>` | 0 | Candidate keyframes to score; 0 uses the device default (10) |
| `--map-id <n>` | -1 | Target map id; negative selects automatically |
| `--no-hint` | off | `relocalize`: send no pose hint, search the whole map |
| `--watch` | off | `status`: keep polling until Ctrl-C |
| `-y, --yes` | off | Do not wait for the operator to press ENTER (scripted runs) |

### startup-pose options

| Option | Meaning |
|---|---|
| `--map <filename>` | Enable auto-load of this map file at boot |
| `--disable` | Disable auto-load |
| `--pose-mode-none` | Clear the startup pose: the map loads, the device relocalizes as usual |

With no modifying option, `startup-pose` just reads the configuration back.

## Walkthroughs

### 1. Pause and resume in place — the "docking" story

The simplest complete story, and the one most applications will copy.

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

(Captured against a dataset replay, which keeps moving while the device is paused — on a device that really stays put the difference is close to zero.)

**The teaching point is step 3.** `tracking frames delivered by the stream during the pause: 0` is the expected result, not a hang. An application that watches only the per-frame stream will think the device died; poll `getTrackingStatus()` instead.

Step 5 shows two traps the demo steps around:

- **The first `ON_TRACK` after a resume can be stale.** Above, the snapshot still read `ON_TRACK` while the flags said `FROZEN`; 0.2 s later the device was actually `RECOVERING` on a fresh live submap (map 8) before settling back on map 1. The demo only accepts `ON_TRACK` once `FROZEN` / `RESUMING` have cleared.
- **The current pose right after `ON_TRACK` is still the held one.** Until the first new tracking frame arrives, `getCurrentPoseSE3()` returns the pose held through the pause, so comparing it with the pre-pause pose always reads `0.000 m`. The demo waits for a fresh on-track frame before measuring.

If the device *was* moved while paused, `LAST_POSE` asserts nothing, so tracking fails its own checks and the ordinary tracking-lost → relocalization path recovers it. That is correct behaviour, not a bug.

### 2. Resume at a known pose — the "carried to a POI" story

```bash
# the device was picked up and put down on the dock
./localization_control -s 192.168.11.1 force-pose --poi DOCK
```

The demo freezes, waits for you to physically move the device (press ENTER when done — no fixed sleep, you get real time), resumes with `FORCE_POSE`, then prints every status transition until the resume has finished.

When the pose is right, verification is quick — measured on a bench replay:

```
[4/4] Watching the pose recovery until the resume has finished...
  [t+0.00s] working_state=RECOVERING tracking_status=OK pose_recovery=IN_PROGRESS map_id=1 flags=LOC_MODE|FROZEN
  [t+0.20s] working_state=RECOVERING tracking_status=OK pose_recovery=IN_PROGRESS map_id=1 flags=LOC_MODE|RESUMING
  [t+0.60s] working_state=RECOVERING tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE|RESUMING
  [t+0.80s] working_state=ON_TRACK tracking_status=OK pose_recovery=SUCCEED map_id=1 flags=LOC_MODE

Outcome: pose recovery SUCCEED, working state ON_TRACK
The asserted pose was verified against the frames that followed.
```

**Run it both ways.** The wrong-pose case is the more valuable demo, because it shows the behaviour applications must design around:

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

Read this one carefully, because **`FAILED` is not the end of the story**. The device probes the asserted pose for up to four frames; when none of them verifies it, `pose_recovery_status` turns `FAILED`, tracking goes lost at the unverified pose — and the resume carries on down the [recovery ladder](#the-recovery-ladder). When a later rung recovers the device, the status turns `SUCCEED`: it reports the outcome of the whole recovery, not of the hint. It is final only once the `RESUMING` flag has cleared, which is what the demo waits for. An application that stops at the first `FAILED` reports a failure for a device that recovered half a second later.

Two other endings are worth recognising. When every rung fails, the resume gives up after the full ladder (about 16 s on the bench) and `FAILED` stands. And when relocalization fails badly enough that the device resets its active map, the reset clears the recovery itself: the flow ends with `pose_recovery_status` back at `NONE` and no verdict at all. The demo reports both, then follows the device for a few seconds while its ordinary tracking-lost handling takes over.

`set-pose` sends the same assertion without pausing first. There is no resume around it, so its `FAILED` is final at once; the device then goes lost at the rejected pose and its ordinary tracking-lost handling relocalizes it. The demo follows it for a few seconds and says where it ended up:

```
  [t+0.60s] working_state=TRACKING_LOST tracking_status=LOST_RECOVERED pose_recovery=FAILED map_id=12 flags=LOC_MODE
      The asserted pose was rejected; following the device for 5s...
  [t+0.81s] working_state=ON_TRACK tracking_status=OK pose_recovery=FAILED map_id=1 flags=LOC_MODE

Outcome: pose recovery FAILED, working state ON_TRACK
The asserted pose did NOT verify and the device went lost at it; ordinary relocalization
then recovered it. pose_recovery_status stays FAILED: it reports the fate of the request,
not where the device ended up.
```

### 3. Resume with relocalization — the "no idea where it is" story

```bash
./localization_control -s 192.168.11.1 relocalize --poi DOCK    # with a hint
./localization_control -s 192.168.11.1 relocalize --no-hint     # without one
```

`RELOCALIZE` never asserts the pose — the supplied pose only decides where the first search stage is centred, widening to the whole map if that fails. The demo prints the elapsed time to `ON_TRACK` so the two can be compared.

**A hint is only worth sending if it is roughly right.** Measured on a bench replay against a small indoor map:

| Hint | Time to `ON_TRACK` (4 runs each) |
|---|---|
| Fresh, correct | 0.41 – 0.81 s |
| None | 0.40 – 2.02 s |
| Stale — about 11 m off | 1.00 – 7.66 s |

The device searches within a few metres of the hint first, so a wrong hint spends that budget (the ~5 s local-relocalization rung of the ladder) before widening to the whole map, ending up **slower than sending no hint at all**. On a small map, map-wide search is already fast enough that a correct hint buys little; on a large one it is worth more. Send a hint when you have a real reason to believe it, not by default.

### 4. Startup pose — the "comes up on the dock" story

Two invocations with a device restart between them.

```bash
# configure
./localization_control -s 192.168.11.1 startup-pose --map auroramap.stcm --poi DOCK

# ... restart the device application ...

# verify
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

The configuration is split across two calls that write **disjoint** fields and never clear each other's work:

- `setAutoLoad()` owns *whether* auto-load runs and *which file* it loads
- `setAutoLoadOptions()` owns only the startup pose: the mode, the POI name and the pose

`getStatus()` returns all five together, so the combination actually in effect can always be inspected. Configuring a startup pose while auto-load is off is allowed — the setting sits dormant until auto-load is enabled.

Also demo the failure path: configure a POI name that does not exist and restart. **The map still loads** — only the pose is skipped, and the reason is recorded in the status. That is deliberate: a POI later renamed or deleted degrades to a normal startup rather than bricking it.

## Key APIs

| API | Purpose |
|---|---|
| `controller.getTrackingStatus()` | The on-demand status snapshot; stays answerable while paused |
| `controller.requestFreezeLocalization(true)` | Freeze localization |
| `controller.resumeLocalization(options)` | Resume, choosing how the pose is re-established |
| `controller.requireForcePose(request)` | Assert a pose without pausing first |
| `persistenceMap.setAutoLoad()` | Whether auto-load runs, and which file |
| `persistenceMap.setAutoLoadOptions()` | The startup pose only |
| `poi.getByName()` | Read a POI's pose to use as the target |
| `dataProvider.getMappingFlags()` | The `FREEZING` / `FROZEN` / `RESUMING` flags |
| `dataProvider.setPoseUpdatePolicy(ON_TRACK_ONLY)` | Keep placeholder poses from lost frames out of the current pose |

## API notes that will bite you

- **Zero every request struct before filling it.** All-zero is the documented default in each one: `slamtec_aurora_sdk_resume_options_t opt = {};`, then set only what you need.
- **`FORCE_POSE` needs the flag, not just the pose.** Setting `opt.pose` without `opt.flags |= SLAMTEC_AURORA_SDK_RESUME_OPTION_HAS_POSE` leaves the pose ignored, and you silently get the saved pre-freeze pose instead. This is the single easiest mistake to make.
- **`requestFreezeLocalization(false)` is not a general resume.** It always uses `LAST_POSE` and ignores any options passed alongside `freeze == true`. Use `resumeLocalization(options)` when the recovery matters.
- **Poll the status, not the stream.** While paused no frames flow, so anything driven by the per-frame callback stalls. `getTrackingStatus()` stays answerable throughout.
- **A returned `true` does not mean "the device is there".** It means the request was accepted. Watch `pose_recovery_status` until it has left `IN_PROGRESS` **and** the `RESUMING` mapping flag has cleared: during a resume `FAILED` only means the asserted pose was rejected, and turns `SUCCEED` if relocalization then recovers the device. Give it a generous timeout — the full ladder can run well past 20 s before it gives up.
- **The snapshot and the mapping flags arrive separately**, about 100 ms apart around every transition. Wait for both to agree — `TRACKING_PAUSED` with `FROZEN`, `ON_TRACK` with no `FREEZING` / `FROZEN` / `RESUMING` — before acting on either.
- **Frames delivered while lost can carry a placeholder pose** near the map origin, and by default `getCurrentPoseSE3()` adopts it. Around pauses, resumes and forced poses that is exactly when tracking briefly goes lost, so this demo sets the pose update policy to `ON_TRACK_ONLY`, which keeps the last on-track pose instead.
- **A force pose is rejected while another resume is in flight**, with `NOT_READY`.
- **Poses are Twb** — base in world, translation plus quaternion. The POI API uses the same convention.

## The recovery ladder

After a resume the device works down these rungs and stops at the first that produces verified tracking. The budgets are worst cases: while frames flow, a wrong pose fails the seed within its four frames — about half a second on a bench replay — and `pose_recovery_status` reports `FAILED` right then, while the rungs below carry on under the `RESUMING` flag:

| Rung | Time budget | Behaviour |
|---|---|---|
| Seed | up to 4 frames, 15 s overall | Match the asserted pose against nearby keyframes |
| Verify | 10 s | Two *consecutive* qualifying frames, each with at least 15 map-owned inliers |
| Local relocalization | 5 s | Search only within 8 m of the hint |
| Map-wide relocalization | 12 s | Widen the search to the whole map |
| Final re-probe | 4 s | Retry the original hint once more — the first frames after a resume are often degraded and by now are usually healthy |
| Held lost | — | Report `LOST` and stay there. Maps are **not** reset, so a later recovery attempt can still succeed |

## Status fields worth polling

| Field | Values |
|---|---|
| `working_state` | `TRACKING_LOST`, `ON_TRACK`, `RECOVERING`, `TRACKING_PAUSED` |
| `pose_recovery_status` | `NONE`, `IN_PROGRESS`, `SUCCEED`, `FAILED` |
| `current_map_id` | The map currently being tracked |
| mapping flags (`getMappingFlags()`) | `FREEZING` → `FROZEN` while paused → `RESUMING` until the resume, recovery included, has finished |

## Use Cases

- **Docking / parking**: pause on the dock without losing the map, come back exactly where you were
- **Carried relocation**: the device is moved with its camera covered and put down at a surveyed point
- **Power cycle**: come straight back up at a known bay through the startup pose
- **Kidnapped robot**: no idea where it is, let the device work it out with `RELOCALIZE`

## Related Demos

- [relocalization](../relocalization/README.md) — triggering relocalization and the pose update policy
- [poi_manager](../poi_manager/README.md) — creating the POIs this demo targets
- [persistence_map](../persistence_map/README.md) — the maps the boot auto-load brings back
