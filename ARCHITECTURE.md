# Gate 9 implementation plan

Build a seated first-person checkpoint in C++17 and Raylib. Use metres, Y up, and the tunnel extending along -Z. Keep the game independent of the working directory.

1. **Shift simulation** — deterministic seeded queues, inspection results, pay ledger, upgrade purchases and incident timers. Model approach, inspection, departure and clearance separately from shutter travel and a delayed attack. Finish a shift only when both the queue and the incident are clear. Test with a plain C++ executable.
2. **Scene** — batch procedural geometry through rlgl. Share the tunnel between the title, booth and camera feed. Generate surfaces in a lighting shader, then composite fog glow, grain and lens falloff. Build articulated visitors from tapered meshes. Project physical desk controls to screen space using the same camera as the scene.
3. **Interface** — one input path for clicks and shortcuts. Keep evidence on a pass and instrument readouts. Freeze simulation in the manual and pause screen. Use a shift report and equipment requisition between nights. Save a checkpoint at shift boundaries, including the seed.
4. **Audio** — synthesize ambient sound and one-shot effects in memory. Mirror time-critical cues visually. Support silent operation.
5. **Delivery** — test the rules, capture representative frames from the real renderer, run a scripted campaign through the executable and package a native macOS app with static Raylib. Document controls and builds.
