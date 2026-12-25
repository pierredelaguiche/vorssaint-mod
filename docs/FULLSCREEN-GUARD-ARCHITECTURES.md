# Full-screen guard: architectures

**The bug.** You pick a Space on one display, and another display leaves the
native full-screen Space it was showing for an ordinary desktop. On
2026-12-15 the Dell dropped Zen's full-screen Space when Claude was activated
on the Yam (iPad) display.

**The goal.** Keep that display on its full-screen Space without undoing
switches you make yourself.

**How the designs are compared.** Only **speed** (time until the display is
right again) and **overhead** (CPU, wakeups, memory, size) count.

**What every design must do.** It is driven by events (interrupts), never by
polling, so it does no work and has no wakeups while nothing happens.

This document covers architecture only: files, interfaces, functions, types,
state and language. The implementation details are left open.

---

> **Outcome (2026-12-15).** Design 3 shipped: `Sources/FullscreenGuardCore`
> plus the `VorssaintFullscreenGuard` helper. Mission Control needed one
> addition the designs below do not cover: a switch made after Mission Control
> closes is not drawn, and the Dock undoes it; asking the Dock to switch by
> activating an app was ignored too. So in Mission Control the guard acts only
> at the user's click, caught by a listen-only mouse tap that is on only while
> Mission Control is open. A click on a display's empty desktop area is left
> to macOS. MOD.md describes the shipped behaviour.

## Shared across all designs

### Measured facts

- `NSWorkspace.activeSpaceDidChangeNotification` does **not** fire for these
  per-display switches, so the event has to come from the WindowServer itself
  (SkyLight).
- `SLSManagedDisplaySetCurrentSpace` together with `SLSShowSpaces` and
  `SLSHideSpaces` restored the Dell in **74 µs** and returned 0. It has not
  been checked yet whether focus stays where you were working.
- Spaces dictionaries mark a native full-screen Space as `type == 4` and an
  ordinary desktop as `type == 0`.

### Decision rule

Every design implements the same rule:

```
restore display D from desktop → full-screen Space F when ALL of:
  D was showing F (type 4) just before
  D now shows a desktop (type 0)
  F still exists (its app did not leave full screen or quit)
  the pointer is not on D          // the user is not acting on D
  D was not restored in the last 1 s   // loop guard
```

### Shared data model

| Concept | Fields |
|---|---|
| `SpaceID` | `uint64` (`id64`) |
| `DisplayUUID` | string; `"Main"` for the main display, as Spaces reports it |
| `DisplayState` | `uuid`, `spaces[]`, `fullscreen` (set or bitmask), `current` |
| `Topology` | the `DisplayState` of every display |
| `Restore` | `display`, `from`, `to` |

### Open measurement (decides the hot path of every design)

Which SkyLight notify events fire on a per-display Space change, and what
does their payload carry? A one-off logger finds out by registering
`SLSRegisterConnectionNotifyProc` for every event ID and recording what
arrives while Spaces change. It runs read-only and only when you say you're
ready.

---

## 1. Hybrid: built into Vorssaint, woken by WindowServer events (Swift)

Inside the running Vorssaint process, reusing `SpaceWindowBridge`. The
WindowServer calls it on a Space change, so it never polls.

### Files

```
Sources/Vorssaint/Services/SpacesOrder/
  FullscreenGuard.swift          final class FullscreenGuard        (lifecycle, event → decide → restore)
  FullscreenGuardSupport.swift   enum FullscreenGuardSupport        (pure rule, unit-tested)
  SkyLightEvents.swift           enum SkyLightEvents                (register/unregister notify procs, C trampoline)
Sources/Vorssaint/Services/Switcher/SpaceWindowBridge.swift
                                 + Topology.DisplayInfo.uuid: String
                                 + static func setCurrentSpace(_ space: UInt64, onDisplay uuid: String) -> Bool
Sources/Vorssaint/Core/Defaults.swift            + DefaultsKey.fullscreenGuardEnabled
Sources/Vorssaint/UI/Settings/DockSettings.swift + Toggle in spacesOrderCard
Sources/Vorssaint/Core/Localization*.swift       + fullscreenGuardName / Caption
Tests/FullscreenGuardTests.swift
```

### Interfaces

