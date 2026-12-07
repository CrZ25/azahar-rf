# MM3D Enhanced: development branch

Base: Azahar RF experimental 9399f27933478219bd3dfc22b3bcb377b46c50fa.
Source for gameplay hooks and tests: tgacquin/mm3d-dekui at 021e95070d62eb4a1d0f745dcdc0a3c5a636a30d (GPL-2.0-or-later headers retained; AI-assisted integration into this personal fork).

This first integration keeps the RF native frontend, touchscreen, original screen composition, resolution options, and texture handling untouched. Two optional Project Restoration USA 1.1 features are available in Android's advanced settings; both default off and require a game restart. No game content or modified layouts are distributed. Install standard Project Restoration separately with your legally obtained compatible game. The title identifier and complete instruction signatures guard each replacement; a missing signature leaves the native instruction unchanged.

When either feature is active for the specified title, the session disables RF's NCE and persistent/ahead JIT translation to keep instruction substitution visible. Other titles retain normal RF behavior. The dev package is isolated from Azahar RF, and automatic update checking is disabled by default.

Host tests:
```sh
bash tools/mm3d/check-qol.sh
```

Build status: unit tests are not full Android compilation or game runtime tests. No claim of 60 FPS interpolation yet. Porting Dekui's renderer-side camera/vertex/effect replay into RF requires a separate integration and game verification; native screen composition must remain intact. Classic saving, classic time, audio, bloom, and other QoL options are also pending. Do not label the branch as a finished mod or stable APK.

The standalone camera midpoint math and presentation clock are now imported and host-tested as interpolation groundwork. They are intentionally not wired into RF's Vulkan renderer yet: these tests do not prove rendered 60 FPS, and they do not change the lower-screen behavior. CTest runs them alongside the two gameplay hook tests on native host builds.

Gameplay stage: optional damage and defense scaling, red/blue potion and bottled fairy healing, drop and ammo restrictions, death penalties, fast time, actor and vegetation/prop distance. Defaults leave gameplay unchanged. Each hook is installed only for non-default options in its family, with the matching original or Restoration instruction signatures. Draw distance controls use integer multipliers (1–3x). Desktop builds retain the default values; Android exposes the options in Advanced settings. Fixture tests for healing, death and draw distance compile but require a user-supplied compatible executable, so their runtime assertions have not been validated here.

Interpolation logic import: the dependency-closed camera, character-pose, particle/effect, world-map, inventory and item-motion interpolation modules from DekUI are now preserved in the isolated MM3D source directory. Their five standalone test programs passed locally. These modules are not yet invoked by RF's renderer; they provide the tested math and recognition layer for the forthcoming replay integration. Do not interpret their import as an enabled 60 FPS mode. RF's renderer has materially different asynchronous decoder, direct-to-swapchain and texture/framebuffer ownership paths; the replay and two physical display presentation integration must be adapted to those paths rather than copying the older rasterizer wholesale.

The native owl sword/stick activation and first-statue tutorial suppression are also available as one optional setting; feather-statue saving remains native. The two independent optional 45–70° field-of-view sliders only replace the verified live top-screen camera projection, leaving menus and lower-screen projections untouched. Native defaults remain 45°. The owl host tests passed, but these hooks still require actual game/device validation.
