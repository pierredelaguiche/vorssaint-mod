// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vorssaint
//
// Event → model → decision → verified restore. Runs on the thread whose run
// loop services the WindowServer connection: in the helper, an otherwise idle
// main thread, so nothing delays a notification.
#include "fsg.h"
#include <CoreGraphics/CoreGraphics.h>
#include <stdio.h>
#include <string.h>

static struct fsg_model g_model;
static struct fsg_overlay g_overlay;
static const uint32_t *g_events;
static uint8_t g_n_events;

/// Rebuilds from a full read, keeping per-display history. `fresh` clears
/// the breakers: used when displays are reconfigured.
static void reload(bool fresh) {
    struct fsg_display_read reads[FSG_MAX_DISPLAYS];
    uint8_t n = fsg_sls_read(reads, FSG_MAX_DISPLAYS);
    if (n == 0) return;
    fsg_model_load(&g_model, reads, n);
    if (fresh) for (uint8_t i = 0; i < g_model.n; i++) g_model.d[i].tripped = false;
}

/// Brings the model up to date after an event. Each display whose Space list
/// is unchanged takes only its new current Space, which keeps the
/// full-screen history; a changed list rebuilds.
static void refresh(void) {
    struct fsg_display_read reads[FSG_MAX_DISPLAYS];
    uint8_t n = fsg_sls_read(reads, FSG_MAX_DISPLAYS);
    if (n == 0) return;
    bool same = n == g_model.n;
    for (uint8_t i = 0; same && i < n; i++) {
        const struct fsg_display *d = &g_model.d[i];
        same = strcmp(d->uuid, reads[i].uuid) == 0 && d->n_spaces == reads[i].n_spaces &&
               d->fullscreen_mask == reads[i].fullscreen_mask &&
               memcmp(d->spaces, reads[i].spaces, sizeof(uint64_t) * d->n_spaces) == 0;
    }
    if (!same) { fsg_model_load(&g_model, reads, n); return; }
    for (uint8_t i = 0; i < n; i++)
        if (!fsg_model_apply_current(&g_model, i, reads[i].current)) { reload(false); return; }
}

/// The restore path, rare by design, so it can afford one more full read:
/// the WindowServer must still show `r->from` on that display, and `r->to`
/// must still be a full-screen Space there.
static bool verified(const struct fsg_restore *r) {
    struct fsg_display_read reads[FSG_MAX_DISPLAYS];
    uint8_t n = fsg_sls_read(reads, FSG_MAX_DISPLAYS);
    for (uint8_t i = 0; i < n; i++) {
        if (strcmp(reads[i].uuid, g_model.d[r->display].uuid) != 0) continue;
        if (reads[i].current != r->from) return false;
        for (uint8_t s = 0; s < reads[i].n_spaces; s++)
            if (reads[i].spaces[s] == r->to) return (reads[i].fullscreen_mask >> s) & 1;
        return false;
    }
    return false;
}

/// Set by events that change the Space list. Cleared by the rebuild the next
/// decision does first, so frequent layout events cost nothing on their own.
static bool g_stale;
static bool g_verbose;
static bool g_respect_pointer = true;

void fsg_engine_set_verbose(bool on) { g_verbose = on; }

/// Verbose lines carry the wall-clock time, so they line up with what the
/// user saw.
#define VLOG(...) do { if (g_verbose) { \
    fprintf(stderr, "%.3f ", CFAbsoluteTimeGetCurrent() + kCFAbsoluteTimeIntervalSince1970); \
    fprintf(stderr, __VA_ARGS__); fflush(stderr); } } while (0)
void fsg_engine_set_respect_pointer(bool on) { g_respect_pointer = on; }

/// The display the guard leaves to the user. -1 reads as "pointer elsewhere":
/// with the setting off, every display is guarded.
static int users_display(void) { return g_respect_pointer ? fsg_sls_pointer_display(&g_model) : -1; }

static void decide_and_restore(uint8_t display, int pointer) {
    struct fsg_display *d = &g_model.d[display];
    if (pointer == (int)display) {
        // The user left full screen here on purpose: never undo that later.
        if (!fsg_is_fullscreen(d, d->current) && d->last_fullscreen) {
            d->last_fullscreen = 0;
            VLOG("fsg: %s left full screen under the pointer: left alone\n", d->uuid);
        }
        return;
    }
    uint64_t now = fsg_now_ns();
    struct fsg_restore r;
    if (!fsg_decide(&g_model, display, pointer, now, &r)) return;
    if (!verified(&r)) {
        VLOG("fsg: skip display %s: WindowServer no longer matches\n", d->uuid);
        return;
    }

    bool ok = fsg_sls_set_current(d->uuid, r.from, r.to);
    if (ok) fsg_note_restore(&g_model, display, now);
    VLOG("fsg: restore display %s %llu -> %llu %s (decide+verify+restore %.3f ms)%s\n",
                d->uuid, (unsigned long long)r.from, (unsigned long long)r.to,
                ok ? "ok" : "FAILED", (double)(fsg_now_ns() - now) / 1e6,
                d->tripped ? " [breaker tripped]" : "");
}

