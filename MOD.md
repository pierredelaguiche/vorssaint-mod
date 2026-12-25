# Vorssaint + browser media controller for Zen and Firefox (personal build)

This branch, `media-controller`, is the official Vorssaint source with one
feature on top: **browser media in the Dynamic Island**, through the
[Now Playing Relay](../nowplaying-relay) add-on in Zen or Firefox. Every tab
playing gets its own card and controls. Sites with an adapter in the add-on
also get their own buttons through **site controls** (see below). zig~zag is
the first such site; YouTube and SoundCloud are planned. In Settings
(Dynamic Island → Music) it is **Show browser media**, with two options:

- **Tabs playing**: with two or more tabs playing (or played), the player
  turns into cards, top to bottom, like a queue: a tab joins when it starts
  playing and leaves when it closes or unloads. Each card has the thumbnail
  (a frame of the video, the cover, or the site's icon; a click opens that tab
  in picture-in-picture), the titles (a click brings the tab forward),
  play/pause and skip, 10 seconds back and forward when the track has an end
  (the island widens a little for them), and a progress bar. Settings choose,
  for YouTube, SoundCloud and zig~zag each, whether their cards show the
  10-second jumps and previous/next. Paused tabs of
  one browser folder share a card once there are two or more; a folder's only
  paused tab keeps a card of its own. Three show, more scroll. zig~zag's
  card carries zig~zag's controls when they are on, its map below the list.
  Every tab with media joins, paused or not started too (hover previews
  aside). A card's right-click menu unloads its tab or **ignores its site**:
  the add-on keeps that site out of the list from then on. Settings lists
  the ignored sites, each with *Stop ignoring*.
  The add-on can run in several browsers or Zen profiles at once (a
  zig~zag window of its own, say): their tabs share one list, each card's
  buttons go back to its own browser, and zig~zag's row follows the one
  playing it. A browser that closes, or goes quiet while another reports,
  leaves the list.
  Needs *Also show other tabs playing* in the add-on's options. One tab alone
  keeps the player. The add-on's list alone decides, not what macOS's own
  Now Playing names at the moment, and the cards stay through a drop of a
  second or two (a page reloading, a late report).
  - Play/pause on a card (or the player, for a tab) sends play or pause, as
    the button shows, never a toggle, and shows it at once: Firefox keeps a
    tab audible for a moment after it stopped, and the add-on's next reports
    confirm it.
  - Optional, off by default: **Play/pause key follows the tab playing**. The
    browser hands macOS one player, sometimes the video touched last; with
    this on, while the browser holds Now Playing the key pauses what you hear,
    or plays the tab heard last. Needs Accessibility. Control Center still
    shows macOS's pick.
  - Card pictures: the cover and icon addresses the page shows are fetched by
    the app without cookies and kept in memory; video frames come from the
    add-on.
- **zig~zag controls**, below.

When zig~zag plays, with zig~zag controls on, the music player shows:

- one group of buttons, as on zig~zag's site:
  - `«`, zig~zag's back button;
  - random, with zig~zag's pixel sailboat: zig~zag's **Explore** (a random
    track on the map) when you are signed in, *shuffle* when you are not;
  - `»`, next, with the mode it follows and a `▾` menu of zig~zag's other
    next modes (navigate, community, surprise me, next in release, Loop), the
    current one checked. Picking one switches to it and plays.
- a **map** button. It opens zig~zag's map below the player:
  - hovering shows the release under the pointer;
  - clicking a spot plays that release in zig~zag, as clicking its own map
    does.

Picture-in-picture is on the covers: the player's cover and each card's
thumbnail bring the tab forward and press the browser's shortcut, only once
the browser is in front, then return you to the app you were on. Only a
click does this; the add-on's own `pip` flag gates nothing. A tab the add-on
first only hears and then lists as a page keeps its card, place and
pending play/pause. The player's title brings its tab (or app) forward.
With the map open, zig~zag's card glides down next to it. Another app playing
(Spotify, Music…) gets a card of its own above the browser's tabs.

The map is a snapshot of zig~zag's own map, refreshed every few seconds while
it is open. Firefox stops drawing a tab you are not looking at, so the
snapshot of a background tab can lag until you look at it again.

