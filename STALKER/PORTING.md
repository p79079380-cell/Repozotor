# S.T.A.L.K.E.R. — PS3 porting plan

## Target

- Console: PlayStation 3, including Super Slim with HEN.
- First game target: S.T.A.L.K.E.R.: Shadow of Chernobyl.
- Output goal: installable homebrew package (`.pkg`) after a working native build exists.
- Initial graphics target: 480p/720p modes; performance targets must be measured on real hardware.

## Important status

This repository currently contains planning/scaffolding only. There is no working PS3 engine port, executable, or PKG yet. A PC OpenXRay build is not a PS3 build.

The open-source engine code does not include the commercial game data. The user must supply legally obtained game assets; no proprietary assets are stored here.

## Technical workstreams

1. **Source and license audit**
   - [x] Identify the Shadow of Chernobyl source baseline and record its upstream commit/license (see [ENGINE_AUDIT.md](ENGINE_AUDIT.md)).
   - [x] Confirm the legacy source uses Visual Studio projects and Direct3D 9 renderers; a native RSX renderer is required.
   - [ ] Separate reusable runtime code from Windows/editor tooling and audit third-party dependencies file by file.

2. **PS3 toolchain**
   - [x] Establish a reproducible PSL1GHT/PS3DEV build environment in CI.
   - [x] Verify compiler, linker, and required system libraries with pinned smoke tests.
   - [x] Build the minimal PS3 ELF skeleton; packaging tools and on-console launch remain unverified.

3. **Platform layer**
   - Replace Windows-specific entry points, threading, timing, file access, and synchronization.
   - Implement PS3 filesystem paths and user-data/save locations.
   - [x] Add DualShock 3 input mapping and adjustable stick settings (CI compile passed; hardware testing pending).
   - [x] Add a DualShock 3 rumble API (implementation compiled in CI; physical motor response still needs console testing).

4. **Rendering**
   - Audit renderer assumptions and unsupported graphics APIs.
   - [x] Build the upstream RSX graphics test in CI; the project's own renderer still needs real-console validation.
   - [x] Add a rotating wireframe cube and perspective ground grid as a CPU-rendered 3D diagnostic in the framebuffer (not yet RSX 3D geometry).
   - [x] Release RSX framebuffer/depth allocations on normal shutdown and every partial initialization failure (CI compile pending).
   - Implement a deliberately reduced RSX renderer profile before attempting full feature parity.

5. **Audio and game systems**
   - Adapt audio output and streaming.
   - Validate memory use, resource streaming, and save/load behavior on hardware.

6. **Packaging and validation**
   - Produce a debug ELF first, then a HEN-compatible package.
   - Test installation, launch, controller input, logs, and stability on a real PS3.
   - Do not claim an FPS target until measured on hardware.

## First milestone

A minimal PS3 homebrew ELF that starts and initializes video and controller input is now compiling in CI. A rotating wireframe diagnostic scene is now included, rendered by the PPU into the framebuffer; it is not hardware-accelerated 3D geometry. The next milestone is to verify it on a real console, then replace this diagnostic path with RSX vertex buffers and shaders.

## References

- OpenXRay source: https://github.com/OpenXRay/xray
- OpenXRay 16 source: https://github.com/OpenXRay/xray-16
- PSL1GHT: https://github.com/ps3dev/PSL1GHT
- PS3DEV toolchain: https://github.com/ps3dev/ps3dev

## Current checklist

- [x] Confirm exact upstream engine revision for Shadow of Chernobyl.
- [x] Record major platform blockers and license restrictions.
- [ ] Complete detailed runtime dependency and third-party license audit.
- [x] Select and pin a PS3DEV/PSL1GHT toolchain release for CI.
- [x] Install/verify the pinned toolchain in CI and compile the first ELF.
- [x] Build a minimal PS3 video/input ELF in CI (hardware display test still pending).\n- [x] Add DualShock 3 settings state: adjustable stick deadzone and look sensitivity.\n- [x] Add visible text/menu rendering and persist controller settings (CI build passes; PS3 hardware test pending).
- [x] Add clean PS3 XMB exit callback and clear stale DualShock 3 state on disconnect (compiled in CI; hardware behavior pending).
- [x] Add a controller-toggleable CPU 3D diagnostic scene.
- [ ] Implement RSX vertex-buffer and shader rendering (PSL1GHT `rsxtest` API audited; project integration not yet done).
- [ ] Begin platform abstraction layer.
