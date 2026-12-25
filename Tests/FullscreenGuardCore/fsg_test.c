// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vorssaint
//
// Pure tests of the full-screen guard's model and decision rule. No
// WindowServer calls. Run: Tests/FullscreenGuardCore/run.sh
#include "fsg.h"
#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

enum { DESK = 4, FS = 1831, MAC = 1844, YAM = 1850, SEC = 1000000000 };

/// Dell: desktop 4 + full-screen 1831; MacBook: 1844; Yam: 1850.
static void setup(struct fsg_model *m, uint64_t dell_current) {
    struct fsg_display_read r[3];
    memset(r, 0, sizeof r);
    strcpy(r[0].uuid, "Main"); r[0].spaces[0] = DESK; r[0].spaces[1] = FS; r[0].n_spaces = 2;
    r[0].fullscreen_mask = 0x2; r[0].current = dell_current;
    strcpy(r[1].uuid, "37D8832A"); r[1].spaces[0] = MAC; r[1].n_spaces = 1; r[1].current = MAC;
    strcpy(r[2].uuid, "A630BDFC"); r[2].spaces[0] = YAM; r[2].n_spaces = 1; r[2].current = YAM;
    memset(m, 0, sizeof *m);
    fsg_model_load(m, r, 3);
}

static void pulled_out_while_working_elsewhere_restores(void) {
    struct fsg_model m; setup(&m, FS);
    CHECK(fsg_model_apply_current(&m, 0, DESK));
    struct fsg_restore r;
    CHECK(fsg_decide(&m, 0, 2, 10ull * SEC, &r));
    CHECK(r.display == 0 && r.from == DESK && r.to == FS);
}

static void user_leaving_full_screen_on_same_display_is_left_alone(void) {
    struct fsg_model m; setup(&m, FS);
    fsg_model_apply_current(&m, 0, DESK);
    struct fsg_restore r;
    CHECK(!fsg_decide(&m, 0, 0, 10ull * SEC, &r));
}

static void unknown_pointer_display_still_restores(void) {
    struct fsg_model m; setup(&m, FS);
    fsg_model_apply_current(&m, 0, DESK);
    struct fsg_restore r;
    CHECK(fsg_decide(&m, 0, -1, 10ull * SEC, &r));
}

static void desktop_to_desktop_does_nothing(void) {
    struct fsg_model m; setup(&m, DESK);
    struct fsg_restore r;
    CHECK(!fsg_decide(&m, 0, 2, 10ull * SEC, &r));
}

static void full_screen_app_gone_does_nothing(void) {
    struct fsg_model m; setup(&m, FS);
    fsg_model_apply_current(&m, 0, DESK);
    // The app left full screen: its Space disappears from the next read.
    struct fsg_display_read r[1]; memset(r, 0, sizeof r);
    strcpy(r[0].uuid, "Main"); r[0].spaces[0] = DESK; r[0].n_spaces = 1; r[0].current = DESK;
    fsg_model_load(&m, r, 1);
    struct fsg_restore out;
    CHECK(!fsg_decide(&m, 0, 2, 10ull * SEC, &out));
}

static void returning_to_full_screen_clears_history(void) {
    struct fsg_model m; setup(&m, FS);
    fsg_model_apply_current(&m, 0, DESK);
    fsg_model_apply_current(&m, 0, FS);
    struct fsg_restore r;
    CHECK(m.d[0].last_fullscreen == 0);
    CHECK(!fsg_decide(&m, 0, 2, 10ull * SEC, &r));
}

static void unknown_space_asks_for_rebuild(void) {
    struct fsg_model m; setup(&m, FS);
    CHECK(!fsg_model_apply_current(&m, 0, 9999));
    CHECK(!fsg_model_apply_current(&m, 7, DESK));
}

