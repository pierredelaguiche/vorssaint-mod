// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vorssaint
//
// The trackpad swipe between Spaces, made in software. The Dock ends it by the
// speed of the fling: with no distance travelled and a very fast one it goes
// to the next Space at once, where the Move-a-Space shortcut slides for about
// 0.6 s. It is still the Dock's own switch, so in Mission Control the outline,
// the preview and the screen agree.
//
// The event fields and the macOS 27 payload come from InstantSpaceSwitcher
// (https://github.com/jurplel/InstantSpaceSwitcher), under the MIT License:
//
//   Copyright (c) 2026 jurplel
//
//   Permission is hereby granted, free of charge, to any person obtaining a
//   copy of this software and associated documentation files (the "Software"),
//   to deal in the Software without restriction, including without limitation
//   the rights to use, copy, modify, merge, publish, distribute, sublicense,
//   and/or sell copies of the Software, and to permit persons to whom the
//   Software is furnished to do so, subject to the following conditions:
//
//   The above copyright notice and this permission notice shall be included in
//   all copies or substantial portions of the Software.
//
//   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
//   FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
//   DEALINGS IN THE SOFTWARE.
#include "fsg.h"
#include <CoreGraphics/CoreGraphics.h>
#include <mach/mach_time.h>
#include <string.h>

enum { PHASE_BEGAN = 1, PHASE_CHANGED = 2, PHASE_ENDED = 4 };
enum { EVENT_GESTURE = 29, EVENT_DOCK_CONTROL = 30 };       // private CGEvent types
enum { HID_VELOCITY = 9, HID_DOCK_SWIPE = 23 };             // IOHIDEventType
enum { MOTION_HORIZONTAL = 1, FLAVOR_DOCK = 3 };
enum { FIELD_TYPE = 55, FIELD_HID_TYPE = 110, FIELD_MOTION = 123, FIELD_PROGRESS = 124, FIELD_POSITION_X = 125,
       FIELD_VELOCITY_X = 129, FIELD_PHASE = 132, FIELD_PHASE_ALIAS = 134, FIELD_ZOOM_Y = 138, FIELD_SENT = 169,
       FIELD_HID_PAYLOAD = 4205 };

#define PROGRESS 0.000016    // the least a 16.16 number holds: nothing left to animate
#define POSITION 0.1
#define FLING 9999.0

#pragma pack(push, 1)
struct hid_base { uint32_t size, type, options; uint8_t depth, reserved[3]; };
/// What macOS 27 reads the swipe from, appended to the serialized event.
struct hid_payload {
    struct { uint64_t timestamp, sender; uint32_t options, attribute_length, event_count; } header;
    struct { struct hid_base base; int32_t x, y, z; uint32_t mask; uint16_t motion, flavor; int32_t progress; } swipe;
    struct { struct hid_base base; int32_t x, y, z; } velocity;   // only as it ends
};
#pragma pack(pop)
_Static_assert(sizeof(struct hid_payload) == 28 + 40 + 28, "unexpected IOHID layout");

static int32_t fixed1616(double v) {
    int32_t f = (int32_t)(v * 65536.0);
    return f || v == 0 ? f : v > 0 ? 1 : -1;
}

