#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#import <CoreGraphics/CoreGraphics.h>
#import <ServiceManagement/ServiceManagement.h>

static CFMachPortRef gEventTap = NULL;
static BOOL gEnabled = YES;

static CGEventRef eventTapCallback(CGEventTapProxy proxy, CGEventType type,
                                   CGEventRef event, void *userInfo)
{
    (void)proxy;
    (void)userInfo;

    if (type == kCGEventTapDisabledByTimeout ||
        type == kCGEventTapDisabledByUserInput) {
        if (gEventTap != NULL) {
            CGEventTapEnable(gEventTap, true);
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

    int64_t deltaY =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventDeltaAxis1);
    int64_t deltaX =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventDeltaAxis2);
    int64_t pointY =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis1);
    int64_t pointX =
        CGEventGetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis2);
    double fixedY =
        CGEventGetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis1);
    double fixedX =
        CGEventGetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis2);

    CGEventSetIntegerValueField(event, kCGScrollWheelEventDeltaAxis1, -deltaY);
    CGEventSetIntegerValueField(event, kCGScrollWheelEventDeltaAxis2, -deltaX);
    CGEventSetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis1, -pointY);
    CGEventSetIntegerValueField(event, kCGScrollWheelEventPointDeltaAxis2, -pointX);
    CGEventSetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis1, -fixedY);
    CGEventSetDoubleValueField(event, kCGScrollWheelEventFixedPtDeltaAxis2, -fixedX);

    return event;
}

static BOOL createEventTap(void)
{
    if (gEventTap != NULL) {
        return YES;
    }

    gEventTap = CGEventTapCreate(kCGSessionEventTap,
                                 kCGTailAppendEventTap,
                                 kCGEventTapOptionDefault,
                                 CGEventMaskBit(kCGEventScrollWheel),
                                 eventTapCallback,
                                 NULL);
    if (gEventTap == NULL) {
        return NO;
    }

    CFRunLoopSourceRef source =
        CFMachPortCreateRunLoopSource(kCFAllocatorDefault, gEventTap, 0);
    if (source == NULL) {
        CFMachPortInvalidate(gEventTap);
        CFRelease(gEventTap);
        gEventTap = NULL;
        return NO;
    }

    CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
    CGEventTapEnable(gEventTap, YES);
    CFRelease(source);
    return YES;
}

static void destroyEventTap(void)
{
    if (gEventTap != NULL) {
        CGEventTapEnable(gEventTap, NO);
        CFMachPortInvalidate(gEventTap);
        CFRelease(gEventTap);
        gEventTap = NULL;
    }
}

@interface AppDelegate : NSObject <NSApplicationDelegate>
@property (strong) NSStatusItem *statusItem;
@property (strong) NSMenuItem *scrollItem;
@property (strong) NSMenuItem *loginItem;
@property (strong) NSTimer *permissionTimer;
@end

@implementation AppDelegate

- (void)applicationDidFinishLaunching:(NSNotification *)notification
{
    (void)notification;

    NSImage *image = [NSImage imageNamed:@"menu-icon"];
    if (image == nil) {
        image = [NSImage imageNamed:NSImageNameActionTemplate];
    }
    image.template = YES;
    image.size = NSMakeSize(18, 18);

    self.statusItem = [[NSStatusBar systemStatusBar]
        statusItemWithLength:NSVariableStatusItemLength];
    self.statusItem.button.image = image;

    NSMenu *menu = [[NSMenu alloc] init];

    self.scrollItem = [[NSMenuItem alloc]
        initWithTitle:@"反向滚动"
               action:@selector(toggleScroll:)
        keyEquivalent:@""];
    self.scrollItem.target = self;
    self.scrollItem.state = gEnabled ? NSControlStateValueOn : NSControlStateValueOff;
    [menu addItem:self.scrollItem];

    self.loginItem = [[NSMenuItem alloc]
        initWithTitle:@"开机自启"
               action:@selector(toggleLoginItem:)
        keyEquivalent:@""];
    self.loginItem.target = self;
    [self refreshLoginItemState];
    [menu addItem:self.loginItem];

    [menu addItem:[NSMenuItem separatorItem]];
    NSMenuItem *quitItem = [[NSMenuItem alloc]
        initWithTitle:@"退出 ScrollShift"
               action:@selector(terminate:)
        keyEquivalent:@"q"];
    [menu addItem:quitItem];

    self.statusItem.menu = menu;

    CFDictionaryRef options = (__bridge CFDictionaryRef) @{
        (__bridge NSString *)kAXTrustedCheckOptionPrompt : @YES
    };
    BOOL trusted = AXIsProcessTrustedWithOptions(options);
    if (trusted) {
        [self startScrollIfNeeded];
    } else {
        self.permissionTimer =
            [NSTimer scheduledTimerWithTimeInterval:1.0
                                             target:self
                                           selector:@selector(checkPermission:)
                                           userInfo:nil
                                            repeats:YES];
    }
}

- (void)checkPermission:(NSTimer *)timer
{
    CFDictionaryRef options = (__bridge CFDictionaryRef) @{
        (__bridge NSString *)kAXTrustedCheckOptionPrompt : @NO
    };
    BOOL trusted = AXIsProcessTrustedWithOptions(options);
    if (trusted) {
        [timer invalidate];
        self.permissionTimer = nil;
        [self startScrollIfNeeded];
    }
}

- (void)startScrollIfNeeded
{
    if (gEnabled) {
        createEventTap();
    }
}

- (void)toggleScroll:(id)sender
{
    gEnabled = !gEnabled;
    self.scrollItem.state = gEnabled ? NSControlStateValueOn : NSControlStateValueOff;

    if (gEnabled) {
        createEventTap();
    } else {
        destroyEventTap();
    }
}

- (void)toggleLoginItem:(id)sender
{
    if (@available(macOS 13.0, *)) {
        SMAppService *service = SMAppService.mainAppService;
        NSError *error = nil;
        BOOL success;
        if (service.status == SMAppServiceStatusEnabled) {
            success = [service unregisterAndReturnError:&error];
        } else {
            success = [service registerAndReturnError:&error];
        }
        if (!success && error != nil) {
            NSLog(@"ScrollShift login item error: %@", error.localizedDescription);
        }
        [self refreshLoginItemState];
    }
}

- (void)refreshLoginItemState
{
    if (@available(macOS 13.0, *)) {
        BOOL enabled = SMAppService.mainAppService.status == SMAppServiceStatusEnabled;
        self.loginItem.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
    } else {
        self.loginItem.state = NSControlStateValueOff;
    }
}

@end

int main(int argc, const char *argv[])
{
    (void)argv;
    NSApplication *application = [NSApplication sharedApplication];
    [application setActivationPolicy:NSApplicationActivationPolicyAccessory];

    AppDelegate *delegate = [[AppDelegate alloc] init];
    application.delegate = delegate;

    return NSApplicationMain(argc, argv);
}
