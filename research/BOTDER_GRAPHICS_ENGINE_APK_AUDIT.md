# BOTDER Graphics Engine — APK audit (12 Dec 2026)

## Base APK
- File: GTA V Clean Project v2.0 (SFILE.MOBI).apk
- Size: 66,254,117 bytes
- SHA-256: f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e
- ABI inspected: arm64-v8a
- APK contains five DEX files and native libraries.

## Findings confirmed by binary inspection
- Launcher DEX strings include NSGraphics, NSGraphicsRows, NSQuality, GRAPHICS_PRESET, REFLECTION_QUALITY, SHADOW_QUALITY, WATER_QUALITY, GRASS_QUALITY, PARTICLE_QUALITY, and TEXTURE_QUALITY.
- Graphics keys include gfx_reflections, gfx_ssao, gfx_water, gfx_shadows, gfx_softShadows, gfx_postfx, gfx_fxaa, gfx_aniso, gfx_distanceScaling, gfx_extendedDistance, and gfx_lod.
- Native libraries libg161.so and libgtav.so both contain GTA V rendering symbols; their binaries are not identical.
- Native symbol/string inspection found CRenderPhaseReflection, CRenderPhaseWaterReflection, WaterReflectionRenderSkyBackground, parser_vehicleLight_mirrorTexture, and entity mirror/water reflection flags.
- Vulkan wrapper is libfzvulkan.so. It dynamically loads the system Vulkan library or a selected driver.
- No standalone GLSL/SPIR-V shader files were found in the APK asset tree during this pass. Shaders may be embedded/compiled in native code or supplied through game data; this is not yet proven.

## What this proves — and what it does not
The existing game engine has reflection-related rendering code and configurable reflection quality. Water reflections and mirror-related vehicle/entity hooks are present. This does not prove that the current Android build supports high-quality environment reflections over all vehicle body panels, nor does it prove that screen-space reflections (SSR) are implemented.

## Safe next engineering steps
1. Decode launcher DEX classes (NSGraphics, NSGraphicsRows, NSQuality, LauncherActivity) to map settings to stored preferences and launch arguments.
2. Trace which native library is actually loaded for the game process and compare its reflection implementation with the other variant.
3. Inspect game data archives/material configuration for vehicle reflection materials and environment cubemaps.
4. Only after the setting-to-engine path is understood, prototype a reversible configuration change. Keep the original APK and all original settings untouched.
5. Build a separate test APK only after the modification is technically justified; then verify install/signature behavior and performance on the OnePlus 9 Pro.

## Current status
- APK recovered and hash verified.
- Static inventory and first-pass native string/symbol audit completed.
- No APK files have been modified.
- No build or device test has been performed.
- Medium/High profiles are design targets, not implemented features yet.