```swift
enum SkyLightEvents {
    typealias Handler = (_ event: UInt32, _ payload: UnsafeRawBufferPointer) -> Void
    static func register(_ events: [UInt32], handler: @escaping Handler) -> Bool
    static func unregister()
}

enum FullscreenGuardSupport {
    struct Restore: Equatable { let display: String; let from: UInt64; let to: UInt64 }
    static func decide(previous: SpaceWindowBridge.Topology, current: SpaceWindowBridge.Topology,
                       pointerDisplay: String?, lastRestore: [String: UInt64], now: UInt64) -> Restore?
}

final class FullscreenGuard {
    static let shared: FullscreenGuard
    func syncWithPreferences()                 // toggle → start()/stop()
    private func onSpaceEvent(_ event: UInt32) // read topology → decide → restore
    private let queue: DispatchQueue           // own serial queue, off Vorssaint's main thread
    private var previous: SpaceWindowBridge.Topology?
    private var lastRestore: [String: UInt64]  // display → ns
}
```

### Hot path

event → one `CGSCopyManagedDisplaySpaces` read (a WindowServer call plus a
dictionary built for every Space) → decide → restore.

### Costs

- **Extra process:** none.
- **Wakeups while idle:** none.
- **Per event:** one topology read, on its own queue.
- **Speed:** event delivery + read + restore (< 0.1 ms).
- **Drawbacks:** every SkyLight event carries a full topology read and copy.
  It stops working whenever Vorssaint isn't running.

---

## 2. Standalone C agent, woken by WindowServer events

The same hot path as design 1, in the smallest process that can host it.
C11, CoreFoundation, CoreGraphics and SkyLight loaded through `dlsym`. No
Swift, Objective-C runtime or AppKit.

### Files

```
Tools/fsguard/
  Makefile                       clang -Os -flto, strip  (~50 KB)
  include/sls.h                  struct sls_api (function pointers, dlsym-resolved)
  src/main.c                     main(): sls_load → register → CFRunLoopRun()
  src/sls.c                      bool sls_load(struct sls_api*)
  src/topology.c                 bool topology_read(const struct sls_api*, struct topology*)
  src/pointer.c                  int  pointer_display(const struct topology*)
  src/policy.c                   bool policy_decide(prev, now, pointer_idx, now_ns, last_restore_ns[], struct restore*)
  src/restore.c                  bool restore_apply(const struct sls_api*, const struct restore*)
  launchd/local.vorssaint.fsguard.plist   RunAtLoad, KeepAlive, ProcessType=Interactive
  tests/policy_test.c
```

### Types

```c
#define FSG_MAX_DISPLAYS 8
#define FSG_MAX_SPACES   32
struct display_state { char uuid[40]; uint64_t spaces[FSG_MAX_SPACES]; uint8_t n_spaces;
                       uint64_t fullscreen_mask; uint64_t current; };
struct topology      { struct display_state d[FSG_MAX_DISPLAYS]; uint8_t n; };
struct restore       { uint8_t display; uint64_t from, to; };
static struct topology g_prev;  static uint64_t g_last_restore_ns[FSG_MAX_DISPLAYS];
```

### Costs

- **Memory:** an extra process of about 1.5–3 MB RSS.
- **Wakeups while idle:** none.
- **Speed:** the same hot path as design 1, without depending on any app.
- **Drawbacks:** it still pays a full topology read and CF allocations on
  every event. It is a second thing to install and update.

---

## 3. NEW: Event-sourced core, with no WindowServer reads on the hot path (C)

**What it improves.** In designs 1 and 2 the dominant cost per event is the
topology read: a WindowServer round trip that copies every display and Space
into dictionaries. This design reads the topology **once at startup and when
displays change**. After that, it keeps a tiny in-memory model up to date
from the event payloads themselves. On the hot path, the only call to the
WindowServer is the restore, and only when one is needed.

C11 core with no allocation on the hot path. The default host is the
design 2 agent. The same core can also be linked into Vorssaint through a
tiny Swift shim, which is the zero-process option.

### Files

