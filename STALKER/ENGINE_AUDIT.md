# Shadow of Chernobyl engine source audit

## Decision

Use the legacy `OpenXRay/xray` repository as the initial source reference for Shadow of Chernobyl. Do not base the first SoC port on `OpenXRay/xray-16`: its current README explicitly says Shadow of Chernobyl is not supported.

## Audited upstream

- Repository: https://github.com/OpenXRay/xray
- Default branch: `master`
- Audited commit: `d7b23596a70374d8a7ffda0e98852f93ce985182`
- Last commit currently visible on that branch: 2019-06-10.
- Main engine tree: `trunk/xr_3da`; supporting modules include `xrCore`, `xrAI`, `xrCDB`, `xrSound`, `xrLua`, `xrParticles`, `xrNetServer`, and others.

## License gate

The upstream `License.txt` identifies the included source as commercial GSC Game World proprietary code and permits redistribution/use subject to retaining notices and a prohibition on commercial use. This is **not** an ordinary permissive MIT/BSD license.

Before copying upstream source into this repository or distributing binaries, preserve the complete upstream notice and review the terms for the exact files and all bundled third-party components. Do not assume every file has the same license: the upstream notice itself says exceptions may apply. No commercial distribution is planned or authorized by this porting plan.

## Porting blockers confirmed from the source layout

- The game solution is Visual Studio project based: `xr_3da/XR_3DA.sln` and `xr_3da/XR_3DA.vcproj`; many engine modules also have `.vcproj` files.
- The tree contains a Direct3D 9 renderer (`xrRender_R1`, `xrRender_R2`) and Direct3D 9 interfaces/headers. PS3 does not provide the Windows Direct3D 9 runtime, so the renderer cannot simply be recompiled for RSX.
- Windows-specific components and tools (including BugTrap and editor/plugin projects) must be excluded or replaced. A minimal game runtime target must be isolated from editor/tooling code.
- This source snapshot is old. It is a useful SoC baseline, not a modern, ready-to-build PS3 engine.

## Recommended technical route

1. Keep the upstream source as a reference; do not import the full tree yet.
2. First prove the PS3DEV/PSL1GHT toolchain with a tiny native ELF that initializes video and reads DualShock 3 input.
3. Create a small PS3 platform layer and a separate RSX renderer test.
4. Inventory the actual runtime project dependencies and replace Windows APIs incrementally.
5. Only then bring over the smallest required engine modules, preserving their notices and tracking third-party licenses.

## Comparison source

- `OpenXRay/xray-16`: https://github.com/OpenXRay/xray-16
- Its current project README lists Call of Pripyat and Clear Sky support, and states that Shadow of Chernobyl is not supported yet. Its modern renderer/API assumptions also do not make it a drop-in PS3 solution.

## Status

This is a source audit only. No engine code has been ported, compiled, or tested on PS3. No ELF or PKG has been produced.
