CC ?= clang
VERSION ?= 0.1.0
CFLAGS ?= -Os -flto -Wall -Wextra -Werror -dead_strip -mmacosx-version-min=13.0
LDFLAGS ?= -flto -framework CoreGraphics -framework CoreFoundation

.PHONY: all clean app dmg clean-intermediate

all: scrollshift

scrollshift: main.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

APP_BUNDLE = build/ScrollShift.app
APP_BINARY = $(APP_BUNDLE)/Contents/MacOS/ScrollShift
APP_RESOURCES = $(APP_BUNDLE)/Contents/Resources

app: $(APP_BINARY)

$(APP_BINARY): App/main.m App/Info.plist Assets/AppIcon.icns Assets/menu-icon.png
	mkdir -p $(APP_BUNDLE)/Contents/MacOS $(APP_RESOURCES)
	$(CC) $(CFLAGS) -fobjc-arc -o $(APP_BINARY) App/main.m \
		-framework AppKit -framework CoreGraphics -framework ApplicationServices -framework ServiceManagement
	cp App/Info.plist $(APP_BUNDLE)/Contents/Info.plist
	cp Assets/AppIcon.icns $(APP_RESOURCES)/AppIcon.icns
	cp Assets/menu-icon.png $(APP_RESOURCES)/menu-icon.png
	codesign --force --sign - --timestamp=none $(APP_BUNDLE)

dmg: app
	mkdir -p build/dmg
	rm -rf build/dmg/ScrollShift.app
	cp -R $(APP_BUNDLE) build/dmg/ScrollShift.app
	ln -sfn /Applications build/dmg/Applications
	hdiutil create -volname ScrollShift -srcfolder build/dmg -ov -format UDZO build/ScrollShift-v$(VERSION)-macOS.dmg
	rm -rf build/dmg

clean-intermediate:
	rm -rf build/dmg

clean:
	rm -rf scrollshift build
