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


## New APK audit — BOTDER-Bridge-Compile-Test.apk

Date: 2026-12-13
Supplied APK SHA-256: `30d350e5caf33f44cf64611478d25005aacbed23f7c5bea4bf77a5ccece53977`

### Confirmed package contents
- Both engine payloads are present: `assets/engine/e161.bin` and `assets/engine/e173.bin`.
- Native libraries include `libfzvulkan.so`, `libhook_impl.so`, `libgsl_alloc_hook.so`, `libfile_redirect_hook.so`, and both engine libraries for ARM64.
- DEX strings confirm application classes/resources for `BOTDERAdvanced`, `BenchmarkResults`, and `VulkanDrivers`.
- The APK is signed by a self-signed certificate with subject `CN=BOTDER Private Offline`, valid 2026-12-12 through 2036-12-09. Updating an installed copy requires a matching signing certificate; this has not been compared with the installed app.

### Benchmark and launch arguments
- App text describes a built-in benchmark of about four minutes and five passes, with frame times; it says the game closes at completion and writes results to a file.
- DEX strings include `-androidFpsTarget=`, `-numTaskSchedulers=4`, and `-numTaskSchedulers=5`.
- These strings establish UI/argument support, not that either engine sustains 50/60 FPS. Native acceptance and pacing remain unverified.

### Vulkan and hook boundary
- `libfzvulkan.so` exports Vulkan entry-point wrappers and uses `adrenotools_open_libvulkan`.
- `libhook_impl.so` contains hook paths for loading a custom Vulkan driver and applying allocator/file-redirection hooks.
- This confirms driver-loading and hook infrastructure, not a measured rendering optimization. Do not intercept shader-module or graphics-pipeline pointers in this iteration; a previous instrumentation attempt was associated with a SIGBUS and is not a safe basis for performance tuning.

### Gameconfig safety finding
Three 144-pool XML files were compared:
- Active packaged `assets/savedata/ns_gameconfig.xml` differs from `ori_gameconfig.xml` only in `FragmentStore` (32,000 to 40,000) and `HandlingData` (1,550 to 1,800).
- Test-only `mod_gameconfig.xml` contains extreme increases, including `FragmentStore` 32,000 to 1,186,500 (37.08x), `DwdStore` 18,600 to 418,600 (22.51x), `DrawableStore` 75,635 to 475,635 (6.29x), and `TxdStore` 80,000 to 380,000 (4.75x).
- Do not copy this test config over the active config. The large pool reservations may increase memory pressure and OOM/crash risk; no evidence shows they improve FPS.

### Corrections and remaining unknowns
- The supplied APK is a distinct concrete compile-test artifact, but it has not been run on the OnePlus 9 Pro.
- No before/after FPS, frame-time, memory, thermal, or clock telemetry exists yet.
- Static inspection does not prove that the benchmark results file contains usable per-pass raw frame-time data; verify the output format and code path before relying on it.
- The earlier safe/inert BOTDER-Render-Probe should be treated as diagnostic-only; do not describe it as a validated shader/pipeline capture tool or optimized build.
- No modification or rebuild of the supplied APK has been made in this audit.


### Additional native-code verification
- Disassembly of representative `libfzvulkan.so` entry points shows the exported Vulkan functions load a function pointer from an internal dispatch table and branch to it; when no pointer is available, they branch to an error/fallback path.
- This is a Vulkan forwarding/dispatch layer. It does not, by itself, transform shaders, cache pipelines, reduce draw calls, or prove frame-time improvements.
- The library also exposes Adreno Tools memory/turbo helper functions. Their presence alone does not establish that the game enables a beneficial mode on the OnePlus 9 Pro; changing turbo behavior without thermal measurements could worsen sustained performance.
