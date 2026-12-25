// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vorssaint
//
// VorssaintFullscreenGuard: the guard's own small process. Vorssaint starts
// it when the setting is on and stops it when it is off. Its main thread
// does nothing but wait for WindowServer notifications, so none is delayed,
// and a fault here never takes Vorssaint down.
//
// Usage: VorssaintFullscreenGuard [-v] [-P] [-M] [event-id ...]
//   -v  log each decision to stderr (for diagnosis; Vorssaint does not pass it)
//   -P  guard every display, including the one under the pointer
//   -M  in Mission Control, keep each display's full-screen Space selected
//       (needs the Move-a-Space shortcuts on, and permission to post keys)
//   --selftest  exit 0 when the WindowServer functions it needs exist
#include "fsg.h"
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

// The WindowServer events the guard listens to (see fsg.h); arguments
// override them for measurements.
static uint32_t default_events[] = {
    FSG_EV_SPACE_VISIBILITY, FSG_EV_SPACE_CREATED, FSG_EV_SPACE_DESTROYED, FSG_EV_SPACES_CHANGED,
};
static uint8_t n_default_events = sizeof default_events / sizeof default_events[0];

static void quit(void *ctx) { (void)ctx; exit(0); }

int main(int argc, char **argv) {
    // Build check: every private function the guard needs still exists.
    if (argc == 2 && argv[1][0] == '-' && argv[1][1] == '-') return fsg_sls_load() ? 0 : 1;
    uint32_t events[64];
    uint8_t n = 0;
    bool want_select = false;
    for (int i = 1; i < argc && n < 64; i++) {
        if (argv[i][0] == '-') {
            if (argv[i][1] == 'v') fsg_engine_set_verbose(true);
            else if (argv[i][1] == 'P') fsg_engine_set_respect_pointer(false);
            else if (argv[i][1] == 'M') want_select = true;
            continue;
        }
        events[n++] = (uint32_t)strtoul(argv[i], NULL, 10);
    }
    if (n == 0) for (uint8_t i = 0; i < n_default_events; i++) events[n++] = default_events[i];
    if (n == 0) { fprintf(stderr, "fullscreen-guard: no events configured\n"); return 2; }
    if (!fsg_engine_start_with(events, n)) { fprintf(stderr, "fullscreen-guard: cannot start\n"); return 1; }
    if (want_select && !fsg_engine_set_mission_control_select(true))
        fprintf(stderr, "fullscreen-guard: Mission Control selection off: needs the Move left/right a space "
                        "shortcuts on and Accessibility for Vorssaint\n");
    fprintf(stderr, "fullscreen-guard: running, %u events\n", n);
    // Quit with the app that started us, so the guard never outlives Vorssaint.
    pid_t parent = getppid();
    if (parent > 1) {
        dispatch_source_t watch = dispatch_source_create(DISPATCH_SOURCE_TYPE_PROC, (uintptr_t)parent,
                                                         DISPATCH_PROC_EXIT, dispatch_get_main_queue());
        dispatch_source_set_event_handler_f(watch, quit);
        dispatch_resume(watch);
        if (getppid() != parent) exit(0);   // parent died before the watch was armed
    }
    CFRunLoopRun();
    return 0;
}
