#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

static const char *const kServiceLabel = "com.scrollshift.lite";
static const char *const kLockFileName = "scrollshiftlite.lock";

static CFMachPortRef g_event_tap;
static int g_lock_fd = -1;

static CGEventRef scroll_callback(CGEventTapProxy proxy, CGEventType type,
                                  CGEventRef event, void *user_info)
{
    (void)proxy;
    (void)user_info;

    if (type == kCGEventTapDisabledByTimeout ||
        type == kCGEventTapDisabledByUserInput) {
        if (g_event_tap != NULL) {
            CGEventTapEnable(g_event_tap, true);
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
    CGEventSetIntegerValueField(event,
                                kCGScrollWheelEventPointDeltaAxis1,
                                -point_y);
    CGEventSetIntegerValueField(event,
                                kCGScrollWheelEventPointDeltaAxis2,
                                -point_x);
    CGEventSetDoubleValueField(event,
                               kCGScrollWheelEventFixedPtDeltaAxis1,
                               -fixed_y);
    CGEventSetDoubleValueField(event,
                               kCGScrollWheelEventFixedPtDeltaAxis2,
                               -fixed_x);
    return event;
}

static int acquire_lock(void)
{
    char lock_path[4096];
    const char *home = getenv("HOME");
    if (home == NULL) {
        return -1;
    }

    snprintf(lock_path,
             sizeof(lock_path),
             "%s/Library/Application Support/ScrollShiftLite",
             home);
    if (mkdir(lock_path, 0755) < 0 && errno != EEXIST) {
        return -1;
    }
    strlcat(lock_path, "/", sizeof(lock_path));
    strlcat(lock_path, kLockFileName, sizeof(lock_path));

    g_lock_fd = open(lock_path, O_RDWR | O_CREAT, 0600);
    if (g_lock_fd < 0) {
        return -1;
    }

    if (flock(g_lock_fd, LOCK_EX | LOCK_NB) < 0) {
        close(g_lock_fd);
        g_lock_fd = -1;
        return -1;
    }
    return 0;
}

static void release_lock(void)
{
    if (g_lock_fd >= 0) {
        flock(g_lock_fd, LOCK_UN);
        close(g_lock_fd);
        g_lock_fd = -1;
    }
}

static Boolean is_trusted(Boolean prompt)
{
    CFDictionaryRef options = NULL;
    if (prompt) {
        CFIndex capacity = 1;
        const void *keys[] = {kAXTrustedCheckOptionPrompt};
        const void *values[] = {kCFBooleanTrue};
        options = CFDictionaryCreate(kCFAllocatorDefault,
                                     keys,
                                     values,
                                     capacity,
                                     &kCFTypeDictionaryKeyCallBacks,
                                     &kCFTypeDictionaryValueCallBacks);
    }

    Boolean trusted = AXIsProcessTrustedWithOptions(options);
    if (options != NULL) {
        CFRelease(options);
    }
    return trusted;
}

static int run_command(const char *path, const char *const argv[])
{
    pid_t pid;
    int status;

    if (posix_spawn(&pid, path, NULL, NULL, (char *const *)argv, environ) != 0) {
        return -1;
    }

    do {
        if (waitpid(pid, &status, 0) < 0) {
            return -1;
        }
    } while (!WIFEXITED(status) && !WIFSIGNALED(status));

    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static int write_launch_agent(const char *executable_path)
{
    char plist_path[4096];
    const char *home = getenv("HOME");
    if (home == NULL) {
        return -1;
    }

    snprintf(plist_path, sizeof(plist_path),
             "%s/Library/LaunchAgents/%s.plist", home, kServiceLabel);

    char agents_dir[4096];
    snprintf(agents_dir, sizeof(agents_dir),
             "%s/Library/LaunchAgents", home);
    if (mkdir(agents_dir, 0755) < 0 && errno != EEXIST) {
        return -1;
    }

    CFStringRef path_ref =
        CFStringCreateWithCString(kCFAllocatorDefault,
                                  executable_path,
                                  kCFStringEncodingUTF8);
    if (path_ref == NULL) {
        return -1;
    }

    CFStringRef agent_ref = CFSTR("--agent");
    const void *arguments_values[] = {path_ref, agent_ref};
    CFArrayRef arguments = CFArrayCreate(kCFAllocatorDefault,
                                          arguments_values,
                                          2,
                                          &kCFTypeArrayCallBacks);
    if (arguments == NULL) {
        CFRelease(path_ref);
        return -1;
    }

    CFStringRef label_ref =
        CFStringCreateWithCString(kCFAllocatorDefault,
                                  kServiceLabel,
                                  kCFStringEncodingUTF8);
    if (label_ref == NULL) {
        CFRelease(arguments);
        CFRelease(path_ref);
        return -1;
    }

    CFStringRef crashed_key = CFSTR("Crashed");
    const void *keep_alive_keys[] = {crashed_key};
    const void *keep_alive_values[] = {kCFBooleanTrue};
    CFDictionaryRef keep_alive =
        CFDictionaryCreate(kCFAllocatorDefault,
                           keep_alive_keys,
                           keep_alive_values,
                           1,
                           &kCFTypeDictionaryKeyCallBacks,
                           &kCFTypeDictionaryValueCallBacks);
    if (keep_alive == NULL) {
        CFRelease(label_ref);
        CFRelease(arguments);
        CFRelease(path_ref);
        return -1;
    }

    const void *keys[] = {
        CFSTR("Label"),
        CFSTR("ProgramArguments"),
        CFSTR("RunAtLoad"),
        CFSTR("KeepAlive"),
        CFSTR("ProcessType"),
    };
    const void *values[] = {
        label_ref,
        arguments,
        kCFBooleanTrue,
        keep_alive,
        CFSTR("Background"),
    };

    CFDictionaryRef plist =
        CFDictionaryCreate(kCFAllocatorDefault,
                            keys,
                            values,
                            5,
                            &kCFTypeDictionaryKeyCallBacks,
                            &kCFTypeDictionaryValueCallBacks);
    if (plist == NULL) {
        CFRelease(keep_alive);
        CFRelease(label_ref);
        CFRelease(arguments);
        CFRelease(path_ref);
        return -1;
    }

    CFDataRef xml_data =
        CFPropertyListCreateData(kCFAllocatorDefault,
                                 plist,
                                 kCFPropertyListXMLFormat_v1_0,
                                 0,
                                 NULL);
    if (xml_data == NULL) {
        CFRelease(plist);
        CFRelease(keep_alive);
        CFRelease(label_ref);
        CFRelease(arguments);
        CFRelease(path_ref);
        return -1;
    }

    int fd = open(plist_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        CFRelease(xml_data);
        CFRelease(plist);
        CFRelease(keep_alive);
        CFRelease(label_ref);
        CFRelease(arguments);
        CFRelease(path_ref);
        return -1;
    }

    const UInt8 *bytes = CFDataGetBytePtr(xml_data);
    CFIndex length = CFDataGetLength(xml_data);
    ssize_t written = 0;
    while (written < length) {
        ssize_t result = write(fd, bytes + written, (size_t)(length - written));
        if (result <= 0) {
            close(fd);
            CFRelease(xml_data);
            CFRelease(plist);
            CFRelease(keep_alive);
            CFRelease(label_ref);
            CFRelease(arguments);
            CFRelease(path_ref);
            return -1;
        }
        written += result;
    }
    close(fd);

    CFRelease(xml_data);
    CFRelease(plist);
    CFRelease(keep_alive);
    CFRelease(label_ref);
    CFRelease(arguments);
    CFRelease(path_ref);

    char target[512];
    snprintf(target, sizeof(target), "gui/%d/%s", getuid(), kServiceLabel);
    const char *const bootout_argv[] = {"/bin/launchctl", "bootout", target, NULL};
    run_command(bootout_argv[0], bootout_argv);

    char domain[32];
    snprintf(domain, sizeof(domain), "gui/%d", getuid());
    const char *const bootstrap_argv[] = {
        "/bin/launchctl", "bootstrap", domain, plist_path, NULL};
    run_command(bootstrap_argv[0], bootstrap_argv);

    return 0;
}

static int create_event_tap(void)
{
    g_event_tap = CGEventTapCreate(kCGSessionEventTap,
                                   kCGTailAppendEventTap,
                                   kCGEventTapOptionDefault,
                                   CGEventMaskBit(kCGEventScrollWheel),
                                   scroll_callback,
                                   NULL);
    if (g_event_tap == NULL) {
        return -1;
    }

    CFRunLoopSourceRef source =
        CFMachPortCreateRunLoopSource(kCFAllocatorDefault, g_event_tap, 0);
    if (source == NULL) {
        CFMachPortInvalidate(g_event_tap);
        CFRelease(g_event_tap);
        g_event_tap = NULL;
        return -1;
    }

    CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
    CGEventTapEnable(g_event_tap, true);
    CFRelease(source);
    return 0;
}

static int install_agent_from_bundle(void)
{
    CFBundleRef bundle = CFBundleGetMainBundle();
    if (bundle == NULL) {
        return -1;
    }

    CFURLRef executable_url = CFBundleCopyExecutableURL(bundle);
    if (executable_url == NULL) {
        return -1;
    }

    CFStringRef executable_string =
        CFURLCopyFileSystemPath(executable_url, kCFURLPOSIXPathStyle);
    if (executable_string == NULL) {
        CFRelease(executable_url);
        return -1;
    }

    char executable_path[4096];
    if (!CFStringGetCString(executable_string,
                            executable_path,
                            sizeof(executable_path),
                            kCFStringEncodingUTF8)) {
        CFRelease(executable_string);
        CFRelease(executable_url);
        return -1;
    }

    int result = write_launch_agent(executable_path);
    CFRelease(executable_string);
    CFRelease(executable_url);
    return result;
}

static void permission_timer(CFRunLoopTimerRef timer, void *info)
{
    (void)info;

    if (is_trusted(false)) {
        CFRunLoopRemoveTimer(CFRunLoopGetCurrent(), timer, kCFRunLoopCommonModes);
        CFRelease(timer);
        if (install_agent_from_bundle() < 0 || create_event_tap() < 0) {
            release_lock();
            exit(1);
        }
    }
}

int main(int argc, char **argv)
{
    if (acquire_lock() < 0) {
        return 0;
    }

    Boolean is_agent = (argc == 2 && strcmp(argv[1], "--agent") == 0);
    if (is_agent) {
        if (!is_trusted(false)) {
            release_lock();
            return 1;
        }
        if (create_event_tap() < 0) {
            release_lock();
            return 1;
        }
        CFRunLoopRun();
        release_lock();
        return 0;
    }

    if (!is_trusted(true)) {
        CFRunLoopTimerContext context = {0};
        CFRunLoopTimerRef timer =
            CFRunLoopTimerCreate(kCFAllocatorDefault,
                                 0.0,
                                 1.0,
                                 0,
                                 0,
                                 permission_timer,
                                 &context);
        if (timer == NULL) {
            release_lock();
            return 1;
        }
        CFRunLoopAddTimer(CFRunLoopGetCurrent(),
                          timer,
                          kCFRunLoopCommonModes);
        CFRunLoopRun();
        release_lock();
        return 0;
    }

    if (install_agent_from_bundle() < 0) {
        release_lock();
        return 1;
    }

    if (create_event_tap() < 0) {
        release_lock();
        return 1;
    }

    CFRunLoopRun();
    release_lock();
    return 0;
}