static void cooldown_blocks_a_second_restore_within_one_second(void) {
    struct fsg_model m; setup(&m, FS);
    struct fsg_restore r;
    fsg_model_apply_current(&m, 0, DESK);
    CHECK(fsg_decide(&m, 0, 2, 10ull * SEC, &r));
    fsg_note_restore(&m, 0, 10ull * SEC);
    CHECK(m.d[0].current == FS);
    fsg_model_apply_current(&m, 0, DESK);
    CHECK(!fsg_decide(&m, 0, 2, 10ull * SEC + SEC / 2, &r));
    CHECK(fsg_decide(&m, 0, 2, 12ull * SEC, &r));
}

static void restore_at(struct fsg_model *m, uint64_t t, bool expect) {
    struct fsg_restore r;
    fsg_model_apply_current(m, 0, DESK);
    bool decided = fsg_decide(m, 0, 2, t, &r);
    CHECK(decided == expect);
    if (decided) fsg_note_restore(m, 0, t);
}

static void repeated_ordinary_use_never_trips(void) {
    struct fsg_model m; setup(&m, FS);
    for (int i = 0; i < 20; i++) restore_at(&m, (10ull + 2 * i) * SEC, true);   // every 2 s
    CHECK(!m.d[0].tripped);
}

static void a_fight_trips_the_breaker_then_it_resets(void) {
    struct fsg_model m; setup(&m, FS);
    const uint64_t ms = SEC / 1000;
    restore_at(&m, 10000 * ms, true);
    restore_at(&m, 11100 * ms, true);
    restore_at(&m, 12200 * ms, true);
    CHECK(!m.d[0].tripped);
    restore_at(&m, 13300 * ms, true);        // 4th within 5 s: trips
    CHECK(m.d[0].tripped);
    restore_at(&m, 20000 * ms, false);       // paused
    restore_at(&m, 43400 * ms, true);        // 30 s later: guarding again
    CHECK(!m.d[0].tripped);
}

static void reload_keeps_history_and_breaker(void) {
    struct fsg_model m; setup(&m, FS);
    fsg_model_apply_current(&m, 0, DESK);
    m.d[0].tripped = true;
    struct fsg_display_read r[1]; memset(r, 0, sizeof r);
    strcpy(r[0].uuid, "Main"); r[0].spaces[0] = DESK; r[0].spaces[1] = FS; r[0].n_spaces = 2;
    r[0].fullscreen_mask = 0x2; r[0].current = DESK;
    uint32_t gen = m.generation;
    fsg_model_load(&m, r, 1);
    CHECK(m.generation == gen + 1);
    CHECK(m.d[0].last_fullscreen == FS);
    CHECK(m.d[0].tripped);
}

static uint64_t decode_hex(const char *hex, uint32_t event, enum fsg_action *action) {
    unsigned char buf[12];
    for (int i = 0; i < 12; i++) { unsigned v; sscanf(hex + 2 * i, "%2x", &v); buf[i] = (unsigned char)v; }
    uint64_t space = 0;
    *action = fsg_event_decode(event, buf, sizeof buf, &space);
    return space;
}

/// Payloads captured from the WindowServer on 2026-12-15.
static void decodes_captured_payloads(void) {
    enum fsg_action a;
    CHECK(decode_hex("040000000000000001aaaaaa", FSG_EV_SPACE_VISIBILITY, &a) == DESK && a == FSG_SHOWN);
    decode_hex("270700000000000000aaaaaa", FSG_EV_SPACE_VISIBILITY, &a);
    CHECK(a == FSG_IGNORE);                                   // 1831 hidden
    CHECK(decode_hex("270700000000000001aaaaaa", FSG_EV_SPACE_VISIBILITY, &a) == FS && a == FSG_SHOWN);
    CHECK(decode_hex("760700000000000000aaaaaa", FSG_EV_SPACE_DESTROYED, &a) == 1910 && a == FSG_DESTROYED);
    CHECK(decode_hex("e40700000000000000aaaaaa", FSG_EV_SPACE_CREATED, &a) == 2020 && a == FSG_CREATED);
    uint64_t space;
    CHECK(fsg_event_decode(FSG_EV_SPACE_CREATED, NULL, 0, &space) == FSG_STALE);     // malformed
    CHECK(fsg_event_decode(FSG_EV_SPACES_CHANGED, NULL, 0, &space) == FSG_STALE);
    CHECK(fsg_event_decode(FSG_EV_SPACE_VISIBILITY, NULL, 0, &space) == FSG_STALE);   // malformed
    CHECK(fsg_event_decode(1325, NULL, 0, &space) == FSG_IGNORE);
}

