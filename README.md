# Gate 9

March 2020. In a fictional city under lockdown, the passengers on the last bus have started coming back to the checkpoint. Some of them are still on the bus.

## Choose a mode

- **Story mode** follows dispatcher Lena Kerr over seven nights and 46 inspections. Read her radio messages, track the copies back to Ward 12 and decide which passengers to trust. Press Enter at each briefing to take the shift. Esc returns to the title.
- **Free mode** starts inside the walkable cabin. Press B to take the desk, or turn around and walk to the green door. Outside, explore any district. On a clear street, press T for a rescue, missing-person or power call, or F for a wave defense. Indoor supply cases can trigger an ambush while exploring off duty. Escape or clear the room to refill arc and reduce infection. Free Mode has all skills, untimed repeating inspections and no payroll. The session ends when you quit or die. Your story save and service record stay intact.
- **Endless survival** starts on the street. Keep fighting through escalating waves and aim for a new personal best.

## Same-device co-op

Press **F2** or **Start** on a controller at the title or during play to join or leave. One computer runs one shared world. In the cabin, both players see the desk. Player one moves through the cabin and stamps the passes. Player two can run the instruments. On patrol each player gets a first-person view, health, cells, arc and separate equipment. Player one leads room changes, uses the shared pack and handles objectives. Both players travel together.

| Player two | Keyboard | Controller |
| --- | --- | --- |
| Move and aim | IJKL and arrow keys | Left and right sticks |
| Sprint and dash | Right Shift and comma | Press left stick and use bottom face button for dash |
| Fire and cycle devices | U or slash, period to cycle | Right trigger and right bumper |
| Arc | O | Left bumper |
| Pass, intercom, UV, thermal at desk | I, J, K, L | Bottom, left, top, right face buttons |
| Shutter at desk | Slash | Left bumper |

Stand within 2.4 metres of a downed partner for 1.6 seconds to revive them. Both players must be up to use a door or leave co-op. If both fall, the patrol ends. A controller can help on keyboards that drop simultaneous key presses.

## Cabin and patrol equipment

Press **B** to stand up or sit down. Walk with WASD and look with the mouse. Press **E** near the desk to sit, near the locker marked with a red cross to collect first aid once per shift, or at the rear door to leave. Standing pauses routine inspections. A breach returns you to the shutter controls.

Use **G** or the mouse wheel outside to cycle emitters. Each one has a different sight, firing pattern and recovery time. Watch the cell meter during swaps. **R** starts a refill.

| Emitter | Cells | Best use |
| --- | --- | --- |
| UV pistol | 1 | Rapid precision hits. Aim at glowing cores to double damage and build arc. |
| Cryo shotgun | 3 | Freeze a group in a forward cone within 8 m. Hits inside 3.5 m deal extra damage. Cover blocks the effect. Bosses shake it off quickly and thawing enemies briefly resist another freeze. |
| Flare | 4 | A bright projectile arcs through the air. Lead a moving target or land it at a group's feet for a 3.6 m burst. |

Hit a frozen enemy directly with Flare for thermal shock. The burst expands to 6 m and grants 25 bonus arc. You can switch devices yourself or set up the combo together.

**One face at the glass. The same face at the rear door. One seat left on the bus.** Start a new shift and check the first ticket before you leave the booth. Your stamp decides who comes with you.

## Last Bus

On nights 1, 4 and 6, press **1** to raise the ticket and **2** to ask both callers which stops they remember. Compare the three shapes in order. Give the last seat to the caller who gets them right with **A** for the window or **D** for the rear door. The copy can fake a pulse and UV signature.

After stamping, press **E** when the lane is clear. Escort the passenger through the swarm. **F** tells them to stop or run. If they're pinned, draw the hunters away or drop a **3** dome close to them. Watch behind you. The copy freezes when you look directly at it.

A successful crossing reduces infection by five points and restores a dome up to the inventory cap. Losing the passenger adds nine points. Choose the wrong caller and a brute takes their place. Starting the defense early with **F** before the first stamp skips that night's escort.

## Quick build

