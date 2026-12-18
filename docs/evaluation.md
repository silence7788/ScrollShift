# Implementation Evaluation

## Recommendation

Build a purpose-specific daemon from scratch, not by stripping Mac Mouse Fix.
Mac Mouse Fix is a full mouse enhancement platform: helper/main-app split,
button remapping, smooth scrolling, device management, configuration, licensing,
localization, logging, and a generic event-tap listener layer. Those layers are
not free at runtime and are not easy to remove without becoming a fork.

The core reverse operation needs only an active scroll-wheel event tap. On each
traditional wheel event, negate the vertical/horizontal line, point, and
fixed-point deltas. Leave continuous events untouched so trackpad scrolling is
not changed.

## Existing implementations

- [Mac Mouse Fix](https://github.com/noah-nuebling/mac-mouse-fix) has a large
  feature-oriented helper. Its scroll path queues events, tracks consecutive
  ticks/swipes, inspects the app under the cursor, supports overrides, and uses
  a generic event-tap system for scroll, buttons, sensors, and keyboard input.
- [Scroll Reverser](https://github.com/pilotmoon/Scroll-Reverser) has the most
  useful reference implementation. It mutates `DeltaAxis`, `PointDeltaAxis`, and
  `FixedPtDeltaAxis`, recovers taps after timeout/disable notifications, and
  identifies devices through the underlying IOHID event sender ID and registry
  properties.
- [UnnaturalScrollWheels](https://github.com/ther0n/UnnaturalScrollWheels) uses
  the lightweight `kCGScrollWheelEventIsContinuous` heuristic and provides a
  useful fallback based on scroll phase and momentum fields.
- `minimal-scroll-reverser-cli` demonstrates that the core can be reduced to a
  small process, but its AppKit-based trackpad heuristic is less lean than a
  pure CoreFoundation daemon.

## Memory observations

On this Mac, the running Mac Mouse Fix processes measured:

- `Mac Mouse Fix Helper`: about 66.6 MB RSS after almost 11 hours.
- Main `Mac Mouse Fix` app: about 120.3 MB RSS after about four minutes.

The ScrollShift prototype built to a 34 KB arm64 executable. The menu bar app
measured about 10 MB RSS and 0% CPU while running in the background. That is
close to the practical floor for a separate macOS process that uses an
event-tap run loop.

That does not make Mac Mouse Fix inefficient for what it does; it is doing much
more than direction reversal. It is simply the wrong base for a "only do one
thing, use almost nothing" process.

## Prototype architecture

The prototype in `main.c`:

- uses one active `kCGSessionEventTap` for `kCGEventScrollWheel`;
- ignores continuous events;
- negates both axes' line, point, and fixed-point deltas;
- re-enables the tap after timeout/user-input disable notifications;
- runs a plain CoreFoundation run loop;
- links only CoreGraphics and CoreFoundation.

This architecture should idle far below a menu-bar Swift/AppKit application and
does not poll. If device accuracy is more important than the last few MB, add a
small sender-ID cache and query IOHID properties only on first sight of an
unknown sender. Do not perform IORegistry/HID lookups on every scroll event.

## Risks

- Accessibility permission is mandatory for an active event tap.
- The continuous flag can misclassify a Magic Mouse or vendor-driver-synthesized
  wheel as a trackpad. HID sender identification is needed for those devices.
- If macOS natural scrolling is disabled, the daemon should be disabled too, or
  it will reverse conventional wheel behavior.
- Some vendor drivers or remote-control apps synthesize scroll events;
  device-specific testing is worthwhile.
