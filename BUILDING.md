# Building Manor Lords NT8

Source reference: commit `1877922a9fc3059c52699d76ff9a4f3c6d1924b3` (archive comment).

## Toolchain

Visual Studio Community 2026 with Desktop development with C++, MSVC v145 (project pins 14.52.37025), Windows SDK 10.0.28000.0, C++20, Release x64. UEVR API 2.39.0 headers and OpenVR header are included in the supplied archive; preserve their notices and verify redistribution terms before publication.

1. Extract the complete source tree locally.
2. Open `Recovery/SteamVR/M2M.slnx` in Visual Studio (not the older Recovery solution).
3. Select Release / x64 and Build Solution (Ctrl+Shift+B).
4. Output: `Work/SteamVR/bin/m2m.dll` (and associated PDB).
5. If your installed toolset differs, review the project properties and retarget deliberately. Record the change.

The archive also contains PowerShell build and packaging scripts intended for the original recovery environment. They may require local tool paths and artifacts. `Scripts/Package-Tabletop.ps1` specifically expects `Artifacts/SteamVR-Phase2/Bestaetigt` and a matching manifest; this base profile is not included in the source archive. A DLL build alone does not produce a complete UEVR profile.

## Source layout

- `Recovery/SteamVR/src/`: active native C++ implementation.
- `Recovery/SteamVR/lua/`: interaction, world rectangle, ray, targeting and identity scripts.
- `Recovery/include/`: API headers.
- `Original/UEVR_sourcecode/dependencies/openvr/`: OpenVR header and license.
- `Scripts/`: local build, validation, packaging and diagnostics.
- `Docs/`: historical recovery and test documentation; review for private paths before publishing.

## Local testing

Close game and UEVR, back up the active profile, copy the DLL into `plugins/m2m.dll` and matching Lua files into their existing profile locations. `interaction.lua`, `m2m_identity.lua`, `m2m_ray.lua`, `m2m_target.lua` belong under `scripts/libs/`; `motion2mouse_world.lua` belongs under `scripts/`. Keep the inherited GUI, helper libraries and configuration from the matching NT8 profile. Do not overwrite unrelated scripts. Test with SteamVR and a disposable save. This guide has not been independently compiled or runtime-tested in the documentation environment.