// ---- Mission Control ----------------------------------------------------
// While it is open every full-screen display shows its desktop; that is
// Mission Control's, and the guard leaves it. The one moment a switch back is
// both safe and drawn is the user's click: the choice is made, and the Dock
// has not yet drawn the close. A switch made after the close is accepted by
// the WindowServer but not drawn, and the Dock pulls the display out again on
// its next animation (measured 2026-12-15). So the guard acts at the click,
// and only then: on every other display that was in full screen before.

static void put_others_back(int leave, const char *why) {
    VLOG("fsg: %s: putting other displays back\n", why);
    refresh();
    g_stale = false;
    for (uint8_t i = 0; i < g_model.n; i++) decide_and_restore(i, leave);
}

// ---- Keeping full screen selected in Mission Control (-M) ---------------
// Mission Control moves each full-screen display to its desktop, and its
// outline follows. The guard steps the selection back with the Dock's own
// shortcut, which acts on the display under the pointer: at once there, and on
// any other display as the pointer enters it. The Dock then draws the
// selection and makes the switch itself, so outline, preview and screen agree.
// A display the pointer never visits goes back at the close, as without -M.

/// Its window can come a moment after the first desktop shows.
#define MC_APPEAR_NS 1000000000ull
/// The Dock follows a key press in about 0.6 s (measured 2026-12-24); past
/// this it ignored it.
#define MC_FOLLOW_NS 2000000000ull

/// A swipe not followed by now was ignored: longer than the Dock's slide, so
/// keys never add to a swipe still under way.
#define MC_SWIPE_NS 800000000ull

static bool g_mc_wanted;   // the setting
static bool g_no_swipe;    // the Dock ignored one: keys from here on

/// One opening of Mission Control. Cleared as a whole when it opens and closes.
static struct {
    bool keys;             // the setting is on, and the shortcuts can be pressed
    bool seen;             // its window was on screen
    bool clicked;          // the user clicked
    int clicked_display;   // the display it was on
    struct {
        uint64_t selected; // the desktop Mission Control selected, 0 if none
        uint64_t expect;   // the Space the Dock was asked to go back to, 0 if none
        uint64_t asked_ns; // when, or when it last moved closer
        bool swiped;       // asked with a swipe, which the Dock may ignore
        bool stepped;      // stepped back once: what follows is the user's choice
    } d[FSG_MAX_DISPLAYS];
} g_mc;

bool fsg_engine_set_mission_control_select(bool on) {
    g_mc_wanted = on;
    return !on || fsg_sls_space_keys_load();
}

static bool mc_visible(void) {
    bool up = fsg_sls_mission_control_visible();
    g_mc.seen |= up;
    return up;
}

static void step_selection(int display, int steps) {
    g_mc.d[display].swiped = !g_no_swipe && fsg_sls_swipe_spaces(steps);
    if (!g_mc.d[display].swiped) fsg_sls_press_space_keys(steps);
    g_mc.d[display].asked_ns = fsg_now_ns();
}

static void reselect(int display, const char *why) {
    if (!g_mc.keys || !g_overlay.open || display < 0 || display >= g_model.n) return;
    // A click made the choice; in a drag, the keys would act on what is dragged.
    if (g_mc.clicked || fsg_sls_mouse_down()) return;
    struct fsg_display *d = &g_model.d[display];
    uint64_t from = g_mc.d[display].selected, to = d->last_fullscreen;
    int steps = from && to ? fsg_space_steps(d, from, to) : 0;
    if (!steps) return;
    // Posted after Mission Control closed, the shortcut would switch a
    // display for real: check it is still on screen right before.
    if (!mc_visible()) return;   // not up yet: the poll asks again
    step_selection(display, steps);
    g_mc.d[display].selected = 0;
    g_mc.d[display].stepped = true;
    g_mc.d[display].expect = to;
    VLOG("fsg: %s: %s selection %llu -> %llu (%d %s)\n", why, d->uuid, (unsigned long long)from,
         (unsigned long long)to, steps < 0 ? -steps : steps, g_mc.d[display].swiped ? "swipes" : "key presses");
}