static CGEventRef with_payload(CGEventRef e, int phase, double sign) {
    struct hid_payload p;
    memset(&p, 0, sizeof p);
    bool ended = phase == PHASE_ENDED;
    size_t len = ended ? sizeof p : offsetof(struct hid_payload, velocity);
    uint64_t t = CGEventGetTimestamp(e);
    p.header.timestamp = t ? t : mach_absolute_time();
    p.header.event_count = ended ? 2 : 1;
    p.swipe.base.size = sizeof p.swipe;
    p.swipe.base.type = HID_DOCK_SWIPE;
    p.swipe.base.options = (uint32_t)phase << 24;
    p.swipe.x = fixed1616(POSITION);
    p.swipe.motion = MOTION_HORIZONTAL;
    p.swipe.flavor = FLAVOR_DOCK;
    p.swipe.progress = fixed1616(sign * PROGRESS);
    p.velocity.base.size = sizeof p.velocity;
    p.velocity.base.type = HID_VELOCITY;
    p.velocity.base.depth = 1;
    p.velocity.x = fixed1616(sign * FLING);

    CFDataRef data = CGEventCreateData(NULL, e);
    if (!data) return NULL;
    static const UInt8 version2[4] = {0, 0, 0, 2};
    CGEventRef out = NULL;
    if (CFDataGetLength(data) >= 4 && memcmp(CFDataGetBytePtr(data), version2, 4) == 0) {
        // Size and field number, big-endian, then the payload.
        UInt8 tag[4] = {(UInt8)(len >> 8), (UInt8)len, FIELD_HID_PAYLOAD >> 8, FIELD_HID_PAYLOAD & 0xFF};
        CFMutableDataRef m = CFDataCreateMutableCopy(NULL, 0, data);
        if (m) {
            CFDataAppendBytes(m, tag, sizeof tag);
            CFDataAppendBytes(m, (const UInt8 *)&p, (CFIndex)len);
            out = CGEventCreateFromData(NULL, m);
            CFRelease(m);
        }
    }
    CFRelease(data);
    return out;
}

static CGEventRef dock_swipe(int phase, double sign) {
    CGEventRef e = CGEventCreate(NULL);
    if (!e) return NULL;
    CGEventSetIntegerValueField(e, FIELD_TYPE, EVENT_DOCK_CONTROL);
    CGEventSetIntegerValueField(e, FIELD_HID_TYPE, HID_DOCK_SWIPE);
    CGEventSetIntegerValueField(e, FIELD_PHASE, phase);
    CGEventSetIntegerValueField(e, FIELD_PHASE_ALIAS, phase);
    CGEventSetIntegerValueField(e, FIELD_MOTION, MOTION_HORIZONTAL);
    CGEventSetDoubleValueField(e, FIELD_PROGRESS, sign * PROGRESS);
    CGEventSetDoubleValueField(e, FIELD_ZOOM_Y, 3.0);
    CGEventSetDoubleValueField(e, FIELD_SENT, (double)mach_absolute_time());
    CGEventSetDoubleValueField(e, FIELD_POSITION_X, POSITION);
    if (phase == PHASE_ENDED) CGEventSetDoubleValueField(e, FIELD_VELOCITY_X, sign * FLING);
    CGEventRef out = with_payload(e, phase, sign);
    CFRelease(e);
    return out;
}

/// The Dock reads the direction through the natural scrolling setting.
static double sign_for(int steps) {
    CFPreferencesAppSynchronize(kCFPreferencesAnyApplication);
    Boolean set = false;
    Boolean natural = CFPreferencesGetAppBooleanValue(CFSTR("com.apple.swipescrolldirection"),
                                                      kCFPreferencesAnyApplication, &set);
    double sign = steps > 0 ? -1 : 1;
    return !set || natural ? sign : -sign;
}

bool fsg_sls_swipe_spaces(int steps) {
    if (__builtin_available(macOS 27, *)) {} else return false;   // earlier systems take another format
    // Began, changed and ended: Mission Control ignores a swipe without the
    // middle one. All are made before any is sent, so none is left half done.
    static const int phases[3] = {PHASE_BEGAN, PHASE_CHANGED, PHASE_ENDED};
    double sign = sign_for(steps);
    CGEventRef swipe[3] = {0}, companion = CGEventCreate(NULL);   // the Dock wants a gesture event with each
    bool ok = companion != NULL;
    if (ok) CGEventSetIntegerValueField(companion, FIELD_TYPE, EVENT_GESTURE);
    for (int i = 0; i < 3; i++) ok &= (swipe[i] = dock_swipe(phases[i], sign)) != NULL;
    for (int n = steps < 0 ? -steps : steps; ok && n > 0; n--)
        for (int i = 0; i < 3; i++) {
            CGEventPost(kCGSessionEventTap, swipe[i]);
            CGEventPost(kCGSessionEventTap, companion);
        }
    for (int i = 0; i < 3; i++) if (swipe[i]) CFRelease(swipe[i]);
    if (companion) CFRelease(companion);
    return ok;
}
