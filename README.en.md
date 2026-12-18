# ScrollShift

[中文](README.md)

ScrollShift is a minimal macOS scroll-direction utility. It keeps the trackpad's natural scrolling direction while reversing traditional mouse-wheel input to the familiar Windows-style direction.

It intentionally does one thing well: make ordinary mouse wheels and the trackpad feel consistent, while staying extremely lightweight in the background.

## Two Independent Packages

ScrollShift ships as two independent packages. You only need to choose one.

| Aspect | Full `ScrollShift.app` | Lite `ScrollShiftLite.app` |
| --- | --- | --- |
| UI | Menu bar icon + toggles | Pure background, no menu bar icon |
| Control | Toggle directly in the graphical menu | Enabled by default and runs automatically at login |
| Best for | Users who prefer visual control | Users who want minimal overhead |
| Package | `ScrollShift-v0.1.0-macOS.dmg` | `ScrollShiftLite-v0.1.0-macOS.dmg` |

The two packages do not switch between modes and do not need to be installed together.

## Features

- Reverses traditional mouse-wheel scrolling
- Preserves natural trackpad scrolling
- Menu bar icon and toggle
- Optional launch-at-login
- Single-purpose implementation
- Very low memory and CPU usage

## Who Is This For?

ScrollShift is for you if you want:

- Trackpad scrolling to stay natural
- Mouse wheels to scroll the Windows way
- Both input methods to feel intuitive
- A background utility that stays out of the way

## Requirements

- macOS 13.0 or later
- Apple Silicon or Intel
- Accessibility permission

## Installation

Download either version:

- Full: `ScrollShift-v0.1.0-macOS.dmg`
- Lite: `ScrollShiftLite-v0.1.0-macOS.dmg`

The installation steps are the same:

1. Open the disk image
2. Drag the corresponding `.app` to `Applications`
3. Launch the app
4. Grant Accessibility permission when prompted

The full version stays in the macOS menu bar; Lite does not show a menu bar icon.


## Usage

The menu bar icon provides:

- **Reverse Scrolling**: enable or disable mouse-wheel reversal
- **Launch at Login**: toggle automatic startup
- **Quit ScrollShift**: exit the app

For best results, keep macOS “Natural scrolling” enabled. If you turn natural scrolling off in System Settings, you should also turn ScrollShift off to avoid reversing the direction twice.

## Build

```sh
make clean
make app
```

Create an installable disk image:

```sh
make dmg
```

Build only the command-line daemon:

```sh
make
```

Build the Lite disk image:

```sh
make lite-dmg
```

## Technical Notes

ScrollShift uses a `CGEventTap` to observe scroll-wheel events and only modifies traditional, non-continuous wheel input. Continuous trackpad events are passed through untouched, so trackpad gestures are not affected.

The core implementation lives in [main.c](main.c) and [App/main.m](App/main.m).

The current version distinguishes wheels from trackpads using `kCGScrollWheelEventIsContinuous`, which is lightweight and effective for ordinary wired and wireless mice.

The Lite binary links only against `CoreGraphics`, `CoreFoundation`, and `ApplicationServices`; it does not load `AppKit`, which keeps its memory footprint lower than the menu bar version.

## Performance

Measured on an Apple Silicon Mac:

| Metric | Full | Lite |
| --- | --- | --- |
| Idle memory | ~10 MB RSS | ~2 MB RSS |
| CPU usage | ~0% | ~0% |
| Resident component | Menu bar app | Background daemon |
| Main dependencies | AppKit, CoreGraphics, etc. | CoreGraphics, CoreFoundation, ApplicationServices |
| Package size | ~54 KB | ~50 KB |

No memory growth was observed in either version during long-running tests.

## Known Limitations

- Magic Mouse and some vendor drivers may emit continuous events and are not fully supported yet
- If macOS natural scrolling is disabled, ScrollShift should also be disabled
- Device-level identification for all mouse models is not implemented yet

## Roadmap

- Optional HID device identification
- Better Magic Mouse support
- Improved icon and installation experience
- Keep the core implementation as small as possible

## License

[Apache License 2.0](LICENSE)