From the repository root, run the command for your system after [installing the prerequisites](#build-from-source).

| Platform | Build | Play |
| --- | --- | --- |
| Windows (PowerShell) | `.\build.bat` | `.\build\cmake\bin\gate9.exe` |
| Linux (desktop) | `./build.sh` | `./build/cmake/bin/gate9` |
| macOS | `make app` | Open **Gate 9.app** |

## Play on macOS

If you cloned the repository, [build from source](#build-from-source) with `make app` first.

Open **Gate 9.app** in the project folder. Select **Story mode**, **Free mode** or **Endless survival**. The packaged Apple Silicon build includes Raylib and requires no downloads, asset folder or working directory. It is signed locally for this Mac. The game contains brief flashing lights, sudden sounds and horror imagery.

## Controls

Click the instruments or their labels at the desk. Press **H** for controls. **Tab** pauses the shift and opens your case log, inventory and city status. On the title screen, Tab shows your service record and permanent bonuses.

| Control | Action |
| --- | --- |
| E | Leave the booth while the lane is quiet, or answer a dispatch call. |
| 1 | Raise or lower the pass. The magnifying lens enlarges its security print. |
| 2 | Use the intercom. The screen transcribes the claimed destination and four-digit pass number. |
| 3 | Scan for concealed cargo under UV. |
| 4 | Take a thermal and pulse reading. |
| A / D | Select WINDOW or REAR during Last Bus. Otherwise stamp APPROVE or DENY. |
| Space | Toggle the steel shutter. Allow about 0.4 seconds for it to close. |
| Right mouse drag / scroll | Look around from your seat / zoom. |
| R or middle click | Recenter the view and reset zoom. |
| H / Esc | Open the field manual / pause. Both stop the shift clock. Esc closes the manual. |
| M / F11 | Toggle audio / borderless fullscreen. |
| Enter | Start or continue from the title, resume from pause, or start the next night from the shop. |

## Outside the cabin

**Stop a departing mimic.** If you approved a mimic, watch for a red ring as it turns away. Click the moving ring or press **F** while the window is open to fire a UV pulse through the glass. You have just under three seconds. Interception prevents the delayed breach and removes 15 infection points. The fine and inspection error stand. Ordinary travelers cannot be targeted.

**Return through the green door.** Tap E near the entrance, even mid-wave or during a trace. Revive any downed partner first. A green marker points back to the booth. The street pauses while you work the desk, and the file timer pauses outside. Your health, UV charge, enemies and completed scans stay with the current shift. Leaving the game still resets to the start of the night.

**Protect the crossing.** The rear camera shows the street while the permit is lowered. After the first file closes, dispatch calls in a swarm. A false approval on the first file adds a runner to each remaining defense wave. Defend against three waves on nights 3, 5 and 7, and two waves on the other nights.

**Answer dispatch.** The second call starts after three files and a successful defense. Your first case is a duplicate pass. Hold E to scan the three numbered contacts and contain the outbreak. On later nights the city may send you to evacuate a resident, find a missing traveler or restore power. Check the amber marker and hold E at each objective. Follow the bag to its owner on a missing-person call. Bring survivors back to the green exit, wait for them to catch up and press E. Finish the seventh case beneath the city.

**Explore between calls.** The street connects four playable areas through glowing doors. Walk up and press E. Facing away from the booth you will find the hospital and underground line on the left, apartments and abandoned shops on the right. Street waves and outdoor pass traces temporarily close those doors. Inside, the green exit leads back out, even during combat. Re-enter to resume a suspended fight. The door cycle takes about a second. Combat pauses while you pass through. Blue radar dots are supply cases. Two hidden rooms hold recordings about the origin of the infection.

**Walk between districts.** Use the north gate at the end of the street to enter Canal Square. Its west doors lead to the hospital and station. The east doors lead to the flats and market. Each district has a signed rear exit to the square and a front exit to Gate 09. Use E to cross these thresholds. Take a rescued resident through either exit when the area is clear. The south exit in the square returns to Gate 09.

**Explore upstairs.** Walk directly into the pharmacy and triage rooms on the hospital ground floor. Climb the stairs at the far end to reach surgery, radiology and wards 21 and 23. Apartments 101 and 102 open off the courtyard. Flats 201 through 204 are upstairs. Each flat has a living area and a separate bedroom. Press **N** for a plan of your current building and **Y** to change tracked jobs. Solid walls, beds, counters, trees, tall shelving and tanks stay intact. Orange capacitors break on a hit or dash. A brown obstacle on the floor map can break.

**Neighborhood calls.** These optional jobs are available during story shifts and Free Mode. Press **E** at each marked stop. Progress lasts for the current shift or Free Mode session. A patrol ambush can follow the second stop. Deal with it or escape through a district door.

| Call | Route | Reward |
| --- | --- | --- |
| Cold chain | Pharmacy → flat 204 → triage | $18 and 8 less infection. Earn another $10 by reaching 204 within 55 seconds of picking up the cold pack. |
| The spare key | Flat 101 → flat 201 → Canal Square | $20 and a rescue |
| Lights on the water | Canal Square → market → station | $16, full arc and restored lights in the square |

**Finish a shift.** After a successful story night, buy upgrades and select **Staff quarters**. Walk to the radio by the window and press **E** for a report and a one-time $5 bonus. The door behind you returns to headquarters. Approach the bed and press **E** to sleep until the next briefing. The seventh night goes straight to the ending. The next night is checkpointed at headquarters so quitting before sleep keeps your progress.

Look for the gap on the right at hospital intake. The next isolation screen opens on the left. Brutes push through the middle of the ward. In the apartment courtyard, keep sight of both sides of the garden as runners close in. At the station, look beyond the fare gates for sirens. In the market, cut through a shelf with a dash to escape an ambush. The old archive and cold store have their own routes through the stacks and cooling tanks.

You can finish more files before responding to a call. Both calls and the remaining inspections must be complete before payroll. A shutter emergency takes priority over leaving the booth.

| Street control | Action |
| --- | --- |
| WASD / mouse | Move and look around. |
| Shift | Sprint. |
| Space | Dash in your movement direction, or forward if standing still. You are immune during the dash. Recharges in 2.2 seconds. |
| Left mouse | Hold to use your current emitter. Glowing cores take bonus damage. |
| G or wheel | Cycle UV pistol, cryo shotgun and Flare. |
| N | Pause patrol and open the floor map with both players, exits, calls and supply cases. |
| Y | Track the next open neighborhood call, including on the map. |
| T | Accept a Free Mode call on a clear street. |
| Right mouse or C | At 100% arc charge, face a mimic to release chain lightning. |
| R | Recharge the 16-cell reserve early. An empty cell recharges automatically. |
| Q | Interrupt nearby attacks and push mimics away. Seven-second cooldown. |
| E | Hold near a resident to scan. Tap near the green medical cache to heal or at the booth door to return at any time. |
| 1 / 2 / 3 | Use a med pack, set off a fictional Nova burst ahead of you, or place a protective Aegis dome. Stand inside its green ring. |
| X | Spend 50 arc for five seconds of Overdrive after training. |
| V | Finish a weakened mimic at close range for 35 arc. Face the enemy and watch for the prompt. |
| Tab | Pause to check evidence, supplies and city infection. |
| F | During Last Bus, call stop or run. Otherwise start the defense early or request two optional waves after clearance. |
| H / Esc | Read the street guide or pause. Both release the mouse. |

**Scavenge.** Press E near a blue case. Each case works once per shift. Carry up to five of each supply. Unused items carry into the next night. Shatter orange capacitors to damage nearby mimics and gain arc charge. Dash through breakable furniture to open a path. A mimic can smash through it too.

**Build an arc.** Start at 50% before service bonuses. Each correct stamp adds 50 percentage points, and each UV hit adds 10, or 20 for a core hit. Watch the charge on the rear camera or the scanner lights. Lightning jumps between up to five targets within 6.5 meters of one another. The first target takes four damage, the second takes three and the rest take two. Facing an empty street preserves the charge.

**Read the attack.** Pink runners mark their path before lunging. Step sideways. Brutes slam the area around them. Violet sirens mark the spot where you were standing. Move out of the circle or time your dash to the warning bar. The Warden arrives in the third wave on night three. At half health it speeds up and calls two runners. Save a flash for the reinforcements. The Choir on night five marks three strike zones and relocates after each cast. The Root on night seven tracks your position until its attack locks in. Watch for flanking mimics if you keep standing still or rely heavily on dashing.

**Watch the street.** From night two, standing in a small area for too long can trigger a ground pulse. Leave the ring before it closes. A siren can strike twice, so keep moving after the first warning. Watch for a timed nest near the end of a wave. Freeze it to buy time or destroy it before a runner and a siren emerge. A second runner hatches in co-op.

The medical cache works once per night. A correct stamp restores 8 health, and six consecutive takedowns without getting hit restore 8. Each required mission pays $8 and restores 25 health when you return or start extra waves. Optional waves count toward the shift tally without paying another bonus. At zero health you can retry the night.

## Routine inspections

Wait for the traveler to reach the glass. Use 1 through 4 in any order. The equipment can run concurrently. A green key label means the check is complete. You must interpret the result.

- The enlarged microprint must say **NTA-09**. Watch for swapped letters.
- Match both the destination and the complete pass number on the intercom log to the ID.
- A red parcel is contraband.
- Accept temperatures from **36.0 to 38.0 C** inclusive with a pulse greater than zero.

Approve only if every check passes. A single fault is enough to deny entry. The stamps remain live during scans, so wait for the evidence you need. Intercom speech is stylized synthesized radio chatter. All information needed to play is visible with sound muted.

## Staying alive

An admitted mimic can cut the power and return after it leaves. Other lanes become unsafe from night two. Routine grid failures pause inspections and recover automatically. When the breach warning tells you to close the shutter, press **Space** once to close the shutter. Leave it shut until **ALL CLEAR**, then press Space again. Closing it during routine inspections disables the instruments while the inspection clock keeps running.

Night one gives 55 seconds per file, night two gives 44 and nights three through seven give 36. A correct stamp earns $16. A wrong denial or timeout costs $24. Admitting a human with a violation costs $30 and admitting a mimic costs $35. A negative balance at the end of any night means dismissal.

## Campaign and survival

- Correct inspections reduce city infection. Bad approvals, unnecessary denials and missed inspections increase it. Infection spreads overnight and affects encounter size and dispatch. Travelers remember the last stamp on their file. A copy can wear the face of someone you admitted, so always check the readings.
- Spend cash at **Headquarters** on CCTV, scanners, deadbolts, alarms, a defensive UV perimeter or backup power. Choose **Training** to spend one point per completed shift. Learn tier I before tier II in each branch. Overdrive leads to Prism, Bastion field to Quickstep, and Scavenger to Trauma care.
- Survive seven nights and recover each case report. City infection, errors and the two secret tapes determine the ending. Losing your balance, your booth or all your health ends the shift early.
- **Endless survival** starts directly in the street with all training. It alternates bosses every fourth wave and resupplies you every third. Use Esc to return to the title. This mode preserves the campaign checkpoint.
- The six service awards grant permanent bonuses for a perfect shift, a rescue, a secret tape, defeating a boss, finishing the campaign and surviving five endless waves. The game stores them and your best wave in a separate `shift.txt.profile` file.

**Continue** restarts the current night with the same queue, opening balance, equipment and city history. Older three-night checkpoints are accepted. The game saves when you begin a night, reach headquarters, buy gear or training, or collect the radio bonus. Starting a fresh story replaces the previous checkpoint when you accept the first briefing. Save locations are `%LOCALAPPDATA%\Gate 9\shift.txt` on Windows, `$XDG_DATA_HOME/gate9/shift.txt` (normally `~/.local/share/gate9/shift.txt`) on Linux and `~/Library/Application Support/Gate 9/shift.txt` on macOS.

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
./build.sh && ./build/cmake/bin/gate9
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

The smoke test captures the cabin, chapter, creatures and split screen in a muted window, writes representative PNGs and a test checkpoint under `build/`, exercises the projected controls, checks that a single E press cannot reopen the door, and plays a scripted campaign. It does not access your real save. The headless tests cover co-op movement, revival, team defeat, thermal shock, six repeat dispatches and scavenging ambushes. They run 100 seeded seven-night campaigns with 1,400 field missions plus breach, timeout, equipment, patrol loss, extra wave and payroll cases.

Run `./build/cmake/bin/gate9 --text-test` from the repository root with a display to verify font metrics and instrument focus. Inspect `build/label-1.png`, `label-2.png`, `label-3.png` and `last-bus.png`. The Fedora job in Desktop build check also generates these images using Mesa and Xvfb.

Gate 9 embeds renamed subsets of Barlow Condensed, Barlow Semi Condensed and IBM Plex Mono from [Google Fonts](https://github.com/google/fonts/tree/main/ofl). No system fonts are required. See the [Barlow](licenses/TransitSans-OFL.txt) and [Plex](licenses/TransitMono-OFL.txt) licenses. Only maintainers regenerating the header need Python, fontTools and `tools/embed_fonts.py`. CMake copies both notices beside the game. The Mac app bundles them with Raylib's license in Resources. Geometry, materials, lens effects, noise, signage, audio samples and the application icon are generated in code.

## Code map

- `src/game.*` holds the seeded queue, economy, upgrades, attack state and verdicts.
- `src/field.cpp` and `src/field.hpp` manage dispatch, movement, wave encounters, contact scans and return to the booth. `src/devices.cpp` handles firing patterns, cover and projectile impacts. `src/city.cpp` draws the street, enemies and animated emitters.
- `src/scene.cpp`, `src/draw.hpp` and `src/shaders.hpp` build and illuminate the 3D scene.
- `src/campaign.cpp` manages city cases, weather, supplies, training and endings. `src/interiors.cpp` builds the district interiors. `src/routes.cpp` owns permanent geometry, movement, route finding, errands and rest. `src/districts.cpp` renders the wings, canal square and quarters.
- `src/app.hpp`, `src/main.cpp` and `src/ui.cpp` handle the window, input, evidence, screens and saves.
- `src/local.cpp` handles cabin movement, story briefings, local inputs, split views and co-op overlays.
- `src/audio.hpp` synthesizes the soundscape and event cues.
- `tests/rules.cpp` checks gameplay independent of graphics. `tools/icon.cpp` generates the application icon.
