// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 zig~zag mod contributors

import AppKit

/// The zig~zag mod is built from a local checkout. Installing the official
/// download would replace it with the plain app, so the update button runs the
/// checkout's `update-mod.sh` instead: it puts the mod on top of the new
/// release, rebuilds, installs and reopens Vorssaint. The build stamps the
/// checkout's path into Info.plist (`ZigZagModRepository`).
enum ZigZagModUpdate {
    static let logPath = ("~/Library/Logs/vorssaint-zigzag-mod-update.log" as NSString).expandingTildeInPath

    static var repository: String? {
        guard let path = Bundle.main.object(forInfoDictionaryKey: "ZigZagModRepository") as? String,
              FileManager.default.isExecutableFile(atPath: (path as NSString).appendingPathComponent("update-mod.sh"))
        else { return nil }
        return path
    }

    /// Starts the rebuild detached from the app (the install quits the app) and
    /// says what happens next. Returns false when this build has no checkout.
    @discardableResult
    static func start(version: String?) -> Bool {
        guard let repository else { return false }
        let script = (repository as NSString).appendingPathComponent("update-mod.sh")
        let process = Process()
        process.executableURL = URL(fileURLWithPath: "/usr/bin/nohup")
        process.arguments = ["/bin/zsh", "-lc", "\"$0\" --relaunch >> \"$1\" 2>&1", script, logPath]
        process.currentDirectoryURL = URL(fileURLWithPath: repository)
        process.standardInput = FileHandle.nullDevice
        process.standardOutput = FileHandle.nullDevice
        process.standardError = FileHandle.nullDevice
        let alert = NSAlert()
        do {
            try process.run()
            alert.messageText = "Updating Vorssaint with the zig~zag mod"
            alert.informativeText = "Vorssaint \(version ?? "") is being built with the mod from \(repository). "
                + "It takes a few minutes; Vorssaint quits and reopens when it is ready. "
                + "If the mod no longer fits the new release, your current version stays. "
                + "Progress: \(logPath)"
        } catch {
            alert.messageText = "The mod update could not start"
            alert.informativeText = "\(error.localizedDescription)\nRun \(script) in Terminal."
        }
        NSApp.activate(ignoringOtherApps: true)
        alert.runModal()
        return true
    }
}
