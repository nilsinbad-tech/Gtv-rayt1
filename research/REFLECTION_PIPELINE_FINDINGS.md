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

A second static pass over both original engine payloads found concrete configuration/resource paths: `user:/ns_gameconfig.xml`, `common:/data/gameconfig.xml`, and `commoncrc:/data/visualsettings.dat`. Both engine versions also reference `commandline.txt`, `shader-cache`, `common.rpf`, `update/update.rpf`, and `update/update2.rpf`. The user's `gameconfig.xml` and `visualsettings.dat` have since been inspected. The gameconfig is memory/streaming configuration; the next target is to trace the runtime consumer of `visualsettings.dat` reflection identifiers. These path strings prove that the engine knows those paths, not that a particular reflection key is valid in either file.

This narrows the next investigation: trace the engine's actual configuration-file and RPF loading path, then determine where the native reflection identifiers are read. The original launcher additions are not copied or repurposed.

### User-supplied gameconfig.xml audit

The supplied `gameconfig.xml` is a `fwAllConfigs` / `CGameConfig` document dominated by `PoolSizes`, population limits, streaming buffers, model-info limits, effects limits, and thread priorities. The visible document structure contains no vehicle-paint, specular, environment-reflection, reflection-quality, or reflection-render-target settings. It is therefore a memory/streaming configuration, not the place to tune the requested mirror-like body reflections. Preserve it unchanged for this graphics task; changing its pools would add crash risk without evidence of a reflection benefit.

## Static disassembly: GlobalEnvironmentReflection lookup traced

A targeted ARM64 disassembly pass now goes beyond string presence and finds a concrete lookup path in both embedded engine versions:

