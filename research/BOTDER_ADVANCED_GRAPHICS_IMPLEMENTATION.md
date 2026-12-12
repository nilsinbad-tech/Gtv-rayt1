# BOTDER Advanced Graphics — implementation map

## Confirmed original launcher architecture

APK under analysis: `GTA.V.Clean.Project.v2.0.SFILE.MOBI.apk`

SHA-256: `f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e`

Relevant source classes from JADX:
- `com.thegwchr.fuzzy.LauncherActivity`
- `com.thegwchr.fuzzy.NSGraphics`
- `com.thegwchr.fuzzy.NSGraphicsRows`
- `com.thegwchr.fuzzy.NSOptions`
- `com.thegwchr.fuzzy.NSQuality`
- `com.thegwchr.fuzzy.NSExitButtonInstall`
- `com.thegwchr.fuzzy.NSTrainer`

## How the original graphics settings work

`LauncherActivity.buildSettingsPanel()` constructs the original settings page. It creates:
- Display: `resolution`, `vsync`, `fpsTarget`.
- Performance: `threadPinning2`, `vulkanDriver` (plus driver import/remove actions).
- Graphics preset: `quality` with low/default/ultra/custom.
- Custom graphics rows built by `buildCustomGraphics()`:
  - `gfx_lod`
  - `gfx_extendedDistance`
  - `gfx_distanceScaling`
  - `gfx_popDensity`
  - `gfx_popVariety`
  - `gfx_shadows`
  - `gfx_softShadows`
  - `gfx_hiresShadows`
  - `gfx_longShadows`
  - `gfx_shadowDistance`
  - `gfx_reflections`
  - `gfx_ssao`
  - `gfx_fxaa`
  - `gfx_grass`
  - `gfx_particles`
  - `gfx_water`
  - `gfx_postfx`
  - `gfx_motionBlur`
  - `gfx_fog`
  - `gfx_aniso`
- Texture quality: `textureQuality` (not shown when low-RAM detection is true).
- Renderer diagnostic flags are conditionally displayed only for bank builds.

All standard launcher settings use SharedPreferences file `launcher`. The row factory `settingRow(...)` writes the selected string value to that preference key. `settingsArgs()` later converts those values into engine launch arguments, including `-width/-height`, `-androidNoVSync`, `-androidFpsTarget`, `-androidQuality`, `-androidGfx`, `-globalLOD`, and `-textureQuality`.

## Existing Clean Project advanced rows are a different feature

`NSGraphicsRows.install()` adds seven effect toggles after the preset/custom graphics area:
- menu FPS fix
- far blur
- god rays
- cloud shadows
- helicopter blur
- underwater blur
- depth of field

These use a separate SharedPreferences file named `ns_graphics` and a native bitmask setter. They are not duplicates of the standard graphics settings and must not be mistaken for the new BOTDER section.

`NSOptions.install()` also adds command-line options for light shaders, rain particles, worker threads, and extends FPS/resolution choices. These should be considered when reproducing the complete set of visible graphics/display options.

## Confirmed application lifecycle

`NSExitButtonInstall.run()` invokes `NSOptions.install()`, `NSQuality.install()`, and `NSGraphicsRows.install()` after the launcher has created its settings panel. This is the existing post-build hook point used by Clean Project's additions.

`NSTrainer.afterGame()` invokes `NSGraphics.start()` before attaching the trainer (offline mode), so the seven `ns_graphics` switches are applied when the game starts.

## BOTDER design decision

Do not create a second independent set of ordinary graphics values. The new **CONFIGURACIÓN AVANZADA** section should be a second UI surface over the same `launcher` preference keys used by the original menu.

Implementation requirements:
1. Preserve the existing original display/performance/graphics sections unchanged.
2. Add a separate section titled **CONFIGURACIÓN AVANZADA**.
3. Duplicate all applicable original display and graphics rows (resolution, VSync, FPS, preset, custom graphics, texture quality), and include the additional Clean Project display/graphics rows that are available at runtime.
4. Both UI surfaces must read from and write to the same `launcher` keys. When either menu changes a value, refresh the corresponding row in the other menu so both show the same selection.
5. Keep the original preset/custom visibility rules: custom-only controls remain grouped under the Custom preset. Do not accidentally expose controls which are intentionally hidden by the preset logic.
6. Keep `vulkanDriver` and driver import/remove actions in the original performance section unless later product design explicitly asks to duplicate driver management. The BOTDER section can expose a read-only driver value if needed; it should not create a second driver picker.
7. Keep the seven existing `ns_graphics` toggles intact and separate. The new BOTDER reflection controls may use their own BOTDER preference namespace, but they must be wired to verified engine controls before being presented as functional.
8. The new reflection profiles MEDIUM/HIGH must not be represented as hardware ray tracing. They can only expose features/quality levels verified in the native engine.

## Technical risk / next implementation gate

The APK is not an Android Studio source project; the inspected source is decompiled DEX output. Before editing the APK, establish a reproducible smali rebuild path and inspect:
- how `NSExitButtonInstall` is scheduled and how often it runs;
- the exact fields in `GtaFrontend.OptionRow` needed to clone a row and keep both rows synchronized;
- `NSQuality` and `NSOptions` listener wrappers, so cloned rows do not bypass their behavior;
- app signing identity and whether an existing private signing key is available.

No APK code has been changed and no modified APK has been built. The original release asset remains unchanged.
