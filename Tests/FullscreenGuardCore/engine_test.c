// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vorssaint
//
// The engine against a scripted WindowServer (the fsg_sls_* functions below
// stand in for sls.c). Run: Tests/FullscreenGuardCore/run.sh
#include "fsg.h"
#include <CoreGraphics/CoreGraphics.h>
#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

enum { DESK_A = 5, MID_A = 708, FS_A = 817, DESK_B = 40, FS_B = 41 };

static struct fsg_display_read server[2];
static bool swipes_work;
static int pointer, swipes, presses, switches, steps_asked;
static bool up, button_down, keys_ok = true;
static uint64_t now_ns;
static void (*poll_cb)(void);
static void (*click_cb)(void);
static void (*enter_cb)(void);

bool fsg_sls_load(void) { return true; }
uint8_t fsg_sls_read(struct fsg_display_read *out, uint8_t cap) { (void)cap; memcpy(out, server, sizeof server); return 2; }
bool fsg_sls_set_current(const char *u, uint64_t from, uint64_t to) {
    (void)from; switches++;
    for (int i = 0; i < 2; i++) if (!strcmp(server[i].uuid, u)) server[i].current = to;
    return true;
}
bool fsg_sls_click_tap(void (*cb)(void)) { click_cb = cb; return true; }
void fsg_sls_on_pointer_display_change(void (*cb)(void)) { enter_cb = cb; }
void fsg_sls_click_watch(bool on) { (void)on; }
bool fsg_sls_space_keys_load(void) { return keys_ok; }
bool fsg_sls_mouse_down(void) { return button_down; }
void fsg_sls_press_space_keys(int steps) { presses++; steps_asked = steps; }
bool fsg_sls_swipe_spaces(int steps) { if (!swipes_work) return false; swipes++; steps_asked = steps; return true; }
bool fsg_sls_mission_control_visible(void) { return up; }
void fsg_sls_poll(void (*cb)(void)) { poll_cb = cb; }
int fsg_sls_pointer_display(const struct fsg_model *m) { (void)m; return pointer; }
bool fsg_sls_register(uint32_t e, void (*cb)(uint32_t, void *, size_t, void *), void *c) { (void)e; (void)cb; (void)c; return true; }
uint64_t fsg_now_ns(void) { return now_ns; }
bool fsg_sls_attach_run_loop(void) { return true; }

static void send(uint32_t event, uint64_t space) {
    unsigned char p[12] = {0};
    memcpy(p, &space, 8);
    p[8] = 1;
    now_ns += 10000000;
    fsg_engine_on_event(event, event == FSG_EV_SPACES_CHANGED ? NULL : p, event == FSG_EV_SPACES_CHANGED ? 0 : 12, NULL);
}
static void show(int d, uint64_t space) { server[d].current = space; send(FSG_EV_SPACE_VISIBILITY, space); }
static void tick(void) { now_ns += 100000000; if (poll_cb) poll_cb(); }

static void reset(uint64_t b_current) {
    memset(server, 0, sizeof server);
    strcpy(server[0].uuid, "A"); server[0].n_spaces = 3; server[0].fullscreen_mask = 0x6;
    server[0].spaces[0] = DESK_A; server[0].spaces[1] = MID_A; server[0].spaces[2] = FS_A; server[0].current = FS_A;
    strcpy(server[1].uuid, "B"); server[1].n_spaces = 2; server[1].fullscreen_mask = 0x2;
    server[1].spaces[0] = DESK_B; server[1].spaces[1] = FS_B; server[1].current = b_current;
    now_ns += 100000000000ull;
    pointer = 0; up = false; button_down = false; keys_ok = true;
    fsg_engine_set_respect_pointer(true);
    static const uint32_t none[1];
    fsg_engine_start_with(none, 0);
    fsg_engine_rebuild();
    // A clean history: every display shown on full screen where it is.
    fsg_engine_set_mission_control_select(true);
    presses = switches = 0;
}