- Both engines contain the \`commoncrc:/data/visualsettings.dat\` path and pass it into the \`CTimeCycle::ApplyLodScaleModifiers\` configuration-loading path. In e161, the path is referenced at \`0x1fa867c\` and passed to the loader at \`0x1fa81bc\`. In e173, the corresponding path reference is at \`0x1fc5340\` and is passed to \`0x1fc4e80\`.
- Both engines directly reference the key \`misc.CrossPMultiplier.GlobalEnvironmentReflection\`, hash it with \`rage::atStringHash\`, and binary-search the loaded key/value table. The key reference and lookup begin at e161 \`0x1fa56d0\` and e173 \`0x1fc2394\`.
- The resulting float is stored in the timecycle object's field at offset \`0x2854\` (e161 \`0x1fa56dc\`; e173 \`0x1fc23a0\`) and read back in the timecycle calculation (e161 \`0x1fa0534\`; e173 \`0x1fbd1f8\`). The calculation multiplies that value by another timecycle scalar before writing the adjusted result.

This is strong static evidence that \`misc.CrossPMultiplier.GlobalEnvironmentReflection\` is not merely an unused string: the engine's timecycle path looks it up from the loaded key/value data and uses the resulting float in a calculation. It does **not** yet establish the key's effective runtime range, whether changing it affects the vehicle-paint shader specifically, or whether it controls the cubemap/specular contribution versus another environment-reflection effect. Do not change the user's baseline value (\`1.00\`) yet. The next step is to trace the adjusted timecycle field into the reflection render/material path and identify a safe controlled test.

## Vehicle material and reflection-resource trace

A separate disassembly pass identified the material-side pieces that must be connected to the timecycle multiplier:

- \`vehicle_paint1\` is referenced by \`RtmaPlugin_QueueReactions\` at e161 \`0x18477b4\`, where it is passed to the material-property lookup routine.
- The same RTMA plugin code parses the \`SpecularTex\` material property at e161 \`0x18515ec\` and records its result in the plugin object. This confirms that the Android engine has a material-side specular-texture path; it does not yet show the actual vehicle shader instructions.
- \`ReflectionTex\` is hashed and looked up during \`CRenderTargets::AllocateRenderTargets\` at e161 \`0x1298238\`.
- The engine also builds the \`DL_REFLECTION_MAP_0\` through \`DL_REFLECTION_MAP_5\` texture-name slots in a separate setup routine around e161 \`0x1314fec\`–\`0x1315130\`.
- \`ReflectionTex2\` is referenced by \`Water::UpdateDynamicGPU\` at e161 \`0x12b5274\`, so that particular use is part of the water path and must not be mistaken for vehicle paint.

These are now concrete engine-side material and reflection-resource paths, but the disassembly has not yet proven that \`vehicle_paint1\` samples \`ReflectionTex\` or one of the \`DL_REFLECTION_MAP\` slots, nor that the timecycle multiplier reaches that exact shader. The next target is the binding path between the vehicle material, its specular/reflection texture slots, and the render target/pipeline.

## What the findings establish — and what they do not

The embedded engine has named controls and material bindings for environment reflection, mirror/water reflection, and vehicle paint/specular appearance. This makes it plausible to tune the existing pipeline toward stronger vehicle reflections without an external ReShade layer.

String presence alone does not reveal the values' types, valid ranges, runtime config source, whether each control is active in this port, or whether the vehicle paint shader samples a live scene reflection versus a pre-authored/cubemap texture. It does not prove screen-space reflections (SSR) or hardware ray tracing. No engine binary has been patched.

## Runtime probe status

The latest probe APK build (Actions run `49049390364`, artifact `BOTDER-Render-Probe`) succeeds and preserves the original native libraries, e161/e173 payloads, and `pipeline-seed.list` byte-for-byte. Its native library is intentionally inert: it creates a diagnostic status file only. It does not inspect engine memory, intercept Vulkan, patch ELF relocations, read shader pointers, capture SPIR-V, or change rendering output. The previous experimental callback implementation has been removed from `native/botder_render_probe.cpp`; do not describe this artifact as a shader-capture build.

## Visualsettings baseline cross-check

The user-provided `visualsettings.dat` archive was previously extracted and measured at 43,979 bytes / 1,346 lines. Its key baseline values were cross-checked against the public `VynDragon/GTA-Stuffs` `modded/update/update.rpf/common/data/visualsettings.dat` reference (same 1,346-line layout):

- `misc.CrossPMultiplier.GlobalEnvironmentReflection` = `1.00`.
- `misc.coronas.zBias.additionalBias.EnvReflection` = `0.0`; `MirrorReflection` = `2.0`; `WaterReflection` = `5.0`.
- `heightReflect.width` = `100.00`; `heightReflect.height` = `220.00`; `heightReflect.specularoffset` = `0.15`.
- `raincollision.specularoffset` = `1.00`.
- `reflection.tweaks.exterior.artificial.boost` = `3.0`.
- `puddles.scale` = `0.015`; `puddles.range` = `0.15`; `puddles.depth` = `0.9`.
- `distantlights.sizeReflections` = `0.8`; `distantlights.sizeUpscaleReflections` = `1.5`.

Static disassembly now confirms that both Android engine versions hash and look up `misc.CrossPMultiplier.GlobalEnvironmentReflection` from the timecycle key/value table and use its float in a timecycle calculation. It still does not prove that editing the key changes vehicle paint reflection intensity at runtime. The corona z-bias keys affect corona depth bias for reflection contexts, not a proven vehicle-paint gloss control. `heightReflect.*` and `reflection.tweaks.*` have not been confirmed as active consumers in these Android payloads. Do not alter these values or infer an effective range until the loader/consumer path is traced.

## Next technical steps

1. Trace the adjusted timecycle field (`this + 0x2854`, then its derived scalar) into the environment-reflection render/material path, and determine whether vehicle paint consumes it.
2. Identify a safe shader/resource inspection mechanism that does not patch engine PLT/GOT slots or read caller-owned pointers from a Vulkan callback.
3. Trace the `vehicle_paint1` RTMA material properties into the shader/pipeline bindings, including `SpecularTex` and the `DL_REFLECTION_MAP` slots.
4. First visual prototype: increase environment/specular reflection while preserving the diffuse/albedo pigment, so red remains red and black remains black.
5. Consider a separate, scaled SSR pass only if depth/color resources and render ordering can be proven available. Otherwise prioritize the engine's existing cubemap/reflection path.
6. Add BOTDER MEDIUM/HIGH/ULTRA profiles only after every setting has a verified runtime consumer.

## APK-only delivery requirement

The deliverable for the user is one installable modified APK based on the exact verified Gatray release (SHA-256 \`f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e\`). The user must not be asked to copy \`visualsettings.dat\`, edit an RPF, or place loose files into game folders.

Because \`visualsettings.dat\` is normally resolved through the game's data/RPF path and is not established as a standalone file inside the original APK, APK-only delivery requires a verified in-app override route. Candidate architecture: bundle the modified settings as an APK asset and make the app's existing file/VFS layer resolve the bundled override for the exact \`commoncrc:/data/visualsettings.dat\` request. This is only a design candidate: do not implement it until the existing OpenIV/file-hook path is traced and it is proven that the override is loaded before the timecycle parser reads the file. Avoid copying into external storage or asking the user to modify RPFs.

A graphics APK must not be produced by merely adding an unused DAT asset. Before calling a build complete, verify: (1) exact original APK SHA-256; (2) only intended APK entries changed/added; (3) the override is reachable by the engine's actual file path; (4) original engine payloads remain byte-identical unless a separately reviewed native patch is required; (5) APK alignment/signature and package identity; and (6) no unsupported claim of improved reflections without an in-game visual test.

## Safety status

- Original release APK SHA-256 is checked by the build workflow before modification.
- Original native libraries, engine payloads, and pipeline seed are verified byte-identical in the probe artifact.
- No rendering shader has been modified.
- No SSR or hardware ray tracing implementation has been demonstrated.


## OpenIV file-redirection hook audit — APK-only override implications

A direct ARM64 disassembly of the original APK's `libopeniv.so` (and the byte-identical `libopn161.so` companion) clarifies what the existing OpenIV hook can and cannot do:

- Both libraries export wrappers for `open`, `open64`, `__open_2`, `stat`, `lstat`, `fstat`, `fopen`, and `opendir`.
- The `open` wrapper calls an internal `redirect_path()` helper before forwarding the request to the real `open` function. The same source file/function names are retained in the ELF symbol table (`openiv_mods.cpp`).
- The redirect helper explicitly tests path prefixes and `.rpf` occurrences, constructs candidate paths using the literal `mods/%s`, checks candidate existence, and only then substitutes the path. Its strings also identify the app's `openiv.disabled` switch and `mods.log`.
- This is evidence of an existing *filesystem mod-overlay mechanism*, not evidence that APK assets can be served directly to the engine or that a file nested inside `common.rpf` can be replaced through the same mechanism.
- The hook's current path transformation does not demonstrate interception of the engine's internal RPF member lookup for `commoncrc:/data/visualsettings.dat`. Therefore, simply adding a DAT to `assets/` would still risk producing an unused file.

### Consequence for the implementation

Do not route the visualsettings override through the existing `mods/%s` overlay until a test proves the engine requests that exact physical path. The APK-only candidate remains: bundle a controlled override in the APK, make it available from app-private storage during startup if required, and integrate at the actual VFS/RPF member-resolution boundary before the timecycle loader reads it. The precise boundary and initialization order are not yet proven. No native hook or game file has been modified.

### Next trace target

Trace the engine's `commoncrc:/data/visualsettings.dat` request through the OpenIV/RPF layer to the archive-member read function, and establish whether the existing hook can be extended safely without changing the original engine payload. Separately continue tracing the adjusted timecycle scalar and vehicle-paint material binding. These are independent prerequisites: proving the file override route does not prove the reflection parameter controls vehicle paint.


## RPF/VFS layer identification — next boundary narrowed

Inspection of the original embedded e161 engine ELF confirms a separate packfile/streaming subsystem alongside the OpenIV filesystem overlay:

- The engine has the virtual archive path family `commoncrc:/` and reports missing RPF archives through its own archive error path.
- The symbol table exposes `rage::strPackfileManager::LoadImageIfUnloaded(int, bool)`, `rage::strPackfileManager::InvalidateIndividualFile(char const*)`, and `rage::strStreamingInfoManager::InvalidateFilesForArchive(int, bool)`.
- The disassembly of `LoadImageIfUnloaded` indexes packfile-manager records, retrieves the archive's image/stream object through a virtual call, and then invokes the packfile load routine. `InvalidateIndividualFile` likewise dispatches through the packfile manager. This is distinct from the `libopeniv.so` wrapper that rewrites OS paths to `mods/%s`.

This narrows the search to the engine's packfile image/member-access path rather than the external mods-directory hook. It does **not** yet identify the exact function that resolves `commoncrc:/data/visualsettings.dat` to an RPF member or the callback/stream object that returns its bytes. That exact member-read boundary, plus load order before `CTimeCycle::ApplyLodScaleModifiers`, remains required before an APK-bundled override can be implemented safely.


## Timecycle consumer disassembly — loaded-table boundary confirmed

A fresh disassembly of the original embedded e161 engine's named function `CTimeCycle::ApplyLodScaleModifiers` at `0x1fa44d8` confirms the consumer side of the settings pipeline:

- The function receives a `rage::tcKeyframeUncompressed&` object and accesses its key/value metadata and backing table; it does not open a file or resolve an RPF member itself.
- The `misc.CrossPMultiplier.GlobalEnvironmentReflection` entry is found in that already-loaded table, and its float is read from the matching entry before the function applies the timecycle modifier calculation.
- Therefore the file-read/override point is upstream of this function: the unresolved work is locating the code that populates the `tcKeyframeUncompressed` key/value table from `commoncrc:/data/visualsettings.dat`, not modifying this consumer.
- The separate `rage::strPackfileManager` symbols remain useful for archive streaming, but their presence alone does not establish that they are the direct reader for this text DAT. Do not hook `LoadImageIfUnloaded` based only on its name.

No file override, engine patch, shader change, or graphics APK has been produced. This disassembly is static evidence only; runtime effect on vehicle paint remains unverified.


## visualsettings.dat text-loader call site — parsing stage narrowed

Further ARM64 disassembly around the e161 call site shows the engine passes the literal `commoncrc:/data/visualsettings.dat` (string at file offset `0x53d21`) as an argument to an internal loader/parser at `0x1fa81bc`. The call site is at `0x1fa867c`–`0x1fa8684`.

Inside that helper, the code:
- constructs/handles a text buffer,
- searches within the text using `strstr`,
- hashes parameter names with `rage::atStringHash`,
- converts numeric text with `atof`,
- and dispatches through object/function pointers while preparing the loaded key/value data.

This is consistent with the already-confirmed loaded key/value table consumed by `CTimeCycle::ApplyLodScaleModifiers`. It narrows the remaining APK-only override investigation to the helper's input acquisition: identify the object/interface passed by the caller and the virtual method that obtains the file bytes for the supplied virtual path. The helper's parsing behavior alone does not identify whether those bytes came directly from an RPF stream, a VFS cache, or an earlier mounted-file layer.

No hook is installed and no original file is changed. The corresponding e173 loader must still be compared before treating offsets as portable across engine versions.


## Input acquisition traced to the engine file-stream interface (e161)

The original e161 ELF was extracted from the compile-test APK and disassembled locally. This adds a more specific result than the previous parser-level trace:

- The call site at `0x1fa866c`–`0x1fa8684` passes the timecycle key/value object and the literal `commoncrc:/data/visualsettings.dat` to the helper at `0x1fa81bc`.
- The helper prepares a path/device lookup through internal engine file/asset-manager routines, then obtains a stream-like object for the resolved path.
- In the read path, the helper passes the destination buffer and requested byte count to a virtual method at vtable offset `0x128`; it then advances its byte cursor using the returned count. It subsequently invokes additional virtual methods at offsets `0x88` and `0x68` for stream cleanup/release.
- The bytes read through this stream are then tokenized into name/value pairs, hashed with `rage::atStringHash`, and numeric values are converted with `atof` before insertion into the timecycle key/value table.

This establishes the practical interception boundary more clearly: the DAT enters the parser through the engine's file-stream abstraction after virtual-path resolution. It is not a direct libc `fopen` of the RPF member, and the existing OpenIV `mods/%s` OS-path redirection is not yet proven to cover it.

### Implementation implication

The least invasive candidate is now to intercept the file-stream/open result for this one exact virtual path (or the immediately upstream path-to-stream resolver), and serve an APK-bundled replacement stream while delegating every other path unchanged. The exact class/vtable identity and the safest hook location still need confirmation; do not patch vtable offsets based only on this call-site observation. Compare the equivalent e173 path before implementation and validate initialization timing.

No hook, DAT replacement, shader change, or rendering modification has been applied. This remains static disassembly evidence, not an in-game test.


## Cross-version confirmation of the visualsettings stream path (e173)

The e173 payload from the same compile-test APK was extracted and disassembled independently. It reproduces the e161 control flow:

- e173 call site: `0x1fc5328`–`0x1fc5348`; it passes the timecycle table object and `commoncrc:/data/visualsettings.dat` to the helper at `0x1fc4e80`.
- The helper again resolves the virtual path through the engine's file/asset path layer, obtains a stream object, reads bytes through the stream's virtual read slot at offset `0x128`, and performs the same key/value parsing.
- The parser and call sequence are structurally equivalent to e161, with the expected address relocation between engine versions.

This means the stream-based override design is not specific to e161. However, identical virtual slot numbers do not prove identical concrete stream classes or safe hook ABI. Before implementing, identify the stream object type/vtable returned by the resolver in both builds and establish a hook point that can substitute only this one DAT while preserving all normal engine reads.

The bridge compile-test APK downloaded for analysis is a private offline checkpoint with a newly generated signing key; it is not the user's installable original-signed APK and must not be presented as the graphics deliverable.


## Deeper stream boundary and material/render separation audit

### visualsettings input: concrete stream boundary

The parser path was re-examined from the e161 call site instead of assuming that the earlier helper address itself was the final device resolver.

- At `0x1fa8238`–`0x1fa8244`, the engine prepares a path buffer and calls its path-formatting helper.
- At `0x1fa8240`, it passes the resulting path to the internal routine at `0x27b6220`.
- That routine calls `0x27bd168` with the path and a zero-valued mode argument, then returns the resulting stream-like object to the timecycle parser.
- The parser consumes the returned object as an interface: it invokes the virtual read slot at vtable byte offset `0x128`, advances its cursor by the returned byte count, and invokes virtual cleanup/release slots at `0x88` and `0x68`.
- The parser then tokenizes the bytes and inserts hashed name/value pairs into the timecycle table.

This narrows the potential substitution boundary to the path-to-stream operation at `0x27b6220` / its callee `0x27bd168`. It does **not** yet identify the concrete device implementation or establish the exact C++ ABI and ownership rules for a replacement stream. Do not install a hook at either address until the concrete returned stream class, vtable, reference lifetime, and e173 equivalence are verified. A custom stream object with guessed vtable entries would risk a startup crash.

### vehicle material and reflection resources: what is proven

- The RTMA material-reaction parser contains a lookup for the material name `vehicle_paint1` and parses material texture attributes including `SpecularTex`; the `ReflectionTex` resource name also exists in the engine's material/render-target vocabulary.
- The engine has a distinct render-target allocation routine, `CRenderTargets::AllocateRenderTargets`, and distinct reflection phases for general, mirror, and water reflections. It also contains the dynamic reflection-map slots `DL_REFLECTION_MAP_0` through `DL_REFLECTION_MAP_5`.
- The water-specific `ReflectionTex2` path is used in `Water::UpdateDynamicGPU`; this is not evidence that vehicle paint samples the same texture.
- The material parser's recognition of `vehicle_paint1` and `SpecularTex` is a material-metadata path. Static evidence gathered so far does not prove that the vehicle-paint shader samples the dynamic reflection targets, nor reveal a verified shader constant/descriptor binding that can safely increase vehicle reflection independently of diffuse paint colour.
- `misc.CrossPMultiplier.GlobalEnvironmentReflection` is confirmed to be loaded into the timecycle table and used in timecycle calculation. Its name and use do not prove that it is the vehicle-paint reflection-strength control. It must not be treated as a car-paint mirror slider without a shader-level dataflow proof.

### e173 cross-version status

The e173 engine independently contains the corresponding `CTimeCycle::ApplyLodScaleModifiers`, `CRenderTargets::AllocateRenderTargets`, `Water::UpdateDynamicGPU`, and RTMA parser routines, with relocated addresses and the same named material/reflection resources. The timecycle virtual-path entry and parser are present at the e173 addresses already recorded above. The exact stream object class and vehicle-paint-to-reflection descriptor dataflow have not yet been proven in either version.

### Implementation gate

The two prerequisites for a safe first prototype remain:

1. Identify the concrete stream/device class and hook contract for the one virtual path `commoncrc:/data/visualsettings.dat`, in both e161 and e173. Then bundle a controlled replacement in the APK and verify that the parser actually receives it while every other path is passed through unchanged.
2. Trace the vehicle-paint material from `vehicle_paint1` through shader/pipeline creation to its actual descriptor or uniform binding. Only then can a native reflection enhancement be added without turning the body paint into chrome or affecting unrelated materials.

No engine code has been hooked, no visualsettings values have been changed, no shader has been patched, and no graphics APK has been built. This audit intentionally stops short of an unsafe speculative patch.


## Confirmed device-open call in both engine versions

A follow-up comparison corrected the previous uncertainty about the exact boundary. The call chain is now directly visible in both engine builds:

- e161: the path-to-stream wrapper at `0x27b6220` calls the device lookup routine at `0x27bd168` with the virtual path and mode `0`. If a device is returned, it calls that device's vtable entry at byte offset `0x30`, passing the original path. The returned pointer is then treated as the stream and passed onward to the parser.
- e173: the equivalent wrapper is `0x27d435c`, and its device lookup target is `0x27db2a4`. It performs the same device-vtable call at byte offset `0x30` with the virtual path, then returns the resulting stream.
- In both versions, the parser later reads from the stream through vtable byte offset `0x128` and releases it through the observed cleanup calls at `0x88` and `0x68`.

This is now a concrete cross-version interception candidate: the device's open-like virtual call at slot `0x30` is where the virtual path becomes a stream. The remaining ABI questions are the concrete device class, the stream implementation returned by the original open, and the exact ownership/refcount contract. Those must be resolved before replacing the stream; simply fabricating a C++ object with guessed vtable methods is unsafe.

The existing OpenIV libc redirection still cannot be assumed to replace the RPF member automatically. It may be useful only if the concrete device's open implementation is shown to pass through the intercepted libc file functions.

## Current readiness

The file-input path is narrowed to a specific virtual method boundary in both e161 and e173. The graphics/material path remains the larger blocker: vehicle paint material metadata and dynamic reflection targets are independently present, but a direct vehicle-paint shader descriptor/uniform link has not yet been demonstrated. No speculative runtime patch has been committed.


## Vehicle material family confirmed from RTMA lookup sequence

The RTMA lookup sequence around e161 `RtmaPlugin_QueueReactions` is broader than the single `vehicle_paint1` entry. It queries multiple named vehicle material variants, including `vehicle_detail2`, `vehicle_generic`, `vehicle_interior`, `vehicle_interior2`, `vehicle_licenseplate`, `vehicle_lightsemissive`, `vehicle_mesh`, `vehicle_mesh_enveff`, `vehicle_mesh2_enveff`, and `vehicle_paint1` through additional paint/enveff variants. These are material-reaction/property lookups, not shader source code. This confirms the engine distinguishes paint from other vehicle surface families, which is useful for keeping any future enhancement scoped to paint materials rather than globally increasing all specular response.

The paint lookup is therefore a promising material filter, but the shader binding still needs to be traced at runtime or through a verified pipeline/descriptor mapping. The APK's `pipeline-seed.list` is a binary GVPL seed (about 2 MB); its presence alone does not provide readable SPIR-V shader source or prove a vehicle-paint reflection binding. No shader bytecode was identified for direct patching in the audited APK payload.


## Cross-version trace of the environment-reflection multiplier

A fresh instruction-level comparison of the timecycle calculation in both embedded engines confirms the same dataflow:

- e161 reads the loaded multiplier from the timecycle object at `this + 0x2854` (instruction at `0x1fa0534)).
- It multiplies that value by the current float at `this + 0x1e18`, then writes the product back to `this + 0x1e18` (instructions at `0x1fa0538`–`0x1fa054c`).
- e173 performs the same operation at relocated addresses: read `this + 0x2854` at `0x1fbd1f8`, multiply by `this + 0x1e18`, and write the result back at `0x1fbd210`.

