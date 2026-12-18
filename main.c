#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static CFMachPortRef g_tap;

static CGEventRef callback(CGEventTapProxy proxy, CGEventType type,
                           CGEventRef event, void *userInfo)
{
    (void)proxy;
    (void)userInfo;

    if (type == kCGEventTapDisabledByTimeout ||
        type == kCGEventTapDisabledByUserInput) {
        if (g_tap != NULL) {
            CGEventTapEnable(g_tap, true);
        }
        return event;
    }

    if (event == NULL || type != kCGEventScrollWheel) {
        return event;
    }

    int64_t continuous =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventIsContinuous);
    if (continuous != 0) {
        return event;
    }

    int64_t delta_y =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventDeltaAxis1);
    int64_t delta_x =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventDeltaAxis2);
    int64_t point_y =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis1);
    int64_t point_x =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis2);
    double fixed_y =
        CGEventGetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis1);
    double fixed_x =
        CGEventGetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis2);

    CGEventSetIntegerValueField(event, kCGScrollWheelEventDeltaAxis1, -delta_y);
    CGEventSetIntegerValueField(event, kCGScrollWheelEventDeltaAxis2, -delta_x);
    CGEventSetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis1,
                                -point_y);
    CGEventSetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis2,
                                -point_x);
    CGEventSetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis1,
                               -fixed_y);
    CGEventSetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis2,
                               -fixed_x);

    return event;
}

static void noop_timer(CFRunLoopTimerRef timer, void *info)
{
    (void)timer;
    (void)info;
}

int main(int argc, char **argv)
{
    const bool benchmark = argc == 2 && strcmp(argv[1], "--benchmark") == 0;
    if (argc > 1 && !benchmark) {
        fprintf(stderr,
                "Usage: scrollshift\n"
                "       scrollshift --benchmark\n"
                "Run as a background launch agent. Requires Accessibility.\n");
        return 2;
    }

    if (benchmark) {
        CFRunLoopTimerContext context = {0};
        CFRunLoopTimerRef timer = CFRunLoopTimerCreate(
            kCFAllocatorDefault, 0.0, 3600.0, 0, 0, noop_timer, &context);
        if (timer == NULL) {
            fprintf(stderr, "scrollshift: could not create benchmark timer.\n");
            return 1;
        }
        CFRunLoopAddTimer(CFRunLoopGetCurrent(), timer, kCFRunLoopCommonModes);
        CFRunLoopRun();
        CFRunLoopRemoveTimer(CFRunLoopGetCurrent(), timer,
                             kCFRunLoopCommonModes);
        CFRelease(timer);
        return 0;
    }

    g_tap = CGEventTapCreate(kCGSessionEventTap, kCGTailAppendEventTap,
                             kCGEventTapOptionDefault,
                             CGEventMaskBit(kCGEventScrollWheel), callback, NULL);
    if (g_tap == NULL) {
        fprintf(stderr,
                "scrollshift: could not create event tap.\n"
                "Grant the running executable Accessibility permission, then try again.\n");
        return 1;
    }

    CFRunLoopSourceRef source =
        CFMachPortCreateRunLoopSource(kCFAllocatorDefault, g_tap, 0);
    if (source == NULL) {
        CFMachPortInvalidate(g_tap);
        CFRelease(g_tap);
        g_tap = NULL;
        fprintf(stderr, "scrollshift: could not create run loop source.\n");
        return 1;
    }

    CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
    CGEventTapEnable(g_tap, true);
    CFRunLoopRun();

    CFRunLoopRemoveSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
    CFRelease(source);
    CFMachPortInvalidate(g_tap);
    CFRelease(g_tap);
    g_tap = NULL;
    return 0;
}