```
Tools/fsguard-es/
  include/fsg_model.h            the model + event structs (no CF types)
  src/model.c                    void model_apply(struct model*, const struct fsg_event*)   // O(1) update
                                 bool model_rebuild(struct model*, const struct sls_api*)    // full read, rare
  src/events.c                   bool events_decode(uint32_t id, const void *payload, size_t len,
                                                    struct fsg_event *out)                   // payload → event
                                 bool events_register(const struct sls_api*, void (*sink)(const struct fsg_event*))
  src/policy.c                   bool policy_on_event(const struct model*, const struct fsg_event*,
                                                      int pointer_idx, uint64_t now_ns, struct restore*)
  src/restore.c                  bool restore_apply(const struct sls_api*, const struct model*, const struct restore*)
  src/display_watch.c            CGDisplayRegisterReconfigurationCallback → model_rebuild
  src/main.c                     host: agent (CFRunLoop) — or —
  Sources/Vorssaint/Services/SpacesOrder/FullscreenGuardCore.swift   host: Swift shim inside Vorssaint
  tests/model_test.c             event sequences → expected model + decisions (replayable logs)
```

### Types

```c
enum fsg_kind { FSG_SPACE_CHANGED, FSG_SPACE_ADDED, FSG_SPACE_REMOVED, FSG_DISPLAYS_CHANGED };
struct fsg_event { enum fsg_kind kind; uint8_t display; uint64_t space; uint64_t prev_space; };

struct model {
    struct display_state d[FSG_MAX_DISPLAYS]; uint8_t n;
    CFStringRef uuid_cf[FSG_MAX_DISPLAYS];    // built once at rebuild, reused by restore (no CF alloc on hot path)
    uint64_t last_restore_ns[FSG_MAX_DISPLAYS];
    uint32_t generation;                      // bumps on rebuild; stale events are dropped
};
```

### Hot path

interrupt → `events_decode` → `model_apply` (array write) →
`policy_on_event` (a few comparisons) → if needed, `restore_apply`. There are
no reads, allocations or locks.

### Safety net

If a payload can't be decoded, or the event's display or Space is unknown,
the core falls back to one `model_rebuild`. That is design 2's behavior, so
it is never less correct than design 2.

### Costs

- **Memory:** the design 2 agent footprint, or ~0 inside Vorssaint.
- **Wakeups while idle:** none.
- **Per event:** tens of nanoseconds of local work.
- **Speed:** event delivery + restore.
- **Drawbacks:** it depends on decoding undocumented event payloads (the
  measurement above), so it needs a replayable event log for tests.

---

## 4. NEW: Prevention inside the Dock (Dock-injected veto), no correction at all

**What it improves.** Designs 1–3 all **correct** the display after it has
already switched. The display briefly shows the desktop, and each switch
costs two Space transitions. The Dock is the process that decides Space
switches. Code running inside it can **veto the switch before it happens**:
nothing to detect, nothing to undo, no flicker.

Objective-C/C payload loaded into `Dock.app`, plus a tiny loader. This is the
scripting-addition approach used by window managers such as yabai.

### Files

```
Tools/fsguard-dock/
  loader/main.c                  inject payload into Dock (task_for_pid + remote thread), re-inject on Dock restart
  loader/local.vorssaint.fsguard-loader.plist     LaunchDaemon (needs root)
  payload/payload.m              __attribute__((constructor)) init: resolve + hook
  payload/hook.c                 hook_install(target_fn, replacement, &original)   // trampoline
  payload/veto.c                 bool veto_should_block(uint64_t display_id, uint64_t from, uint64_t to,
                                                        int pointer_display, uint64_t now_ns)   // same rule, as a pre-check
  payload/symbols.c              bool symbols_find(struct dock_fns*)   // pattern-scan Dock for the per-display
                                                                       // "switch to Space" function (macOS-version table)
  include/dock_fns.h             struct dock_fns { void (*switch_space)(...); ... }
  tests/veto_test.c
```

### Hot path

The Dock calls its switch function, then the hook, then `veto_should_block`
(a few comparisons). Either the original function is called or the call is
dropped. No events, no IPC, no restore.

### Costs

- **Extra process:** none (the loader exits after injecting).
- **Wakeups while idle:** none.
- **Speed:** the best possible. The wrong switch never happens.
- **Size:** a payload of tens of KB.
- **Drawbacks:**
  - System Integrity Protection has to be **partially disabled**. On Apple
    Silicon the arm64e boot-arg has to be set too. Both lower the security
    of the whole Mac.
  - The Dock function has to be found again after every macOS update.
  - A bug crashes the Dock.

These drawbacks don't count under the two metrics, but they are real.

---

## Comparison

All figures are **design estimates and have not been measured.**

