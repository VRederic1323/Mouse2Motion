// ============================================================================
// PROJECT: Motion2Mouse (UEVR Profile Plugin)  -  v31 / 1.0 "Chord"
// AUTHOR:  Frederic1323
//
// AUFTEILUNG (v31, 1 Header + 4 Quelldateien -> EINE DLL):
//   Motion2Mouse.h    - DIESER Header: Klasse, Member, Deklarationen,
//                       kleine Inline-Helfer. Wird von allen .cpp inkludiert.
//   Motion2Mouse.cpp  - Kern: on_initialize, XInput, Crash-Guard, der
//                       komplette Tick (Cursor-Mathe, Chord, Wheel,
//                       Self-Turn, Mausrad), create_plugin()-Export.
//   M2M_Input.cpp     - Eingabe/Ausgabe: Bindings, VK-Parser, Engine-
//                       Reflection + Projektion, Cursor-/Maus-/Tasten-
//                       Ausgabe, Spielfenster, Self-Turn-Mathe, cvars.
//   M2M_Widgets.cpp   - Widget-Welt: Popup-Watch, Solo, HUD-Tetris,
//                       Widget-Dump, Stereo-Fix, UEVR-Mod-Werte.
//   M2M_Config.cpp    - Konfiguration: apply_kv, Hot-Reload, GUI-JSON,
//                       Profile, Default-Config-Vorlage, Lua-Cmd-Datei.
//
// NEU in v31 (gegenueber v30): CHORD-LAYER - linker Grip gehalten +
// rechter Trigger = linke Maustaste HALTEN -> Auswahlrechteck ziehen.
// Kurzer Grip-Tap ohne Trigger feuert weiterhin MMB. Config: chord=1,
// chord_trigger_r=lmb, chord_grip=tap|pass|off, chord_tap_ms=350.
//
// KONZEPT (unveraendert): Slate-Cursor steuert die 3D-Welt, UI an der
// Hand. Alle Bindings frei konfigurierbar in motion2mouse_config.txt.
// ============================================================================
#pragma once

#include <windows.h>
#include "InputRoute.h"
#include "SpatialAnchor.h"
#include <atomic>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <string>
#include <sstream>
#include <filesystem>
#include <memory>
#include <array>
#include <cstring>
#include <map>
#include <vector>
#include "uevr/Plugin.hpp"

using namespace uevr;

