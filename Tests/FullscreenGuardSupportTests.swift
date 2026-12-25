// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 zig~zag mod contributors

import Foundation

/// The Swift side of the full-screen guard: how settings become the helper's
/// arguments, and that every language has its Settings text. The guard's
/// logic itself is tested in C (Tests/FullscreenGuardCore/run.sh).
enum FullscreenGuardSupportTests {
    static func run(_ suite: TestSuite) {
        suite.expect(FullscreenGuardSupport.arguments(guardPointerDisplay: false) == [],
                     "the display under the pointer is left alone by default")
        suite.expect(FullscreenGuardSupport.arguments(guardPointerDisplay: true) == ["-P"],
                     "guarding the pointer's display passes -P")
        suite.expect(FullscreenGuardSupport.arguments(guardPointerDisplay: false, missionControlSelection: true) == ["-M"],
                     "keeping full screen selected in Mission Control passes -M")
        suite.expect(FullscreenGuardSupport.arguments(guardPointerDisplay: true, missionControlSelection: true) == ["-P", "-M"],
                     "both options pass both flags")
        suite.expect(FullscreenGuardSupport.executableName == "VorssaintFullscreenGuard",
                     "the helper's name matches build.sh")
        for language in AppLanguage.allCases {
            let text = FeatureStrings.fullscreenGuard(language)
            let all: [String] = [text.enable, text.enableHint, text.pointerDisplay, text.pointerDisplayHint,
                                 text.missionControl, text.missionControlHint]
            suite.expect(!all.contains(where: { $0.isEmpty }),
                         "full-screen guard text is complete in \(language.rawValue)")
        }
    }
}
