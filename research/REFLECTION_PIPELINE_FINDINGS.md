# BOTDER Graphics Engine — Reflection Pipeline Findings

Date: 2026-12-12
Repository: nilsinbad-tech/Gtv-rayt1
Branch: botder-native-render-audit

## Confirmed native reflection identifiers

Static string inspection of both embedded ARM64 engine payloads, `assets/engine/e173.bin` and `assets/engine/e161.bin`, found matching reflection-related identifiers.

### Reflection and environment parameters
- `reflectionQuality`, `ReflectionQuality`, `reflectionMSAA`, `ReflectionMSAA`
- `gReflectionMipCount`, `Reflection_MipBlur`, `reflectionBlur`, `reflection_hdr_mult`
- `gReflectionTweaks`, `reflection_tweak_directional`, `reflection_tweak_emissive`
- `misc.CrossPMultiplier.GlobalEnvironmentReflection`
- `sky_mirror_reflection`, `sun_mirror_reflection`, `moon_mirror_reflection`
- `reflection_tweak_exterior_amb`, `reflection_tweak_interior_amb`

### Vehicle paint / specular material identifiers
- `vehicle_paint1` through `vehicle_paint9`
- `vehicle_paint1_enveff` through `vehicle_paint7_enveff`
- `vehicle_paint_ramps`
- `SpecularTex`, `SpecularRampTexture`, `SpecularColor`, `Specular2Color`, `Specular2Factor`, `Specular2ColorIntensity`
- `DL_REFLECTION_MAP_0` through `DL_REFLECTION_MAP_5`
- `REFLECTION_MAP_COLOUR`, `REFLECTION_MAP_COLOUR_CUBE`, `REFLECTION_MAP_DEPTH`

### Reflection render targets / passes
- `CRenderPhaseReflection`
- `CRenderPhaseMirrorReflection`
- `CRenderPhaseWaterReflection`
- `RenderCubeMap`, `SmartBlitCubeMapTexture`
- `MIRROR_RT`, `MIRROR_RT_RESOLVED`, `MIRROR_DT`
- `ReflectionTex`, `ReflectionTex2`

## Launcher settings trace — result

A static audit of the launcher classes bundled with the original APK found the preference name `gfx_reflections` only in the launcher's legacy low-memory preset/migration data. Its old preset value is `0`. In the inspected classes it is not exposed as an active reflection-quality control and there is no demonstrated call that maps it to the engine's `reflectionQuality`, `reflectionMSAA`, or other native identifiers.

The low-memory preset also contains other graphics keys, but that does not establish that these names are live engine console variables in this Android port. Do not force `gfx_reflections=1` or invent `REFLECTION_QUALITY` command-line arguments: no supported consumer has been demonstrated.

A second static pass over both original engine payloads found concrete configuration/resource paths: `user:/ns_gameconfig.xml`, `common:/data/gameconfig.xml`, and `commoncrc:/data/visualsettings.dat`. Both engine versions also reference `commandline.txt`, `shader-cache`, `common.rpf`, `update/update.rpf`, and `update/update2.rpf`. The strongest next target is to inspect the game's actual `ns_gameconfig.xml` and `visualsettings.dat` content and determine whether the reflection identifiers are consumed there. These path strings prove that the engine knows those paths, not that a particular reflection key is valid in either file.

This narrows the next investigation: trace the engine's actual configuration-file and RPF loading path, then determine where the native reflection identifiers are read. The original launcher additions are not copied or repurposed.\n\n### User-supplied gameconfig.xml audit\n\nThe supplied `gameconfig.xml` is a `fwAllConfigs` / `CGameConfig` document dominated by `PoolSizes`, population limits, streaming buffers, model-info limits, effects limits, and thread priorities. The visible document structure contains no vehicle-paint, specular, environment-reflection, reflection-quality, or reflection-render-target settings. It is therefore a memory/streaming configuration, not the place to tune the requested mirror-like body reflections. Preserve it unchanged for this graphics task; changing its pools would add crash risk without evidence of a reflection benefit.

## What the findings establish — and what they do not

The embedded engine has named controls and material bindings for environment reflection, mirror/water reflection, and vehicle paint/specular appearance. This makes it plausible to tune the existing pipeline toward stronger vehicle reflections without an external ReShade layer.

String presence alone does not reveal the values' types, valid ranges, runtime config source, whether each control is active in this port, or whether the vehicle paint shader samples a live scene reflection versus a pre-authored/cubemap texture. It does not prove screen-space reflections (SSR) or hardware ray tracing. No engine binary has been patched.

## Runtime probe status

The current probe APK build succeeds and preserves the original native libraries, e161/e173 payloads, and `pipeline-seed.list` byte-for-byte. However, the current source deliberately leaves Vulkan PLT/GOT interception disabled. It initializes the BOTDER library but does not capture SPIR-V at runtime and does not change rendering output. The artifact's generic build note must not be interpreted as evidence that shader capture is active.

The previous crash-risk path is still present as dormant source code and must not be re-enabled unchanged. In particular, no dereference of caller-owned `pCode` memory or engine GOT patching should be reintroduced until a safer capture path has been independently validated.

## Next technical steps

1. Trace native engine configuration-file access and identify the real settings source.
2. Identify a safe shader/resource inspection mechanism that does not patch engine PLT/GOT slots or read caller-owned pointers from a Vulkan callback.
3. Map vehicle-paint shader inputs and reflection resources before changing any shader.
4. First visual prototype: increase environment/specular reflection while preserving the diffuse/albedo pigment, so red remains red and black remains black.
5. Consider a separate, scaled SSR pass only if depth/color resources and render ordering can be proven available. Otherwise prioritize the engine's existing cubemap/reflection path.
6. Add BOTDER MEDIUM/HIGH/ULTRA profiles only after every setting has a verified runtime consumer.

## Safety status

- Original release APK SHA-256 is checked by the build workflow before modification.
- Original native libraries, engine payloads, and pipeline seed are verified byte-identical in the probe artifact.
- No rendering shader has been modified.
- No SSR or hardware ray tracing implementation has been demonstrated.