It is a **personal build**: it keeps Vorssaint's name, app id and settings, so
it replaces your installed Vorssaint and feels exactly like it. It is not for
sharing as is (see [Sharing](#sharing)).

## Install

1. Build and install. This replaces `/Applications/Vorssaint.app` and keeps
   your settings:

   ```bash
   ./build.sh --install && open -a Vorssaint
   ```

2. macOS asks for Accessibility, Screen Recording and the other permissions
   **once**, because the build is signed on this Mac and not with Vorssaint's
   certificate. Later rebuilds keep them.
3. In Vorssaint, open **Settings → Features → Dynamic Island**, add
   **zig~zag controls**, and make sure it is switched on in the island's Music
   settings.
4. In Zen, open Now Playing Relay's **Sites…** page, tick **Connect to a Mac
   app**, and allow the permission Zen asks for.

Settings shows *Add-on connected* once zig~zag is open.

## Updates

You still get every Vorssaint release:

- Vorssaint's **Update** button runs `update-mod.sh` instead of installing the
  official download, which would remove the mod.
- `update-mod.sh` replays the mod on the newest release, runs the tests that
  cover it, builds, installs, and reopens Vorssaint. It takes a few minutes.
  The log is in `~/Library/Logs/vorssaint-zigzag-mod-update.log`.
- You can run it by hand at any time:

  ```bash
  ./update-mod.sh --relaunch          # --force rebuilds even when up to date
  ```

If the mod no longer applies to a new release, or its tests fail, nothing is
installed. Your current version keeps running, and the mod needs a small fix
(ask an agent: "update the media-controller branch to the latest Vorssaint release").

The checkout must stay in this folder and on the `media-controller` or
`fullscreen-guard` branch, because the build records its path.

## Back to the official app

Download Vorssaint from its
[releases page](https://github.com/vorssaint/vorssaint-utils/releases) and
install it over this one:

- Your settings stay.
- Permissions are granted once more.
- The add-on keeps working, through Now Playing only.

## Site controls

The island does not know any site by name for its buttons. The add-on sends
each site's extra buttons in one shape (`controls`: id, label, SF Symbol or
the site's own icon, on/off for toggles). The island draws them between `«`
and `»` and presses one by its id (`ZigZagSupport.SiteAction`,
`Command.action`). zig~zag's random button is the first: it is drawn with
zig~zag's own sailboat. An add-on from before site controls still works: its
`canShuffle` becomes the random button.

Still zig~zag only, for now: the next-mode menu's families, the map, and the
Settings item's name. They move to site controls as other sites need them.

## How it connects

```
zig~zag tab ─ Now Playing Relay ─(native messaging)─ VorssaintZigZagBridge ─(Unix socket)─ Vorssaint
```

- **No network port.** Zen starts the small helper inside Vorssaint.app. The
  helper's manifest, which Vorssaint writes to
  `~/Library/Application Support/Mozilla/NativeMessagingHosts/nowplaying_relay_bridge.json`,
  allows only Now Playing Relay's id.
- The helper relays to a socket in your private temporary folder.
  - Vorssaint creates it readable by you only.
  - It accepts only your own processes.
  - It caps every message at 64 KB; a map snapshot is a JPEG made small
    enough to fit.
  - It takes up to 8 browsers at once, each on a connection of its own.
- Switching the feature off removes the manifest.

## What the mod changes

- The zig~zag code itself:
  - `Sources/Vorssaint/Services/Notch/ZigZag*.swift`
  - `Sources/Vorssaint/UI/Notch/NotchZigZagControls.swift`
  - `Sources/Vorssaint/Core/NotchZigZagStrings.swift` (every language)
  - `Sources/ZigZagBridgeHelper/`
  - `Tests/NotchZigZagTests.swift`
- Small hooks elsewhere: the feature catalog, defaults, notch layout, Settings
  and `build.sh`. Search for `ZigZag`.
- Updates: `Sources/Vorssaint/Services/Update/ZigZagModUpdate.swift`, plus one
  check in `UpdateService.downloadAndInstall()`.

## Sharing

You can't publish this under the Vorssaint name: see [TRADEMARKS.md](TRADEMARKS.md).
[SHARING-AGENT.md](SHARING-AGENT.md) is a step-by-step brief for a coding agent
to rename everything first.

### Map panel
- The panel shows zig~zag's own view, centred on the playing tile when it
  opens and after the track changes (the add-on cuts its picture there).
- zig~zag's sailboat marks the playing tile, where the add-on finds it on the
  page, drawn by the app so cached pictures stay right. No sailboat is drawn
  when the page shows none over the map.
- The wheel or a pinch zooms zig~zag's own map, which draws it sharp at any
  scale; the panel shows the zoom at once and zig~zag's picture follows.
  Drag to pan: the picture follows the pointer, then zig~zag's map moves.
- Refresh every 2.5 s at rest, 0.3 s while you work on it. Unchanged maps are
  not sent again, and recent pictures are kept briefly in memory.

## Now Playing from every source

macOS's Now Playing names one app at a time, and for a browser one tab,
often not the one playing. With the add-on connected, each tab it lists is a
source of its own beside the app macOS reports (`NotchMediaSources`):

- the island follows the source that started playing last; with everything
  paused, the one it followed stays;
- a browser's own reading gives way to its tabs when it names one of them or
  one of them plays;
- the player's source menu lists apps and tabs; a tab picked there holds
  until it closes, or until another source starts while it is paused;
- the island player, its strip, song notices, the lock screen and the
  radial menu show the source followed; its buttons and progress bar drive
  it (a tab through the add-on).

macOS's own Control Center keeps its own choice; no app can change it.

## Roadmap

Planned, not built yet. Each one needs the matching adapter in
[Now Playing Relay](../nowplaying-relay) first (see its README, *Roadmap*).

### YouTube and YouTube Music

- **Cover at once.** Take the add-on's thumbnail as soon as the video starts,
  and keep Vorssaint's session-file lookup as the fallback when the add-on is
  not connected.
- **Controls**: `«` and `»` drive the playlist or *Up next*. A `▾` menu
  carries autoplay, loop and shuffle, drawn by the same view as zig~zag's
  next modes.
- **YouTube Music**: square album cover, artist and album, plus like,
  repeat and shuffle.
- **Picture-in-picture** on the cover, as for zig~zag; it is most useful
  for YouTube videos.

### SoundCloud

- **Card**: cover (or the uploader's avatar), title and uploader, plus
  play/pause, skip and the progress bar with seek.
- **Extra buttons**: like, repeat and shuffle, in a `▾` menu.
- **Embedded players** on other sites: covered by the add-on alone, since
  they reach the island through Now Playing like any tab.

### For both: from zig~zag controls to site controls

- Started: extra buttons already come through site controls (see *Site
  controls*). Next, make `NotchZigZagControls` a general **site controls** view, drawn from
  what the add-on reports: the buttons a site has, its modes, and whether it
  has a map. zig~zag becomes one site among several, keeping its map and
  random button.
- Settings: one switch per site under *Show browser media*, instead of the
  single *zig~zag controls* item. Each site's strings go in every language,
  like `NotchZigZagStrings.swift`.
- Tests next to `Tests/NotchZigZagTests.swift`, with recorded add-on
  messages for each site.
- Keep the change inside the mod's own files and hooks (see *What the mod
  changes*), so `update-mod.sh` still replays it on new Vorssaint releases.

## Full-screen guard (branch `fullscreen-guard`)

Settings → Dock → Spaces order → **Keep full screen on other displays**.

The problem: you change Spaces on one display, and macOS also pulls another
display out of the full-screen app it was showing. With the guard on, that
display is put straight back, within a few milliseconds of the WindowServer
reporting the switch.

- **Leaving full screen yourself.** The display under the pointer is left
  alone, so you can still leave full screen there. **Guard the display under
  the pointer too** removes that exception.
- **How it runs.** The guard is a separate 55 KB C helper,
  `Contents/MacOS/VorssaintFullscreenGuard`, with no AppKit. Vorssaint starts
  it while the switch is on and restarts it if it exits, at most 3 times a
  minute. The helper quits by itself when Vorssaint quits.
- **Cost while idle.** It only wakes on WindowServer Space events, so it uses
  no CPU when nothing happens. Only while Mission Control is open does it also
  look, every 100 ms, whether it still is: closing it may send no event. It
  shows about 10 MB resident, most of it shared system libraries.
- **Safety.**
  - It never switches a display unless the WindowServer still shows the
    expected desktop and the full-screen Space still exists.
  - It waits 1 s before switching the same display again.
  - A breaker leaves a display alone for 30 s after 4 restores within 5 s,
    which signals a fight with macOS.
- **Mission Control.** While it is open the guard does nothing: those
  desktops belong to Mission Control. It acts once, at your click (a press
  and release in place, so dragging a window does not count). The display you
  clicked keeps your choice, also with **Guard the display under the
  pointer too** on; every other display that was in full screen
  goes back. Only at that moment is the switch drawn: after Mission Control
  has closed, the Dock ignores it. A listen-only mouse listener, on only
  while Mission Control is open, catches the click; it needs no permission.
  Clicking a display's empty desktop area is macOS's "cancel": that display
  returns to its full-screen app, as in stock macOS. The guard does not
  override it, since nothing it can do afterwards is reliably drawn.
- **Keep full screen selected in Mission Control** (option). Mission Control
  first selects each full-screen display's desktop, and its outline and
  preview follow. With this on, the guard steps the selection back with a
  simulated fast trackpad swipe, which the Dock finishes without its slide.
  If the Dock has not moved within 0.8 s, the guard uses the Dock's own "Move
  left/right a space" shortcut from then on, until it restarts. Either way the
  Dock redraws the outline and the preview and makes the switch itself, so
  they never disagree. Both act on the display under the pointer: that one is put back
  at once, any other as the pointer enters it, and one the pointer never
  visits goes back at the close as above. Each display is stepped back once
  per opening, so a desktop you then pick stays picked. No keys are pressed
  while a mouse button is held or after a click. Needs the two shortcuts on
  and Accessibility for Vorssaint, both read again at each opening; the
  pointer is never moved.
- **Leaving full screen on purpose.** When the display under the pointer
  leaves full screen, the guard remembers that and won't put it back later.
- **Limits.** The restore bypasses the Dock, so only the wrong Space's
  background animation is cut short. For a frame or two the desktop (its
  icons) can show before full screen returns.
- **More detail.** Design and measurements are in
  `docs/FULLSCREEN-GUARD-ARCHITECTURES.md`; the core is in
  `Sources/FullscreenGuardCore`, and its tests run with
  `Tests/FullscreenGuardCore/run.sh`.
