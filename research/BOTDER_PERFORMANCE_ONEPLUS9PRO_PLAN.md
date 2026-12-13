# BOTDER Performance Edition — OnePlus 9 Pro

## Objective
Optimize the existing GTA V Android build for the OnePlus 9 Pro (Snapdragon 888 / Adreno 660, Android 14) while preserving current visual settings, resolution, texture quality, and effects. The target is a stable 50 FPS floor where scenes and engine limits permit, with 60 FPS as the stretch target. No FPS target is guaranteed until measured on-device.

## Important baseline correction
The repository audit has not identified a completed, validated BOTDER graphics-modified APK. The verified base is the untouched GTA V Clean Project v2.0 APK:
- Package: com.thegwchr.fuzzy
- SHA-256: f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e

The available BOTDER-Render-Probe is a diagnostic build, not a performance mod and not a graphics enhancement. It captures Vulkan shader/pipeline metadata and must not be represented as a performance release. Do not use it as the optimization baseline without explicitly accounting for probe overhead.

## Confirmed architecture and existing controls
- The game has two distinct engine payloads: e161.bin and e173.bin; both use the Vulkan wrapper libfzvulkan.so.
- Launcher settings are stored in SharedPreferences file launcher.
- Existing display controls: resolution, vsync, fpsTarget.
- Existing performance control: threadPinning2.
- Existing graphics controls include texture quality, LOD, extended distance, distance scaling, population density/variety, shadows, soft/high-resolution/long shadows, shadow distance, reflections, SSAO, FXAA, grass, particles, water, post-FX, motion blur, fog, and anisotropic filtering.
- settingsArgs() serializes launcher values into engine arguments including -width, -height, -androidNoVSync, -androidFpsTarget, -androidQuality, -androidGfx, -globalLOD, and -textureQuality.
- The launcher also has seven Clean Project effect toggles stored separately in ns_graphics; preserve their existing behavior.
- The two engine payloads are different builds and must be profiled separately. Do not assume an optimization or offset for e161 also applies to e173.

## Optimization principles
1. Preserve the visual baseline first. Do not lower resolution, texture quality, reflection quality, shadow quality, or effect settings as an automatic optimization.
2. Separate CPU-bound, GPU-bound, memory/streaming-bound, shader-compilation stutter, and thermal/power-limit behavior before changing code.
3. Prefer reducing redundant work, synchronization stalls, shader/pipeline compilation hitches, allocation churn, and avoidable CPU overhead.
4. Keep reversible changes and feature flags. Each change must have a before/after measurement and a rollback path.
5. Avoid speculative Vulkan hooks in the live render path. Earlier hook experiments caused native instability; profiling must be read-only or isolated until proven safe.
6. Keep the original APK unchanged. Build any test as a separate private/offline package and verify the base hash, package ID, signing, install, launch, save/load, and Story Mode.

## Measurement protocol required before tuning
Record identical test scenes and settings on the OnePlus 9 Pro:
- Cold launch and warm launch.
- Stationary camera scene, driving through a dense city, fast vehicle traversal, and a demanding weather/time-of-day scene.
- Per run: average FPS, 1% low if available, frame-time graph / stutter count, CPU/GPU utilization and clocks if available, memory use, temperature, and time until thermal throttling.
- Compare engine 1.61 and 1.73 independently.
- Capture baseline with the normal game build, not the diagnostic probe. If only the probe is available, quantify its overhead separately.

## Work sequence
### Gate A — identify the actual installable base
Recover the user's current APK only if it differs from the verified clean APK; calculate SHA-256, package ID, version, signing certificate, ABI contents, and compare its native libraries/assets with the clean base. Never claim a modified APK exists until a real artifact is recovered and verified.

### Gate B — map launcher values and engine behavior
Trace the exact allowed values and serialization for fpsTarget, resolution, vsync, threadPinning2, quality preset, texture quality, and all graphics keys. Verify which values e161/e173 actually consume. Do not infer that a launcher option is effective merely because its preference key exists.

### Gate C — read-only profiling and static audit
Inspect engine imports/symbols and existing logs for frame pacing, Vulkan synchronization, memory allocation, streaming, worker scheduling, and shader cache behavior. Prefer system-supported Android/Adreno diagnostics and game-side counters; do not add invasive hooks before a safe measurement path exists.

### Gate D — reversible optimizations
Only implement changes supported by evidence, one at a time. Prioritize:
- shader/pipeline cache reuse and avoiding first-use compilation stalls, if the current engine path permits it;
- streaming and asset I/O scheduling without reducing asset quality;
- CPU worker scheduling / thread affinity only after measuring core utilization and migration costs;
- Vulkan queue/resource synchronization and redundant state changes only where source/binary evidence identifies a safe target;
- memory allocation and transient buffer reuse only after confirming the relevant allocator path.

### Gate E — build and validation
Produce separate test builds for 1.61 and 1.73 if engine-specific changes are needed. Verify APK integrity, package identity, ABI, signature, and original asset preservation. Do not deliver a build as optimized until it is installed and measured on the target phone.

## Current status
- Repository static audit and launcher-setting map are available.
- Original clean APK hash is known and verified.
- The only previously confirmed APK artifact is a diagnostic Render Probe, not a graphics or performance mod.
- No target-device frame-time telemetry has yet been supplied in this workstream.
- No performance optimization has yet been implemented or validated.
- This plan intentionally starts with identifying the true current APK and measuring the baseline, not by blindly changing graphics settings.


## User clarification — one APK with dual engine payloads (2026-12-13)

The user has one installed application/APK. That single APK contains or can select either engine payload (1.61 or 1.73); do not treat this as two separate user-facing APK products. Performance work should preserve one APK/package and follow the engine-selection path at runtime. If engine-specific binary changes are eventually necessary, keep them isolated behind the existing engine selection inside the same APK rather than asking the user to maintain two apps.

## Current work checkpoint
- Confirmed launcher FPS target is serialized as -androidFpsTarget; a launcher option does not prove native frame pacing accepts or sustains the value.
- Confirmed worker scheduler choices AUTO/5/4 map to -numTaskSchedulers only for explicit values. Treat these as controlled test variables; do not force a value without frame-time/thermal evidence.
- Excluded Low Memory mode because it disables/reduces HD assets and visual effects, contrary to the user's requirement.
- The safe inert Render Probe source currently present on this branch does not hook Vulkan or alter rendering. The earlier Vulkan-capture probe build recorded in the prior audit is a separate diagnostic artifact and was associated with SIGBUS reports; do not use its performance as a baseline or repeat its invasive hook approach without fixing the alignment/memory-safety issue.
- No valid before/after FPS comparison can be claimed without on-device telemetry from the user's actual installed APK. The exact modified APK used in the earlier crash episode has not yet been hash-identified in this performance branch.

## Immediate next engineering actions
1. Reconcile the exact historical diagnostic APK hash and crash logs with the current safe/inert probe source; do not conflate the two probe builds.
2. Trace -androidFpsTarget through both engine payloads in the one APK and establish accepted values and frame-pacing behavior.
3. Add a non-invasive performance telemetry path (frame-time sampling and system counters where Android exposes them) or use existing supported Android/Adreno profiling; avoid Vulkan pointer interception.
4. Benchmark AUTO/5/4 under identical scenes and unchanged graphics settings, recording sustained clocks and temperature to separate CPU scheduling from thermal throttling.
5. Only then implement the first reversible optimization, rebuild one APK, and validate install/launch/gameplay on the OnePlus 9 Pro.