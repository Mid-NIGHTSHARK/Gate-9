# Gate 9

A first-person inspection game for one night guard, eighteen travelers and three increasingly short shifts. Work from your seat in a tunnel checkpoint. Check each traveler before the clock runs down, keep your wages above water, and seal the glass when something comes back.

## Play on macOS

If you cloned the repository, [build from source](#build-from-source) with `make app` first.

Open **Gate 9.app** in the project folder. Select **New shift** or press Enter. The packaged Apple Silicon build includes Raylib and requires no downloads, asset folder or working directory. It is signed locally for this Mac. The game contains brief flashing lights, sudden sounds and horror imagery.

## Controls

Click the instruments or their labels. Every time-critical action also has a keyboard shortcut.

| Control | Action |
| --- | --- |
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

**Continue** restarts the current night with the same queue, opening balance and equipment. The game saves when you begin a night, reach the shop and buy gear. A new shift replaces the previous checkpoint. On macOS the file is `~/Library/Application Support/Gate 9/shift.txt`.

## Build from source

The tested stack is Apple Clang, C++17, Raylib 6.0, pkg-config and GNU Make on Apple Silicon. The renderer uses OpenGL 3.3 shaders. If building on another Mac, install the Xcode Command Line Tools and the following Homebrew packages first.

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

The smoke test opens a muted window, writes representative PNGs and a test checkpoint under `build/`, exercises the projected controls and plays a scripted campaign. It does not access your real save. The headless tests run 100 seeded campaigns plus breach, timeout, equipment and payroll cases.

The Makefile uses the installed static Raylib library on macOS. A pkg-config build path for Linux is also included but has not been tested. Fonts use local system faces with a built-in Raylib fallback. Geometry, materials, lens effects, noise, signage, audio samples and the application icon are generated in code. The app includes Raylib's license in its Resources folder.

## Code map

- `src/game.*` holds the seeded queue, economy, upgrades, attack state and verdicts.
- `src/scene.cpp`, `src/draw.hpp` and `src/shaders.hpp` build and illuminate the 3D scene.
- `src/app.hpp`, `src/main.cpp` and `src/ui.cpp` handle the window, input, evidence, screens and saves.
- `src/audio.hpp` synthesizes the soundscape and event cues.
- `tests/rules.cpp` checks gameplay independent of graphics. `tools/icon.cpp` generates the application icon.
