# PS3DEV / PSL1GHT toolchain notes

## Selected toolchain

Use the maintained `ps3dev/ps3dev` master project as the starting point. It bundles the PS3 compiler toolchain, libraries, and PSL1GHT environment; the project recommends using its prebuilt release when possible.

- Project: https://github.com/ps3dev/ps3dev
- Latest release checked for this audit: `nightly-2026-12-18`
- Linux x86-64 archive: https://github.com/ps3dev/ps3dev/releases/download/nightly-2026-12-18/ps3dev-linux-X64.tar.gz
- The release is a prerelease/nightly, not a stable version. Pin this exact tag for reproducible CI until deliberately updated.
- The release archive is large (about 304 MB); CI should cache it or use the release asset rather than rebuilding the full compiler on every run.

## Environment contract

The upstream README documents these variables:

```sh
export PS3DEV=/usr/local/ps3dev
export PSL1GHT=$PS3DEV
export PATH=$PATH:$PS3DEV/bin
export PATH=$PATH:$PS3DEV/ppu/bin
export PATH=$PATH:$PS3DEV/spu/bin
```

A working install is checked with:

```sh
ppu-gcc --version
```

The upstream Linux build-from-source dependency list includes autoconf, automake, bison, flex, gcc/g++, libelf, make, texinfo, ncurses, patch, Python, Subversion, wget, zlib, libtool, bzip2, GMP, pkg-config, OpenSSL development headers, and Clang. Prefer the pinned prebuilt release for CI.

## Relevant PSL1GHT sample baselines

The SDK repository contains separate examples for:
- `samples/input/padtest` — controller input.
- `samples/graphics/rsxtest` — RSX graphics.
- `samples/video` — video configuration examples.

These are reference implementations only; they still need to be built and tested in our pinned environment. PSL1GHT can produce ELF/SELF outputs, and samples with a package target can expose a `make pkg` target.

## Planned CI verification

1. Run on Ubuntu x86-64.
2. Download and unpack the pinned nightly toolchain.
3. Set the environment variables above and verify `ppu-gcc --version`.
4. Build the smallest possible app from this repository.
5. Upload the resulting ELF (and SELF/PKG only if the build target actually creates them) as GitHub Actions artifacts.
6. Keep hardware validation separate: a successful CI compile does not prove launch or RSX behavior on a PS3.

## Current status

GitHub Actions downloaded and unpacked the 2026-12-18 archive. The controller `padtest` sample successfully compiled to ELF and SELF. The RSX graphics sample then failed because its `rsx-cgc` shader compiler requires GLIBC_2.43, newer than Ubuntu 24.04 provides. The workflow was updated to Ubuntu 26.04 for the next run. This is a CI build result only; the test has not been launched on a PS3.


## Repository workflow

A GitHub Actions workflow is now present at `.github/workflows/ps3-smoke.yml`. It downloads the pinned toolchain, checks out the pinned PSL1GHT source, and attempts to build the upstream `padtest` and `rsxtest` examples. If the run succeeds, it uploads the resulting ELF/SELF files as the `stalker-ps3-smoke-tests` artifact.

Workflow page: https://github.com/p79079380-cell/Repozotor/actions/workflows/ps3-smoke.yml

The workflow is installed and active. Latest verified run: `padtest.elf` and `padtest.self` were built and uploaded as artifact `stalker-ps3-smoke-tests`; the RSX sample failed on the Ubuntu 24.04 GLIBC version. The workflow now targets Ubuntu 26.04. The updated revision needs a new Actions run. CI artifact: https://github.com/p79079380-cell/Repozotor/actions/runs/52107148709/artifacts/17974439795. The binaries are SDK smoke tests, not the S.T.A.L.K.E.R. game.


## Latest CI diagnosis (2026-12-27)

The Ubuntu 26.04 run successfully builds the controller `padtest` into ELF and SELF. The RSX sample compiles its generated shaders, then fails because the pinned sample calls the removed `rsxSetUpdateFragmentProgramParameter` symbol. The pinned PSL1GHT headers document the corresponding current operation as `rsxUpdateFragmentProgramLocation`. The workflow now applies this compatibility rename to the checked-out sample only (without modifying upstream or vendoring its source) before building it. This is still a compile-time smoke test; hardware behavior remains unverified.


## RSX framebuffer bring-up (2026-12-27)

Added an initial RSX video module under `STALKER/ps3/source/stalker_video.cpp`. It selects 720p when available (480p fallback), allocates two RSX framebuffers and a depth buffer, initializes the RSX context, clears the active render target and flips frames with VSYNC. The prototype polls the DualShock 3 and toggles the clear shade on START as a simple hardware input-to-display probe.

The first CI attempt exposed C/C++ name mangling at the video module boundary; the public header now uses `extern "C"` guards. The next CI run must confirm the corrected link. Compilation alone does not confirm display output on a physical PS3.