This is stronger than confirming a lookup: the configured multiplier actively scales a timecycle field in both engine builds. The semantic name of the field at offset `0x1e18` has not yet been resolved, and there is still no dataflow proof from that field into the vehicle-paint shader or its reflection descriptors. Therefore this parameter is a confirmed live timecycle control, but not yet a confirmed vehicle-body reflection-strength control. Keep the user's baseline at `1.00` until the downstream consumer is identified and a controlled in-game comparison can be made.

## File-device RTTI inventory — stream class still unresolved

A further static inventory of the e161 ELF's RTTI name strings found the engine's file-device class family: `rage::fiDevice`, `fiDeviceRelative`, `fiDeviceCrc`, `fiDeviceLocal`, `fiDeviceMemory`, `fiDeviceCount`, and `fiDeviceGrowBuffer`. This narrows the likely class family involved in virtual-path resolution, and the `commoncrc:/` prefix makes the CRC device family a relevant candidate to investigate.

However, the static image does not expose the live registered device instances in the global device registry. The presence of the RTTI names does not prove which concrete instance handles `commoncrc:/data/visualsettings.dat`, nor does it identify the stream class returned by its open method. The vtable slot observations (device open-like slot `0x30`, stream read slot `0x128`, cleanup slots `0x88` and `0x68`) remain call-site evidence only. No hook or replacement stream should be built until the registered device, returned stream vtable, and ownership contract are established in both e161 and e173.


