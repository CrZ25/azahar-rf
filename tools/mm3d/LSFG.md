# External LSFG experiment

Graphics settings exposes a launcher for the independently installed LSFG Android
companion (com.lsfg.android). The existing bundled interpolation preset is unchanged.
The companion controls its own per-Android-app profiles and multiplier; this is not
an in-process renderer or a per-ROM LSFG setting. Do not enable both engines.

The companion requires the user's own legitimate Lossless.dll and its capture
permissions. No DLL, extracted shader, or third-party app code ships here.
Dual physical display capture, input routing, latency, and Adreno 722 performance
are not validated. If capture interferes with touch or the second display, stop it.

For native integration the MIT Android framegen backend exposes
createContextFromAHB, presentContext and waitIdle. A future adapter must export
or allocate two input AHardwareBuffers, keep them alive through dispatch, allocate
one output per generated frame, synchronize queue ownership across Vulkan devices,
and independently schedule top-screen output. The reference checkout's DXBC
submodule could not be fetched in this environment, so no native backend was built.
