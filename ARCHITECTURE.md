# Gate 9 implementation plan

Build a first-person checkpoint and street patrol in C++17 and Raylib. Use metres, Y up, and the tunnel extending along -Z. Keep the game independent of the working directory.

1. **Shift simulation** — deterministic seeded queues, inspection results, pay ledger, upgrade purchases and incident timers. Model approach, inspection, departure and clearance separately from shutter travel and a delayed attack. Finish a shift only when both the queue and the incident are clear. Test with a plain C++ executable.
2. **Scene** — batch procedural geometry through rlgl. Share the tunnel between the title, booth and camera feed. Generate surfaces in a lighting shader, then composite fog glow, grain and lens falloff. Build articulated visitors from tapered meshes. Project physical desk controls to screen space using the same camera as the scene.
3. **Interface** — one input path for clicks and shortcuts. Keep evidence on a pass and instrument readouts. Freeze simulation in the manual and pause screen. Use a shift report and equipment requisition between nights. Save a checkpoint at shift boundaries, including the seed.
4. **Audio** — synthesize ambient sound and one-shot effects in memory. Mirror time-critical cues visually. Support silent operation.
5. **Delivery** — test the rules, capture representative frames from the real renderer, run a scripted campaign through the executable and package a native macOS app with static Raylib. Document controls and builds.

## Field missions

The desk and street share one campaign. The frame router reads E once before choosing a side of the door. The HUD only queues mouse requests. During a deployment, `Game::patrol` consumes movement and action input while `Game::tick` preserves the suspended inspection. The dispatch check waits until any outstanding shutter threat is resolved. Returning pauses the street, even during combat. Completed jobs settle once. Dispatch works from the first three pass records, and a completed trace can mark a remaining file. The rear camera renders the same street state without the first-person overlay. New saves include city history and retain a reader for legacy shifts.

Street simulation uses an XZ ground plane and independent look angles. The scene converts ground positions into world coordinates for models, the first-person view and markers. The headless pilot in `tests/patrol.hpp` uses the same input structure as the player to exercise movement, scans, wave combat and extraction.

## Seven-night campaign

- Keep the street as the hub. Doors lead to separate rooms with local coordinates. The field owns the room, active call, escort, supplies and destroyed props. Keep room encounters suspended when the player backs out. Route E through the existing single input path.
- Store infection, remembered residents, evidence, supplies and training with the shift. Preserve old checkpoints. Keep lifetime awards and the endless record in an independent profile so retries and survival runs cannot erase progress.
- Resolve mission objectives, encounters, scavenging and skill effects in the headless simulation. Share navigation targets between HUD, scene and test player. Dispatch responds to decisions and the seeded city state. Use procedural sounds, scenery and weather.
- Exercise all seven nights with randomized queues, validate the save transition, run focused rules tests and inspect actual rendered frames for the new areas, combat, menus and endings.

## Story, Free Mode and local players

The menu keeps the player count across shift changes. A chapter starts from a pending save and commits that save on entering the watch. Free Mode has its own in-memory queue and repeatable dispatches. It bypasses automatic calls, payroll, timeouts and profile writes. Endless survival retains its own wave record.

The cabin has two input states. Sitting projects controls onto desk objects. Standing captures the mouse and constrains the camera to the walkable space behind the counter. Door events go through the same deploy and extraction code as the desk shortcut.

`Field` contains the lead agent and an optional partner. Each has independent motion, view angles, damage, emitter, cells, arc and recovery timers. Both submit inputs before the shared enemy update. Damage areas are tested against both agents. While one agent is down, the other can revive them by proximity. Only the lead changes rooms. Outside the cabin the renderer uses two 800 by 900 targets with separate cameras, then composites them into the same 1600 by 900 canvas. All window and gamepad bindings stay outside the headless simulation.

## Transitions, districts and combat

A successful deploy, extraction or room change starts a 1.08 second door sequence. The simulation has already selected the destination. The frame router holds patrol and desk input while each view draws the moving interlock, then advances the camera into the destination. A chair transition interpolates the viewing angles along the shorter turn. The smoke test checks that a second door press during the animation leaves the destination unchanged.

Room geometry uses half extents in `field.hpp`. Movement, breakable cover, spawn checks and emitter traces read the same fixtures. The district also selects its pickup coordinates, mission stops, opening enemy formation, light palette and animated scenery. Layout tests keep stops and supplies clear of fixtures.

`devices.cpp` resolves UV immediately, tests Frost against a cone and intervening cover, and advances Flare projectiles in short steps. Each projectile keeps its owner after a swap. Hit feedback uses the original shot duration. Both players share enemy freeze and thaw timers. Late-wave nests can hatch once per wave. New enemies are appended only after the enemy update loop finishes.

## Walkable districts

Hospital and apartment floors share a continuous XZ navigation space. A stair run from z = -38 to -46 raises the floor by four metres. Camera, actors, projectiles and interaction markers sample the same elevation. All doors within each building are open passages. The front and rear exits switch district coordinates. Canal Square joins the four rear entrances and the north street gate.

Permanent furniture and walls are built once per district in `routes.cpp`. The renderer, hit tracing, movement, route map and navigation grid consume these structures. Short motion substeps keep a dash from skipping through a wall. If the direct route is blocked, a breadth-first search finds a path through permanent obstacles and selects the furthest visible waypoint. The player, companions and test pilot share collision rules. Breakable props are tracked separately and have an explicit allowlist.

Side calls keep independent progress through the current shift. The cold delivery timer advances during patrol. The booth interception window checks the current departing visitor and preserves the penalty. Headquarters keeps the next-night checkpoint. Quarters use the same first-person movement with a single shared view and a separate interaction path for the bed, radio and return door.