## External RAGE interface cross-check — do not equate the observed slot with fiDevice::Open

A comparison against the public CitizenFX/FiveM RAGE device interface provides an important ABI caution:

- The public `rage::fiDevice` interface declares `Open(const char*, bool)` as an early virtual method, followed by bulk-open, create, read, seek, close, and metadata methods. In that interface, byte offset `0x30` would not be the `Open` method; it falls later in the vtable sequence.
- The public implementation obtains devices through `fiDevice::GetDevice(path, allowRoot)`, and mounted RPFs are represented as devices. The public source also shows ordinary file access as a device handle followed by separate `Read` and `Close` calls, rather than necessarily returning a heap-allocated stream object.
- The Android engine's previously observed call at device-object vtable byte offset `0x30` therefore cannot safely be labelled `fiDevice::Open` based only on the argument being a path. The Android class may have a different interface, an adapter/wrapper object, or the call may target a different virtual interface entirely.

This comparison does not identify the Android concrete class; it tightens the requirement. Before hooking, the Android lookup result's actual vtable must be mapped from its registered object and its target function disassembled. The function signature, return type, and ownership must be derived from the Android caller/callee dataflow, not borrowed from desktop RAGE/FiveM headers. The earlier phrase “open-like virtual call” remains a candidate description only, not a confirmed `fiDevice::Open` identification.

