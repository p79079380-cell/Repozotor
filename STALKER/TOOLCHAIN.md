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

Toolchain selection and release asset are identified. The toolchain has **not** yet been installed in a build runner for this project, and no PS3 test application has been compiled.
