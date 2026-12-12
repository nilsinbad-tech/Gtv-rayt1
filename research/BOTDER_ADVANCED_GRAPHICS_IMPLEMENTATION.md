# BOTDER Advanced Graphics — implementation map

## Confirmed original launcher architecture

APK under analysis: `GTA.V.Clean.Project.v2.0.SFILE.MOBI.apk`

SHA-256: `f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e`

Relevant source classes from JADX:
- `com.thegwchr.fuzzy.LauncherActivity`
- `com.thegwchr.fuzzy.GtaFrontend` (`OptionRow`)
- `com.thegwchr.fuzzy.NSGraphics`
- `com.thegwchr.fuzzy.NSGraphicsRows`
- `com.thegwchr.fuzzy.NSOptions`
- `com.thegwchr.fuzzy.NSQuality`
- `com.thegwchr.fuzzy.NSExitButtonInstall`
- `com.thegwchr.fuzzy.NSTrainer`

## Original settings and preference contract

`LauncherActivity.buildSettingsPanel()` constructs the original settings page:

**Display**
- `resolution`
- `vsync`
- `fpsTarget`

**Performance**
- `threadPinning2`
- `vulkanDriver` plus driver import/remove actions

**Graphics**
- `quality` preset: low/default/ultra/custom
- `textureQuality` (hidden when low-RAM detection is true)
- Custom graphics values created by `buildCustomGraphics()`:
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
- Renderer diagnostic flags are conditionally displayed only for bank builds.

All these standard values are stored in SharedPreferences file `launcher`. The `settingRow(...)` listener writes the selected string to its key. `settingsArgs()` later translates these values into engine launch arguments, including `-width/-height`, `-androidNoVSync`, `-androidFpsTarget`, `-androidQuality`, `-androidGfx`, `-globalLOD`, and `-textureQuality`.

## Additional graphics controls already installed by Clean Project

`NSGraphicsRows.install()` adds seven effect toggles:
- menu FPS fix
- far blur
- god rays
- cloud shadows
- helicopter blur
- underwater blur
- depth of field

They use the separate SharedPreferences file `ns_graphics` and a native bitmask setter. These are not duplicates of the normal launcher graphics values.

`NSOptions.install()` adds command-line controls for light shaders and rain particles, adds worker-thread choices, and expands FPS/resolution choices. Its custom-only options write arguments into `commandline.txt`; their existing listener behavior must be preserved if they are mirrored.

## Lifecycle and row behavior

The launcher creates `settingsPanel`, `settingRows`, and `settingKeys` in `LauncherActivity`. It posts `NSExitButtonInstall` to the main-thread Handler during launcher setup. That hook calls `NSOptions.install()`, `NSQuality.install()`, and `NSGraphicsRows.install()` once the settings view exists.

`GtaFrontend.OptionRow` contains:
- private `options: String[]`
- private `index: int`
- `listener: OptionRow.Listener`
- `setIndex(int)`, which refreshes the displayed selection
- `index()`

Its listener receives the selected index. The original `LauncherActivity.settingRow()` listener captures the preference key and its allowed value array. `NSQuality` wraps the preset listener to manage the Custom-only visibility and Super Low preset. `NSOptions` wraps custom-only rows to maintain `commandline.txt`.

## BOTDER implementation design

The new **CONFIGURACIÓN AVANZADA** is a second UI surface over the existing `launcher` keys—not a second independent settings store.

1. Preserve the original normal settings page and all its rows.
2. Add a separate **CONFIGURACIÓN AVANZADA** section containing the same applicable display and graphics controls.
3. Both menus read/write the same `launcher` values. A change in either view must refresh the matching row in the other view.
4. Keep preset behavior: custom-only controls remain hidden unless `quality=custom`; texture quality follows the original low-RAM visibility rule.
5. Mirror the effective values and option labels after `NSOptions.install()` modifies FPS/resolution choices. Do not bypass its existing command-line side effects for shader/rain/worker-thread options.
6. Keep driver import/remove actions in the original performance section; do not create a second driver installer.
7. Preserve the existing seven `ns_graphics` toggles as their own feature group. Do not rename or erase them.
8. Add BOTDER reflection controls only after each parameter is tied to a verified engine path. MEDIUM/HIGH must not be described as hardware ray tracing.

A safe row-mirroring implementation should use one preference key per setting and a synchronization registry of original/advanced rows. On selection, write the shared value once and update both row indices. Avoid invoking the original listener twice: some listeners write command-line arguments or manage preset visibility. For wrapped rows, route through the original listener exactly once, then synchronize the counterpart row. For preset changes, refresh advanced custom-row visibility from the same `quality` value.

## Next implementation gate

The APK is not an Android Studio source project; JADX output is decompiled DEX source, not a ready-to-build project. Before changing the APK:
- confirm the exact smali rebuild/sign pipeline and preserve all original DEX/resources/native libraries;
- inspect the scheduling/duplication guard around `NSExitButtonInstall`;
- inspect all listener wrappers and the actual row ordering after `NSOptions.install()`;
- verify signing certificate and whether a matching private signing key exists.

No APK code has been changed and no modified APK has been built. The original release asset remains unchanged.
