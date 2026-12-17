# Mouse2Motion
### Full UEVR Strategy Profiles

Bringing motion-controller interaction to Unreal Engine strategy games through UEVR.

**Manor Lords — NT8 | Work in progress | Windows / SteamVR (OpenVR)**

Mouse2Motion (M2M) combines a native C++ UEVR plugin with game-specific Lua scripts to make strategy games playable with VR motion controllers. Instead of relying exclusively on a physical mouse and keyboard, players can point at the world, interact with menus on a floating panel and issue mouse-based game commands using their controllers. The long-term goal is a fully spatial tabletop experience, not a claim that every feature is already native VR.

## Features

- Controller-driven world ray, cyan laser and spatial hit marker.
- Gaze, View, Hand, Free Hand and pinned Spatial panel modes.
- Mixed panel/world interaction (Outside mode): aim outside an open panel to interact with the game world.
- Mouse and keyboard emulation, camera movement, zoom, configurable bindings and haptics.
- Building selection, construction and road placement through existing game input paths.
- Ground-projected selection rectangle with configurable materials.
- Experimental spatial resident labels; optional name, activity, workplace and status fields when available.
- Read-only probes for assignment arcs, floating icons, selection and hover identity.
- Input routing, tracking/focus safeguards and diagnostic logging.

Native raycasting does not mean native gameplay commands: building and unit selection still use existing mouse-based paths in this release. Native selection writes are intentionally disabled. Assignment arcs and floating icons are research switches, not finished replacement graphics. Full tabletop manipulation, two-handed scaling, mixed reality, virtual hands and OpenXR/VDXR support remain future work.

## Requirements

Windows PC, a legally obtained copy of Manor Lords, UEVR, SteamVR/OpenVR and compatible tracked motion controllers. NT8 was developed against UEVR plugin API 2.39.0. This is an experimental mod; compatibility with other game builds, headsets and UEVR versions is not guaranteed. Back up saves and existing profiles before testing.

## Installation

1. Download the matching **Manor Lords profile ZIP** from this repository's Releases (once published). The source ZIP is not an installable profile.
2. Close Manor Lords and UEVR. Back up `%APPDATA%\UnrealVRMod\ManorLords-Win64-Shipping` and your saves.
3. Start your VR runtime and SteamVR, then launch Manor Lords and UEVR.
4. Import the profile ZIP using UEVR's Import Config function. Select the Manor Lords process, choose OpenVR and inject.
5. Close the UEVR configuration overlay and return focus to the game. Test in a disposable save first.
6. Open the UEVR Script UI to configure Mouse2Motion. See [GUI guide](GUI.md).

Do not mix DLLs and Lua scripts from different test builds. If injection fails or the game crashes, close both applications and restore the backed-up profile.

## Controller guide

The table describes the documented NT4/NT8 guarded logical input layout, not a universal physical controller mapping. UEVR/controller bindings may differ; X/A/B/Y are logical gamepad slots. The complete runtime profile is needed to verify the effective layout.

| Input | Action |
|---|---|
| Right trigger | Left mouse button; hold to drag |
| Right grip | Right mouse button / cancel; hold for information overlay |
| Left grip, short tap (<350 ms) | Middle mouse button |
| Left grip + right trigger | Drag chord, takes priority over ordinary input |
| Left trigger | Shift modifier |
| X | Toggle panel |
| A | Space (game pause action with default game binding) |
| B / Y | Escape |
| Left stick | WASD camera movement |
| Right stick | F/G and configured scroll/zoom behavior |
| D-pad up/down/left/right | 1 / 2 / Q / E (context-dependent) |
| Back | F10 |
| L3 | No default action; quick-action wheel disabled in documented baseline |

### First steps

**Panel:** press X, aim the laser at a menu control and press the right trigger. Close the panel before changing its mode. In Free mode move and rotate the panel with the left controller. To pin it, open it at the desired position and use Spatial: Pin open panel. Face me reorients it; Release to Gaze releases the pin.

**World:** enable Outside ON. Aim beyond the panel boundary and press the right trigger to select a building or interact with the terrain. A right grip press cancels or sends the game's right-click action. Genuine dialogs and invalid tracking may block clicks intentionally.

**Construction:** open the building menu, choose the building, aim at valid terrain and use the right trigger to place it. Follow the game's own placement/rotation rules. Use right grip to cancel. For roads choose the road tool, point at the terrain and place points using the right trigger. Unexpected panel opening is a known NT8 issue.

**Selection rectangle:** enable Ground rectangle enabled, aim at terrain, hold the right trigger and move the controller, then release. The decal is the visual rectangle; actual unit selection depends on the existing game input route. The drag chord is an alternative input route. Do not assume every unit can be selected by a native ray hit.

**Resident labels:** enable Resident Tooltips ON, aim at a resident and adjust the font and height settings. Names are the established display path; other fields may be missing. Original building information remains in the normal game panel.

## Documentation

- [Script UI and configuration reference](GUI.md)
- [Building from source](BUILDING.md)
- [Release notes](RELEASE-NOTES.md)

## Known limitations

- Outside mode can lose the laser or become blocked after map transitions or particular popup/construction actions.
- Direct resident and military-unit hit detection is incomplete; selection is not fully native.
- Original HUD icons, assignment arcs and full original spatial widgets are not yet replaced.
- Experimental decal/spline replacements are not part of this NT8 release.
- SteamVR/OpenVR is the initial target; OpenXR injection is unresolved.
- This project is not a finished tabletop conversion and may crash. Keep backups.

## Roadmap

Stabilize world and panel input → native unit selection and commands → spatial HUD → world grab, scaling and rotation → full tabletop mode → OpenXR/VDXR → mixed reality and tracked hands. Additional game profiles are developed separately and are not included in this Manor Lords release.

## Credits and licensing

Mouse2Motion development: VRederic1323 (proposed GitHub identity). Built on the UEVR ecosystem: https://github.com/praydog/UEVR . OpenVR is a Valve technology. Manor Lords belongs to its respective rights holders. This is an unofficial community project, not affiliated with the game developer or UEVR maintainers.

Project license: pending review of the original M2M source and third-party redistribution rights. No new license is asserted here. Preserve all original copyright and license notices. Do not redistribute game assets, SDK dumps or third-party components without permission.

## Feedback

Use GitHub Issues once enabled. Include game build, UEVR version, runtime, headset, profile version, reproduction steps and a sanitized log. Never upload personal paths, credentials or save files unintentionally.