/// Recorded 2026-12-24: opening, and the selection the guard steps back.
static void open_mission_control(uint64_t t, bool b_too) {
    send(FSG_EV_SPACE_CREATED, t);
    up = true;
    show(0, DESK_A);
    if (b_too) show(1, DESK_B);
    send(FSG_EV_SPACE_DESTROYED, t);
}

static void a_silent_close_is_noticed_and_the_next_opening_works(void) {
    reset(FS_B);
    for (int round = 1; round <= 3; round++) {
        open_mission_control(900 + (uint64_t)round, true);
        CHECK(presses == 2 * round - 1 && steps_asked == 2);
        show(0, FS_A);                                  // the Dock follows the keys
        pointer = 1; enter_cb();
        CHECK(presses == 2 * round && steps_asked == 1);   // the second display too
        show(1, FS_B);
        tick();
        CHECK(poll_cb != NULL);                         // still open
        send(FSG_EV_SPACES_CHANGED, 0);                 // closing: the window is still up
        up = false;
        tick();
        CHECK(poll_cb == NULL);                         // closed, and nothing runs any more
        pointer = 0;
    }
    CHECK(switches == 0);                               // never behind the Dock's back
}

static void an_opening_before_the_poll_is_not_a_closing(void) {
    reset(FS_B);
    open_mission_control(910, true);
    show(0, FS_A); pointer = 1; enter_cb(); show(1, FS_B);
    tick(); up = false; pointer = 0;                    // closed; no tick yet
    open_mission_control(911, true);
    CHECK(presses == 3 && switches == 0);
    CHECK(poll_cb != NULL);
}

static void a_desktop_picked_in_mission_control_stays(void) {
    reset(DESK_B);
    open_mission_control(920, false);
    show(0, FS_A);
    tick();
    show(0, DESK_A);                                    // the user selects the desktop
    CHECK(presses == 1);
    tick();
    CHECK(presses == 1);
    up = false; tick();
    pointer = 1;
    show(1, FS_B); show(1, DESK_B);                     // later, working elsewhere
    CHECK(switches == 0);
}

static void spaces_in_between_do_not_end_it(void) {
    reset(FS_B);
    open_mission_control(930, true);
    show(0, MID_A);
    CHECK(poll_cb != NULL);
    show(0, FS_A);
    pointer = 1; enter_cb();
    CHECK(presses == 2 && switches == 0);
}

static void a_late_window_is_waited_for(void) {
    reset(DESK_B);
    send(FSG_EV_SPACE_CREATED, 940);
    show(0, DESK_A);                                    // no window yet: no keys
    CHECK(presses == 0);
    tick();
    CHECK(presses == 0 && poll_cb != NULL);
    up = true; tick();
    CHECK(presses == 1);
}

static void a_pull_out_with_no_mission_control_is_put_back(void) {
    reset(FS_B);
    pointer = 1;
    show(0, DESK_A);
    CHECK(switches == 1 && server[0].current == FS_A);
}

static void a_click_after_a_silent_close_does_nothing(void) {
    reset(DESK_B);
    open_mission_control(950, false);
    show(0, FS_A); tick();
    up = false;
    click_cb();
    CHECK(poll_cb == NULL && switches == 0);
}

/// Dragging a window onto another display: a key press would move it along.
static void no_keys_during_a_drag(void) {
    reset(FS_B);
    open_mission_control(960, true);
    show(0, FS_A);
    button_down = true; pointer = 1;
    tick(); tick();
    CHECK(presses == 1);
    button_down = false; tick();
    CHECK(presses == 2);
}

/// The click is the user's choice: keys sent after it would change it.
static void no_keys_at_or_after_a_click(void) {
    reset(FS_B);
    open_mission_control(970, true);
    show(0, FS_A);
    pointer = 1; click_cb();
    CHECK(presses == 1);
    tick();
    CHECK(presses == 1);
}

static void no_keys_as_it_closes(void) {
    reset(DESK_B);
    send(FSG_EV_SPACE_CREATED, 980);
    show(0, DESK_A);
    send(FSG_EV_SPACE_DESTROYED, 980);
    up = true;
    send(FSG_EV_SPACE_CREATED, 981);                    // the closing animation
    CHECK(presses == 0);
}