/// The Dock ignored the swipe: press the keys instead, now and from here on.
static void retry_with_keys(int display) {
    if (display < 0 || display >= g_model.n || !g_mc.d[display].swiped || !g_mc.d[display].expect) return;
    if (fsg_now_ns() - g_mc.d[display].asked_ns < MC_SWIPE_NS || g_mc.clicked || fsg_sls_mouse_down()) return;
    refresh();   // it may have switched without a word
    const struct fsg_display *d = &g_model.d[display];
    int steps = fsg_space_steps(d, d->current, g_mc.d[display].expect);
    if (!steps) { g_mc.d[display].expect = 0; return; }
    if (!mc_visible()) return;
    g_no_swipe = true;
    step_selection(display, steps);
    VLOG("fsg: %s ignored the swipe: keys from here on\n", d->uuid);
}

/// Whether `display` going from `prev` to `space` is the Dock carrying out the
/// guard's key presses, perhaps past the Spaces in between.
static bool dock_followed(int display, uint64_t prev, uint64_t space) {
    uint64_t to = g_mc.d[display].expect, now = fsg_now_ns();
    if (!g_overlay.open || !to) return false;
    const struct fsg_display *d = &g_model.d[display];
    int before = fsg_space_steps(d, prev, to), left = fsg_space_steps(d, space, to);
    bool closer = left > 0 ? before > left : before < left;
    if (now - g_mc.d[display].asked_ns >= MC_FOLLOW_NS || (space != to && !closer)) {
        g_mc.d[display].expect = 0;   // not the guard's doing: the user's
        return false;
    }
    if (space == to) g_mc.d[display].expect = 0;
    g_mc.d[display].asked_ns = now;
    return true;
}

static void on_pointer_enter(void) {
    if (g_overlay.open) reselect(fsg_sls_pointer_display(&g_model), "pointer entered");
}

static void mc_poll(void);
static void overlay_changed(bool was_open) {
    if (g_overlay.open == was_open) return;
    memset(&g_mc, 0, sizeof g_mc);
    // Read at each opening: the shortcuts and the permission can change while
    // the guard runs.
    if (g_overlay.open && g_mc_wanted && !(g_mc.keys = fsg_sls_space_keys_load()))
        VLOG("fsg: selection not kept: shortcuts off, or keys may not be posted\n");
    fsg_sls_click_watch(g_overlay.open);
    fsg_sls_poll(g_overlay.open ? mc_poll : NULL);
    VLOG("fsg: Mission Control %s\n", g_overlay.open ? "open: waiting for the click" : "over");
}

/// Brings `g_overlay` in line with Mission Control's window. With every display
/// back on full screen (as -M leaves them) it closes without a Space event;
/// taken for open, the next opening then read as a closing, and the guard
/// switched displays under it (measured 2026-12-24). Presses no keys: it also
/// runs at a click and as a closing begins.
static void mc_check(void) {
    if (!g_overlay.open) return;
    uint64_t now = fsg_now_ns();
    if (mc_visible()) {
        g_overlay.opened_ns = now;   // seen up: not a missed close, however long it stays
        return;
    }
    bool seen = g_mc.seen;
    if (!seen && now - g_overlay.opened_ns < MC_APPEAR_NS) return;
    fsg_overlay_close(&g_overlay);
    g_overlay.closed_now = false;
    overlay_changed(true);
    // It never came: another transition, such as an app going full screen,
    // pulled the displays out.
    if (!seen) put_others_back(users_display(), "not Mission Control");
}

static void mc_poll(void) {
    mc_check();
    if (!g_overlay.open) return;
    int pointer = fsg_sls_pointer_display(&g_model);
    reselect(pointer, "Mission Control is up");
    retry_with_keys(pointer);
}

/// A click (press and release in place) while Mission Control is open: the
/// display under it keeps what the user picked, whatever the settings; every
/// other display goes back.
static void on_click(void) {
    mc_check();   // it may have closed without a word: then this click is not one in it
    if (!g_overlay.open) return;
    g_mc.clicked = true;
    g_mc.clicked_display = fsg_sls_pointer_display(&g_model);
    put_others_back(g_mc.clicked_display, "click in Mission Control");
}

