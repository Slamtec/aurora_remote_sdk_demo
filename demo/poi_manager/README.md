# Aurora POI Manager Demo (SDK 2.2)

This demo drives the **POI (point of interest)** API introduced with Aurora SDK 2.2, from an interactive console with an auto-refreshing dashboard.

A POI marks a meaningful location of the map. The device anchors each POI to a keyframe, so the POI pose keeps following the map while the map is being optimized — a POI does not drift away from the place it marks when the map is refined or a loop closes.

## Features

- **Create**: add a POI at the device's current pose, or at a pose typed in
- **Query**: enumerate every POI, look one up by id or by name, or several in one batch, cached or straight from the device
- **Modify**: rename, move (which re-anchors it to the nearest keyframe), change the user defined property, or update several in one batch
- **Remove**: one POI, several in one batch with per-item results, or all of them
- **Cache control**: read and set the client side cache lifetime, or force a reload
- **Update monitors**: follow POI changes through a callback, with no application polling — for every POI, or for a single one
- **Device events**: log the `POI_UPDATED` device status event

## Requirements

- Aurora device with firmware 2.2 or later
- Aurora Remote SDK 2.2+

The demo reports `NOT_SUPPORTED` and stops on firmware that does not know about POIs.

## Building

```bash
cd build
cmake ..
make poi_manager
```

## Usage

```bash
# Auto-discover and connect to the first available device
./poi_manager

# Connect to a specific device
./poi_manager 192.168.11.1
```

### Controls

| Key | Action |
|---|---|
| `A` | Add a POI at the device's current pose (refused until the device has reported a pose) |
| `X` | Add a POI at a pose typed in |
| `G` | Look a POI up by id or by name (goes to the device, not the cache). Several, comma separated, make a batch lookup with per-item results |
| `N` | Rename a POI |
| `M` | Move a POI to the device's current pose |
| `P` | Set the user defined property |
| `U` | Batch-set the property of several POIs in one request, showing the per-item outcome |
| `D` | Delete one POI |
| `B` | Batch delete several POIs (ids or names), showing the per-item outcome |
| `C` | Clear **every** POI on the device (needs typing `clear` to confirm) |
| `F` | Reload the POI cache from the device |
| `L` | Change the cache lifetime |
| `O` | Unregister the POI update monitor, or register it — for every POI, or only the one you name |
| `R` | Refresh the dashboard |
| `Q` | Quit |

A POI is addressed by its **id** when you type a number, and by its **name** otherwise.

## Dashboard

```
================================================================================
        AURORA SDK - POI MANAGER                            [22:04:59]
================================================================================

# DEVICE
-------------------------------------------------------------------------------
  Working State:      ON_TRACK   Map ID: 1
  Current Pose:       t[1.204, 0.317, 0.008] q[0.000, 0.000, 0.021, 1.000]
  POI Cache Lifetime: 10000 ms   Monitor: ON, watching every POI (5 events, 0 POI_UPDATED)

# POINTS OF INTEREST
-------------------------------------------------------------------------------
  POI Count: 5
  +----+------------+--------------------------+--------------------------+-------+
  | #  | ID         | Name                     | Position (x, y, z)       | Flags |
  +----+------------+--------------------------+--------------------------+-------+
  |  0 |          1 | POI_2                    | -0.70, 1.82, -0.15       | -     |
  |  1 |          2 | POI_3                    | 29.63, 19.93, 0.28       | -     |
  |  2 |          3 | POI_4                    | -0.70, 1.82, -0.15       | -     |
  |  3 |          4 | POI_5                    | 5.62, 4.51, 0.24         | -     |
  |  4 |          5 | POI_6                    | 7.98, 6.24, 0.24         | -     |
  +----+------------+--------------------------+--------------------------+-------+

# RECENT EVENTS
-------------------------------------------------------------------------------
  [22:04:57] [monitor] UPDATED id=6 name='DOCK' 1.50, 2.50, 0.25
  [22:04:57] [device] POI_UPDATED - the POI set changed on the device
```

## Key APIs (all on `sdk.poi`)

| API | Purpose |
|---|---|
| `add()` | Create a POI at a pose, with an optional name and property |
| `getById()` / `getByName()` / `get()` | Look one POI up |
| `getMulti()` | Look several up in one operation, with per-item results |
| `getAll()` / `getList()` | Enumerate every POI |
| `update()` / `rename()` / `setPose()` / `setProperty()` | Modify a POI |
| `updateMulti()` | Modify several in one operation |
| `remove()` / `removeById()` / `removeByName()` | Remove one POI |
| `removeMulti()` | Remove several, with per-item results |
| `clear()` | Remove every POI on the device |
| `setCacheLifetime()` / `getCacheLifetime()` / `refreshCache()` | Cache control |
| `monitorUpdates()` / `monitorUpdatesById()` / `monitorUpdatesByName()` | Follow POI changes through a callback — every POI, or one |

## Technical Notes

### The client side cache

