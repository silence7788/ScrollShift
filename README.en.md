# ScrollShift

[中文](README.md)

ScrollShift is a minimal macOS scroll-direction utility. It keeps the trackpad's natural scrolling direction while reversing traditional mouse-wheel input to the familiar Windows-style direction.

It intentionally does one thing well: make ordinary mouse wheels and the trackpad feel consistent, while staying extremely lightweight in the background.

## Two Independent Packages

ScrollShift ships as two independent packages:

- **Standard `ScrollShift.app`**: menu bar mode with toggles and a status icon
- **Lite `ScrollShiftLite.app`**: background-only mode with no menu bar icon, enabled by default at login, and lower resource usage

You can choose either one; they do not require each other and do not switch between modes.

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

1. Download `ScrollShift-v0.1.0-macOS.dmg`
2. Open the disk image
3. Drag `ScrollShift.app` to `Applications`
4. Launch the app
5. Grant Accessibility permission when prompted

ScrollShift runs as a menu bar app and does not appear in the Dock.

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

- Binary size: about 34 KB
- Idle RSS: about 10 MB
- CPU usage: about 0%
- No memory growth observed during long-running tests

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
