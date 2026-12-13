# Gate 9

One night guard, eighteen travelers and three nights on the quarantine line. Screen travelers at the tunnel checkpoint, step outside to fight mimic waves and answer infection calls from the city.

**Press E to step outside.** Press F there to start the defense early, or check the first traveler and wait for the perimeter call. At the green Gate 09 door, tap E to return at any time.

## Quick build

From the repository root, run the command for your system after [installing the prerequisites](#build-from-source).

| Platform | Build | Play |
| --- | --- | --- |
| Windows (PowerShell) | `.\build.bat` | `.\build\cmake\bin\gate9.exe` |
| Linux (desktop) | `./build.sh` | `./build/cmake/bin/gate9` |
| macOS | `make app` | Open **Gate 9.app** |

## Play on macOS

If you cloned the repository, [build from source](#build-from-source) with `make app` first.

Open **Gate 9.app** in the project folder. Select **New shift** or press Enter. The packaged Apple Silicon build includes Raylib and requires no downloads, asset folder or working directory. It is signed locally for this Mac. The game contains brief flashing lights, sudden sounds and horror imagery.

## Controls

Click the instruments or their labels at the desk. Press **H** to switch between the booth and street control guides.

| Control | Action |
| --- | --- |
| E | Leave the booth while the lane is quiet, or answer a dispatch call. |
| 1 | Raise or lower the pass. The magnifying lens enlarges its security print. |
| 2 | Use the intercom. The screen transcribes the claimed destination and four-digit pass number. |
| 3 | Scan for concealed cargo under UV. |
| 4 | Take a thermal and pulse reading. |
| A / D | Stamp APPROVE or DENY immediately. |
| Space | Toggle the steel shutter. Allow about 0.4 seconds for it to close. |
| Right mouse drag / scroll | Look around from your seat / zoom. |
| R or middle click | Recenter the view and reset zoom. |
| H / Esc | Open the field manual / pause. Both stop the shift clock. Esc closes the manual. |
| M / F11 | Toggle audio / borderless fullscreen. |
| Enter | Start or continue from the title, resume from pause, or start the next night from the shop. |

## Outside the cabin

**The green door always lets you back in.** Tap E near the entrance, even mid-wave or during a trace. A green marker points back to the booth. The street pauses while you work the desk, and the file timer pauses outside. Your health, UV charge, enemies and completed scans stay with the current shift. Leaving the game still resets to the start of the night.

**Protect the crossing.** The rear camera shows the street while the permit is lowered. After the first file closes, dispatch calls in a swarm. A false approval on the first file adds a runner to each remaining defense wave. Clear two waves on nights one and two, then three on night three.

**Follow the paperwork.** After file three and the defense, dispatch asks you to trace the first three passes. Look for their numbers on the amber markers. People you admitted can reappear on the street. A denied pass leads to a local contact. If you let a mimic through, track the infected identity. Otherwise, one of the passes has been copied. Hold E near each contact, scan all three and contain the outbreak. The dual scanner upgrade speeds up these scans. Finishing the trace can flag a suspicious pass still in the desk queue.

You can finish more files before responding to a call. Both calls and the remaining inspections must be complete before payroll. A shutter emergency takes priority over leaving the booth.

| Street control | Action |
| --- | --- |
| WASD / mouse | Move and look around. |
| Shift | Sprint. |
| Space | Dash in your movement direction, or forward if standing still. You are immune during the dash. Recharges in 2.2 seconds. |
| Left mouse | Hold to fire the UV blaster. Glowing core hits deal double damage. Only mimics take damage. |
| Right mouse or C | At 100% arc charge, face a mimic to release chain lightning. |
| R | Recharge the 16-shot cell early. An empty cell recharges automatically. |
| Q | Interrupt nearby attacks and push mimics away. Seven-second cooldown. |
| E | Hold near a resident to scan. Tap near the green medical cache to heal or at the booth door to return at any time. |
| F | Start the defense early or request two optional waves after clearance. |
| H / Esc | Read the street guide or pause. Both release the mouse. |

**Build an arc.** Start each night at 50%. Each correct stamp adds 50 percentage points, and each UV hit adds 10, or 20 for a core hit. Watch the charge on the rear camera or the scanner lights. Lightning jumps between up to five targets within 6.5 meters of one another. The first target takes four damage, the second takes three and the rest take two. Facing an empty street preserves the charge.

**Read the attack.** Pink runners mark their path before lunging. Step sideways. Brutes slam the area around them. Violet sirens mark the spot where you were standing. Move out of the circle or time your dash to the warning bar. The Warden arrives in the third wave on night three. At half health it speeds up and calls two runners. Save a flash for the reinforcements.

The medical cache works once per night. A correct stamp restores 8 health, and five consecutive takedowns without getting hit restore 15. Each required mission pays $8 and restores 25 health when you return or start extra waves. Optional waves count toward the shift tally without paying another bonus. At zero health you can retry the night.

## First inspection

Wait for the traveler to reach the glass. Use 1 through 4 in any order. The equipment can run concurrently. A green key label means the check is complete. You must interpret the result.

- The enlarged microprint must say **NTA-09**. Watch for swapped letters.
- Match both the destination and the complete pass number on the intercom log to the ID.
- A red parcel is contraband.
- Accept temperatures from **36.0 to 38.0 C** inclusive with a pulse greater than zero.

Approve only if every check passes. A single fault is enough to deny entry. The stamps remain live during scans, so wait for the evidence you need. Intercom speech is stylized synthesized radio chatter. All information needed to play is visible with sound muted.

## Staying alive

An admitted mimic can cut the power and return after it leaves. Other lanes become unsafe on nights two and three. When the lights go out, press **Space** once to close the shutter. Leave it shut until **ALL CLEAR**, then press Space again. Closing it during routine inspections disables the instruments while the inspection clock keeps running.

Night one gives 55 seconds per file, night two gives 44 and night three gives 36. A correct stamp earns $16. A wrong denial or timeout costs $24. Admitting a human with a violation costs $30 and admitting a mimic costs $35. A negative balance at the end of any night means dismissal.

Click an item's price in Requisitions between nights. The CCTV link provides an early live view, the dual scanner runs UV and thermal together, the deadbolt prevents one missed breach per shift and the trip alarm adds three seconds to the response window. Purchases persist for the rest of the run. Survive all three audits to see daylight. A flawless run earns a separate ending.

**Continue** restarts the current night with the same queue, opening balance and equipment. The game saves when you begin a night, reach the shop and buy gear. A new shift replaces the previous checkpoint. Save locations are `%LOCALAPPDATA%\Gate 9\shift.txt` on Windows, `$XDG_DATA_HOME/gate9/shift.txt` (normally `~/.local/share/gate9/shift.txt`) on Linux and `~/Library/Application Support/Gate 9/shift.txt` on macOS.

## Build from source

Windows and Linux use CMake 3.25 or newer, a C compiler and a C++17 compiler. The first build downloads Raylib 6.0 from GitHub and verifies its SHA-256 checksum. No separate Raylib installation is needed. Playing requires a desktop with OpenGL 3.3 support.

Download and extract the source ZIP, or clone the project with Git.

```sh
git clone https://github.com/Mid-NIGHTSHARK/Gate-9.git
cd Gate-9
```

### Windows

Install [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/) with **Desktop development with C++**, including MSVC, a Windows SDK and CMake tools. Open **Developer PowerShell for VS** in the Gate-9 directory.

```powershell
.\build.bat
.\build\cmake\bin\gate9.exe
```

### Linux

The build command is the same across distributions. Install the tools and development headers using your distribution's package manager first. Check `cmake --version` and use a [newer CMake](https://cmake.org/download/) if your package is older than 3.25.

**Debian, Ubuntu and Linux Mint**

```sh
sudo apt update
sudo apt install build-essential cmake libasound2-dev libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev
```

**Fedora**

```sh
sudo dnf install gcc gcc-c++ make cmake alsa-lib-devel mesa-libGL-devel libX11-devel libXrandr-devel libXi-devel libXcursor-devel libXinerama-devel libatomic
```

**Arch Linux and Manjaro**

```sh
sudo pacman -S --needed base-devel cmake alsa-lib mesa libglvnd libx11 libxrandr libxi libxcursor libxinerama
```

**openSUSE**

```sh
sudo zypper install gcc gcc-c++ make cmake alsa-devel Mesa-libGL-devel libX11-devel libXrandr-devel libXi-devel libXcursor-devel libXinerama-devel libatomic1
```

**Other desktop distributions** need equivalent packages for GCC or Clang, Make, CMake, ALSA, OpenGL, X11, Xrandr, Xi, Xcursor and Xinerama. See [Raylib's Linux dependency guide](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux) for additional distributions. The default build uses X11 or XWayland.

Run these commands from the project directory on any supported Linux desktop.

```sh
./build.sh
./build/cmake/bin/gate9
```

If a ZIP extraction dropped the executable bit, use `sh build.sh`. To build for native Wayland only, install the Wayland development headers, scanner, protocols, pkg-config and xkbcommon development headers, then run `./build.sh -DGLFW_BUILD_WAYLAND=ON -DGLFW_BUILD_X11=OFF`.

### Manual CMake build and tests

These commands work in both PowerShell and a POSIX shell. The first two are equivalent to the build scripts. The last runs the headless campaign tests.

```sh
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --config Release --parallel
ctest --test-dir build/cmake -C Release --output-on-failure
```

### macOS

Install the Xcode Command Line Tools and the following Homebrew packages first.

```sh
xcode-select --install  # only if command line tools are missing
brew install raylib pkgconf
```

From the project root run any of these targets.

```sh
make              # builds build/gate9
make run          # builds and launches the game
make app          # generates the icon and signs Gate 9.app on macOS
make test         # headless C++ rules tests
./build/gate9 --smoke
```

The smoke test opens a muted window, writes representative PNGs and a test checkpoint under `build/`, exercises the projected controls, checks that a single E press cannot reopen the door, and plays a scripted campaign. It does not access your real save. The headless tests run 100 seeded campaigns with 600 field missions plus breach, timeout, equipment, patrol loss, extra wave and payroll cases.

The Makefile uses the installed static Raylib library on macOS. Fonts use local system faces with a built-in Raylib fallback. Geometry, materials, lens effects, noise, signage, audio samples and the application icon are generated in code. The app includes Raylib's license in its Resources folder.

## Code map

- `src/game.*` holds the seeded queue, economy, upgrades, attack state and verdicts.
- `src/field.cpp` and `src/field.hpp` manage dispatch, movement, wave encounters, contact scans and return to the booth. `src/city.cpp` draws the street and the UV blaster.
- `src/scene.cpp`, `src/draw.hpp` and `src/shaders.hpp` build and illuminate the 3D scene.
- `src/app.hpp`, `src/main.cpp` and `src/ui.cpp` handle the window, input, evidence, screens and saves.
- `src/audio.hpp` synthesizes the soundscape and event cues.
- `tests/rules.cpp` checks gameplay independent of graphics. `tools/icon.cpp` generates the application icon.