Query results are served from a client side cache whenever possible, so querying the location of a POI normally costs no network round trip. Cached entries are dropped as soon as the SDK observes something that may have moved the POI — its anchor keyframe changed, the POI changed on the device, the map was reset or reloaded, the device changed — and in any case after the cache lifetime (10 s by default).

The cache is **fed by the map syncing stream**, so this demo enables map data syncing at startup. Without it every query goes to the device. A cached pose can also lag the device by one polling round; pass `use_cached_value = false` when the very latest pose is required — which is what the `G` key does.

### The current pose right after connecting

`getCurrentPoseSE3WithTimestamp()` succeeds with an all-zero pose and a **zero timestamp** before the device has reported one — right after connecting, or while the device has no sensor input. Taking that at face value would silently anchor a POI at the map origin, so the `A` and `M` keys check the timestamp and refuse instead.

### Update monitors

A monitor reports each changed or removed POI, **whoever changed it**: this client, another client, or the device itself when map optimization moves a POI's pose. Move the device around with a POI in view and the monitor reports pose updates nobody asked for.

The monitor starts silent — it reports state as the SDK learns it. Calling `refreshCache()` right after registering delivers the current POI set as the initial population, which is why the event log fills up immediately at startup.

> **The callback runs on an SDK worker thread**, between other network replies. Never block in it, and never call a POI operation (or any other blocking SDK call) from it — the operation would wait for the very thread the callback is holding. Hand the event over to an application thread instead; this demo just appends it to a mutex-protected log.

`RemotePOIMonitor` owns the registration: destroying it or calling `unregister()` removes the monitor, and once that returns the callback is guaranteed not to be running and never to run again. The one rule that costs is: do not hold a lock the callback also takes while unregistering, or the wait for a delivery in progress can deadlock.

A monitor can also watch **a single POI**, addressed by id or by name — press `O` twice and type a name. Only that POI's changes are delivered; the device still pushes `POI_UPDATED` for every change, so the two counters on the dashboard drift apart. A name-addressed monitor follows its POI through a rename: the rename itself is still reported, later changes no longer match.

With map data syncing enabled, monitoring is event driven and costs no periodic traffic while nothing changes. Without it the SDK falls back to re-reading the POI set about once per second, so monitoring works either way.

### Status codes vs error codes

The generic error code returned by the POI functions maps several reasons onto the same value, so a `slamtec_aurora_sdk_poi_status_t` is reported alongside it. When the exact reason matters, that is what to look at:

| Status | Meaning |
|---|---|
| `NOT_FOUND` | No POI carries the requested id or name |
| `NAME_ALREADY_EXISTS` | Another POI already carries the requested name |
| `NO_ANCHOR_KEYFRAME` | The map has no keyframe to anchor the POI to yet |
| `MAP_SAVING` | A map save is streaming the POI set, so it cannot be modified right now |
| `POSE_UNAVAILABLE` | The POI exists, but its anchor keyframe is gone: the pose is the last known one |
| `TIMEOUT` | The answer did not arrive in time; the device may still apply the operation |

SDK 2.2 also adds two general error codes used here: `NOT_FOUND` and `ALREADY_EXIST`.

### Batch operations can partially succeed

`getMulti()`, `updateMulti()` and `removeMulti()` report the outcome of each POI separately through `item_results`, in the order the request listed them. The return value is only `true` when every item succeeded. The `G`, `U` and `B` keys demonstrate this — pass real names alongside one that does not exist and you get:

```
The batch did not fully succeed (error NOT_FOUND)
  name 'demo_a' -> id 2, OK
  name 'demo_x' -> id 1, OK
  name 'ghost_poi' -> id 0, NOT_FOUND
```

For a POI selected by name, `item_results[i].poi_id` is the resolved id on success and `0` when the device could not resolve the name.

### Timeouts

Every POI call takes a timeout, and `0` waits indefinitely. On a timeout the SDK abandons the request: a late answer is never reported to the application. The device is *not* told to stop, because the POI protocol carries no cancel message, so it still completes the operation. After a timed out add, update, remove or clear the outcome is therefore **unknown** — re-query to learn what happened. The SDK drops its cached POI set on a timeout so the next query reads the device again.

### Names

A non-empty name is unique within the device; an empty name is allowed and leaves the POI addressable by id only. Names must fit `SLAMTEC_AURORA_SDK_POI_NAME_MAX_LEN` (64) including the terminator — an oversized name is rejected rather than truncated, since a truncated name would address a different POI.

## Use Cases

- **Docking stations and waypoints**: mark the places a robot must return to, and read them back as poses to navigate or force-pose to
- **Inspection routes**: record the points of a patrol against the map, surviving map optimization
- **Multi-client coordination**: one client marks, another follows the changes through a monitor

## Related Demos

- [localization_control](../localization_control/README.md) — force the device's pose onto a POI, or come up at one after a reboot
- [persistence_map](../persistence_map/README.md) — POIs are saved into the map, so save the map to keep them across restarts
