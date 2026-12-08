CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter $(shell pkg-config --cflags sdl3 cairo pangocairo)
LDFLAGS := $(shell pkg-config --libs sdl3 cairo pangocairo) -lm -lpthread -Wl,-rpath,'$$ORIGIN/../lib'

SRCS := src/main.cpp src/save.cpp src/audio.cpp src/levels.cpp src/physics.cpp src/renderer.cpp
OBJS := $(patsubst src/%.cpp,build/obj/%.o,$(SRCS))

APPDIR := build/StickmanHook.AppDir
TARGET := build/stickman-hook
ICON_BIN := build/gen_icon
ICON_PNG := build/stickman-hook.png

.PHONY: all clean appdir

all: $(TARGET) $(ICON_PNG)

build/obj/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

$(ICON_BIN): tools/gen_icon.cpp
	@mkdir -p $(dir $@)
	$(CXX) -std=c++17 -O2 $< -o $@ $(shell pkg-config --cflags --libs cairo) -lm

$(ICON_PNG): $(ICON_BIN)
	./$(ICON_BIN) $@

appdir: all
	rm -rf "$(APPDIR)"
	mkdir -p "$(APPDIR)/usr/bin" "$(APPDIR)/usr/lib" "$(APPDIR)/usr/share/icons/hicolor/256x256/apps"
	cp "$(TARGET)" "$(APPDIR)/usr/bin/stickman-hook"
	strip "$(APPDIR)/usr/bin/stickman-hook"
	chmod +x "$(APPDIR)/usr/bin/stickman-hook"
	cp -L /usr/lib/libSDL3.so.0 "$(APPDIR)/usr/lib/libSDL3.so.0"
	cp "$(ICON_PNG)" "$(APPDIR)/stickman-hook.png"
	cp "$(ICON_PNG)" "$(APPDIR)/.DirIcon"
	cp "$(ICON_PNG)" "$(APPDIR)/usr/share/icons/hicolor/256x256/apps/stickman-hook.png"
	cp stickman-hook.desktop "$(APPDIR)/stickman-hook.desktop"
	printf '#!/bin/sh\nHERE="$$(dirname "$$(readlink -f "$$0")")"\nexport LD_LIBRARY_PATH="$${HERE}/usr/lib$${LD_LIBRARY_PATH:+:$${LD_LIBRARY_PATH}}"\nexec "$${HERE}/usr/bin/stickman-hook" "$$@"\n' > "$(APPDIR)/AppRun"
	chmod +x "$(APPDIR)/AppRun"
	desktop-file-validate "$(APPDIR)/stickman-hook.desktop"

clean:
	rm -rf build