| | 1: Hybrid in Vorssaint | 2: C agent | 3: Event-sourced core | 4: Dock veto |
|---|---|---|---|---|
| Strategy | correct after | correct after | correct after | prevent before |
| Trigger | SkyLight event | SkyLight event | SkyLight event | Dock call itself |
| Extra process | none | ~1.5–3 MB | none (in Vorssaint) or ~1.5–3 MB | none (loader exits) |
| Idle wakeups | 0 | 0 | 0 | 0 |
| Work per event | 1 topology read + CF dicts | 1 topology read + CF dicts | O(1) array update, no IPC | a few compares inside Dock |
| Wrong Space visible for | event + read + restore | event + read + restore | event + restore | never |
| Space transitions per incident | 2 | 2 | 2 | 0 |
| Size | +3 Swift files | ~50 KB | ~20 KB core (+ host) | ~tens of KB payload + loader |
| Breaks on macOS update | private API | private API | private API + event payload format | Dock internals (most fragile) |
| Security cost | none | none | none | partial SIP off |

**Ranking on speed and overhead alone:** 4 > 3 > 1 ≈ 2. Design 1 beats 2 on
overhead because it adds no process; design 2 beats 1 on speed because it
doesn't depend on Vorssaint.

**Recommended path:**

1. Run the event logger. It decides whether design 3's payload decoding is
   possible.
2. If it is, build design 3 hosted inside Vorssaint. That gives zero
   processes, no idle work and an O(1) hot path.
3. If the payloads can't be decoded, design 3 falls back to exactly design 1.
4. Keep design 4 only if the brief flicker of correcting after the switch is
   unacceptable and lowering SIP is acceptable.

---

## Evaluation: the chosen form of design 3 (speed, overhead, stability)

| Choice | Picked | Why |
|---|---|---|
| Core language | **C11, no allocation on the hot path** | Smallest and fastest. Testable without the WindowServer (`Tests/FullscreenGuardCore/run.sh`). |
| Host | **A small helper process, `VorssaintFullscreenGuard`, started and stopped by Vorssaint** | **Speed:** WindowServer notifications arrive on the run loop of the thread that owns the connection. In Vorssaint that's a busy main thread; in the helper it's an idle one. **Stability:** a fault in either process can't take down the other, and Vorssaint can restart the helper. **Overhead:** about 36 KB on disk and an idle process of a few MB, with no wakeups. |
| Trigger | SkyLight notifications, plus `CGDisplayRegisterReconfigurationCallback` | Interrupts only, except a 100 ms check while Mission Control is open. |
| Model updates | An event updates the in-memory model; a display change or an unknown Space rebuilds it from one read | The hot path stays O(1). Until event payloads are decoded, an event costs one read. |
| Restore safety | **Verify before restoring:** a fresh read must still show the expected desktop and full-screen Space | Restores are rare, so the extra read costs nothing in practice. A stale model can never cause a wrong switch. |
| Runaway protection | 1 s cooldown per display. A breaker leaves a display alone after more than 3 restores in 10 s, until displays are reconfigured. | Stops a fight with macOS or with the user. |
| Failure mode | Any missing SkyLight symbol leaves the guard off | It never guesses. |

**Measured so far.**

- A process receives SkyLight notifications **only while running an app
  event loop** (`NSApplication run`, activation policy prohibited, so there's
  no Dock icon or window).
- A plain `CFRunLoop` received none, even after `NSApplicationLoad`. That was
  checked with three logger builds on 2026-12-15.
- So the helper runs an invisible `NSApplication`. It is still idle between
  events.
- The live Spaces API names the main display by its real UUID, not by
  `"Main"`, so the pointer lookup accepts either.

**Events measured on 2026-12-15.** Payloads are 12 bytes: a little-endian
Space id (8 bytes), a flag byte and 3 bytes of padding.

| ID | Payload | Meaning | Guard's use |
|---|---|---|---|
| 1329 | id + flag | Space shown (1) or hidden (0) on its display | hot path: O(1) model update, then the decision |
| 1327 | id | Space created, including transient ones during transitions | mark the model stale |
| 1328 | id | Space destroyed | mark the model stale |
| 1508 | none | Spaces layout changed | mark the model stale |
| 1401 | none | Space change finished | not used |

All the 1329 show and hide events of one switch, across all three displays,
arrived within about 50 ms. A stale model is rebuilt lazily, at the next 1329
show, so frequent layout events cost nothing on their own.