static void a_click_belongs_to_the_display_it_was_on(void) {
    reset(DESK_B);
    open_mission_control(990, false);
    show(0, FS_A);
    click_cb(); pointer = 1;                            // the pointer leaves before the switch
    show(0, DESK_A);
    up = false; tick();
    show(0, DESK_A);
    CHECK(switches == 0);
}

/// The Dock ignored the keys: later switches are the user's.
static void keys_the_dock_ignored_are_forgotten(void) {
    reset(DESK_B);
    open_mission_control(1000, false);
    CHECK(presses == 1);
    for (int i = 0; i < 30; i++) tick();
    show(0, MID_A); show(0, DESK_A);
    pointer = 1; click_cb();
    CHECK(switches == 0);
}

/// Another transition (an app going full screen) pulled the display out.
static void a_transition_that_is_not_mission_control_is_put_back(void) {
    reset(DESK_B);
    pointer = 1;
    send(FSG_EV_SPACE_CREATED, 1010);
    show(0, DESK_A);
    send(FSG_EV_SPACE_DESTROYED, 1010);
    for (int i = 0; i < 12; i++) tick();
    CHECK(switches == 1 && server[0].current == FS_A && presses == 0 && poll_cb == NULL);
}

static void shortcuts_and_permission_are_read_at_each_opening(void) {
    reset(DESK_B);
    keys_ok = false;
    fsg_engine_set_mission_control_select(true);        // as at launch, before Accessibility is granted
    keys_ok = true;
    open_mission_control(1020, false);
    CHECK(presses == 1);
    show(0, FS_A); up = false; tick();
    keys_ok = false;                                    // the user switched them off
    open_mission_control(1021, false);
    CHECK(presses == 1);
}

static void the_clicked_display_is_left_alone_even_when_guarded(void) {
    reset(FS_B);
    fsg_engine_set_mission_control_select(false);
    fsg_engine_set_respect_pointer(false);
    open_mission_control(1030, true);
    click_cb();
    CHECK(server[0].current == DESK_A && server[1].current == FS_B && switches == 1);
}

/// Runs last: once the Dock ignored a swipe, the guard keeps to the keys.
static void a_swipe_is_used_until_the_dock_ignores_one(void) {
    swipes_work = true;
    reset(DESK_B); swipes = 0;
    open_mission_control(1040, false);
    CHECK(swipes == 1 && presses == 0 && steps_asked == 2);
    show(0, MID_A); show(0, FS_A);
    for (int i = 0; i < 12; i++) tick();
    CHECK(swipes == 1 && presses == 0);                 // followed: nothing more
    up = false; tick();
    open_mission_control(1041, false);
    CHECK(swipes == 2 && presses == 0);
    for (int i = 0; i < 6; i++) tick();
    CHECK(presses == 0);                                // it may still be sliding
    server[0].current = MID_A;                          // one of the two steps landed, unannounced
    for (int i = 0; i < 6; i++) tick();
    CHECK(swipes == 2 && presses == 1 && steps_asked == 1);
    show(0, FS_A); up = false; tick();
    open_mission_control(1042, false);
    CHECK(swipes == 2 && presses == 2);
    CHECK(switches == 0);
    swipes_work = false;
}

int main(void) {
    no_keys_during_a_drag();
    no_keys_at_or_after_a_click();
    no_keys_as_it_closes();
    a_click_belongs_to_the_display_it_was_on();
    keys_the_dock_ignored_are_forgotten();
    a_transition_that_is_not_mission_control_is_put_back();
    shortcuts_and_permission_are_read_at_each_opening();
    the_clicked_display_is_left_alone_even_when_guarded();
    a_silent_close_is_noticed_and_the_next_opening_works();
    an_opening_before_the_poll_is_not_a_closing();
    a_desktop_picked_in_mission_control_stays();
    spaces_in_between_do_not_end_it();
    a_late_window_is_waited_for();
    a_pull_out_with_no_mission_control_is_put_back();
    a_click_after_a_silent_close_does_nothing();
    a_swipe_is_used_until_the_dock_ignores_one();
    printf("engine: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
