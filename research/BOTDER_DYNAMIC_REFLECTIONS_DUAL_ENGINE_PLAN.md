# BOTDER Dynamic Reflections — Dual-engine implementation plan

Status: engineering workstream opened; no graphics modification or installable APK is claimed yet.

## Target

- Android GTA V port on OnePlus 9 Pro (Snapdragon 888 / Adreno 660, Android 14).
- Support both embedded engine builds: e161 (1.61) and e173 (1.73).
- Visual goal: strong, crisp environment reflections on vehicle paint while preserving diffuse paint colour; separately assess glass, mirrors, water and wet roads.
- Preserve the user's original game APK and engine payloads as the baseline. Any test build must be reversible and clearly labelled.

## Important architecture correction

A normal Android floating overlay cannot inject reflection rendering into another app's Vulkan render passes. Screen capture/post-processing can only alter the final 2D image and cannot produce true view-dependent 3D reflections from scene geometry that is absent from the captured frame.

For the requested dynamic-reflection result, the renderer-side component must execute inside the GTA process (or be integrated into a game build). A separate BOTDER companion app may provide controls and profiles, but it cannot independently add true 3D reflections to an unrelated process under ordinary Android app sandboxing. Do not market a screen filter as dynamic ray tracing.

## Evidence already established

- Both e161 and e173 contain a text parser for the virtual path `commoncrc:/data/visualsettings.dat`.
- Both engines load `misc.CrossPMultiplier.GlobalEnvironmentReflection` into a timecycle field and multiply a live timecycle scalar with it. The downstream semantic meaning is not yet resolved; it is NOT yet proven to control vehicle paint reflections.
- The engines contain separate reflection-related render phases/targets and vehicle material families including `vehicle_paint1`.
- Vehicle-paint metadata and reflection resources have not yet been connected to a verified shader descriptor/uniform binding.
- The Android virtual-device lookup/open-like call and stream ABI are not sufficiently identified to safely replace a stream. Do not hook vtable slot 0x30 based on guesswork.
- Previous speculative Vulkan shader-pointer probing caused a SIGBUS risk. Do not re-enable shader-memory reads or Vulkan interception until a safe, validated capture design exists.

## Work packages

### 1. Establish a safe dual-engine baseline
- Verify the original APK SHA-256 before every build.
- Record engine selection and actual loaded engine (e161/e173) independently of the launcher label.
- Keep original native libraries, engine blobs, pipeline seed and package identity unchanged unless a reviewed patch specifically requires a change.
- Maintain a clean control build and a rollback path.

### 2. Prove configuration delivery before changing values
- Resolve the concrete Android virtual device and stream implementation for both engine builds.
- Trace the exact parser input and ownership/lifetime contract.
- Prove that a test replacement for `commoncrc:/data/visualsettings.dat` reaches the parser in both versions.
- Only then run a reversible baseline-vs-1.10 experiment for `misc.CrossPMultiplier.GlobalEnvironmentReflection`; treat this strictly as a diagnostic timecycle experiment, not a promised paint-reflection control.

### 3. Trace vehicle paint reflection dataflow
- Identify the vehicle-paint shader/pipeline variant selected for `vehicle_paint1`.
- Trace its descriptor sets, sampled image bindings, uniform/constant buffers and per-material values in e161 and e173.
- Determine whether the environment reflection texture is sampled by the paint shader and whether the same texture is updated dynamically.
- Keep diffuse pigment separate from specular/gloss/Fresnel response. Do not globally raise specular for every material.
- Confirm whether the current Android renderer can provide screen-space depth/normal data adequate for SSR; otherwise document the limitation.

### 4. Implement only after the binding is proven
- Add a reversible, version-specific native patch or compatible engine-side module.
- Start with paint-only reflection response and conservative quality settings.
- Add separate controls for intensity, sharpness/roughness response and quality only when each maps to a verified engine parameter.
- Add glass/water/wet-road tuning as separate material paths, not one global multiplier.
- Keep the 1.61 and 1.73 offsets/build fingerprints isolated; never reuse offsets blindly.

### 5. Validation and delivery gates
- Build and install-test each engine target separately.
- Verify launch, loading, driving, camera movement, scene changes and long-session stability.
- Compare identical scenes with control and modified builds.
- Confirm red remains red and black remains black while reflected environment detail becomes stronger.
- Report FPS, frame pacing, GPU load/thermal behavior where measurable.
- Do not call the result 4K, ray tracing, or true dynamic reflections unless the implementation and measured output justify those terms.
- Do not publish an APK until it passes package integrity, alignment, signing and runtime checks.

## User input currently available

The user reports that both GTA V 1.61 and 1.73 work. No further user action is needed for the initial audit and engineering work. If the active graphics driver becomes relevant to a reproducible runtime test, request its exact name/version then rather than blocking the static work now.

## Current milestone

Milestone 0: dual-engine workstream created. The next technical gate is the Android stream/device ABI and the vehicle-paint shader descriptor path. No reflection enhancement is implemented yet.
