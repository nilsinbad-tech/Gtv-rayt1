# BOTDER Graphics Engine — engine binary follow-up

## New finding: the large engine payloads
- APK assets/engine/e173.bin: 54,989,376 bytes; ELF 64-bit ARM AArch64 shared object, Android 30, NDK r29, not stripped.
- APK assets/engine/e161.bin: 54,813,448 bytes; ELF 64-bit ARM AArch64 shared object, Android 30, NDK r29, not stripped.
- Both binaries dynamically depend on libfzvulkan.so.
- Both import vkCreateShaderModule, vkCreateGraphicsPipelines, and vkDestroyShaderModule.
- Both contain GTA V/RAGE engine symbols, including CRenderPhaseWaterReflection and CRenderPhaseReflection data, and vehicle mirror texture metadata.
- e173.bin and e161.bin are distinct builds (different sizes and bytes). Their exact runtime selection path has not yet been traced.

## Graphics settings evidence in DEX
- classes.dex and classes5.dex contain the setting keys gfx_reflections, gfx_ssao, gfx_water, gfx_shadows, gfx_softShadows, gfx_postfx, gfx_fxaa, gfx_aniso, gfx_distanceScaling, gfx_extendedDistance, gfx_lod, gfx_motionBlur, and gfx_particles.
- Launcher-related classes include NSGraphics, NSGraphicsRows, NSQuality, NSGpu, LauncherActivity, and BhaiMenuService.
- Localized setting labels include REFLECTION_QUALITY, GRAPHICS_PRESET, SHADOW_QUALITY, WATER_QUALITY, GRASS_QUALITY, and TEXTURE_QUALITY.
- This proves the launcher has existing graphics-setting identifiers and UI classes. It does not yet prove which values are accepted by the native engine or how the preferences are passed at launch.

## Engine/data archive observations
- assets/savedata/ns_gameconfig.xml is a GTA V gameconfig/pool configuration. It is not a reflection shader configuration file.
- assets/pipeline-seed.list is a binary pipeline seed/cache data file (GVPL header), not a human-readable shader source.
- No standalone GLSL or SPIR-V shader source files were identified in the assets listing.
- The engine binaries import Vulkan shader/pipeline creation functions, so shader code or compiled shader payloads may be embedded or loaded from game data/cache. This remains to be traced.

## What this means for the project
The APK already has a Vulkan-based GTA V engine, a reflection render phase, water reflection rendering, mirror texture metadata, and launcher graphics controls. The best next route is to reverse-map the existing reflection-quality preference and identify which engine payload (e173/e161) is selected. A new SSR or full vehicle environment-reflection feature cannot be claimed until the render path and shader/material inputs are understood.

## Work completed
- Recovered original APK from Library and verified its known SHA-256.
- Inventoried APK assets and native libraries.
- Inspected ELF metadata and symbol tables for libgtav.so, libg161.so, libfzvulkan.so, e173.bin, and e161.bin.
- Compared the two engine payloads and confirmed they are different builds.
- No original APK bytes have been modified; no APK has been rebuilt or installed.

## Next steps
1. Decode classes.dex/classes5.dex to inspect NSGraphics, NSGraphicsRows, NSQuality, NSGpu, and launch argument handling.
2. Trace e173/e161 selection from launcher/native loader code.
3. Trace the reflection-quality preference into the native engine and identify accepted quality levels.
4. Inspect shader cache/pipeline formats and vehicle material reflection flags before attempting a patch.
5. Prototype on a copy only, then verify signing and device stability.