### Updated implementation gate

Do not hook vtable slot `0x30` yet. First establish whether the lookup returns a `fiDevice`, a stream factory, or another adapter; map the exact vtable and method in both e161/e173; then follow the returned value into the parser's read and release calls. If the Android object is a normal `fiDevice`-style device, a safer design may be to substitute at a higher-level path resolver or provide a compatible device/file handle, rather than fabricate the parser's apparent stream object.


## Vehicle-paint shader reference cross-check — actionable material model, not Android proof

Public GTA V shader documentation provides a useful reference model for interpreting the Android engine's RTMA findings:

- Sollumz documents `vehicle_paint1` as the common vehicle-paint shader with Diffuse, Dirt, and Specular inputs; UV0 carries Diffuse/Specular and UV1 carries Dirt. The `vehicle_paint1_enveff` variant adds snow samplers while retaining the same paint/specular inputs.
- Adrian Courrèges' GTA V graphics study describes the specular buffer as carrying specular intensity (red), glossiness/smoothness (green), and Fresnel intensity (blue). This is consistent with treating paint colour (diffuse) separately from specular response.
- The public shader reference also distinguishes the paint shader from glass and generic metal families, supporting the requirement that a paint enhancement must be scoped to the paint pipeline rather than applied as a global material multiplier.