/// The captured sequence: Dell shows desktop 4 while full screen 1831 hides,
/// with the pointer on the Yam display.
static void replayed_sequence_restores_dell(void) {
    struct fsg_model m; setup(&m, FS);
    enum fsg_action a;
    uint64_t shown = decode_hex("040000000000000001aaaaaa", FSG_EV_SPACE_VISIBILITY, &a);
    int display = fsg_display_of_space(&m, shown);
    CHECK(display == 0);
    CHECK(fsg_model_apply_current(&m, (uint8_t)display, shown));
    struct fsg_restore r;
    CHECK(fsg_decide(&m, 0, 2, 10ull * SEC, &r) && r.to == FS && r.from == DESK);
    CHECK(fsg_display_of_space(&m, 4242) == -1);
}

// ---- Mission Control, replayed from the 2026-12-15 recordings --------------

enum { BUILTIN_DESK = 1844, BUILTIN_FS = 1958, SMALL_DESK = 1974, SMALL_FS = 1954,
       T1 = 2028, T2 = 2029, T3 = 2030, T4 = 2031 };

/// Dell on its desktop, the built-in and the small display in full screen.
static void setup_three(struct fsg_model *m) {
    struct fsg_display_read r[3];
    memset(r, 0, sizeof r);
    strcpy(r[0].uuid, "B3170482"); r[0].spaces[0] = DESK; r[0].spaces[1] = FS; r[0].n_spaces = 2;
    r[0].fullscreen_mask = 0x2; r[0].current = DESK;
    strcpy(r[1].uuid, "37D8832A"); r[1].spaces[0] = BUILTIN_DESK; r[1].spaces[1] = BUILTIN_FS;
    r[1].n_spaces = 2; r[1].fullscreen_mask = 0x2; r[1].current = BUILTIN_FS;
    strcpy(r[2].uuid, "A630BDFC"); r[2].spaces[0] = SMALL_DESK; r[2].spaces[1] = SMALL_FS;
    r[2].n_spaces = 2; r[2].fullscreen_mask = 0x2; r[2].current = SMALL_FS;
    memset(m, 0, sizeof *m);
    fsg_model_load(m, r, 3);
}

/// What the engine does with a "shown" event: apply it, then ask the overlay.
static bool shown(struct fsg_overlay *o, struct fsg_model *m, uint64_t space, uint64_t t) {
    int d = fsg_display_of_space(m, space);
    uint64_t prev = m->d[d].current;
    fsg_model_apply_current(m, (uint8_t)d, space);
    return fsg_overlay_shown(o, m, (uint8_t)d, prev, t);
}

static void mission_control_opening_is_left_alone(void) {
    struct fsg_model m; setup_three(&m);
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    fsg_overlay_created(&o, T1, 9ull * SEC); fsg_overlay_created(&o, T2, 9ull * SEC);   // opening animation
    CHECK(!shown(&o, &m, BUILTIN_DESK, 10ull * SEC));             // its desktops: not the bug
    CHECK(!shown(&o, &m, SMALL_DESK, 10ull * SEC));
    CHECK(o.open);
    CHECK(!fsg_overlay_destroyed(&o, T1));
    CHECK(!fsg_overlay_destroyed(&o, T2));                        // opened, still up
    CHECK(o.open);
    fsg_overlay_created(&o, T3, 11ull * SEC); fsg_overlay_created(&o, T4, 11ull * SEC);   // closing animation
    CHECK(!shown(&o, &m, BUILTIN_FS, 11ull * SEC));               // macOS brings them back
    CHECK(!shown(&o, &m, SMALL_FS, 11ull * SEC));
    CHECK(!fsg_overlay_destroyed(&o, T3));
    CHECK(fsg_overlay_destroyed(&o, T4));                         // closed: settle now
    CHECK(!o.open && fsg_model_settled(&m));
    struct fsg_restore r;
    for (uint8_t i = 0; i < 3; i++) CHECK(!fsg_decide(&m, i, 0, 12ull * SEC, &r));
}