void fsg_engine_on_event(uint32_t event, void *data, size_t len, void *ctx) {
    (void)ctx;
    uint64_t space = 0;
    switch (fsg_event_decode(event, data, len, &space)) {
    case FSG_IGNORE:
        return;
    case FSG_STALE:
        g_stale = true;
        // Clicking an app window ends Mission Control with a layout event as
        // its window goes: no closing animation to wait for.
        if (event == FSG_EV_SPACES_CHANGED && !g_overlay.closing && !g_overlay.n_transient) mc_check();
        return;
    case FSG_CREATED:
        // A Space in no display's list is a transition (Mission Control,
        // its closing, a full-screen animation). Rare: a full read is fine.
        refresh();
        g_stale = false;
        mc_check();   // closed unnoticed: this is an opening, not its closing
        if (fsg_display_of_space(&g_model, space) < 0) {
            bool was_closing = g_overlay.closing;
            fsg_overlay_created(&g_overlay, space, fsg_now_ns());
            VLOG("fsg: transition Space %llu\n", (unsigned long long)space);
            // A closing animation starts with the click; a keyboard close
            // has none. Either way this is the last moment to act.
            if (g_overlay.closing && !was_closing) put_others_back(users_display(), "Mission Control closing");
        }
        return;
    case FSG_DESTROYED:
        g_stale = true;
        if (fsg_overlay_destroyed(&g_overlay, space)) overlay_changed(true);
        return;
    case FSG_SHOWN:
        break;
    }
    // Hot path: one array lookup and write. A rebuild only when the Space
    // list changed since the last decision, or the Space is not known.
    // `prev` is read before any refresh: a refresh already takes the new
    // current Space, and the switch itself is what Mission Control shows by.
    int display = fsg_display_of_space(&g_model, space);
    uint64_t prev = display >= 0 ? g_model.d[display].current : 0;
    if (g_stale) { refresh(); g_stale = false; display = fsg_display_of_space(&g_model, space); }
    if (display < 0 || !fsg_model_apply_current(&g_model, (uint8_t)display, space)) {
        refresh();
        display = fsg_display_of_space(&g_model, space);
        if (display < 0) return;
    }
    if (dock_followed(display, prev, space)) {   // Mission Control stays open
        VLOG("fsg: %s shows %llu (was %llu): the Dock followed the selection\n", g_model.d[display].uuid,
             (unsigned long long)space, (unsigned long long)prev);
        return;
    }
    bool was_open = g_overlay.open;
    bool free_to_act = fsg_overlay_shown(&g_overlay, &g_model, (uint8_t)display, prev, fsg_now_ns());
    if (g_overlay.closed_now && was_open && !g_mc.clicked && mc_visible()) {
        // A display back on full screen, yet it is still up: the user moved
        // the selection by keyboard or swipe.
        g_overlay.open = true;
        free_to_act = false;
    }
    g_overlay.closed_now = false;
    VLOG("fsg: %s shows %llu (was %llu)%s\n", g_model.d[display].uuid, (unsigned long long)space,
         (unsigned long long)prev, free_to_act ? "" : ", held");
    overlay_changed(was_open);
    if (g_overlay.open && g_mc_wanted && fsg_is_fullscreen(&g_model.d[display], prev) &&
        !fsg_is_fullscreen(&g_model.d[display], space)) {
        int pointer = fsg_sls_pointer_display(&g_model);
        if (g_mc.d[display].stepped || g_mc.clicked) {
            // The guard stepped it back already, or the user clicked: this
            // desktop is the user's choice, now and later. A click counts for
            // the display it was on, wherever the pointer went since.
            if (display == (g_mc.clicked ? g_mc.clicked_display : pointer)) g_model.d[display].last_fullscreen = 0;
        } else {
            // Mission Control moved this display to its desktop.
            g_mc.d[display].selected = space;
            if (pointer == display) reselect(display, "under the pointer");
        }
    }
    if (free_to_act) decide_and_restore((uint8_t)display, users_display());
}

void fsg_engine_rebuild(void) {
    reload(true);
    // A display change ends any transition: start clean rather than wait.
    bool was_open = g_overlay.open;
    memset(&g_overlay, 0, sizeof g_overlay);
    overlay_changed(was_open);
}

static void on_display_change(CGDirectDisplayID id, CGDisplayChangeSummaryFlags flags, void *ctx) {
    (void)id; (void)ctx;
    if (flags & kCGDisplayBeginConfigurationFlag) return;
    fsg_engine_rebuild();
}

bool fsg_engine_start_with(const uint32_t *events, uint8_t n_events) {
    if (!fsg_sls_load()) return false;
    g_events = events; g_n_events = n_events;
    reload(true);
    if (g_model.n == 0) return false;
    bool any = false;
    for (uint8_t i = 0; i < g_n_events; i++) any |= fsg_sls_register(g_events[i], fsg_engine_on_event, NULL);
    CGDisplayRegisterReconfigurationCallback(on_display_change, NULL);
    fsg_sls_on_pointer_display_change(on_pointer_enter);
    if (!fsg_sls_click_tap(on_click)) VLOG("fsg: no click listener: app-window clicks in Mission Control are not guarded\n");
    return any && fsg_sls_attach_run_loop();
}
