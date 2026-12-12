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

## Advanced mobile UI visual specification (confirmed by user)

The advanced page must look and feel like a distinct premium mobile graphics console, not like a recolored copy of the stock settings list.

### Visual identity
- Page title: **BOTDER ADVANCED / GRAPHICS LAB**.
- Deep navy/near-black base (#07111F / #0B1422), cyan/electric-blue primary accents (#43DFFF / #00BFFF), restrained violet secondary accent (#8B7CFF), readable white text and muted blue-grey helper text.
- High-contrast cards with rounded corners, thin cyan edge strokes, subtle gradient/soft glow treatment; selected controls get a clear illuminated state.
- Compact technical labels and small status captions (e.g. RENDER ENGINE, REFLECTIONS, DISPLAY, IMAGE QUALITY) while keeping normal Spanish labels understandable.
- Distinct MEDIUM and HIGH profile cards with obvious selected state and a short plain-language description.
- Modern selectors/toggles/sliders; avoid dense tiny text, horizontal overflow, or controls that require precision tapping.

### Mobile-first behavior
- Portrait-first layout for Android phones, full-width cards, minimum comfortable touch targets, vertical scrolling, and safe-area/inset-aware spacing.
- Keep animations minimal and inexpensive (short fades/state transitions only); no continuously animated backgrounds, particle effects, or expensive blur layers that could compete with GTA V.
- The advanced page is a separate destination inside the APK launcher graphics settings, opened by a dedicated **CONFIGURACIÓN AVANZADA** entry. It must not replace or restyle the original settings page.
- Include a clear back/return control to the original launcher settings. The in-game floating trainer/menu is out of scope and must remain untouched.

### Content structure
1. Header/status panel: BOTDER ADVANCED, Graphics Lab, renderer/device status where the value is genuinely available.
2. Reflection Engine: MEDIUM/HIGH profile cards; only expose switches/levels after a verified engine mapping exists. Do not label the implementation hardware ray tracing.
3. Display: duplicate resolution, VSync and target FPS.
4. Performance: duplicate thread pinning if applicable; Vulkan driver import/remove remains only in the original page.
5. Graphics: duplicate preset, texture quality (respect original low-RAM visibility), and every custom graphics option from the original page.
6. Clean Project extras: retain the seven existing ns_graphics toggles in their own group, preserving their original preference store and native bitmask behavior.

### Functional and safety requirements
- Every duplicated standard control reads/writes the exact same launcher preference key as the original. The two views must refresh each other after changes, including after NSOptions changes the allowed FPS/resolution choices.
- Preserve original listeners and their side effects; invoke each original listener once only. Preserve Custom visibility and low-RAM texture-quality behavior.
- Do not add decorative controls that claim to change rendering when no verified engine path exists. Reflection profile cards may be shown as a clearly marked preview/locked state until the native mapping is verified.
- Preserve original APK contents, Clean Project attribution, and the untouched original release asset. Modified APK must be rebuilt, signed with a BOTDER-owned key, signature-verified, and install-tested separately.

## Signing / online-service compatibility gate (newly confirmed)

The launcher contains an APK integrity check in `com.thegwchr.fuzzy.C0275a.m31a(Context)`. It compares the installed signing-certificate SHA-256 against the official expected value and also requires the packaged native-library filename set to match an exact whitelist (`libgtav.so`, `libfzvulkan.so`, `libhook_impl.so`, `libmain_hook.so`, `libfile_redirect_hook.so`, `libgsl_alloc_hook.so`, all under `arm64-v8a`). A rebuilt APK signed with a BOTDER-owned key will therefore fail the official-build check even if its APK signature is valid. The launcher explicitly warns that GWSC and Online are unavailable when this check fails.

The original signing certificate is visible in the APK, but the corresponding private signing key is not present in the APK and cannot be recovered from it. Do not claim that re-signing preserves official identity or online compatibility. Unless the user supplies an authorized official signing key or the project owner provides a supported signing route, treat any modified APK as a private/offline build and preserve the integrity check rather than silently bypassing it. This gate must be resolved and documented before producing a distributable APK.

## User deployment target: private offline Story Mode only

The user has explicitly confirmed that they play GTA V Story Mode offline only and do not use GTA Online. Therefore the BOTDER build is a private, offline-focused build. Online/GWSC compatibility is not a release requirement and must not block the graphics work. Do not remove or patch the APK integrity check merely to restore Online/GWSC; leave those services unavailable in the private re-signed build. Preserve Story Mode functionality, local saves where feasible, the original game assets, and the original Clean Project attribution. Before installation testing, verify that the package installs and launches Story Mode offline; test save/load and core gameplay. Clearly label the output as offline/private if a BOTDER signing key is used.

Priority order for this user: (1) preserve offline Story Mode stability, (2) implement the separate futuristic advanced launcher page with shared settings, (3) connect only verified rendering controls, (4) tune reflection quality for the OnePlus 9 Pro. Do not spend effort restoring Online/GWSC.

## 2026-12-12 implementation checkpoint

A successful APKTool rebuild-feasibility run (`49027920740`) produced a rebuilt unsigned APK and a full decoded Smali tree. The rebuild output verified with APK Signature Scheme v2 after test signing; this is a feasibility check only, not a BOTDER release. The original APK SHA-256 was re-confirmed as `f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e`. The trace workflow's JADX release-asset download failed with HTTP 403, so it has been changed to use APKTool from Ubuntu packages and export Smali directly; this avoids the blocked GitHub release asset. `LauncherActivity.buildSettingsPanel()` and `settingRow()` are present in the decoded Smali, confirming the actual launcher surface and its preference-backed rows can be traced without modifying the in-game trainer. The extracted settings include resolution, VSync, FPS target, thread pinning, Vulkan driver, quality preset, texture quality, and conditional renderer diagnostics. Next implementation step: map each original row's preference key, option values, and listener side effects in Smali, then add the separate advanced page without replacing the original panel. No BOTDER APK or reflection enhancement has been built yet.

## Verified launcher setting-row trace (APKTool Smali, 2026-12-12)

The rebuild-feasibility artifact contains the decoded launcher Smali. `LauncherActivity.settingRow(title, preferenceKey, storedValues, labels)` reads from the launcher's existing `prefs` SharedPreferences object, creates one `GtaFrontend.OptionRow`, attaches `LauncherActivity$44` as its listener, then registers the row in `settingRows` and maps it to its preference key in `settingKeys`. This is the actual shared-preference mechanism; a second page must read/write the same `prefs` keys and refresh the matching OptionRow, not create an independent preference file.

The decoded `buildSettingsPanel()` directly creates rows for `resolution`, `vsync`, `fpsTarget`, `threadPinning2`, `vulkanDriver`, `quality`, and `textureQuality`. It also creates renderer-diagnostic rows only under its diagnostic-build condition. `settingsArgs()` reads `resolution`, `vsync`, and `fpsTarget` and serializes launch flags including `-width`, `-height`, `-androidNoVSync`, and `-androidFpsTarget`; the quality and graphics argument mapping continues in the same method and must be traced before altering it. The row listener is the existing side-effect path and must not be called twice during synchronization.

Important scope correction: this trace proves the launcher rows and preference mechanism, but does not yet prove that all `gfx_*` settings listed in the earlier high-level audit are ordinary visible rows in `buildSettingsPanel()`. Those keys need to be traced through `NSOptions`, `NSQuality`, and the remainder of `settingsArgs()` before duplicating them. Next safe implementation unit is a read-only preference/row synchronization prototype and a compile/rebuild test; do not yet add nonfunctional reflection sliders or change renderer binaries.

## Verified custom graphics keys and launch mapping

`LauncherActivity.CUSTOM_GFX` contains 15 suffixes, stored under the shared `launcher` preferences as `gfx_<suffix>`: `shadows`, `softShadows`, `hiresShadows`, `longShadows`, `shadowDistance`, `reflections`, `ssao`, `fxaa`, `grass`, `particles`, `water`, `postfx`, `motionBlur`, `fog`, `aniso`. `gfx_lod` is a separate preference read before that array; together these make 16 base Custom graphics controls. If the selected LOD enables PC-distance settings, four more suffixes are included: `extendedDistance`, `distanceScaling`, `popDensity`, `popVariety`. In Custom mode, `settingsArgs()` reads these same `gfx_*` keys and serializes non-empty values into `-androidGfx=<name>:<value>;...`; it also reads `gfx_lod` separately and emits `-globalLOD=<value>`. Outside Custom mode it emits `-androidQuality=<preset>`; Ultra additionally supplies `-globalLOD=1.0` unless overridden. Texture quality is read from `textureQuality` unless low-RAM detection forces `0`. Thread pinning reads `threadPinning2` and can emit `-androidNoAffinity`.

The advanced page therefore must duplicate the visible Custom controls using the exact `gfx_*` keys, and must preserve the `quality=custom` visibility rule. The earlier list of custom controls should be corrected to 16 base values, with the four PC-distance values conditional. `reflections` is an existing quality setting; it is not evidence of a new reflection algorithm. The new BOTDER reflection modes must remain separate until a native parameter or rendering hook is proven to consume them.

## Listener and synchronization behavior verified

`GtaFrontend.OptionRow.step()` changes its displayed index, then invokes its attached listener once. The base `LauncherActivity$44.changed(index)` writes the selected stored value into the existing `launcher` SharedPreferences using `apply()`. Some existing rows have listener wrappers installed by `NSQuality`/`NSOptions` to perform additional visibility or `commandline.txt` side effects. Therefore the advanced page must route a selection through the original row's current listener exactly once, then update the matching original/advanced row indices and call `refresh()`/`setIndex()` for display only. Calling both listeners would risk duplicate side effects. `OptionRow.setIndex()` itself only normalizes the index and refreshes the display; it does not call the listener. This gives a concrete synchronization strategy without a second preference store.


## 2026-12-12 launcher trace recovery and listener audit

The launcher trace workflow now completes with APKTool 2.11.1, which supports the APK's DEX 040 files. The earlier run failed because Ubuntu's packaged APKTool 2.7.0 could not decode DEX 040; this was a tooling incompatibility, not APK corruption. Successful run: `49029262169`. Artifact: `BOTDER-Launcher-Settings-Trace` (artifact ID `16640286105`). The downloaded trace confirms the original APK hash remains `f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e`.

Additional verified details from Smali:

- `OptionRow.step()` updates the selected index and then invokes exactly one attached `listener.changed(index)`. `setIndex(index)` only updates the display and does not invoke the listener.
- The base row listener (`LauncherActivity$44`) writes the mapped value to the launcher's existing `launcher` SharedPreferences.
- `NSQuality.install()` replaces the quality row's listener with an `NSQuality` wrapper. Its `changed()` performs Super Low state transitions and delegates to the original listener. A mirrored quality row must invoke the current wrapper once, not the base listener directly.
- `NSOptions.install()` wraps selected custom-only option rows. Its listener can update `commandline.txt` and preference-backed option state; a mirrored row must preserve that wrapper and invoke it once.
- The Custom LOD row is also wrapped by `LauncherActivity$43`: after delegating to the original save listener, it shows/hides the four PC-distance controls in the original custom panel. An advanced duplicate must additionally update the visibility of its own four corresponding controls.
- `NSExitButtonInstall.run()` applies `NSOptions`, `NSQuality`, `NSGraphicsRows`, and other Clean Project integrations after the base settings panel exists. The advanced page must be installed after these wrappers have been applied so it mirrors the effective listeners and options.
- `NSGraphicsRows.install()` adds its own controls into the original settings panel and uses the separate `ns_graphics` preference/bitmask system. Keep these controls separate and untouched unless explicitly mirrored with their original listener behavior.

Implementation implication: do not create advanced copies by calling `LauncherActivity.settingRow()`, because that method also registers each new row in the launcher's global `settingRows` and `settingKeys` collections. Instead, construct presentation-only mirrored rows (or equivalent controls) from the original rows after all installers run, associate each with its original row and preference key, delegate changes through the original row's *current* listener exactly once, then update both displayed indices with `setIndex()`. The advanced LOD wrapper must also synchronize its own PC-distance group visibility. This is a design derived from the actual Smali trace; no APK source has yet been modified.


## 2026-12-12 post-trace integration checkpoint

The downloaded `BOTDER-Launcher-Settings-Trace` artifact was inspected directly. The exact post-panel installation hook is `NSExitButtonInstall.run()`: it installs `NSOptions`, `NSQuality`, `NSGraphicsRows`, `NSStability`, `NSLowMemory`, `NSDrivers`, `NSAbout`, `NSSaves`, and `NSMods` before returning. This confirms the advanced-page hook belongs at the end of this run method, after the existing wrappers and additions, not in `LauncherActivity.buildSettingsPanel()` and not in `NSTrainer.afterGame()`.

The trace artifact also contains the concrete `GtaFrontend$OptionRow` implementation. Its public constructor is `(Context, CharSequence, String[], int)`; `index()`, `refresh()`, `setIndex(int)`, and `step(int)` are available. This makes a presentation-only mirror technically possible, but it does not by itself expose a safe public route to the original row's private listener. The next code change must therefore first establish a package-local bridge/registry to the existing row listener and preference-key mapping, then add the advanced page. It must not create a second settings store or call the base listener directly when a wrapper is installed.

The artifact confirms the current checkpoint is still analysis-only: no launcher Smali, resources, native libraries, or original APK bytes have been changed. The original release asset remains untouched. The next implementation slice is the launcher-side bridge plus a separate advanced-page container, followed by APKTool rebuild and static verification before attempting a private offline install test. Reflection MEDIUM/HIGH remains preview/locked until a verified native parameter path is wired.


## 2026-12-12 additional Smali inspection — integration boundary

A second direct inspection of the exported Smali confirms the exact post-install order in `NSExitButtonInstall.run()`: the existing integrations run through `NSMods.install()`, then the exit control is added, the home skin is applied, and language reopening runs. A BOTDER hook should be placed after the existing wrappers have been installed; it must also account for the later skin/language refresh so the advanced destination is not overwritten.

The `GtaFrontend$OptionRow.listener` field is package-local (not private). A new helper in the same `com.thegwchr.fuzzy` package can therefore access the current listener directly and delegate a change exactly once, preserving the `NSQuality` and `NSOptions` wrappers. This removes the need for reflection just to invoke the effective listener. The option array and index remain private; the helper should use the existing `index()`/ `setIndex()` methods and construct mirrored rows from a captured copy of the visible labels.

The launcher row collections `settingRows` and `settingKeys`, and the `settingsPanel` reference, are private. A small package-local accessor added to `LauncherActivity` is preferable to reflection for exposing a read-only snapshot of row/key pairs and the current panel. The accessor must not register mirrored rows into the global list, because that list is used by the original navigation/focus system.

Implementation sequence now narrowed to:
1. Add a minimal package-local accessor in `LauncherActivity` that returns a snapshot of the original row/key associations and exposes the existing settings panel only to the advanced-page installer.
2. Add a package-local BOTDER page helper that creates a separate scrollable view, uses presentation-only mirror rows, delegates through each original row's current listener once, and synchronizes indices without calling listeners again.
3. Add one guarded hook after the current NS wrappers are installed; ensure skin/language refresh does not erase the new entry.
4. Build with APKTool 2.11.1, run DEX/smali verification, zipalign and sign with a BOTDER-owned private key. Keep the original release APK and its signing identity untouched.
5. Do not expose MEDIUM/HIGH as working render profiles yet. Show them as a clearly labelled preview/locked capability until a native render parameter is traced to an actual setter/consumer.

No APK code has been modified in this checkpoint. This is a more precise implementation plan, not a claim that a modified APK exists.


## 2026-12-12 OptionRow encapsulation check

A closer read of `GtaFrontend$OptionRow.smali` corrected one detail in the proposed mirror-row design: the `options` array is private, while `listener` is package-local. A same-package helper can call the effective listener, but cannot safely copy the option labels without a small accessor on OptionRow. The correct bridge is a package-local `optionsCopy()[Ljava/lang/String;` method that returns a clone of the private array, plus package-local LauncherActivity accessors that return a snapshot of the row/key associations and the current panel. Returning a clone avoids exposing mutable internal option storage.

The original `settingRow()` implementation confirms it creates the row from the display-label array, attaches `LauncherActivity$44`, and then registers the row in the global `settingRows` and `settingKeys` collections. The advanced page must not call this method for mirrored controls. It should build a separate presentation container and mirror rows, use `optionsCopy()` for the visible labels, delegate the current original listener exactly once, and synchronize both indices through `setIndex()`.

This check is a code-level refinement only. No APK source, DEX, resource, native library, or release asset has been modified. The next patch must add and test these accessors before the advanced screen is attached, so an incorrect mirror cannot corrupt the original settings navigation.


## 2026-12-12 launcher bridge compile verification

Commit `74b60f6eb98ad74a346038460bffb9aa7f42bced` completed workflow run `49031693940` successfully. The workflow decoded the exact original release APK, added the package-local OptionRow option-array clone accessor and LauncherActivity row/key/panel accessors, rebuilt with APKTool 2.11.1, zip-aligned, signed the private offline checkpoint, and uploaded artifact `BOTDER-Bridge-Compile-Test` (artifact ID `16640714018`). The embedded `original.sha256` confirms the downloaded input was the expected original APK hash `f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e`. The rebuilt APK archive passes ZIP integrity checks and retains all five DEX files, AndroidManifest.xml, and the ARM64 native libraries. This is still a bridge/accessor compile checkpoint, not the advanced UI build and not a device/gameplay test.

Next implementation gate: inspect the launcher's actual settings navigation/container lifecycle and skin/language refresh behavior, then add a separate advanced-page destination and an entry point without altering the original graphics page. Only after the screen can be opened and closed safely should mirror rows and shared-listener synchronization be added. Reflection MEDIUM/HIGH remains clearly marked preview until an engine consumer is verified.


## 2026-12-12 Graphics Lab navigation prototype

Commit `50c578af0fa02266ce78dbf696cd8ae4a0e2e6b9` added a guarded **BOTDER ADVANCED • CONFIGURACIÓN AVANZADA** entry to the existing launcher settings panel after the Clean Project wrappers and language reopen hook. The entry opens a separate Graphics Lab dialog with the BOTDER navy/cyan/violet visual identity, Story Mode/offline label, and MEDIUM/HIGH preview cards explicitly marked as not connected to the renderer. The original settings rows and trainer overlay are not replaced. Successful workflow run `49032110516` rebuilt and signed this prototype from the verified original APK; artifact ID `16641422658`. The artifact ZIP integrity check passed and its contents retain the five DEX files, manifest, and ARM64 game/Vulkan libraries. The embedded input hash matches the expected original APK SHA-256.

A small HIGH-card padding correction was committed afterward as `a0e8bd935aec3c633aac95981ff7f23ed0b0527d`; this later commit has not yet been rebuilt in Actions. Do not treat the earlier artifact as containing that correction.

This is a navigation/UI-shell prototype only. It does not yet duplicate the original graphics controls, synchronize values, or change reflection rendering. Next steps are to rebuild the padding correction, then implement the shared-key mirrored controls in staged groups and verify listener delegation. No device install/gameplay test has been performed.


## 2026-12-12 user-approved architecture correction — independent BOTDER settings

This section supersedes the earlier proposal that BOTDER mirror controls read/write the original `launcher` preference keys. The user's explicit requirement is that BOTDER Advanced be a fully independent graphics configuration system.

- The original Clean Project graphics page, its `launcher` SharedPreferences, row listeners, command-line generation, and all original controls remain untouched.
- BOTDER uses its own SharedPreferences file named `botder_graphics`. It must not read, write, mirror, or synchronize the original `launcher` values.
- BOTDER may present its own equivalents of display and graphics controls, but those values are BOTDER-owned. A separate adapter must translate only verified BOTDER values into an isolated launch configuration; it must not mutate the original settings store or overwrite the original `commandline.txt` without a reversible, BOTDER-owned mechanism.
- MEDIUM/HIGH are BOTDER-owned profile selections. The profile choice can be persisted now, but must remain explicitly marked as a saved preference / preview until a verified engine consumer applies it.
- Existing Clean Project extras under `ns_graphics` remain untouched and are not silently imported into BOTDER.
- No original option listeners, `OptionRow` wrappers, `settingsArgs()`, or original launcher preference keys may be used as the BOTDER implementation bridge.

### Current implementation slice

Commit `3d9ed816f469eef25634f38213d956973f885260` adds MEDIUM/HIGH profile buttons to the Graphics Lab prototype. Their click listener writes only `reflection_profile` to the BOTDER-specific `botder_graphics` SharedPreferences file. The APK build workflow includes static checks for this storage namespace and for the two profile buttons.

This slice does not yet apply render settings. The next implementation units are:
1. Add a BOTDER-owned preference model for each advanced control, with defaults and range validation.
2. Build the complete independent mobile UI (display, performance, texture, shadows, reflections, water, post-processing, and other applicable graphics controls) without touching the original page.
3. Trace a separate BOTDER launch/configuration handoff that does not modify the original launcher preferences or original configuration files.
4. Reverse-map reflection variables to actual native consumers/setters before enabling MEDIUM/HIGH render application.
5. Keep unknown or unsupported controls visibly locked instead of presenting decorative controls as functional.

The original APK release remains the sole build input and must be SHA-256 verified before each rebuild. A BOTDER-signed output is a private offline build; retain the original APK and do not bypass its integrity check.
