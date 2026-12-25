// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 zig~zag mod contributors

import Foundation

/// Runs VorssaintFullscreenGuard, the small C process that keeps a display on
/// its full-screen Space when Spaces change on another display (see
/// Sources/FullscreenGuardCore). It lives in its own process because the
/// WindowServer delivers its notifications on the thread that services the
/// connection: there it is an idle thread, so nothing delays a restore, and a
/// fault in either process cannot take the other down.
///
/// The helper quits by itself when Vorssaint goes away, quit or crash alike,
/// so nothing here has to run at termination. A helper that exits on
/// its own is started again, at most `maximumRestarts` times a minute, so a
/// macOS that refuses it cannot make it spin.
final class FullscreenGuardProcess {
    static let shared = FullscreenGuardProcess()

    private static let maximumRestarts = 3
    private static let restartWindow: TimeInterval = 60

    private var process: Process?
    /// The arguments the running helper was started with; a change restarts it.
    private var runningArguments: [String] = []
    private var restarts: [Date] = []

    private init() {}

    private var helperURL: URL {
        Bundle.main.bundleURL.appendingPathComponent("Contents/MacOS/\(FullscreenGuardSupport.executableName)")
    }

    /// Whether the guard should run: the Spaces order feature is installed and
    /// the guard's switch is on.
    static var isWanted: Bool {
        AppFeature.spacesOrder.isAvailable
            && UserDefaults.standard.bool(forKey: DefaultsKey.fullscreenGuardEnabled)
    }

    /// Starts, restarts or stops the helper to match the settings. Main thread.
    func syncWithPreferences() {
        dispatchPrecondition(condition: .onQueue(.main))
        guard Self.isWanted else { stop(); return }
        let arguments = FullscreenGuardSupport.arguments(
            guardPointerDisplay: UserDefaults.standard.bool(forKey: DefaultsKey.fullscreenGuardPointerDisplay),
            missionControlSelection: UserDefaults.standard.bool(forKey: DefaultsKey.fullscreenGuardMissionControl))
        if let process, process.isRunning, arguments == runningArguments { return }
        stop()
        start(arguments: arguments)
    }

    func stop() {
        guard let process else { return }
        self.process = nil
        process.terminationHandler = nil
        if process.isRunning { process.terminate() }
    }

    /// A fresh log in ~/Library/Logs/Vorssaint for the helper's start-up line and errors.
    private static func logHandle() -> FileHandle? {
        let folder = FileManager.default.homeDirectoryForCurrentUser
            .appendingPathComponent("Library/Logs/Vorssaint", isDirectory: true)
        try? FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        let url = folder.appendingPathComponent(FullscreenGuardSupport.logName)
        guard FileManager.default.createFile(atPath: url.path, contents: nil) else { return nil }
        return try? FileHandle(forWritingTo: url)
    }

    private func start(arguments: [String]) {
        guard FileManager.default.isExecutableFile(atPath: helperURL.path) else { return }
        let process = Process()
        process.executableURL = helperURL
        process.arguments = arguments
        process.standardOutput = FileHandle.nullDevice
        process.standardError = Self.logHandle() ?? FileHandle.nullDevice
        process.terminationHandler = { [weak self] ended in
            DispatchQueue.main.async { self?.helperEnded(ended) }
        }
        do {
            try process.run()
        } catch {
            return
        }
        self.process = process
        runningArguments = arguments
    }

    /// The helper exited without being asked to: start it again unless it
    /// keeps failing.
    private func helperEnded(_ ended: Process) {
        guard ended === process else { return }
        process = nil
        let now = Date()
        restarts = restarts.filter { now.timeIntervalSince($0) < Self.restartWindow }
        guard restarts.count < Self.maximumRestarts else { return }
        restarts.append(now)
        syncWithPreferences()
    }
}
