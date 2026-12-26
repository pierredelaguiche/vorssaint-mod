# Vorssaint + browser media controller for Zen and Firefox (personal build)

This branch, `media-controller`, is the official Vorssaint source with one
feature on top: **browser media in the Dynamic Island**, through the
[Now Playing Relay](../nowplaying-relay) add-on in Zen or Firefox. Every tab
playing gets its own card and controls. Sites with an adapter in the add-on
also get their own buttons through **site controls** (see below). zig~zag is
the first such site; YouTube, YouTube Music and SoundCloud have theirs too. In Settings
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

Picture-in-picture is on the covers: a click on the player's cover or a card's
thumbnail selects the tab and presses the browser's shortcut there, while the
browser stays in the background and on its Space. The browser comes forward
only when the app cannot tell which of several windows has the tab, or the tab
is not in the window you used last. Videos that float by themselves when you
switch tabs are the browser's own setting (see the add-on's README). Only a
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
   **Browser media**, and make sure it is switched on in the island's Music
   settings. **Site controls** there has one switch per site.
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

The checkout must stay in this folder and on the `media-controller` branch, because
the build records its path.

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
the site's own icon, on/off for toggles). The island draws them in one
group (zig~zag's between its `«` and `»`) and presses one by its id (`ZigZagSupport.SiteAction`,
`Command.action`). zig~zag's random button is the first: it is drawn with
zig~zag's own sailboat. An add-on from before site controls still works: its
`canShuffle` becomes the random button.

Every tab carries its own `controls` (`Tab.actions`), so any site's row is the
same view (`NotchZigZagRow`, drawn from `SiteControls`): below the player for
the tab it follows, or in the tab's card while it plays, with the cards in one
column. A button with `menu` goes in the `▾` menu. Settings lists each site
once (*Site controls*): its switch, and what its cards show; zig~zag's keeps the key it always had
(`notchZigZagControls`).

`modes` is only for a site's pick-one "what plays next" menu, since picking one
also skips. Modes and the map come with the page the add-on leads with, which
is zig~zag's.

What the sites give:

- **YouTube**: autoplay, and loop and shuffle in a playlist, in one `▾` at the
  end of the card's buttons, or below the lone player.
- **YouTube Music** and **SoundCloud**: a row of like, shuffle and repeat, lit
  when on. SoundCloud's are in the row rather than a `▾`, so their state shows.
- Previous and next stay with the card's or player's own transport.
- A card names the album when there is one. A song's square cover shows whole,
  over a blur of itself, instead of a frame of its video.
- While an ad plays, the card keeps the track and its cover and says *Ad
  playing*; the progress bar waits.
- The cover comes from the add-on as soon as it has loaded, for a lone tab too.
  Vorssaint's lookup in the browser's session file stays the fallback when the
  add-on is not connected.
- A button the site did not take outlines its row in orange for 3 seconds.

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

Everything planned for YouTube, YouTube Music and SoundCloud is built. Still to
be confirmed by hand in Zen (the add-on's README, *Roadmap*, has the sites'
own list):

- picture-in-picture with the browser on another Space, with the add-on's
  select-only `focus` (the app's half is tested in Zen);
- the translations of the new strings, by someone who speaks each language.
