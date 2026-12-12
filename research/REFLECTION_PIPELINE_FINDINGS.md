# BOTDER Graphics Engine — Reflection Pipeline Findings

Date: 2026-12-12  
Repository: nilsinbad-tech/Gtv-rayt1  
Branch: botder-graphics-engine-analysis

## New finding: reflection controls and vehicle paint bindings exist in the native engine

Static string inspection of both embedded ARM64 engine payloads, `assets/engine/e173.bin` and `assets/engine/e161.bin`, found matching reflection-related identifiers. This is stronger evidence than the earlier generic render-phase symbols that the engine contains tunables and material bindings relevant to the requested visual target.

### Reflection and environment parameters
Observed identifiers include:
- `reflectionQuality`, `ReflectionQuality`, `reflectionMSAA`, `ReflectionMSAA`
- `gReflectionMipCount`, `Reflection_MipBlur`, `reflectionBlur`, `reflection_hdr_mult`
- `gReflectionTweaks`, `reflection_tweak_directional`, `reflection_tweak_emissive`
- `misc.CrossPMultiplier.GlobalEnvironmentReflection`
- `sky_mirror_reflection`, `sun_mirror_reflection`, `moon_mirror_reflection`
- `reflection_tweak_exterior_amb`, `reflection_tweak_interior_amb`

### Vehicle paint / specular material identifiers
Observed:
- `vehicle_paint1` through `vehicle_paint9`
- `vehicle_paint1_enveff` through `vehicle_paint7_enveff`
- `vehicle_paint_ramps`
- `SpecularTex`, `SpecularRampTexture`, `SpecularColor`, `Specular2Color`, `Specular2Factor`, `Specular2ColorIntensity`
- `DL_REFLECTION_MAP_0` through `DL_REFLECTION_MAP_5`
- `REFLECTION_MAP_COLOUR`, `REFLECTION_MAP_COLOUR_CUBE`, `REFLECTION_MAP_DEPTH`

### Reflection render targets / passes
Observed:
- `CRenderPhaseReflection`
- `CRenderPhaseMirrorReflection`
- `CRenderPhaseWaterReflection`
- `RenderCubeMap`, `SmartBlitCubeMapTexture`
- `MIRROR_RT`, `MIRROR_RT_RESOLVED`, `MIRROR_DT`
- `ReflectionTex`, `ReflectionTex2`

### What this establishes
The embedded engine has named controls and shader/material bindings for environment reflection, mirror/water reflection, and vehicle paint/specular appearance. That makes it plausible to tune the existing pipeline toward stronger vehicle reflections without adding an external ReShade layer.

### What this does NOT establish
String presence alone does not reveal the values' types, valid ranges, runtime config source, whether each control is active in this port, or whether the vehicle paint shader samples a live scene reflection versus a pre-authored/cubemap texture. It does not prove screen-space reflections (SSR) or hardware ray tracing. No engine binary has been patched.

## Next technical step
Trace how the launcher preference keys (`gfx_reflections`, `REFLECTION_QUALITY`, and related graphics settings) are serialized and passed to the native engine. Then map those controls to the native reflection tunables and determine which changes can be made safely for MEDIUM and HIGH profiles.

## Safety status
- Original APK remains unchanged.
- No modified APK has been built or tested.
- Work remains on the analysis branch.
