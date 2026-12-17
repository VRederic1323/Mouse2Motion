# Mouse2Motion — NT8 Script UI guide

Open UEVR's Script UI after injection. The following reference covers the controls explicitly present in the supplied NT8 Lua files and the NT8 packaging script. The inherited `motion2mouse_gui.lua` and complete runtime profile are not included in the supplied source archive; additional legacy controls and their exact labels cannot be exhaustively verified here. These are M2M controls, not a manual for every built-in UEVR setting.

## Panel and world interaction

| Control | Explanation |
|---|---|
| NT8 Gaze + Save | Opens the panel in the direction you look; releases a spatial pin. |
| NT8 Hand + Save | Hand-attached panel, free rotation disabled. |
| NT8 Free + Save | Hand-attached panel with free rotation enabled. |
| NT8 View + Save | View-relative panel mode. |
| Free / Outside | Current free-hand and mixed-interaction state. |
| Outside ON / OFF | Allow or disallow world interaction beyond an open panel. |
| Spatial: Pin open panel | Fix the currently open panel in space. |
| Face me | Reorient the spatial panel toward the player. |
| Release to Gaze | Release spatial pin and return to Gaze mode. |
| Save NT8 | Persist current NT8 GUI values. |

Change panel modes while the panel is closed. Pinning requires an open panel. World input may be blocked by focus loss, invalid tracking or genuine dialogs.

## Resident tooltips

| Control | Explanation |
|---|---|
| Resident Tooltips ON / OFF | Enable/disable the custom spatial resident label. |
| Show Name | Include resident name. |
| Show Activity | Include activity when available. |
| Show Workplace | Include workplace when available. |
| Show Status | Include status when available. |
| Font Size (%) | 30–150%; default GUI fallback 60%. |
| Font Color (RRGGBB) | Six hexadecimal digits, e.g. FFFFFF for white. |
| Text Shadow | Dark shadow for readability. |
| Tooltip Height | 0–600 Unreal units; GUI fallback 220. |

Click Save NT8 after editing. These settings affect custom labels, not the original full game tooltip. Name display is established; completeness of other fields is not guaranteed.

## HUD research controls

| Control | Explanation |
|---|---|
| Assignment Arcs ON / OFF | Read-only diagnostic sampling of original arcs and family relationships; does not replace arcs. |
| Floating Icons ON / OFF | Read-only diagnostic sampling of original icon data; does not render replacement icons. |
| Floating Icon Size | 0.25–3; preview setting for future implementation. |
| Floating Icon Height | 0–1500; preview setting for future implementation. |
| Floating Icon Face Player | Future-facing orientation preference. |

Leave research switches off for ordinary play. Diagnostic sampling also depends on the diagnostic configuration.

## Motion2Mouse - World / Rechteck

| Control or status | Explanation |
|---|---|
| Ground rectangle enabled | Toggle ground selection decal. |
| Material | 1 work, 2 market, 3 bounds, 4 market field, 5 vegetable field, 6 plague. Uses existing game materials. |
| Start delay (s) | 0–0.5 seconds; default 0.12. Delay before drag rectangle appears. |
| Swap axes (if rect is rotated 90) | Correct a 90-degree orientation mismatch. |
| Plugin signal | Shows LMB HELD or idle. |
| Bridge | Reports whether plugin communication has been observed. |
| RTS / Material / Ground / Decal | Status of game engine lookup, material, ground hit and decal. |
| ERROR | Last reported error, if any. |

Changes in this section are saved automatically by the script.

## Interaction Configuration (developer controls)

These controls are defined in the supplied interaction.lua developer widget tree. Availability depends on the runtime UI configuration. Keep the release defaults unless troubleshooting.

| Control | Explanation |
|---|---|
| Interaction Type | None, Mesh, Widget, Mesh and Widget: select interaction subsystem. |
| Attach To | Left Hand, Right Hand or Head: attachment origin. |
| Location | XYZ positional offset, -50 to 50. |
| Rotation | Pitch/yaw/roll offset, -180 to 180 degrees. |
| Mesh Interaction Distance | 1–10000; mesh trace distance. |
| Mesh Enable Hit Testing | Enable mesh hit testing. |
| Mesh Trace Channel | 0–100; Unreal collision channel index. |
| Interaction Source | World, Mouse, CenterScreen or Custom widget pointer source. |
| Pointer Index | 1–100; widget interaction pointer identity. |
| Widget Interaction Distance | 1–10000; widget trace distance. |
| Widget Enable Hit Testing | Enable widget hit testing. |
| Widget Trace Channel | 0–100; widget collision channel index. |
| Interaction Depth Offset | -50 to 50; depth adjustment. |
| Interaction Z Offset | -20 to 20; vertical adjustment. |
| Show Laser | Toggle interaction laser. |
| Laser Length Offset | -200 to 200; adjust legacy laser length. |
| Laser Color | Color picker; exact effect depends on active rendering path. |

Native targeting has its own validated world ray; legacy trace distance and color settings need not override every native targeting behavior.

## Advanced configuration (source-supported keys, not verified GUI labels)

`plugins/motion2mouse_config.txt` and `data/motion2mouse_gui.json` in the active profile hold configuration. GUI values can override text settings. Back up both before editing. The C++ parser in `Recovery/SteamVR/src/M2M_Config.cpp` is the authoritative reference for supported keys.

| Keys / family | Purpose |
|---|---|
| native_target | Enable shared native targeting; 0 selects classic path. |
| ml_guard / ml_swap_buttons | Guarded Manor Lords input and alternative right-hand roles. Keep tested layout. |
| bind_* | Map logical controller slots to keyboard/mouse actions. |
| smoothing_tau / deadzone / trigger_threshold | Pointer smoothing, stick deadzone and trigger threshold. |
| scroll_speed / scroll_invert / scroll_mode | Scroll behavior. |
| rotate_self_* | Optional snap/smooth turning, speed, direction, pivot and deadzone. Not full tabletop rotation. |
| ui_hand_mode / ui_hand_toggle | Panel mode and toggle input. |
| ui_hand_size / ui_hand_lift / ui_hand_side / ui_hand_forward | Panel size and hand-relative placement. |
| ui_view_dist / ui_view_y | View-relative panel distance and vertical placement. |
| ui_gesture / ui_hand_on / ui_hand_off / ui_hand_dwell | Gesture toggle and thresholds. |
| ui_auto_show / ui_click_close / ui_popup_watch / ui_popup_close | Automatic panel behavior; can affect construction and popups. |
| ui_pause / ui_pause_key | Automatic pause behavior. |
| haptics / panel_haptics / hover_haptics | Master, panel and hover vibration settings. |
| wheel / wheel_button | Legacy quick-action wheel; disabled in documented baseline. |
| diag_enabled / diag_ms / diag_detail / diag_ray / diag_input | Diagnostic enable, sampling, detail, ray and input logging. |
| nt5_free / nt5_mixed | Free hand and Outside modes. |
| nt5_selection / nt5_hover | Read-only selection and hover probes. |
| nt71_names / nt71_size / nt71_lift | Resident label enable, size and lift. |
| nt8_* | Resident label styling and HUD research switches described above. |

Do not enable undocumented experimental commands merely because they exist in the source. Preserve the original profile for recovery.
