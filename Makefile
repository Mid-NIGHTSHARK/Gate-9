CXX ?= c++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -Isrc
RAY = -isystem $(shell pkg-config --variable=includedir raylib)
LIBS = $(shell pkg-config --libs raylib)
ifeq ($(shell uname),Darwin)
LIBS = $(shell pkg-config --variable=libdir raylib)/libraylib.a -framework Cocoa -framework IOKit -framework CoreVideo -framework OpenGL -framework CoreAudio -framework AudioToolbox -framework CoreFoundation
endif

.PHONY: all test run app
all: build/gate9
build:
	mkdir -p build
build/gate9: src/*.cpp src/*.hpp Makefile | build
	$(CXX) $(CXXFLAGS) $(RAY) src/*.cpp -o $@ $(LIBS)
test: | build
	$(CXX) $(CXXFLAGS) tests/rules.cpp src/game.cpp src/devices.cpp src/routes.cpp src/field.cpp src/campaign.cpp -o build/rules
	./build/rules
run: all
	./build/gate9
build/Gate9.icns: tools/icon.cpp Makefile | build
	mkdir -p build/Gate9.iconset
	$(CXX) $(CXXFLAGS) $(RAY) tools/icon.cpp -o build/icon $(LIBS)
	./build/icon
	iconutil -c icns build/Gate9.iconset -o $@
app: all build/Gate9.icns
	mkdir -p "Gate 9.app/Contents/MacOS" "Gate 9.app/Contents/Resources"
	cp build/gate9 "Gate 9.app/Contents/MacOS/Gate9"
	cp build/Gate9.icns "Gate 9.app/Contents/Resources/"
	cp licenses/*-OFL.txt "Gate 9.app/Contents/Resources/"
	cp Info.plist "Gate 9.app/Contents/"
	cp "$(shell pkg-config --variable=prefix raylib)/LICENSE" "Gate 9.app/Contents/Resources/raylib-license.txt"
	codesign --force --sign - "Gate 9.app"
