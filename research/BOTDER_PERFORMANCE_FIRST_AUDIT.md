# BOTDER Performance Edition — first static audit

Date: 2026-12-13
Target: OnePlus 9 Pro / Snapdragon 888 / Adreno 660 / Android 14
Branch: botder-performance-oneplus9pro

## Confirmed launcher behavior from the latest Launcher Sync Audit artifact

### FPS target
- The launcher stores the selected target under the preference key fpsTarget.
- The Clean Project NSOptions code contains an add40() routine. It inserts the value 40 immediately after the existing 30 FPS option when the current option arrays contain 30 and the row has not already been extended.
- This proves that a 40 FPS choice is added by the launcher logic in that case. It does not prove that the engine can sustain 40 FPS or that a 50/60 FPS option is supported by the selected engine build.
- The exact native frame pacing implementation and accepted target range remain unverified.

### Worker scheduling
- The launcher adds a separate WORKER THREADS selector associated with threadPinning2.
- Its visible choices are AUTO, 5, and 4.
- The explicit values append -numTaskSchedulers=5 or -numTaskSchedulers=4 to commandline.txt; AUTO adds no explicit scheduler-count argument.
- This is a real engine launch argument, but the best value for Snapdragon 888 is not established. Do not force 5 or 4 without comparing frame times, CPU utilization, and thermals.

### Low Memory mode — excluded from this project
Static inspection of NSLowMemory shows that its low-memory preset:
- adds -noHDTextures, -noHDVehicles, and -noHDWeapons;
- sets textureQuality to 0;
- reduces or clears LOD and extended-distance settings;
- reduces population density and variety;
- lowers or disables shadows, reflections, SSAO, grass, particles, post-FX, and fog.

This mode directly conflicts with the user's requirement to preserve high visual quality. BOTDER Performance Edition must not enable Low Memory mode or apply its preset as an optimization.

## Safe conclusions so far
1. The launcher exposes an FPS target and a worker scheduler selector; neither one alone is proof of higher real FPS.
2. The worker scheduler choice is a test variable, not a predetermined optimization.
3. The Low Memory preset is explicitly unsuitable because it reduces visual quality and HD assets.
4. A 50/60 FPS target must be verified in the native engine and measured on the phone; adding a launcher label alone would not create performance.
5. The first useful optimization work should focus on identifying frame-time bottlenecks and avoiding shader compilation/streaming stalls while keeping the current visual settings.

## Blockers to a true before/after optimization
- No verified current user-installed graphics-modified APK is present in the repository artifacts. The known original clean APK hash is f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e.
- BOTDER-Render-Probe is diagnostic-only and captures Vulkan shader/pipeline metadata; it is not an optimized build and its instrumentation can affect performance measurements.
- No target-device frame-time, CPU/GPU clock/utilization, memory, or thermal telemetry is available yet.
- Engine 1.61 and 1.73 must be treated as separate test targets.

## Next actions
1. Identify and hash the exact APK the user currently calls modified; compare it to the clean base and diagnostic probe.
2. Trace fpsTarget values from the launcher into the selected native engine, including whether 50 and 60 are valid and how frame pacing is enforced.
3. Inspect the engine's existing shader/pipeline cache and streaming paths before writing runtime hooks.
4. Establish a reproducible on-device baseline with visual settings unchanged.
5. Change one variable at a time and keep a rollback build.
