# S.T.A.L.K.E.R. — PS3 porting plan

## Target

- Console: PlayStation 3, including Super Slim with HEN.
- First game target: S.T.A.L.K.E.R.: Shadow of Chernobyl.
- Output goal: installable homebrew package (.pkg) after a working native build exists.
- Initial graphics target: 480p/720p modes; performance targets must be measured on real hardware.

## Important status

This repository contains a native PS3 diagnostic prototype, not a playable S.T.A.L.K.E.R. port. CI now builds a prototype PKG. The application has a controller-driven three-card trilogy launcher shell (with abstract placeholder cover art), a settings menu, a first-person exploration prototype with DualShock walking/turning/vertical camera look, simple building collision, a reticle/HUD, and an RSX shader path that submits three independently transformed indexed cubes (shared 8-vertex/36-index mesh) plus a separate indexed ground slab using RSX vertex buffers and vertex/fragment programs. The current vertex shader now applies uploaded projection and camera model-view matrices directly on the RSX; the player can walk and turn through a small blockout area with the DualShock 3. An RSX Z-buffer clear and LESS depth test are enabled. Mesh vertices stay in local space in three immutable RSX buffer slices; the vertex shader applies the uploaded projection and per-object model-view matrices. Full triangle clipping is still future work. Visual correctness still needs a console test. The shader path has compiled and packaged in CI, but has not yet been visually validated on a real PS3. The PKG contains no S.T.A.L.K.E.R. engine or game data.

The open-source engine code does not include the commercial game data. The user must supply legally obtained game assets; no proprietary assets are stored here. A first PS3-side recursive importer now copies a complete source directory from mounted USB storage into `/dev_hdd0/game/STK000001/USRDIR/gamedata`, preserving subdirectories and copying `.db` archives unchanged. It reports copied file count, byte count, and skipped files. The home screen's TRIANGLE action invokes the importer when a supported USB folder is found. Archive extraction, resource decoding, and runtime loading are not implemented.

The launcher currently shows Shadow of Chernobyl, Clear Sky, and Call of Pripyat as selectable cards. D-pad LEFT/RIGHT changes selection; CROSS opens the SoC diagnostic scene. The other two entries display a clear not-yet-ported message rather than pretending to launch. The cards use abstract placeholder artwork; user-provided lawful cover images and the requested final visual polish remain future work.\n\n## Technical workstreams

1. **Source and license audit**
   - [x] Identify the Shadow of Chernobyl source baseline and record its upstream commit/license (see [ENGINE_AUDIT.md](ENGINE_AUDIT.md)).
   - [x] Confirm the legacy source uses Visual Studio projects and Direct3D 9 renderers; a native RSX renderer is required.
   - [ ] Separate reusable runtime code from Windows/editor tooling and audit third-party dependencies file by file.

2. **PS3 toolchain**
   - [x] Establish a reproducible PSL1GHT/PS3DEV build environment in CI.
   - [x] Verify compiler, linker, and required system libraries with pinned smoke tests.
   - [x] Build the minimal PS3 ELF/SELF skeleton in CI.
   - [x] Build a prototype PKG in CI (installation and launch remain unverified on-console).

3. **Original game data import**\n   - [x] Add a recursive PS3 USB-to-HDD copy routine for the user's own game installation, preserving directory structure and original archive files.\n   - [ ] Add an import screen, source selection, free-space check, progress display, cancellation, and resumable copy.\n   - [ ] Inspect SoC database archives and implement or integrate a compatible `.db` reader.\n   - [ ] Convert/load original meshes, textures, levels, sounds, configs, and scripts through platform-specific resource backends.\n   - [ ] Validate imported data against a complete legally obtained Shadow of Chernobyl installation.\n\n4. **Platform layer**
   - Replace Windows-specific entry points, threading, timing, file access, and synchronization.
   - Implement PS3 filesystem paths and user-data/save locations.
   - [x] Add DualShock 3 input mapping and adjustable stick settings (CI compile passed; hardware testing pending).
   - [x] Add a DualShock 3 rumble API (implementation compiled in CI; physical motor response still needs console testing).

