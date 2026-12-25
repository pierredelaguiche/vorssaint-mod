# Brief for a coding agent: rename the zig~zag mod before it is shared

The `zigzag-mod` branch is a **personal** build that keeps Vorssaint's name and
identity. Vorssaint's [TRADEMARKS.md](TRADEMARKS.md) forbids publishing a
modified build that way. Before anything is pushed to a public place, turn it
into a renamed fork, following every step below.

**Do not push, publish, or open upstream issues or PRs without the owner's
explicit OK.** Vorssaint wants features discussed in an issue first.

## 0. Before you start

- Ask the owner for the new **name**. Also ask for:
  - a **reverse-DNS bundle id** they control, e.g. `io.github.<user>.<name>`;
  - the **GitHub `owner/repo`** for releases.
- Work on a new branch made from `zigzag-mod`, e.g. `public`. Keep `zigzag-mod`
  as the owner's personal build; never rewrite it.
- Set a neutral repo-local git identity unless the owner gives one, and never
  use their personal email.
- Read what an earlier attempt kept in [`sharing/`](sharing):
  - `fork-rebrand.py`: an idempotent rename of user-visible strings, plists,
    bundle ids and URL schemes;
  - `MakeForkArtwork.swift`: draws a replacement icon;
  - `rebrand-reference.diff`: how that attempt changed `build.sh`,
    `setup-signing.sh`, `AppInfo.swift` and `BundleMigration.swift`.

    It was made against v3.4.6, so expect to adapt it.
  - `Tests/DeveloperInstallIsolationTests.sh` (upstream) proves a renamed
    build never touches an official install.

## 1. Rename (TRADEMARKS.md: name, icon, bundle id, signing, update feed)

1. Copy `sharing/fork-rebrand.py` and `sharing/MakeForkArtwork.swift` into
   `Tools/`. Put the new name inside both, then run
   `python3 Tools/fork-rebrand.py`.
   It changes:
   - user-visible "Vorssaint" in Swift strings, `.plist` and `.strings` files;
   - `com.vorssaint.utils` → the new bundle id;
   - the `vorssaint-new-file` URL schemes;
   - the fan-control plist name.

   It leaves `SPDX` and `Copyright` lines alone. **Keep them**: GPL-3.0-or-later
   requires it.
2. Port the hand-made parts (see `sharing/rebrand-reference.diff`):
   - **`build.sh`**:
     - app names and executables;
     - the signing identity and keychain names;
     - the stamp for the optional `<NAME>_REPOSITORY`;
     - remove the loop that deletes legacy official apps on install.
   - **`Tools/setup-signing.sh`**: the identity name and certificate organisation.
   - **`Sources/Vorssaint/Core/AppInfo.swift`**:
     - the name and copyright ("based on Vorssaint (GPL-3.0-or-later)");
     - the repository from Info.plist;
     - website, Discord, coffee and social links → the fork's repository;
     - `unconfiguredServiceURL`.
   - **Vorssaint's hosted services off**: screenshot/recording sharing
     endpoints, the feedback endpoint, and the update feed. `UpdateService`
     checks only the fork's own repository, or nothing.
   - **`BundleMigration`**: only for `com.vorssaint.*`.
   - **Protect the fork's own ids** in Cleaner, Uninstaller and App Updates,
     next to Vorssaint's.
   - **Icon and logo**: `Resources/Brand`, `Resources/AppIcon*`. Remove
     Vorssaint's brand mark.
   - **`.github`**: drop FUNDING, CODEOWNERS, release and issue workflows and
     templates that point at Vorssaint; keep CI with the new executable name.
3. Rename the mod's own identifiers:
   - `VorssaintZigZagBridge` → `<Name>ZigZagBridge` (`build.sh`,
     `ZigZagBridgeProtocol.helperName`, tests);
   - socket names `vorssaint(-dev)-zigzag.sock`;
   - the manifest description;
   - `NSLog` prefixes and queue labels (`com.vorssaint.zigzag-bridge`).

   Keep the native host name `nowplaying_relay_bridge` and the add-on id, so
   the published add-on talks to both builds. Note: two apps cannot own the
   same host name at once; whichever was enabled last wins. Document that.
4. **Updates for other people**: `ZigZagModUpdate` / `update-mod.sh` rebuild
   from a local checkout. That suits the owner, not users. In the public build,
   drop the `ZigZagModRepository` stamp and the `ZigZagModUpdate` hook in
   `UpdateService`. Then let `UpdateService` use the fork's own GitHub releases
   (`<NAME>_REPOSITORY`), as the reference diff does. Publishing signed, notarized
   releases needs the owner's Developer ID; ask.

## 2. Check

- `./build.sh --dev` builds, and `./build.sh --test` passes.
  - One wheel-scroll test in `DragSelectionWheelTests` failed on this Mac
    before any mod code existed nearby. Check whether pure upstream fails it
    too before blaming the rename:
    `./build.sh --test-suite=scroll-modifier` on a clean upstream checkout.
- The Developer build installs **next to** an official Vorssaint, and the
  install test proves neither touches the other.
- `grep -rn -i vorssaint` shows only copyright/SPDX lines, attributions
  ("based on Vorssaint"), and `com.vorssaint.*` migration/protection code.
- **Personal data scan**: no names, emails, `/Users/...` paths, local
  hostnames or tokens anywhere in the tree or in commit messages. Check the git
  author of every new commit.

## 3. Docs

Write the README:

- what it is;
- that it is an unofficial fork, not affiliated with Vorssaint or zig~zag;
- install, permissions, and the privacy of the bridge;
- the trademark notice.

Replace `MOD.md` with a public install guide. Link Now Playing Relay's AMO
page if it is published by then.

## 4. Hand back to the owner

Report:

- the branch;
- the build and test results;
- what is not verified;
- the exact command that would push.

Then wait for their OK.