static void display_left_on_its_desktop_after_mission_control_goes_back(void) {
    struct fsg_model m; setup_three(&m);
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    fsg_overlay_created(&o, T1, 9ull * SEC); fsg_overlay_created(&o, T2, 9ull * SEC);
    shown(&o, &m, BUILTIN_DESK, 10ull * SEC);
    shown(&o, &m, SMALL_DESK, 10ull * SEC);
    fsg_overlay_destroyed(&o, T1); fsg_overlay_destroyed(&o, T2);
    fsg_overlay_created(&o, T3, 11ull * SEC); fsg_overlay_created(&o, T4, 11ull * SEC);
    shown(&o, &m, SMALL_FS, 11ull * SEC);                         // only the small one returns
    fsg_overlay_destroyed(&o, T3);
    CHECK(fsg_overlay_destroyed(&o, T4));
    struct fsg_restore r;
    // The pointer is on the Dell: the built-in goes back.
    CHECK(fsg_decide(&m, 1, 0, 12ull * SEC, &r) && r.from == BUILTIN_DESK && r.to == BUILTIN_FS);
    CHECK(!fsg_decide(&m, 2, 0, 12ull * SEC, &r));
}

static void click_during_the_opening_animation_closes_at_the_first_return(void) {
    struct fsg_model m; setup_three(&m);
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    fsg_overlay_created(&o, T1, 9ull * SEC); fsg_overlay_created(&o, T2, 9ull * SEC);
    shown(&o, &m, BUILTIN_DESK, 10ull * SEC);
    shown(&o, &m, SMALL_DESK, 10ull * SEC);
    fsg_overlay_destroyed(&o, T1); fsg_overlay_destroyed(&o, T2);
    shown(&o, &m, BUILTIN_FS, 10ull * SEC + SEC / 2);            // a display back: over
    CHECK(!o.open && o.closed_now);
    o.closed_now = false;
    CHECK(shown(&o, &m, SMALL_FS, 10ull * SEC + SEC / 2));        // the rest is ordinary
    CHECK(!o.closed_now);
}

static void ordinary_switch_without_transition_acts(void) {
    struct fsg_model m; setup_three(&m);
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    CHECK(shown(&o, &m, BUILTIN_DESK, 10ull * SEC));
    CHECK(!o.open);
}

static void a_missed_close_is_forgotten(void) {
    struct fsg_model m; setup_three(&m);
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    fsg_overlay_created(&o, T1, 9ull * SEC);
    shown(&o, &m, BUILTIN_DESK, 10ull * SEC);
    fsg_overlay_destroyed(&o, T1);
    CHECK(o.open);
    CHECK(!shown(&o, &m, SMALL_DESK, 30ull * SEC));
    CHECK(shown(&o, &m, SMALL_FS, 10ull * SEC + FSG_OVERLAY_MAX_NS));
    CHECK(!o.open);
}

static void a_real_space_does_not_open_anything(void) {
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    CHECK(!fsg_overlay_destroyed(&o, DESK));
    CHECK(o.n_transient == 0 && !o.open);
}

/// The regression: a real Space (a new full-screen app) announced before it
/// joined a display's list was taken for a transition and held the guard off
/// for good.
static void a_real_space_announced_early_never_blocks(void) {
    struct fsg_model m; setup_three(&m);
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    fsg_overlay_created(&o, 2091, 5ull * SEC);        // not in any list yet
    CHECK(o.n_transient == 1);
    // Seconds later, an ordinary pull-out: the guard must act.
    CHECK(shown(&o, &m, BUILTIN_DESK, 20ull * SEC));
    CHECK(!o.open && o.n_transient == 0);
    // And once the Space joins a list it is dropped at once.
    struct fsg_display_read r[1]; memset(r, 0, sizeof r);
    strcpy(r[0].uuid, "X"); r[0].spaces[0] = 2091; r[0].n_spaces = 1; r[0].current = 2091;
    struct fsg_model m2; memset(&m2, 0, sizeof m2); fsg_model_load(&m2, r, 1);
    fsg_overlay_created(&o, 2091, 21ull * SEC);
    fsg_overlay_prune(&o, &m2, 21ull * SEC);
    CHECK(o.n_transient == 0);
}

