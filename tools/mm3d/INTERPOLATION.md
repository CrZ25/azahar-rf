# Experimental top-screen motion interpolation

The Android Vulkan renderer has an opt-in bundled post-processing preset
**MM3D 60 FPS interpolation (experimental)**. This is an independent image-space
fallback, not DekUI's geometry-replay implementation. It uses the existing
librashader per-screen history, a low-resolution block motion search, and
confidence-weighted half-motion sampling. When RF receives a repeated native
frame at the next vblank, the previous and current images match and the shader
returns the native picture. It requests presentation on each vblank.

Select the Vulkan graphics API, turn stereoscopy off, select the preset under
Post-processing shader, keep emulation speed at 100%, and use a 60 Hz display
mode. The bottom display uses the native RF renderer and is not interpolated.
Internal rendering resolution and texture replacement remain available, but
another post-processing preset cannot be stacked with this one.

No gameplay timing changes, ROM patches, or single-screen UI changes are made.
This is intended for a steady 30 Hz source. Unstable cadence, fast movement,
cuts, occlusion, camera rotations, and HUD edges may show artifacts or native
fallback instead of a convincing midpoint. It is not a guarantee of 60 FPS
on-device. Test at 1x first, then raise resolution. Disable the preset to return
to ordinary RF presentation. It does not run under OpenGL or stereoscopy.

The shader stages can be compiled on Linux with
`python3 tools/mm3d/check-interpolation-shaders.py` and system libshaderc.
This checks GLSL to SPIR-V compilation, not librashader reflection, Vulkan
execution, APK build, timing, or physical-device performance.
