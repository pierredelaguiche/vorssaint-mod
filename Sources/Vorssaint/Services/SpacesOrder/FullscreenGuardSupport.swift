// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 zig~zag mod contributors

/// The full-screen guard's helper contract, kept apart from the process
/// handling so the tests can check it without starting anything.
enum FullscreenGuardSupport {
    /// The helper in Contents/MacOS; build.sh names it the same.
    static let executableName = "VorssaintFullscreenGuard"

    /// The helper's arguments for the current settings (see its usage line in
    /// Sources/FullscreenGuardHelper/main.c). No `-v`: decisions are not
    /// logged, only start-up and errors.
    static func arguments(guardPointerDisplay: Bool, missionControlSelection: Bool = false) -> [String] {
        (guardPointerDisplay ? ["-P"] : []) + (missionControlSelection ? ["-M"] : [])
    }

    /// Where the helper's start-up line and errors go: ~/Library/Logs/Vorssaint.
    static let logName = "FullscreenGuard.log"
}