5. **Rendering**
   - Audit renderer assumptions and unsupported graphics APIs.
   - [x] Build the upstream RSX graphics test in CI; the project's own renderer still needs real-console validation.
   - [x] Add a rotating wireframe cube and perspective ground grid as a CPU-rendered 3D diagnostic in the framebuffer.
   - [x] Add RSX framebuffer/depth allocation cleanup on normal shutdown and partial initialization failure (CI compile passed; hardware validation pending).
   - [x] Add an initial RSX shader path with indexed geometry, vertex/fragment programs, and per-object vertex-buffer slices (CI compile/package passed; console visual test pending).
   - [x] Add explicit model/view/perspective matrix composition and upload projection plus per-object model-view matrices to the RSX vertex shader; mesh vertices remain in local space.
   - [x] Add the first separate indexed ground mesh to the RSX environment path.
   - [ ] Replace the diagnostic cubes with reusable indexed meshes, add lit scene geometry, and create a reduced renderer profile.

6. **Audio and game systems**
   - Adapt audio output and streaming.
   - Validate memory use, resource streaming, and save/load behavior on hardware.

7. **Packaging and validation**
   - [x] Produce a prototype PKG in CI and upload it as an Actions artifact.
   - [ ] Test installation, launch, controller input, logs, and stability on a real PS3.
   - Do not claim an FPS target until measured on hardware.

## PS3 platform layer progress\n\nThe PS3 platform boundary now exposes microsecond time, sleep, directory checks, directory creation, regular-file size queries, bounded file read/write helpers, and a streaming file API through `stalker_platform.h/.c`. The recursive USB asset importer now copies files in 32 KiB chunks through the platform streaming interface rather than calling `fopen`/`fread`/`fwrite` directly. Directory creation and regular-file checks are also routed through the platform boundary. The main loop uses measured frame time (clamped to 50 ms) for movement and camera updates; controller settings use the bounded platform file API. This is a PS3/POSIX adapter seam, not yet a port of OpenXRay `xrCore`; path normalization, memory, threads, synchronization, and logging still need dedicated adapters.\n\n## First milestone

A minimal PS3 homebrew diagnostic ELF/SELF and PKG now build in CI. The application initializes video and controller input, displays a settings menu, and includes an early first-person exploration prototype over RSX-rendered blockout buildings and ground. A separate initial RSX path now compiles vertex and fragment shaders, updates three distinct eight-vertex RSX buffer slices for independently positioned/rotated cubes, composes model/view/perspective matrices on the PPU, uploads them to the RSX vertex shader, clears the attached Z-buffer, enables LESS depth comparisons/writes, and submits the shared indexed cube mesh three times and an additional indexed ground slab. The RSX vertex shader now performs the matrix transforms. Full near-plane triangle clipping and real-console visual validation remain future work. This is the first GPU geometry step, not yet a complete game renderer. The next milestone is to validate the image on real hardware and expand the path to reusable meshes, lighting, and scene rendering.

## References

- OpenXRay source: https://github.com/OpenXRay/xray
- OpenXRay 16 source: https://github.com/OpenXRay/xray-16
- PSL1GHT: https://github.com/ps3dev/PSL1GHT
- PS3DEV toolchain: https://github.com/ps3dev/ps3dev

## Current checklist

- [x] Confirm exact upstream engine revision for Shadow of Chernobyl.
- [x] Record major platform blockers and license restrictions.
- [ ] Complete detailed runtime dependency and third-party license audit.\n- [x] Add the recursive USB game-data copy module and connect it to the home-screen TRIANGLE action (runtime resource loading pending).
- [x] Select and pin a PS3DEV/PSL1GHT toolchain release for CI.
- [x] Install/verify the pinned toolchain in CI and compile the first ELF.
- [x] Build a minimal PS3 video/input ELF in CI (hardware display test still pending).
- [x] Add DualShock 3 settings state: adjustable stick deadzone and look sensitivity.
- [x] Add visible text/menu rendering and persist controller settings (CI build passes; PS3 hardware test pending).
- [x] Add clean PS3 XMB exit callback and clear stale DualShock 3 state on disconnect (compiled in CI; hardware behavior pending).
- [x] Add a controller-toggleable first-person exploration scene with walking, horizontal/vertical camera look, sprint and building collision.
- [x] Compile and package the RSX three-object indexed-mesh path with RSX-side matrix transforms and depth testing enabled in CI.
- [x] Compile and package the ground-slab environment mesh in CI.
- [ ] Validate RSX shader output and controller behavior on a real PS3.
- [ ] Expand RSX rendering into a reusable scene renderer.\n- [x] Add the first three-entry trilogy launcher shell with controller navigation; entries beyond SoC remain placeholders.
- [x] Extend platform abstraction with PS3 time/sleep, directory checks, and file read/write; controller settings migrated; continue moving runtime calls incrementally.