/// Recorded 2026-12-15: a click on an app window on the Dell. No closing
/// animation; the laptop comes back by itself, the iPad stays on its desktop.
static void clicking_an_app_window_closes_when_a_display_comes_back(void) {
    struct fsg_model m; setup_three(&m);
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    fsg_overlay_created(&o, T1, 9ull * SEC); fsg_overlay_created(&o, T2, 9ull * SEC);
    shown(&o, &m, BUILTIN_DESK, 10ull * SEC);
    shown(&o, &m, SMALL_DESK, 10ull * SEC);
    fsg_overlay_destroyed(&o, T1); fsg_overlay_destroyed(&o, T2);
    CHECK(o.open && !o.closed_now);
    shown(&o, &m, BUILTIN_FS, 16ull * SEC);                       // the laptop returns
    CHECK(!o.open && o.closed_now);
    struct fsg_restore r;
    CHECK(fsg_decide(&m, 2, 0, 16ull * SEC, &r) && r.from == SMALL_DESK && r.to == SMALL_FS);
    CHECK(!fsg_decide(&m, 1, 0, 16ull * SEC, &r));
}

static void the_dock_overlay_going_closes(void) {
    struct fsg_overlay o; memset(&o, 0, sizeof o);
    fsg_overlay_close(&o);
    CHECK(!o.closed_now);                                         // nothing was open
    o.open = true;
    fsg_overlay_close(&o);
    CHECK(!o.open && o.closed_now);
}

/// Mission Control's selection is stepped with the Move-a-Space shortcut, one
/// press per Space between the desktop it selected and the full-screen Space.
static void steps_follow_the_display_order(void) {
    struct fsg_display_read r;
    memset(&r, 0, sizeof r);
    strcpy(r.uuid, "B3170482");
    r.spaces[0] = 41; r.spaces[1] = 5; r.spaces[2] = 25; r.spaces[3] = 501;   // the Dell, 2026-12-17
    r.n_spaces = 4; r.fullscreen_mask = 0xd; r.current = 5;
    struct fsg_model m;
    memset(&m, 0, sizeof m);
    fsg_model_load(&m, &r, 1);
    CHECK(fsg_space_steps(&m.d[0], 5, 501) == 2);
    CHECK(fsg_space_steps(&m.d[0], 5, 41) == -1);
    CHECK(fsg_space_steps(&m.d[0], 5, 5) == 0);
    CHECK(fsg_space_steps(&m.d[0], 5, 9999) == 0);   // not on this display: never press
    CHECK(fsg_space_steps(&m.d[0], 9999, 501) == 0);
}

int main(void) {
    steps_follow_the_display_order();
    clicking_an_app_window_closes_when_a_display_comes_back();
    the_dock_overlay_going_closes();
    a_real_space_announced_early_never_blocks();
    mission_control_opening_is_left_alone();
    display_left_on_its_desktop_after_mission_control_goes_back();
    click_during_the_opening_animation_closes_at_the_first_return();
    ordinary_switch_without_transition_acts();
    a_missed_close_is_forgotten();
    a_real_space_does_not_open_anything();
    decodes_captured_payloads();
    replayed_sequence_restores_dell();
    pulled_out_while_working_elsewhere_restores();
    user_leaving_full_screen_on_same_display_is_left_alone();
    unknown_pointer_display_still_restores();
    desktop_to_desktop_does_nothing();
    full_screen_app_gone_does_nothing();
    returning_to_full_screen_clears_history();
    unknown_space_asks_for_rebuild();
    cooldown_blocks_a_second_restore_within_one_second();
    repeated_ordinary_use_never_trips();
    a_fight_trips_the_breaker_then_it_resets();
    reload_keeps_history_and_breaker();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