These references give us a grounded material hypothesis for the desired result: preserve the diffuse pigment and tune only the paint's specular/gloss/Fresnel response, while separately confirming whether this Android port's paint shader receives a live environment map. They do not establish that the Android 1.61/1.73 payloads use identical shader bytecode, bindings, channel semantics, or runtime constants. The Android shader descriptor/uniform path is still untraced, so no shader or material values should be patched from these references alone.

References:
- Sollumz, Vehicle Shaders: https://docs.sollumz.org/documentation/fragments.yft/vehicle-shaders
- Adrian Courrèges, GTA V Graphics Study: https://www.adriancourreges.com/blog/2015/11/02/gta-v-graphics-study/
- CitizenFX RAGE device interface: https://github.com/citizenfx/fivem/tree/master/code/components/rage-device-five


## First implementation strategy — conservative, reversible prototype

The implementation target is now deliberately narrowed to the smallest change supported by the current evidence, rather than waiting for a complete shader reconstruction:

1. Keep the original `visualsettings.dat` as the baseline and preserve every unrelated entry.
2. Use only `misc.CrossPMultiplier.GlobalEnvironmentReflection` as the first candidate setting, because both e161 and e173 demonstrably load it into the timecycle table and multiply a live timecycle field with it.
3. Treat a small increase (initial test candidate: 1.10, with 1.00 as the control) as an experiment, not as a guaranteed paint-reflection control. Do not jump to large values or alter corona, puddle, height-reflection, or unverified material settings in the same test.
4. Do not patch the paint shader or Vulkan callbacks in this first pass. The paint-to-reflection descriptor path is not yet proven, and the previous experimental shader-pointer callback caused a crash risk.
5. Package the altered DAT only after the exact virtual-path override is demonstrably reachable before the timecycle parser. The current OpenIV overlay redirects physical OS paths to `mods/%s`; it has not yet been proven to replace a member inside `common.rpf` or the engine's `commoncrc:/` stream. Therefore, do not ship an APK that merely contains an unused DAT asset or silently changes an unrelated physical file.
6. The first deliverable must remain based on the verified original Gatray APK hash, preserve package identity and original engine payloads, pass APK alignment/signature checks, and be labeled a test build until the user confirms the in-game visual result.

This is the chosen implementation order: first prove the narrow DAT override route and run a reversible 1.00-versus-1.10 test; then use the result to decide whether this live timecycle scalar contributes meaningfully to vehicle reflections. Only after that should the paint-specific native shader path be modified. No graphics change is claimed as implemented by this strategy note.