// ---------------------------------------------------------------------------
// Vektor-Helfer (OpenVR-Konvention: +X rechts, +Y oben, -Z vorne)
// inline im Header, damit alle Uebersetzungseinheiten sie nutzen koennen
// ---------------------------------------------------------------------------
inline UEVR_Vector3f v_add(const UEVR_Vector3f& a, const UEVR_Vector3f& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline UEVR_Vector3f v_sub(const UEVR_Vector3f& a, const UEVR_Vector3f& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline UEVR_Vector3f v_scale(const UEVR_Vector3f& a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline float v_dot(const UEVR_Vector3f& a, const UEVR_Vector3f& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline UEVR_Vector3f v_cross(const UEVR_Vector3f& a, const UEVR_Vector3f& b) {
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
inline UEVR_Vector3f v_norm(const UEVR_Vector3f& a) {
    float l = std::sqrt(v_dot(a, a));
    if (l < 1e-6f) return { 0.0f, 0.0f, -1.0f };
    return { a.x / l, a.y / l, a.z / l };
}

inline UEVR_Vector3f q_rotate(const UEVR_Quaternionf& q, const UEVR_Vector3f& v) {
    const float tx = 2.0f * (q.y * v.z - q.z * v.y);
    const float ty = 2.0f * (q.z * v.x - q.x * v.z);
    const float tz = 2.0f * (q.x * v.y - q.y * v.x);
    UEVR_Vector3f r;
    r.x = v.x + q.w * tx + (q.y * tz - q.z * ty);
    r.y = v.y + q.w * ty + (q.z * tx - q.x * tz);
    r.z = v.z + q.w * tz + (q.x * ty - q.y * tx);
    return r;
}

inline UEVR_Quaternionf q_normalize(UEVR_Quaternionf q) {
    float n = std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    if (n < 1e-6f) return { 1.0f, 0.0f, 0.0f, 0.0f };
    return { q.w / n, q.x / n, q.y / n, q.z / n };
}

inline UEVR_Quaternionf q_mul(const UEVR_Quaternionf& a, const UEVR_Quaternionf& b) {
    return {
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w
    };
}

inline UEVR_Quaternionf q_conjugate(const UEVR_Quaternionf& q) {
    return { q.w, -q.x, -q.y, -q.z };
}

// ===========================================================================
// Die Plugin-Klasse. Methoden sind auf die vier .cpp-Dateien verteilt -
// die Kommentare an den Deklarationen sagen, wo eine Methode definiert ist.
// ===========================================================================
class Motion2Mouse : public uevr::Plugin {
public:
    Motion2Mouse() = default;
    bool on_message(HWND,UINT,WPARAM,LPARAM) override;

    // MouseLeftClick (v41): "Nur-Klick"-LMB - feuert beim LOSLASSEN
    // einen kompletten Klick (down+up), haelt aber nie. Ein Button
    // damit kann Gebaeude anklicken, aber niemals ziehen/Box-Select.
    enum class BindType { None, Key, MouseLeft, MouseRight, MouseMiddle, MouseLeftClick };
    struct Binding {
        BindType type = BindType::None;
        WORD vk = 0;
        bool held = false;
    };

    enum class MouseBtn { Left, Right, Middle };
    enum class PanelMode { Hand, View, Gaze };

    // --- Motion2Mouse.cpp ---
    void on_initialize() override;
    void on_custom_event(const char*,const char*) override;
    void on_pre_calculate_stereo_view_offset(UEVR_StereoRenderingDeviceHandle,int,float,
        UEVR_Vector3f*,UEVR_Rotatorf*,bool) override;
    void on_xinput_get_state(uint32_t* retval, uint32_t user_index, XINPUT_STATE* state) override;
    void on_present() override;
    bool m_freeHand{},m_mixed{},m_calibrated{};
    float m_ntPitch{};
    UEVR_Quaternionf m_gripZero{};
    target::SpatialAnchor<UEVR_Vector3f> m_spatial{};
    std::string m_spatialCommand;
    void on_post_engine_tick(API::UGameEngine*,float) override;
    void on_pre_engine_tick(API::UGameEngine* engine, float delta) override;

private:
    // ------------------------------------------------------------------
    // Motion2Mouse.cpp - Kern & Tick
    // ------------------------------------------------------------------
    void tick_impl(API::UGameEngine* engine, float delta);
    void send_wheel(int delta_120);
    void install_paks_from_profile();
    std::string plugin_dir_file(const char* name);
    const std::string& config_path();
    static void module_anchor() {}

    // ------------------------------------------------------------------
    // M2M_Input.cpp - Bindings, Reflection/Projektion, Ausgabe
    // ------------------------------------------------------------------
    void set_default_bindings();
    void exec_binding_tap(const Binding& b);
    static WORD parse_ui_toggle(std::string v);
    void apply_binding(Binding& b, bool pressed);
    static WORD vk_from_name(std::string n);
    static Binding parse_binding(std::string v);

    bool resolve_reflection(API::UObject* pc, API::UObject* pcm);
    void read_vec3(const uint8_t* buf, int off, double out[3]) const;
    void write_vec3(uint8_t* buf, int off, const double in[3]) const;
    bool m_projectImpact{};
    bool project_point(const double* point,float& out_nx,float& out_ny);
    bool engine_project(float r, float u, float f, float& out_nx, float& out_ny);
    void set_engine_mouse(int px, int py);

    static BOOL CALLBACK enum_windows_proc(HWND hwnd, LPARAM lparam);
    HWND get_game_window();
    float get_game_aspect();
    void output_cursor(float nx, float ny);
    route::Trigger m_triggerPath{};
    bool m_requestGuard{},m_requestedSwap{};
    bool m_mlGuard{},m_swap{},m_routed{},m_armed{},m_replyDue{},m_prevPanel{};
    int m_build=-1,m_road=-1,m_slate=-1,m_vis[5]{-1,-1,-1,-1,-1};
    uintptr_t m_savedWidget[5]{},m_lastPawn{};
    int m_savedVisibility[5]{};
    route::Popup m_popupState=route::Popup::None;
    bool m_routeOK{},m_hudSafe{},m_focus{},m_projected{};
    float m_rawX{},m_rawY{};
    route::Button m_routes[3]{};
    unsigned m_sequence{},m_seenReset{};
    std::atomic<unsigned> m_reset{},m_osHeld{};
    std::atomic<HWND> m_guardWindow{};
    HWND m_postedTo[3]{};
    bool m_frameworkUI{},m_waitNeutral{};
    unsigned long long m_sampleAt{};
    const char* m_reason="idle";
    const char* m_surface="none";
    void retry_releases();
    void prepare_route(bool projected,float x,float y);
    void sync_world_hud();
    Binding m_primary{BindType::MouseLeft,0,false};
    Binding m_secondary{BindType::MouseRight,0,false};
    int hud_snapshot(API::UObject* w,int vis) const;
    bool shield_build_menu(bool protect);
    std::atomic<unsigned long long> m_windowEdges[6]{};
    unsigned m_probeInput{},m_probeTicks{};
    void cancel_mouse(const char* reason);
    bool emit_button(MouseBtn btn,bool down);
    void route_report(const char* action,int button,unsigned id=0,const double* xyz=nullptr,const char* why=nullptr);
    void mouse_tap(MouseBtn btn);
    void send_mouse_button(MouseBtn btn, bool down);
    void send_key(WORD vk, bool down);

    void replace_panel_static();
    void rotate_view_yaw(float degrees);
    bool exec_console(const std::string& cmd);
    void update_cvars();
    void run_api_line(const std::string& line);

    // ------------------------------------------------------------------
    // M2M_Widgets.cpp - Popup-Watch & Widget-Werkzeuge
    // ------------------------------------------------------------------
    API::UObject* panel_get_child(API::UObject* panel, int index);
    void widget_set_visibility(API::UObject* w, uint8_t vis);
    int  widget_get_visibility(API::UObject* w);
    void widget_set_render_translation(API::UObject* w, float x, float y);
    void widget_set_render_scale(API::UObject* w, float sx, float sy);
    void widget_set_tint(API::UObject* w, float r, float g, float b, float a);
    bool find_hud_move(const std::wstring& wprop, float& out_x, float& out_y);
    void solo_hide_widgets(bool first_time);
    void solo_restore_widgets();
    void dump_mainui_widgets();
    void update_widget_space_fix(float delta);
    void list_hide(const std::vector<std::wstring>& names, std::vector<uint8_t>& saved);
    void list_restore(const std::vector<std::wstring>& names, const std::vector<uint8_t>& saved);
    void update_popup_watch(float delta);
    void update_tetris();
    void update_canvas_hud();
    void tetris_save(const std::wstring& wname, float x, float y);
    bool set_widget_visibility(const wchar_t* prop_name, int vis);
    void set_slate_pitch(float degrees);
    void apply_uevr_mods();
    void read_uevr_ui_settings_live();
    void push_ui_mod_values(bool follow_view, float dist, float size, float x_off, float y_off);
    void restore_ui_originals();

    // ------------------------------------------------------------------
    // M2M_Config.cpp - Konfiguration, Hot-Reload, GUI-JSON, Lua-API
    // ------------------------------------------------------------------
    struct KV { std::string k, v; };

    std::string get_exe_stem();
    void apply_kv(const std::string& key, std::string value);
    void check_command_file();
    static void parse_flat_json(const std::string& text, std::map<std::string, std::string>& out);
    void apply_gui_kv(const std::string& key, const std::string& val);
    void apply_gui_values();
    void process_gui_commands();
    void check_gui_json();
    void check_config_hot_reload();
    static int parse_config_version(const std::string& raw);
    void load_plugin_config();
    void write_default_config(const std::string& filename);

    // ------------------------------------------------------------------
    // Kleine Helfer - inline im Header (von mehreren Dateien genutzt)
    // ------------------------------------------------------------------
    static std::wstring widen(const std::string& s) {
        return std::wstring(s.begin(), s.end());
    }

    static std::string narrow(const std::wstring& w) {
        std::string s;
        s.reserve(w.size());
        for (wchar_t c : w) s.push_back((c < 128) ? (char)c : '?');
        return s;
    }

    static std::string to_lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return s;
    }

    bool ui_toggle_uses(WORD mask) const {
        return m_ui_hand_enabled && m_ui_toggle_mask == mask;
    }

    bool wheel_uses(WORD mask) const {
        return m_wheel_enabled && m_wheel_mask == mask;
    }

    bool uiacc_uses(WORD mask) const {
        return m_uiacc_mask != 0 && m_uiacc_mask == mask;
    }

    void tap_key(WORD vk) {
        send_key(vk, true);
        send_key(vk, false);
    }

    // ==================================================================
    // MEMBER-VARIABLEN (unveraendert aus v31, alle mit Default-Werten)
    // ==================================================================

    // Reflection-Cache
    bool m_refl_ready = false;
    bool m_refl_failed = false;
    bool m_is_double = false;
    bool m_has_set_mouse_location = false;
    int m_off_world = 0, m_off_screen = 0, m_off_projret = 0, m_off_rel = -1;
    int m_off_locret = 0, m_off_rotret = 0;
    int m_off_sml_x = 0, m_off_sml_y = 0;
    bool m_use_engine_projection = true;

    // UEVR-Slate-Werte
    float m_ui_distance = 2.0f;
    float m_ui_size = 2.0f;
    float m_ui_x_offset = 0.0f;
    float m_ui_y_offset = 0.0f;
    bool  m_ui_follows_view = false;
    float m_cfg_timer = 0.0f;

    // Hand-UI
    bool  m_ui_hand_enabled = true;
    PanelMode m_panel_mode = PanelMode::Gaze;
    bool  m_ui_gesture_outward = true;
    WORD  m_ui_toggle_mask = 0x4000;
    bool  m_ui_toggle_was = false;
    float m_ui_hand_size = 0.45f;
    float m_ui_hand_lift = 0.12f;
    float m_ui_hand_on = 0.68f;
    float m_ui_hand_off = 0.40f;
    float m_ui_hand_dwell = 0.30f;
    float m_ui_view_dist = 0.50f;
    float m_ui_view_y = -0.35f;
    float m_gesture_timer = 0.0f;
    UEVR_Vector3f m_hand_center{};
    UEVR_Vector3f m_panel_local{};
    bool m_anchor_valid=false;
    bool  m_hand_ui_shown = false;
    bool  m_hand_ui_parked = false;

    // Config-Hot-Reload
    std::filesystem::file_time_type m_cfg_mtime{};
    bool m_cfg_mtime_valid = false;

    // Haptik
    bool m_haptics = true;

    // Linkshaender / Restore
    bool m_left_handed = false;
    bool m_ui_restore_req = false;
    bool m_ui_restore_done = false;
    bool m_orig_captured = false;
    float m_orig_distance = 2.0f, m_orig_size = 2.0f, m_orig_x = 0.0f, m_orig_y = 0.0f;
    bool  m_orig_follow = false;

    // Panel-Platzierung
    float m_ui_hand_side = 0.10f;
    float m_ui_hand_forward = 0.05f;

    // World-Abbildung / Decoupled Pitch
    bool m_world_flat = true;
    bool m_decoupled_pitch = true;
    bool m_decoupled_set = false;

    // Cursor-/Klick-Methoden
    bool m_cursor_windows = true;
    bool m_cursor_windows_panel_only = false;
    bool m_ui_auto_show = false;
    bool m_auto_show_req = false;
    bool m_auto_hide_req = false;

    // Klick-schliesst-Panel (v11, v12: freie Zonen + Logger)
    bool  m_click_close = true;
    float m_click_close_y = 0.80f;
    float m_click_close_delay = 0.25f;
    bool  m_click_close_pending = false;
    float m_click_close_t = 0.0f;
    bool  m_click_log = false;
    std::vector<std::array<float, 4>> m_click_zones;

    // Self-Turn Reset (v12)
    UEVR_Quaternionf m_init_ro{ 1.0f, 0.0f, 0.0f, 0.0f };
    bool m_init_ro_captured = false;
    bool m_rotate_reset_req = false;
    bool m_rotate_reset_done = false;
    bool m_rotate_reset_now = false;

    // HUD-Tetris (v12)
    std::vector<std::tuple<std::string, float, float>> m_hud_scales;
    bool m_popup_solo_move = true;

    // v13: Alle-Container-Logik + Restore-Wache + Dump + Enforce
    bool m_any_open_last = false;
    int  m_solo_restore_polls = 0;
    bool m_hud_list_req = false;
    bool m_hud_enforce = true;

    // v17: Drag-/Box-Select-Assist
    bool  m_drag_assist = true;
    float m_drag_lock = 0.12f;      // seconds the cursor is frozen after LMB down
    float m_drag_smooth = 2.5f;     // extra smoothing while dragging
    bool  m_lmb_held = false;
    float m_drag_t = 0.0f;
    float m_drag_sx = 0.5f, m_drag_sy = 0.5f;

    // v18: Drag overlay - the game's selection rectangle is UMG drawn on
    // the UI layer (= the UEVR slate). In world mode the slate is parked
    // tiny, so the rectangle is invisible. While a real drag is happening,
    // we temporarily bring the slate up as a fullscreen follow-view
    // overlay so you SEE the rectangle, and re-park it on release.
    bool  m_drag_overlay = true;
    float m_drag_overlay_dist = 1.0f;
    float m_drag_overlay_size = 1.6f;
    bool  m_drag_overlay_active = false;
    bool  m_drag_map_quad = true;      // v23: cursor = laser x overlay quad
    UEVR_Vector3f m_ov_center{};       // v24: static gaze-anchored quad center

    // v25: constant cursor calibration for ALL slate windows
    float m_cur_off_x = 0.0f;
    float m_cur_off_y = 0.0f;

    // v26: PER-WINDOW cursor calibration - added ON TOP of the global pair
    float m_off_menu_x = 0.0f, m_off_menu_y = 0.0f;
    float m_off_panel_x = 0.0f, m_off_panel_y = 0.0f;
    float m_off_drag_x = 0.0f, m_off_drag_y = 0.0f;

    // v26 EXPERIMENTAL: window tilt via UEVR mod values + passthrough
    float m_drag_pitch = 0.0f;   // degrees while the drag overlay is up
    float m_panel_pitch = 0.0f;  // degrees while the main panel is open
    std::vector<std::pair<std::string, std::string>> m_uevr_mods;
    bool m_uevr_mods_dirty = false;

    // v23: generic widget tint (property, r, g, b, a)
    std::vector<std::tuple<std::string, float, float, float, float>> m_widget_tints;

    // v17: Quick-Action Wheel (blind radial: hold button + flick stick)
    bool  m_wheel_enabled = false;
    WORD  m_wheel_mask = 0x0040;    // default: L3
    Binding m_wheel[8]{};
    bool  m_wheel_active = false;
    int   m_wheel_sector = -1;

    // v19: Stereo widget fix
    bool  m_wspace_fix = false;          // EXPERIMENTAL - default off (v21)
    std::string m_wspace_filter;         // lowercase substring filter (empty = all)

    // v21: drag overlay shows ONLY the selection rectangle
    bool m_drag_overlay_clean = true;
    bool m_overlay_hid = false;

    // v21: UI-only mode for first/third person games
    bool m_ui_only = false;

    // v27: WORLD HIT-BOX FIX
    bool m_world_hide = true;
    bool m_world_hidden = false;
    std::vector<uint8_t> m_world_saved;

    // v30: HUD MODE
    route::MouseProfile m_configMouse{};
    bool m_requestHud{};
    bool m_hud_mode = false;
    bool m_hud_mode_push = false;

    // v28: TILTED-SLATE AWARENESS
    bool  m_slate_face_hmd = false;
    float m_slate_pitch = 0.0f;

    // v28: classic RTS edge scrolling in world mode
    bool  m_edge_scroll = false;
    float m_edge_margin = 0.02f;

    // v27: drag overlay anchor - gaze (head) or laser (controller aim)
    bool m_drag_anchor_laser = false;

    // v22: safe mode - crash isolation switch
    bool m_safe_mode = false;

    // v22: overlay hide list (broader than popup_hide) + save buffer
    std::vector<std::wstring> m_overlay_hide = {
        L"top_and_side_bars", L"playerLord", L"main_tabs_HB", L"TimeControls_HB",
        L"DateTimeHB", L"questMsg_Grid", L"RegionPanel", L"Tutorials_Canvas",
        L"DropCollectionCanvas"
    };
    std::vector<uint8_t> m_overlay_saved;

    // v22: UI-access button (FPS/3rd person)
    WORD m_uiacc_mask = 0;              // 0 = disabled
    WORD m_uiacc_vk = VK_ESCAPE;
    bool m_uiacc_pause = true;
    WORD m_uiacc_pause_vk = VK_SPACE;
    bool m_uiacc_open = false;
    bool m_uiacc_was = false;

    // v21 EXPERIMENTAL: console variables / commands via reflection
    std::vector<std::string> m_cvars;
    bool m_cvars_dirty = false;
    bool m_cvar_refl_failed = false;
    float m_wspace_timer = 0.0f;
    bool  m_wspace_scan_logged = false;   // v37: einmalige Bestandsaufnahme
    int   m_wspace_flipped = 0;
    bool  m_wspace_refl_ready = false;
    int   m_wspace_param_off = 0;

    // v32: Haptik im Panel/Menue separat abschaltbar (panel_haptics=0):
    // betrifft die Auf/Zu-Pulse des Panels und den Hover-Puls bei
    // offenem Panel. Welt-Haptik (Einrasten, Snap-Turn) bleibt aktiv.
    bool  m_panel_haptics = true;
    // v14: Hover-Einrasten + Haptik (spielgetrieben ueber Tooltip-Widget)
    bool  m_hover_haptics = true;
    float m_hover_strength = 0.45f;
    std::wstring m_hover_widget = L"whiteTooltipBorder";
    bool  m_cursor_snap = true;
    float m_cursor_snap_factor = 3.0f;
    float m_hover_timer = 0.0f;
    bool  m_hovering = false;

    // Menue-Modus / Sanierung
    bool m_menu_mode = true;
    bool m_menu_restored = false;
    bool m_profile_appended = false;
    bool m_scroll_invert = true;

    // Mausrad (v11)
    float m_scroll_accum = 0.0f;
    bool  m_scroll_postmessage = false;

    // Crash-Guard (v11)
    bool m_tick_err_logged = false;

    // Lua-Steuer-API
    bool m_ext_bindings = true;
    bool m_ext_cursor = true;
    float m_cmd_timer = 0.0f;
    std::filesystem::file_time_type m_cmd_mtime{};
    bool m_cmd_mtime_valid = false;

    // Popup-Watch
    bool m_popup_watch = true;
    bool m_popup_solo = false;
    bool m_popup_solo_enforce = true;   // v11: dauerhaft wegdruecken
    bool m_popup_solo_active = false;
    float m_popup_offset_x = 0.0f;
    float m_popup_offset_y = 0.0f;
    bool m_popup_vec2_double = true;
    std::vector<std::wstring> m_solo_hide = { L"top_and_side_bars", L"C_Gameplay" };
    bool m_ui_pause = true;
    WORD m_ui_pause_vk = 0x20;
    bool m_paused_by_panel = false;
    bool m_popup_close = true;
    bool m_popup_was = false;
    bool m_panel_from_popup = false;
    bool m_popup_disabled = false;
    bool m_popup_refl_ready = false;
    int  m_popup_ret_off = 0;
    int  m_popup_find_tries = 0;
    float m_popup_timer = 0.0f;
    float m_popup_find_cd = 0.0f;
    API::UObject* m_mainui = nullptr;
    bool m_ui_hide_hud = false;
    bool m_vis_refl_ready = false;
    int  m_vis_param_off = 0;
    int  m_hud_vis_state = 4;
    std::wstring m_hud_container = L"top_and_side_bars";
    std::string m_popup_class = "WidgetBlueprintGeneratedClass /Game/UI/HUD/MainUICPP.MainUICPP_C";
    std::vector<std::wstring> m_popup_containers = { L"inventory_canvas", L"DynamicBigPanels" };
    std::vector<int> m_popup_counts;
    int m_popup_src = -1;
    std::vector<std::wstring> m_popup_hide = {
        L"top_and_side_bars", L"playerLord", L"main_tabs_HB", L"TimeControls_HB", L"DateTimeHB"
    };
    std::vector<uint8_t> m_popup_hide_saved;

    // v44: nohit = Widgets DAUERHAFT klick-transparent (Visible ->
    // SelfHitTestInvisible; Kinder bleiben klickbar). popup_nohit =
    // dasselbe, aber nur solange das Gaze-Panel ZU ist. Enforce jede
    // Poll-Runde, weil das Spiel Visibility selbst zuruecksetzt.
    // Gedacht fuer Hintergrund-Border/Images (bottom_bar_border_1,
    // paperBG_*, buildings_border, ...), die im 3D-Bau-Modus Klicks
    // fressen. WICHTIG: Namen laufen ueber widen() (wchar_t*-Pflicht!).
    std::vector<std::wstring> m_nohit;
    std::vector<std::wstring> m_popup_nohit;

    // v45: freie Quellenwahl fuer das 3D-Bodenrechteck (Decal-Broadcast)
    // und das Drag-/Info-Overlay. lmb = wie bisher (folgt der LMB-Bruecke,
    // egal worauf lmb gebunden ist), trigger = roher Slot trigger_r
    // (bRightTrigger-Achse), grip = roher Slot grip_r (Button 0x0200).
    // Merke: je nach UEVR-Build feuert der PHYSISCHE Trigger den Slot
    // grip_r und umgekehrt - einfach beide Werte durchprobieren.
    enum class SrcSel { Lmb, Trigger, Grip };
    SrcSel m_ground_rect_src = SrcSel::Lmb;
    SrcSel m_overlay_src     = SrcSel::Lmb;
    bool  m_trig_r_now = false, m_grip_r_now = false; // Roh-Zustand dieses Frames
    float m_ov_src_t = 0.0f; // Haltezeit fuer Nicht-LMB-Overlay-Quellen

    // v44: Park-Position des ausgeblendeten Gaze-Panels, konfigurierbar
    // via panel_park=<dist>,<size>,<x>,<y>. NEGATIVE Distanz = Quad
    // liegt HINTER dem Kopf -> kann garantiert keine Klicks/Laser-Hits
    // mehr fangen. Default = bisheriges Verhalten (mini, unter dir).
    float m_park_dist = 0.3f;
    float m_park_size = 0.01f;
    float m_park_x    = 0.0f;
    float m_park_y    = -1.5f;

    // Self-turn (v11 ausgebaut)
    bool  m_rotate_self = false;
    float m_rotate_self_speed = 120.0f;
    bool  m_rotate_self_invert = false;
    bool  m_rotate_self_pivot = true;
    bool  m_rotate_self_snap_mode = true;   // Standard: Snap-Turn
    float m_rotate_self_snap = 30.0f;
    bool  m_rotate_self_order = false;
    SHORT m_rotate_self_deadzone = 12000;
    bool  m_rotate_self_in_panel = false;
    bool  m_snap_ready = true;
    bool  m_rotate_self_logged = false;

    // v38: CANVAS-HUD (AHUD::DrawHUD) - Manor Lords malt POI-Icons,
    // Squad-Banner und die Zeiger-Boegen per Canvas NACH dem Stereo-
    // Split -> nur ein Auge. canvas_hud=0 schaltet bShowHUD am HUD-
    // Actor ab: DrawHUD laeuft nicht mehr, alle Ein-Auge-Marker weg.
    bool  m_canvas_hud = true;
    std::string m_canvas_hud_class = "Class /Script/ManorLords.HudCPP";
    API::UObject* m_hud_actor = nullptr;
    float m_chud_timer = 0.0f;

    // v33: HAND-TETRIS - Widgets live mit dem Laser verschieben.
    // Panel offen + tetris=1: D-Pad links/rechts waehlt ein Widget
    // (Auswahl wird gelb getoent), Klick-Finger HALTEN = Widget folgt
    // dem Laser, loslassen = hud_move wird in die Config geschrieben.
    bool  m_tetris = false;
    bool  m_tetris_tint = true;
    bool  m_tetris_active_now = false;
    bool  m_tetris_was_active = false;
    int   m_tetris_sel = 0;
    bool  m_tetris_drag = false;
    bool  m_tetris_dpl_was = false;
    bool  m_tetris_dpr_was = false;
    bool  m_tetris_grab_was = false;
    float m_tetris_gx = 0.5f, m_tetris_gy = 0.5f;   // Cursor beim Greifen
    float m_tetris_wx = 0.0f, m_tetris_wy = 0.0f;   // Widget-Offset beim Greifen
    float m_tetris_cx = 0.0f, m_tetris_cy = 0.0f;   // aktueller Offset
    std::vector<std::wstring> m_tetris_widgets;

    // v35: GRIP-DRAG - physischer rechter Grip doppelt belegt:
    // kurzer Tap = normale Belegung (rmb, Info-Fenster),
    // HALTEN (>= grip_drag_ms) = linke Maustaste gehalten = Rechteck
    // ziehen. Der Trigger bleibt frei fuer normale Klicks.
    bool  m_grip_drag = false;
    bool  m_gd_on_grip = false;   // v41: Weiche auf Slot grip_r statt trigger_r
    float m_gd_hold = 0.25f;
    bool  m_gd_was = false;
    float m_gd_t = 0.0f;
    Binding m_bind_gdrag{ BindType::MouseLeft, 0, false };

    // v31: Chord-Layer (linker Grip = Doppelbelegung)
    bool  m_chord_enabled = true;
    int   m_chord_grip_mode = 0;      // 0=tap, 1=pass, 2=off
    float m_chord_tap = 0.35f;
    bool  m_chord_was = false;
    bool  m_chord_used = false;
    float m_chord_t = 0.0f;
    Binding m_bind_chord{ BindType::MouseLeft, 0, false };

    // Config location
    std::string m_cfg_path;

    // v20: GUI JSON watcher
    std::string m_gui_path;
    std::filesystem::file_time_type m_gui_mtime{};
    bool m_gui_mtime_valid = false;
    std::map<std::string, std::string> m_gui_values;
    std::map<std::string, long long> m_gui_cmd_seen;

    // HUD-Anordnung + Pause-Automatik
    std::vector<std::tuple<std::string, float, float>> m_hud_moves;
    bool m_hud_moves_dirty = true;
    bool m_popup_pause = true;
    bool m_paused_by_popup = false;
    WORD m_popup_pause_vk = VK_SPACE;
    bool m_popup_x_closes = true;
    WORD m_popup_close_vk = VK_ESCAPE;
    int  m_popup_count_last = 0;
    float m_ui_gaze_y = -0.05f;
    bool m_cursor_engine = true;
    bool m_click_postmessage = false;
    int  m_last_client_x = 0, m_last_client_y = 0;
    int  m_last_engine_x = -1, m_last_engine_y = -1;

    // Modus (nur wenn ui_hand=0)
    bool  m_world_mode = false;
    bool  m_r3_was_pressed = false;
    float m_world_fov_deg = 100.0f;

    // Optionen
    float m_smoothing_tau = 0.04f;
    float m_scroll_speed = 1.5f;

    bool  m_have_smooth = false;
    float m_smooth_x = 0.5f;
    float m_smooth_y = 0.5f;

    // Eingabe-Status
    // v32: XINPUT-BLOCK - dem SPIEL einen leeren Controller uebergeben.
    // Manor Lords (u.a.) schaltet bei Gamepad-Aktivitaet in den Gamepad-
    // Eingabemodus und setzt den Cursor JEDEN FRAME auf sein eigenes
    // Zielkreuz-Panel -> Machtkampf mit unserem Cursor (Laser verliert).
    // Das Plugin liest den Status fuer die Bindings und nullt ihn danach.
    bool  m_xinput_block = true;
    // v32: LMB-Status-Broadcast an motion2mouse_world.lua (xinput_block
    // nullt den Gamepad-Status - das Lua-Skript kann ihn nicht mehr
    // selbst lesen; das Plugin schreibt den Zustand als Datei)
    bool  m_lmb_file_state = false;
    std::string m_chord_bcast_path;   // <profil>\data\motion2mouse_chord.json
    BYTE  m_trigger_threshold = 30;
    WORD  m_buttons = 0;
    BYTE  m_ltrig = 0, m_rtrig = 0;
    SHORT m_thumb_lx = 0, m_thumb_ly = 0, m_thumb_rx = 0, m_thumb_ry = 0;
    SHORT m_stick_deadzone = 8000;

    // Bindings
    Binding m_bind_trigger_r, m_bind_grip_r, m_bind_trigger_l, m_bind_grip_l;
    Binding m_bind_a, m_bind_b, m_bind_x, m_bind_y;
    Binding m_bind_dpad_up, m_bind_dpad_down, m_bind_dpad_left, m_bind_dpad_right;
    Binding m_bind_back, m_bind_l3;
    Binding m_bind_lstick_up, m_bind_lstick_down, m_bind_lstick_left, m_bind_lstick_right;
    Binding m_bind_rstick_left, m_bind_rstick_right;

    HWND m_game_hwnd = nullptr;
};
