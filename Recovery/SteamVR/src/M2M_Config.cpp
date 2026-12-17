// ============================================================================
// M2M_Config.cpp  -  v31 "Chord"  -  KONFIGURATION
// apply_kv (Schluessel -> Einstellung), Hot-Reload der Textdatei, GUI-JSON-
// Watcher, Lua-Kommandodatei, Profil-Schichten (global/controller/game)
// und die Default-Config-Vorlage.
//
// HINWEIS zu den "chain breaker"-Kommentaren in apply_kv: MSVC bricht ab
// C1061 bei zu langen else-if-Ketten ab. An diesen Stellen beginnt bewusst
// ein NEUES 'if' (ohne else) - logisch identisch (ein Schluessel trifft nie
// zwei Zweige), aber die Kette wird geteilt. NICHT in 'else if' aendern!
// ============================================================================

#include "pch.h"
#include "Motion2Mouse.h"
#include "Guarded.hpp"
#include "Diagnostics.h"
#include "Target.h"

std::string Motion2Mouse::get_exe_stem() {
    char exe_path[MAX_PATH]{};
    if (GetModuleFileNameA(nullptr, exe_path, MAX_PATH) == 0) return {};
    return std::filesystem::path(exe_path).stem().string();
}

void Motion2Mouse::apply_kv(const std::string& key, std::string value) {
    while (!value.empty() && (value.back() == '\r' || value.back() == ' ' || value.back() == '\t')) value.pop_back();
    if(key.starts_with("nt8_")){
        const bool on=value=="1" || value=="true";
        auto& label=resident::settings;
        if(key=="nt8_name")label.name=on;
        if(key=="nt8_activity")label.activity=on;
        if(key=="nt8_workplace")label.workplace=on;
        if(key=="nt8_status")label.status=on;
        if(key=="nt8_shadow")label.style.shadow=on;
        if(key=="nt8_font")try{label.style.percent=std::clamp(std::stoi(value),30,150);}catch(...){}
        if(key=="nt8_color" && value.size()==6 && value.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos)
            label.style.rgb=std::stoul(value,nullptr,16);
        if(key=="nt8_arcs")diag::arcs=on;
        if(key=="nt8_icons")diag::icons=on;
        if(key=="nt8_face")diag::iconFace=on;
        if(key=="nt8_size" || key=="nt8_height")try{
            auto n=std::stof(value);
            if(std::isfinite(n)){
                if(key=="nt8_size")diag::iconSize=std::clamp(n,.25f,3.f);
                else diag::iconHeight=std::clamp(n,0.f,1500.f);
            }
        }catch(...){}
        return;
    }
    if(key=="nt71_names"){target::namesEnabled=value=="1" || value=="true";return;}
    if(key=="nt71_size" || key=="nt71_lift"){
        try{
            const float n=std::stof(value);
            if(std::isfinite(n)){
                if(key=="nt71_size")target::labelSize=std::clamp(n,.6f,1.6f);
                else target::labelLift=std::clamp(n,0.f,600.f);
            }
        }catch(...){}
        return;
    }
    if(key=="nt5_free"){m_freeHand=value=="1" || value=="true";return;}
    if(key=="nt5_mixed"){m_mixed=value=="1" || value=="true";return;}
    if(key=="nt5_pitch"){try{float v=std::stof(value);if(std::abs(v)<=90)m_ntPitch=v;}catch(...){}return;}
    if(key=="nt5_selection"){diag::selectionProbe=value=="probe";return;}
    if(key=="nt5_hover"){diag::hoverProbe=value=="probe";return;}
    if(key=="ml_guard"){m_requestGuard=value=="1";return;}
    if(key=="ml_swap_buttons"){m_requestedSwap=value=="1";return;}
    if(key=="native_target"){target::enabled=value=="1";return;}
    if (diag::options.apply(key,value)) return;

    try {
        if (key == "smoothing_tau")     m_smoothing_tau = std::stof(value);
        else if (key == "world_fov")         m_world_fov_deg = std::stof(value);
        else if (key == "world_engine")      m_use_engine_projection = (std::stoi(value) != 0);
        else if (key == "deadzone")          m_stick_deadzone = static_cast<SHORT>(std::stoi(value));
        else if (key == "trigger_threshold") m_trigger_threshold = static_cast<BYTE>(std::stoi(value));
        else if (key == "scroll_speed")      m_scroll_speed = std::stof(value);
        else if (key == "scroll_invert")     m_scroll_invert = (std::stoi(value) != 0);
        else if (key == "scroll_mode")       m_scroll_postmessage = (to_lower(value).rfind("post", 0) == 0);

        else if (key == "cursor_windows") {
            const std::string v = to_lower(value);
            m_configMouse.panelOnly = (v.rfind("panel", 0) == 0);
            m_configMouse.windows = m_configMouse.panelOnly || (std::atoi(v.c_str()) != 0);
        }
        else if (key == "ui_auto_show")      m_ui_auto_show = (std::stoi(value) != 0);
        else if (key == "ui_popup_watch")    m_popup_watch = (std::stoi(value) != 0);
        else if (key == "ui_hide_hud")       m_ui_hide_hud = (std::stoi(value) != 0);
        else if (key == "hud_container")     m_hud_container = widen(value);
        else if (key == "ui_popup_close")    m_popup_close = (std::stoi(value) != 0);
        else if (key == "popup_mainui_class") m_popup_class = value;
        else if (key == "popup_pause")       m_popup_pause = (std::stoi(value) != 0);
        else if (key == "popup_x_closes")    m_popup_x_closes = (std::stoi(value) != 0);
        else if (key == "popup_close_key") {
            WORD vk = vk_from_name(value);
            if (vk != 0) m_popup_close_vk = vk;
        }
        else if (key == "ui_gaze_y")         m_ui_gaze_y = std::stof(value);
        else if (key == "popup_pause_key") {
            WORD vk = vk_from_name(value);
            if (vk != 0) m_popup_pause_vk = vk;
        }
        else if (key == "hud_move") {
            std::istringstream hs(value);
            std::string prop, sx, sy;
            if (std::getline(hs, prop, ',') && std::getline(hs, sx, ',') && std::getline(hs, sy)) {
                try {
                    m_hud_moves.emplace_back(prop, std::stof(sx), std::stof(sy));
                }
                catch (...) {}
            }
        }
        else if (key == "popup_solo")        m_popup_solo = (std::stoi(value) != 0);
        else if (key == "popup_solo_enforce") m_popup_solo_enforce = (std::stoi(value) != 0);
        else if (key == "popup_hide") {
            m_popup_hide.clear();
            std::istringstream ps(value);
            std::string item;
            while (std::getline(ps, item, ',')) {
                while (!item.empty() && (item.back() == ' ' || item.back() == '\r')) item.pop_back();
                size_t st = item.find_first_not_of(' ');
                if (st != std::string::npos) m_popup_hide.push_back(widen(item.substr(st)));
            }
        }
        else if (key == "rotate_self")        m_rotate_self = (std::stoi(value) != 0);
        else if (key == "rotate_self_speed")  m_rotate_self_speed = std::stof(value);
        else if (key == "rotate_self_invert") m_rotate_self_invert = (std::stoi(value) != 0);
        else if (key == "rotate_self_pivot")  m_rotate_self_pivot = (std::stoi(value) != 0);
        else if (key == "rotate_self_mode")   m_rotate_self_snap_mode = (to_lower(value).rfind("snap", 0) == 0);
        else if (key == "rotate_self_snap")   m_rotate_self_snap = std::stof(value);
        else if (key == "rotate_self_order")  m_rotate_self_order = (std::stoi(value) != 0);
        else if (key == "rotate_self_deadzone") m_rotate_self_deadzone = static_cast<SHORT>(std::stoi(value));
        else if (key == "rotate_self_in_panel") m_rotate_self_in_panel = (std::stoi(value) != 0);
        else if (key == "popup_solo_hide") {
            m_solo_hide.clear();
            std::istringstream hs(value);
            std::string it2;
            while (std::getline(hs, it2, ',')) {
                while (!it2.empty() && (it2.back() == ' ' || it2.back() == '\r')) it2.pop_back();
                size_t st = it2.find_first_not_of(' ');
                if (st != std::string::npos) m_solo_hide.push_back(widen(it2.substr(st)));
            }
        }
        else if (key == "ui_pause")          m_ui_pause = (std::stoi(value) != 0);
        else if (key == "ui_pause_key") {
            WORD vk = vk_from_name(value);
            if (vk != 0) m_ui_pause_vk = vk;
        }
        else if (key == "ui_click_close")       m_click_close = (std::stoi(value) != 0);
        else if (key == "ui_click_close_y")     m_click_close_y = std::stof(value);
        else if (key == "ui_click_close_delay") m_click_close_delay = std::stof(value);
        else if (key == "ui_click_log")         m_click_log = (std::stoi(value) != 0);

        // chain breaker (MSVC C1061: nesting limit) - NICHT zu else-if machen!
        // v44: nohit/popup_nohit (Klick-Transparenz) + panel_park (Park-Pose)
        if (key == "nohit" || key == "popup_nohit") {
            auto& lst = (key == "nohit") ? m_nohit : m_popup_nohit;
            lst.clear();
            std::istringstream ns(value);
            std::string item;
            while (std::getline(ns, item, ',')) {
                while (!item.empty() && (item.back() == ' ' || item.back() == '\r')) item.pop_back();
                size_t st = item.find_first_not_of(' ');
                if (st != std::string::npos) lst.push_back(widen(item.substr(st))); // widen: get_property braucht wchar_t*
            }
        }
        else if (key == "panel_park") {
            std::istringstream ps(value);
            std::string sd, ss, sx, sy;
            if (std::getline(ps, sd, ',') && std::getline(ps, ss, ',') &&
                std::getline(ps, sx, ',') && std::getline(ps, sy)) {
                try {
                    m_park_dist = std::stof(sd); m_park_size = std::stof(ss);
                    m_park_x = std::stof(sx);    m_park_y = std::stof(sy);
                }
                catch (...) {}
            }
        }
        else if (key == "ground_rect_source" || key == "overlay_source") {
            const std::string v = to_lower(value);
            SrcSel s = SrcSel::Lmb;
            if (v.rfind("trig", 0) == 0) s = SrcSel::Trigger;
            else if (v.rfind("grip", 0) == 0) s = SrcSel::Grip;
            if (key == "ground_rect_source") m_ground_rect_src = s;
            else                             m_overlay_src = s;
        }
        else if (key == "ui_click_zone") {
            std::istringstream zs(value);
            std::string s1, s2, s3, s4;
            if (std::getline(zs, s1, ',') && std::getline(zs, s2, ',') &&
                std::getline(zs, s3, ',') && std::getline(zs, s4)) {
                try {
                    std::array<float, 4> z{ std::stof(s1), std::stof(s2), std::stof(s3), std::stof(s4) };
                    if (z[0] > z[2]) std::swap(z[0], z[2]);
                    if (z[1] > z[3]) std::swap(z[1], z[3]);
                    m_click_zones.push_back(z);
                }
                catch (...) {}
            }
        }
        else if (key == "hud_scale") {
            std::istringstream hs(value);
            std::string prop, sx, sy;
            if (std::getline(hs, prop, ',') && std::getline(hs, sx, ',') && std::getline(hs, sy)) {
                try {
                    m_hud_scales.emplace_back(prop, std::stof(sx), std::stof(sy));
                }
                catch (...) {}
            }
        }
        else if (key == "popup_solo_move")  m_popup_solo_move = (std::stoi(value) != 0);
        else if (key == "rotate_reset")     m_rotate_reset_req = (std::stoi(value) != 0);
        else if (key == "hud_list")         m_hud_list_req = (std::stoi(value) != 0);
        else if (key == "hud_move_enforce") m_hud_enforce = (std::stoi(value) != 0);
        else if (key == "hover_haptics")    m_hover_haptics = (std::stoi(value) != 0);
        else if (key == "hover_strength")   m_hover_strength = std::stof(value);
        else if (key == "hover_widget")     m_hover_widget = widen(value);
        else if (key == "cursor_snap")      m_cursor_snap = (std::stoi(value) != 0);
        else if (key == "cursor_snap_factor") m_cursor_snap_factor = std::stof(value);
        else if (key == "drag_assist")      m_drag_assist = (std::stoi(value) != 0);
        else if (key == "drag_overlay")      m_drag_overlay = (std::stoi(value) != 0);
        else if (key == "widget_space_fix")  m_wspace_fix = (std::stoi(value) != 0);
        else if (key == "widget_space_filter") m_wspace_filter = to_lower(value);
        else if (key == "drag_overlay_clean") m_drag_overlay_clean = (std::stoi(value) != 0);
        else if (key == "ui_only")           m_ui_only = (std::stoi(value) != 0);
        else if (key == "world_hide_hud")    m_world_hide = (std::stoi(value) != 0);
        else if (key == "drag_overlay_anchor") m_drag_anchor_laser = (to_lower(value).rfind("laser", 0) == 0);
        else if (key == "slate_face_hmd")    m_slate_face_hmd = (std::stoi(value) != 0);
        else if (key == "slate_align")       m_slate_face_hmd = (to_lower(value).rfind("view", 0) == 0);
        else if (key == "hud_mode") {
            m_requestHud = (std::stoi(value) != 0);
        }
        else if (key == "slate_pitch")       m_slate_pitch = std::stof(value);
        else if (key == "edge_scroll")       m_edge_scroll = (std::stoi(value) != 0);
        else if (key == "edge_margin")       m_edge_margin = std::stof(value);
        else if (key == "cvar") { m_cvars.push_back(value); m_cvars_dirty = true; }
        else if (key == "safe_mode")         m_safe_mode = (std::stoi(value) != 0);
        else if (key == "overlay_hide") {
            m_overlay_hide.clear();
            std::istringstream ps(value);
            std::string item;
            while (std::getline(ps, item, ',')) {
                while (!item.empty() && (item.back() == ' ' || item.back() == '\r')) item.pop_back();
                size_t st = item.find_first_not_of(' ');
                if (st != std::string::npos) m_overlay_hide.push_back(widen(item.substr(st)));
            }
        }
        else if (key == "ui_access_button")  m_uiacc_mask = (to_lower(value) == "none") ? 0 : parse_ui_toggle(value);
        else if (key == "ui_access_key") {
            WORD vk = vk_from_name(value);
            if (vk != 0) m_uiacc_vk = vk;
        }
        else if (key == "ui_access_pause")   m_uiacc_pause = (std::stoi(value) != 0);
        else if (key == "ui_access_pause_key") {
            WORD vk = vk_from_name(value);
            if (vk != 0) m_uiacc_pause_vk = vk;
        }
        else if (key == "drag_overlay_dist") m_drag_overlay_dist = std::stof(value);
        else if (key == "drag_overlay_size") m_drag_overlay_size = std::stof(value);
        else if (key == "drag_overlay_map")  m_drag_map_quad = (to_lower(value).rfind("quad", 0) == 0);
        else if (key == "cursor_offset_x")   m_cur_off_x = std::stof(value);
        else if (key == "cursor_offset_y")   m_cur_off_y = std::stof(value);
        else if (key == "cursor_offset_menu_x")  m_off_menu_x = std::stof(value);
        else if (key == "cursor_offset_menu_y")  m_off_menu_y = std::stof(value);
        else if (key == "cursor_offset_panel_x") m_off_panel_x = std::stof(value);
        else if (key == "cursor_offset_panel_y") m_off_panel_y = std::stof(value);
        else if (key == "cursor_offset_drag_x")  m_off_drag_x = std::stof(value);
        else if (key == "cursor_offset_drag_y")  m_off_drag_y = std::stof(value);
        else if (key == "drag_overlay_pitch")    m_drag_pitch = std::stof(value);
        else if (key == "ui_panel_pitch")        m_panel_pitch = std::stof(value);
        else if (key == "uevr_mod") {
            const size_t c = value.find(',');
            if (c != std::string::npos) {
                m_uevr_mods.emplace_back(value.substr(0, c), value.substr(c + 1));
                m_uevr_mods_dirty = true;
            }
        }
        else if (key == "widget_tint") {
            std::istringstream ts(value);
            std::string prop, r, g, b, a;
            if (std::getline(ts, prop, ',') && std::getline(ts, r, ',') &&
                std::getline(ts, g, ',') && std::getline(ts, b, ',') && std::getline(ts, a)) {
                try {
                    m_widget_tints.emplace_back(prop,
                        std::stof(r), std::stof(g), std::stof(b), std::stof(a));
                    m_hud_moves_dirty = true;
                }
                catch (...) {}
            }
        }
        else if (key == "drag_lock_ms")     m_drag_lock = std::stof(value) / 1000.0f;
        else if (key == "drag_smooth")      m_drag_smooth = std::stof(value);
        else if (key == "wheel")            m_wheel_enabled = (std::stoi(value) != 0);
        else if (key == "wheel_button")     m_wheel_mask = parse_ui_toggle(value);
        else if (key == "wheel_1")          m_wheel[0] = parse_binding(value);
        else if (key == "wheel_2")          m_wheel[1] = parse_binding(value);
        else if (key == "wheel_3")          m_wheel[2] = parse_binding(value);
        else if (key == "wheel_4")          m_wheel[3] = parse_binding(value);
        else if (key == "wheel_5")          m_wheel[4] = parse_binding(value);
        else if (key == "wheel_6")          m_wheel[5] = parse_binding(value);
        else if (key == "wheel_7")          m_wheel[6] = parse_binding(value);
        else if (key == "wheel_8")          m_wheel[7] = parse_binding(value);

        // chain breaker (MSVC C1061) - v31 Chord-Layer. NICHT zu else-if!
        if (key == "chord")                 m_chord_enabled = (std::stoi(value) != 0);
        else if (key == "chord_trigger_r")  m_bind_chord = parse_binding(value);
        else if (key == "chord_tap_ms")     m_chord_tap = std::stof(value) / 1000.0f;
        else if (key == "chord_grip") {
            const std::string cv = to_lower(value);
            if (cv.rfind("pass", 0) == 0)      m_chord_grip_mode = 1;
            else if (cv.rfind("off", 0) == 0)  m_chord_grip_mode = 2;
            else                               m_chord_grip_mode = 0; // tap
        }
        else if (key == "xinput_block")     m_xinput_block = (std::stoi(value) != 0);
        else if (key == "panel_haptics")    m_panel_haptics = (std::stoi(value) != 0);
        else if (key == "tetris")           m_tetris = (std::stoi(value) != 0);
        else if (key == "grip_drag")        m_grip_drag = (std::stoi(value) != 0);
        else if (key == "canvas_hud")       m_canvas_hud = (std::stoi(value) != 0);
        else if (key == "canvas_hud_class") m_canvas_hud_class = value;
        else if (key == "grip_drag_ms")     m_gd_hold = std::stof(value) / 1000.0f;
        else if (key == "grip_drag_slot")   m_gd_on_grip = (to_lower(value).rfind("grip", 0) == 0);
        else if (key == "tetris_tint")      m_tetris_tint = (std::stoi(value) != 0);
        else if (key == "tetris_widgets") {
            m_tetris_widgets.clear();
            m_tetris_was_active = false; // Liste beim naechsten Aktivieren neu
            std::istringstream ps(value);
            std::string item;
            while (std::getline(ps, item, ',')) {
                while (!item.empty() && (item.back() == ' ' || item.back() == '\r')) item.pop_back();
                size_t st = item.find_first_not_of(' ');
                if (st != std::string::npos) m_tetris_widgets.push_back(widen(item.substr(st)));
            }
        }
        else if (key == "popup_offset_x")    m_popup_offset_x = std::stof(value);
        else if (key == "popup_offset_y")    m_popup_offset_y = std::stof(value);
        else if (key == "popup_vec2_double") m_popup_vec2_double = (std::stoi(value) != 0);
        else if (key == "popup_containers") {
            m_popup_containers.clear();
            std::istringstream ps(value);
            std::string item;
            while (std::getline(ps, item, ',')) {
                while (!item.empty() && (item.back() == ' ' || item.back() == '\r')) item.pop_back();
                size_t st = item.find_first_not_of(' ');
                if (st != std::string::npos) m_popup_containers.push_back(widen(item.substr(st)));
            }
        }
        else if (key == "cursor_engine")     m_configMouse.engine = (std::stoi(value) != 0);
        else if (key == "click_postmessage") m_configMouse.message = (std::stoi(value) != 0);

        else if (key == "world_flat")        m_world_flat = (std::stoi(value) != 0);
        else if (key == "decoupled_pitch")   m_decoupled_pitch = (std::stoi(value) != 0);

        else if (key == "haptics")           m_haptics = (std::stoi(value) != 0);

        else if (key == "left_handed")       m_left_handed = (std::stoi(value) != 0);
        else if (key == "ui_restore")        m_ui_restore_req = (std::stoi(value) != 0);

        else if (key == "ui_hand")           m_configMouse.hand = (std::stoi(value) != 0);
        else if (key == "ui_hand_side")      m_ui_hand_side = std::stof(value);
        else if (key == "ui_hand_forward")   m_ui_hand_forward = std::stof(value);
        else if (key == "ui_hand_mode") {
            const std::string v = to_lower(value);
            if (v.rfind("view", 0) == 0) m_panel_mode = PanelMode::View;
            else if (v.rfind("hand", 0) == 0) m_panel_mode = PanelMode::Hand;
            else                              m_panel_mode = PanelMode::Gaze;
        }
        else if (key == "ui_hand_size")      m_ui_hand_size = std::stof(value);
        else if (key == "ui_hand_lift")      m_ui_hand_lift = std::stof(value);
        else if (key == "ui_hand_toggle")    m_ui_toggle_mask = parse_ui_toggle(value);
        else if (key == "ui_gesture")        m_ui_gesture_outward = (to_lower(value).rfind("out", 0) == 0);
        else if (key == "ui_hand_on")        m_ui_hand_on = std::stof(value);
        else if (key == "ui_hand_off")       m_ui_hand_off = std::stof(value);
        else if (key == "ui_hand_dwell")     m_ui_hand_dwell = std::stof(value);
        else if (key == "ui_view_dist")      m_ui_view_dist = std::stof(value);
        else if (key == "ui_view_y")         m_ui_view_y = std::stof(value);
        else if (key == "ui_hand_gesture")   m_ui_hand_on = std::stof(value);

        else if (key == "bind_trigger_r")   m_bind_trigger_r = parse_binding(value);
        else if (key == "bind_grip_r")      m_bind_grip_r = parse_binding(value);
        else if (key == "bind_trigger_l")   m_bind_trigger_l = parse_binding(value);
        else if (key == "bind_grip_l")      m_bind_grip_l = parse_binding(value);
        else if (key == "bind_a")           m_bind_a = parse_binding(value);
        else if (key == "bind_b")           m_bind_b = parse_binding(value);
        else if (key == "bind_x")           m_bind_x = parse_binding(value);
        else if (key == "bind_y")           m_bind_y = parse_binding(value);
        else if (key == "bind_dpad_up")     m_bind_dpad_up = parse_binding(value);
        else if (key == "bind_dpad_down")   m_bind_dpad_down = parse_binding(value);
        else if (key == "bind_dpad_left")   m_bind_dpad_left = parse_binding(value);
        else if (key == "bind_dpad_right")  m_bind_dpad_right = parse_binding(value);
        else if (key == "bind_back")        m_bind_back = parse_binding(value);
        else if (key == "bind_l3")          m_bind_l3 = parse_binding(value);
        else if (key == "bind_lstick_up")    m_bind_lstick_up = parse_binding(value);

        // chain breaker (MSVC C1061: nesting limit) - NICHT zu else-if!
        if (key == "bind_lstick_down")  m_bind_lstick_down = parse_binding(value);
        else if (key == "bind_lstick_left")  m_bind_lstick_left = parse_binding(value);
        else if (key == "bind_lstick_right") m_bind_lstick_right = parse_binding(value);
        else if (key == "bind_rstick_left")  m_bind_rstick_left = parse_binding(value);
        else if (key == "bind_rstick_right") m_bind_rstick_right = parse_binding(value);
    }
    catch (...) {}
}

// ------------------------------------------------------------------
// LUA-STEUER-API: motion2mouse_cmd.txt
// ------------------------------------------------------------------
void Motion2Mouse::check_command_file() {
    namespace fs = std::filesystem;
    std::error_code ec;
    const auto t = fs::last_write_time("motion2mouse_cmd.txt", ec);
    if (ec) return;
    if (m_cmd_mtime_valid && t == m_cmd_mtime) return;
    m_cmd_mtime = t;
    m_cmd_mtime_valid = true;

    std::ifstream f("motion2mouse_cmd.txt");
    if (!f.good()) return;

    std::string line;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = to_lower(line.substr(0, eq));
        const std::string v = to_lower(line.substr(eq + 1));

        if (k == "bindings") m_ext_bindings = (v != "0");
        else if (k == "cursor")   m_ext_cursor = (v != "0");
        else if (k == "haptics")  m_haptics = (v != "0");
        else if (k == "recenter") { if (v != "0") m_rotate_reset_now = true; }
        else if (k == "panel") {
            if (v == "open") { m_auto_show_req = true; m_panel_from_popup = false; }
            else if (v == "close") { m_auto_hide_req = true; m_panel_from_popup = false; }
            else if (v == "toggle") {
                if (m_hand_ui_shown) m_auto_hide_req = true; else m_auto_show_req = true;
                m_panel_from_popup = false;
            }
        }
    }
}

// ------------------------------------------------------------------
// v20: minimal tolerant parser for the FLAT json object the GUI
// writes: { "key": "string" | number | true/false, ... }
// ------------------------------------------------------------------
void Motion2Mouse::parse_flat_json(const std::string& text,
    std::map<std::string, std::string>& out) {
    size_t i = 0;
    const size_t n = text.size();

    auto skip_ws = [&]() {
        while (i < n && (text[i] == ' ' || text[i] == '\t' ||
            text[i] == '\r' || text[i] == '\n')) ++i;
        };
    auto read_string = [&]() -> std::string {
        std::string s;
        ++i;
        while (i < n && text[i] != '"') {
            if (text[i] == '\\' && i + 1 < n) {
                ++i;
                if (text[i] == 'n') s.push_back('\n');
                else s.push_back(text[i]);
            }
            else s.push_back(text[i]);
            ++i;
        }
        ++i;
        return s;
        };
    auto skip_nested = [&]() {
        // consume a balanced {...} or [...] block, strings included -
        // GUI preset snapshots must NEVER leak as live values
        const char open = text[i];
        const char close = (open == '{') ? '}' : ']';
        int depth = 0;
        bool in_str = false;
        while (i < n) {
            const char c = text[i];
            if (in_str) {
                if (c == '\\' && i + 1 < n) ++i;
                else if (c == '"') in_str = false;
            }
            else {
                if (c == '"') in_str = true;
                else if (c == open) ++depth;
                else if (c == close) {
                    --depth;
                    ++i;
                    if (depth == 0) return;
                    continue;
                }
            }
            ++i;
        }
        };

    while (i < n) {
        skip_ws();
        if (i >= n) break;
        const char c0 = text[i];
        if (c0 == '{' || c0 == '}' || c0 == ',') { ++i; continue; }
        if (c0 != '"') break;

        const std::string key = read_string();
        skip_ws();
        if (i >= n || text[i] != ':') break;
        ++i;
        skip_ws();
        if (i >= n) break;

        if (text[i] == '{' || text[i] == '[') {
            skip_nested();          // key deliberately dropped
            continue;
        }

        std::string val;
        if (text[i] == '"') {
            val = read_string();
        }
        else if (text[i] == 't') { val = "1"; i += 4; }
        else if (text[i] == 'f') { val = "0"; i += 5; }
        else if (text[i] == 'n') { val = "";  i += 4; }
        else {
            while (i < n && (isdigit((unsigned char)text[i]) || text[i] == '-' ||
                text[i] == '+' || text[i] == '.' || text[i] == 'e' || text[i] == 'E')) {
                val.push_back(text[i]);
                ++i;
            }
        }
        out[key] = val;
    }
}

// apply one GUI value through the normal config pipeline
void Motion2Mouse::apply_gui_kv(const std::string& key, const std::string& val) {
    // list keys arrive as ONE string with ';' separated entries
    if (key == "hud_move" || key == "hud_scale" || key == "ui_click_zone" || key == "cvar") {
        if (key == "hud_move")      m_hud_moves.clear();
        if (key == "hud_scale")     m_hud_scales.clear();
        if (key == "ui_click_zone") m_click_zones.clear();
        if (key == "cvar") { m_cvars.clear(); m_cvars_dirty = true; }
        std::istringstream ss(val);
        std::string item;
        while (std::getline(ss, item, ';')) {
            const size_t st = item.find_first_not_of(' ');
            if (st == std::string::npos) continue;
            apply_kv(key, item.substr(st));
        }
        m_hud_moves_dirty = true;
        return;
    }
    apply_kv(key, val);
}

void Motion2Mouse::apply_gui_values() {
    for (const auto& kv : m_gui_values) {
        if (kv.first.rfind("cmd_", 0) == 0) continue; // commands handled separately
        apply_gui_kv(kv.first, kv.second);
    }
    if (!m_gui_values.empty()) m_hud_moves_dirty = true;
}

// one-shot command counters from the GUI (fire on change)
void Motion2Mouse::process_gui_commands() {
    for (const auto& kv : m_gui_values) {
        const std::string& k = kv.first;
        if (k.rfind("cmd_", 0) != 0) continue;
        long long v = 0;
        try { v = std::stoll(kv.second); }
        catch (...) { continue; }

        auto it = m_gui_cmd_seen.find(k);
        const bool first_sight = (it == m_gui_cmd_seen.end());
        const long long last = first_sight ? v : it->second;
        m_gui_cmd_seen[k] = v;
        if (first_sight || v == last) continue; // no new press

        if(k=="cmd_spatial"){
            auto op=m_gui_values.find("spatial_action");
            if(op!=m_gui_values.end())m_spatialCommand=op->second;
        }
        else if (k == "cmd_panel") {
            if (m_hand_ui_shown) m_auto_hide_req = true; else m_auto_show_req = true;
            m_panel_from_popup = false;
        }
        else if (k == "cmd_rotate_reset") m_rotate_reset_now = true;
        else if (k == "cmd_api") {
            auto ai = m_gui_values.find("api_cmd");
            if (ai != m_gui_values.end()) run_api_line(ai->second);
        }
        else if (k == "cmd_ui_restore")   restore_ui_originals();
        else if (k == "cmd_hud_list")     m_hud_list_req = true;
    }
}

void Motion2Mouse::check_gui_json() {
    namespace fs = std::filesystem;
    std::error_code ec;

    // resolve the json location once: probe the known landing spots of
    // UEVR's json.dump_file plus sensible fallbacks
    if (m_gui_path.empty()) {
        const fs::path plugin_dir = fs::path(plugin_dir_file("x")).parent_path();
        const fs::path profile_dir = plugin_dir.parent_path();

        const fs::path candidates[] = {
            profile_dir / "data" / "motion2mouse_gui.json",
            profile_dir / "motion2mouse_gui.json",
            profile_dir / "scripts" / "motion2mouse_gui.json",
            profile_dir / "scripts" / "data" / "motion2mouse_gui.json",
            fs::path("motion2mouse_gui.json"),
            fs::path("data") / "motion2mouse_gui.json",
        };
        for (const auto& c : candidates) {
            if (fs::exists(c, ec)) {
                m_gui_path = c.string();
                API::get()->log_info("[Motion2Mouse] GUI json found: %s", m_gui_path.c_str());
                break;
            }
        }
        if (m_gui_path.empty()) return; // GUI not saved yet
    }

    const auto t = fs::last_write_time(m_gui_path, ec);
    if (ec) { m_gui_path.clear(); return; }
    if (m_gui_mtime_valid && t == m_gui_mtime) return;
    m_gui_mtime = t;
    m_gui_mtime_valid = true;

    std::ifstream f(m_gui_path, std::ios::binary);
    if (!f.good()) return;
    std::stringstream ss;
    ss << f.rdbuf();

    m_gui_values.clear();
    parse_flat_json(ss.str(), m_gui_values);
    process_gui_commands();
    apply_gui_values();
    API::get()->log_info("[M2M2] panelOptions free=%d mixed=%d names=%d",m_freeHand,m_mixed,target::namesEnabled);
    API::get()->log_info("[M2M2] guiPanel mode=%s",m_panel_mode==PanelMode::Gaze?"gaze":m_panel_mode==PanelMode::View?"view":"hand");
    API::get()->log_info("[Motion2Mouse] GUI settings applied (%zu values)", m_gui_values.size());
}

void Motion2Mouse::check_config_hot_reload() {
    std::error_code ec;
    const auto t = std::filesystem::last_write_time(config_path(), ec);
    if (ec) return;

    if (m_cfg_mtime_valid && t != m_cfg_mtime) {
        const bool prev_hand = m_ui_hand_enabled;
        load_plugin_config();
        apply_gui_values(); // GUI overrides survive a txt reload

        if (prev_hand && !m_ui_hand_enabled) restore_ui_originals();

        if (m_ui_restore_req && !m_ui_restore_done) {
            restore_ui_originals();
            m_ui_restore_done = true;
        }
        if (!m_ui_restore_req) m_ui_restore_done = false;

        // rotate_reset=1 -> Start-Rotation im naechsten Tick wiederherstellen
        if (m_rotate_reset_req && !m_rotate_reset_done) {
            m_rotate_reset_now = true;
            m_rotate_reset_done = true;
        }
        if (!m_rotate_reset_req) m_rotate_reset_done = false;
    }
    m_cfg_mtime = t;
    m_cfg_mtime_valid = true;
}

// config_version aus dem Rohtext lesen (0 wenn nicht vorhanden)
int Motion2Mouse::parse_config_version(const std::string& raw) {
    const size_t pos = raw.find("config_version");
    if (pos == std::string::npos) return 0;
    const size_t eq = raw.find('=', pos);
    if (eq == std::string::npos) return 0;
    try { return std::stoi(raw.substr(eq + 1, 8)); }
    catch (...) { return 0; }
}

void Motion2Mouse::load_plugin_config() {
    const std::string filename = config_path();
    m_hud_moves.clear();
    m_hud_scales.clear();
    m_click_zones.clear();
    m_hud_moves_dirty = true;
    m_cvars.clear();
    m_cvars_dirty = true;
    m_widget_tints.clear();
    m_uevr_mods.clear();
    m_uevr_mods_dirty = true;

    {
        std::error_code ec;
        if (!std::filesystem::exists(filename, ec) &&
            std::filesystem::exists("motion2mouse_config.txt", ec) &&
            filename != "motion2mouse_config.txt") {
            std::filesystem::copy_file("motion2mouse_config.txt", filename, ec);
            if (!ec) API::get()->log_info("[Motion2Mouse] Config migrated next to the plugin DLL");
        }
    }

    std::string raw;
    {
        std::ifstream probe(filename, std::ios::binary);
        if (probe.good()) {
            std::stringstream ss;
            ss << probe.rdbuf();
            raw = ss.str();
        }
    }

    const int cfg_ver = parse_config_version(raw);

    if (raw.empty()) {
        write_default_config(filename);
    }
    else if (cfg_ver < 42) {
        // Aeltere Config -> sichern und neue Vorlage mit allen aktuellen
        // Schaltern + Spielprofilen erzeugen. Eigene Anpassungen aus
        // motion2mouse_config_old.txt uebernehmen!
        std::error_code ec;
        const std::string backup = plugin_dir_file("motion2mouse_config_old.txt");
        std::filesystem::remove(backup, ec);
        std::filesystem::rename(filename, backup, ec);
        write_default_config(filename);
        API::get()->log_info("[Motion2Mouse] Config v%d erkannt -> als motion2mouse_config_old.txt gesichert, new template written (see config_version)", cfg_ver);
    }

    std::ifstream infile(filename);
    if (!infile.good()) return;

    std::map<std::string, std::vector<KV>> sections;
    std::string current = "global";
    std::string line;

    while (std::getline(infile, line)) {
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        line = line.substr(start);

        if (line.empty() || line[0] == '#') continue;

        if (line[0] == '[') {
            size_t close = line.find(']');
            if (close != std::string::npos) {
                current = to_lower(line.substr(1, close - 1));
                if (current.empty()) current = "global";
                sections[current];
            }
            continue;
        }

        std::istringstream iss(line);
        std::string key, value;
        if (std::getline(iss, key, '=') && std::getline(iss, value)) {
            sections[current].push_back({ to_lower(key), value });
        }
    }
    infile.close();

    std::string controller_name;
    for (const auto& kv : sections["global"]) {
        if (kv.k == "controller") { controller_name = to_lower(kv.v); continue; }
        apply_kv(kv.k, kv.v);
    }

    const std::string game_section = "game:" + to_lower(get_exe_stem());
    auto game_it = sections.find(game_section);

    if (game_it != sections.end()) {
        for (const auto& kv : game_it->second) {
            if (kv.k == "controller") controller_name = to_lower(kv.v);
        }
    }

    if (game_it == sections.end() && !get_exe_stem().empty() && !m_profile_appended) {
        m_profile_appended = true;
        std::ofstream app(filename, std::ios::app);
        if (app.good()) {
            app << "\n[game:" << get_exe_stem() << "]\n";
            app << "# automatisch angelegt - Tasten hier an das Spiel anpassen\n";
        }
    }

    while (!controller_name.empty() && (controller_name.back() == '\r' || controller_name.back() == ' ')) controller_name.pop_back();
    if (!controller_name.empty() && controller_name != "auto") {
        auto ctrl_it = sections.find("controller:" + controller_name);
        if (ctrl_it != sections.end()) {
            for (const auto& kv : ctrl_it->second) apply_kv(kv.k, kv.v);
        }
    }

    if (game_it != sections.end()) {
        for (const auto& kv : game_it->second) {
            if (kv.k == "controller") continue;
            apply_kv(kv.k, kv.v);
        }
    }
}

// ------------------------------------------------------------------
// DEFAULT-CONFIG-VORLAGE (nur ASCII - keine Umlaute/Sonderzeichen,
// sonst landet Kauderwelsch in der geschriebenen Datei)
// ------------------------------------------------------------------
void Motion2Mouse::write_default_config(const std::string& filename) {
    std::ofstream o(filename);
    o << "# ================================================================\n";
    o << "# Motion2Mouse configuration (1.0)\n";
    o << "# ================================================================\n";
    o << "# Layer order: defaults -> [global] -> [controller:X] -> [game:EXE]\n";
    o << "# HOT-RELOAD: edit + save this file while the game is running -\n";
    o << "# changes apply after ~1 second. No restart needed.\n";
    o << "# Binding values: lmb / rmb / mmb / none / key:NAME (key:0x?? works)\n";
    o << "# Unknown game? On first launch the plugin auto-creates an empty\n";
    o << "# [game:EXE] section with the correct name for you to fill in.\n";
    o << "# Tip: the in-headset GUI (motion2mouse_gui.lua in the profile's\n";
    o << "# scripts folder) edits this file from inside the UEVR menu.\n";
    o << "\n";
    o << "[global]\n";
    o << "config_version=42\n";
    o << "controller=quest\n";
    o << "smoothing_tau=0.04\n";
    o << "world_engine=1\n";
    o << "world_fov=100\n";
    o << "#\n";
    o << "# --- Mouse wheel ---\n";
    o << "# Wheel events are sent as clean 120-step detents (many UE games\n";
    o << "# ignore odd deltas -> zoom would not work at all).\n";
    o << "# scroll_mode: sendinput = global (default), postmessage = directly\n";
    o << "# to the game window (try this if zoom still does not react)\n";
    o << "scroll_speed=1.5\n";
    o << "scroll_invert=1\n";
    o << "scroll_mode=sendinput\n";
    o << "#\n";
    o << "# --- Self-turn: right stick X turns YOU ---\n";
    o << "# rotate_self=1 enables it. rotate_self_mode:\n";
    o << "#   smooth = continuous at rotate_self_speed deg/s\n";
    o << "#   snap   = snap turning by rotate_self_snap degrees per flick\n";
    o << "#            (VR-comfortable, no smooth-turn nausea)\n";
    o << "# Turn does not take effect / feels wrong? -> try rotate_self_order=1\n";
    o << "# (quaternion order differs between UEVR builds).\n";
    o << "# Wrong direction? rotate_self_invert=1. World orbits a distant\n";
    o << "# point instead of you? toggle rotate_self_pivot.\n";
    o << "# rotate_self_in_panel=0: do not turn while the panel is open.\n";
    o << "rotate_self=0\n";
    o << "rotate_self_mode=snap\n";
    o << "rotate_self_snap=30\n";
    o << "rotate_self_speed=120\n";
    o << "rotate_self_invert=0\n";
    o << "rotate_self_order=0\n";
    o << "rotate_self_pivot=1\n";
    o << "rotate_self_deadzone=12000\n";
    o << "rotate_self_in_panel=0\n";
    o << "# rotate_reset: briefly set to 1 + save = restore the rotation\n";
    o << "# captured at game start (escape hatch if the view got twisted).\n";
    o << "# Set it back to 0 afterwards. The open panel is re-anchored\n";
    o << "# automatically.\n";
    o << "rotate_reset=0\n";
    o << "#\n";
    o << "# --- XINPUT BLOCK (v32) ---\n";
    o << "# xinput_block=1 (default): the GAME receives an empty controller.\n";
    o << "# The plugin reads the real state for its bindings first. Without\n";
    o << "# this, games with gamepad support (Manor Lords!) switch to gamepad\n";
    o << "# input mode and move the cursor to their own crosshair panel EVERY\n";
    o << "# FRAME - fighting our cursor (roads get placed beside the laser,\n";
    o << "# clicks land off-target). Set to 0 only if a game needs real\n";
    o << "# gamepad input.\n";
    o << "xinput_block=1\n";
    o << "#\n";
    o << "# --- CANVAS HUD (v38): the one-eye markers ---\n";
    o << "# Manor Lords paints the floating resource icons, squad banners\n";
    o << "# and the pointer arcs via the classic AHUD canvas path - which\n";
    o << "# runs AFTER the stereo split in UEVR: one eye only. That path\n";
    o << "# cannot be made stereo-correct. canvas_hud=0 turns it off\n";
    o << "# entirely (bShowHUD=false on the HUD actor): no more one-eye\n";
    o << "# artifacts. Warnings still appear in the regular UI panels.\n";
    o << "# Live-toggleable via hot reload.\n";
    o << "canvas_hud=1\n";
    o << "canvas_hud_class=Class /Script/ManorLords.HudCPP\n";
    o << "#\n";
    o << "# --- GRIP-DRAG (v35): the physical right grip, dual use ---\n";
    o << "# grip_drag=1: a short grip TAP keeps its normal binding (rmb =\n";
    o << "# info windows), HOLDING the grip past grip_drag_ms holds the\n";
    o << "# LEFT mouse button instead -> drag the selection rectangle. The\n";
    o << "# trigger stays free for plain clicks. Pauses while the chord\n";
    o << "# owns the slot (left grip held).\n";
    o << "# grip_drag_slot: which XINPUT SLOT carries the physical grip on\n";
    o << "# your UEVR build - trigger (old swapped mapping) or grip (new\n";
    o << "# straight mapping). Wrong side? Just flip this value.\n";
    o << "# TIP - full separation of click and drag:\n";
    o << "#   bind_trigger_r=lmbclick  (click-only LMB: opens info, can\n";
    o << "#                             NEVER drag or box-select)\n";
    o << "#   grip_drag=1 + grip_drag_slot=grip  (hold grip = LMB held =\n";
    o << "#                             rectangle/roads/fields, tap = rmb)\n";
    o << "grip_drag=0\n";
    o << "grip_drag_ms=250\n";
    o << "grip_drag_slot=trigger\n";
    o << "#\n";
    o << "# --- CHORD LAYER (v31): left grip + right trigger = LMB ---\n";
    o << "# HOLD the left grip and pull the right trigger -> the LEFT MOUSE\n";
    o << "# BUTTON is held: that is how you drag the selection rectangle.\n";
    o << "# While the grip is held, the right trigger is detached from its\n";
    o << "# normal binding (rmb).\n";
    o << "# chord_grip=tap  (default): a short grip tap WITHOUT the trigger\n";
    o << "#   still fires the grip binding (mmb) as a tap on release.\n";
    o << "# chord_grip=pass: the grip binding stays fully held.\n";
    o << "# chord_grip=off : the grip binding is silent during the chord.\n";
    o << "# chord_tap_ms: max duration counted as a 'short tap'.\n";
    o << "chord=1\n";
    o << "chord_trigger_r=lmb\n";
    o << "chord_grip=tap\n";
    o << "chord_tap_ms=350\n";
    o << "#\n";
    o << "# --- Cursor methods ---\n";
    o << "# cursor_engine:  1 = drive Unreal's internal Slate cursor\n";
    o << "#                 (SetMouseLocation - the hook all hover/click\n";
    o << "#                 interactions read from)\n";
    o << "# cursor_windows: 1 = always move the Windows cursor too,\n";
    o << "#   panel = only while the hand panel is open (world stays clean),\n";
    o << "#   0 = never (careful: UI clicks in the panel need it!)\n";
    o << "# click_postmessage: 1 = deliver clicks as window messages with\n";
    o << "#   coordinates (full OS-cursor bypass), 0 = SendInput\n";
    o << "cursor_engine=1\n";
    o << "cursor_windows=1\n";
    o << "click_postmessage=0\n";
    o << "#\n";
    o << "# world_flat: 1 = take only camera yaw, controller pitch maps 1:1\n";
    o << "#   (correct with decoupled pitch; fixes height-dependent offset)\n";
    o << "#   0 = full camera rotation (if decoupled pitch is off)\n";
    o << "world_flat=1\n";
    o << "# decoupled_pitch: 1 = auto-enable UEVR Decoupled Pitch at startup\n";
    o << "decoupled_pitch=1\n";
    o << "# haptics: master switch for all haptic pulses\n";
    o << "haptics=1\n";
    o << "# panel_haptics=0: no pulses for panel open/close and no hover\n";
    o << "# pulse while the panel is open - world haptics stay active\n";
    o << "panel_haptics=1\n";
    o << "# --- Target snap & lock-on haptics ---\n";
    o << "# The game itself reports when the laser hits something selectable\n";
    o << "# (its tooltip appears). hover_widget = the tooltip widget of the\n";
    o << "# main UI (find names via hud_list=1). When it becomes visible:\n";
    o << "#   hover_haptics=1 -> short lock-on pulse on the laser controller\n";
    o << "#   cursor_snap=1   -> the cursor gets 'sticky' over the target\n";
    o << "#     (smoothing x cursor_snap_factor) and softly snaps on instead\n";
    o << "#     of sliding past small targets. World mode only.\n";
    o << "hover_haptics=1\n";
    o << "hover_strength=0.45\n";
    o << "hover_widget=whiteTooltipBorder\n";
    o << "cursor_snap=1\n";
    o << "cursor_snap_factor=3.0\n";
    o << "# --- Drag & box-select assist ---\n";
    o << "# drag_assist=1: while the left mouse button is held, the cursor\n";
    o << "# gets steadier (smoothing x drag_smooth) so selection rectangles\n";
    o << "# do not jitter - and it is frozen for the first drag_lock_ms\n";
    o << "# after the press, so hand jitter cannot turn a click into an\n";
    o << "# accidental micro-drag.\n";
    o << "drag_assist=1\n";
    o << "drag_lock_ms=120\n";
    o << "drag_smooth=2.5\n";
    o << "# drag_overlay=1: the selection rectangle is drawn on the UI layer\n";
    o << "# (= the slate), which is parked in world mode - you would never\n";
    o << "# see it. While you are actually dragging, the slate is brought up\n";
    o << "# as a fullscreen follow-view overlay (rectangle visible!) and\n";
    o << "# re-parked the moment you release. Quick clicks do not flash it.\n";
    o << "drag_overlay=1\n";
    o << "drag_overlay_dist=1.0\n";
    o << "drag_overlay_size=1.6\n";
    o << "# drag_overlay_clean=1: while the rectangle overlay is up, the\n";
    o << "# whole HUD list is hidden - a COMPLETELY empty overlay with\n";
    o << "# nothing but the selection box. Restored on release.\n";
    o << "drag_overlay_clean=1\n";
    o << "# overlay_hide: the widget list hidden while the rectangle overlay\n";
    o << "# is up (broader than popup_hide - quest messages, region panel,\n";
    o << "# cards, tutorials, control hints ... a COMPLETELY empty overlay).\n";
    o << "# NOTE: Cards_canvas / big_panels / gameCanvas_Controls are NOT in\n";
    o << "# the default list - the game's translucent selection rectangle\n";
    o << "# lives in one of them. Re-add one only if it brings noise back.\n";
    o << "overlay_hide=top_and_side_bars,playerLord,main_tabs_HB,TimeControls_HB,DateTimeHB,questMsg_Grid,RegionPanel,Tutorials_Canvas,DropCollectionCanvas\n";
    o << "# cursor_offset_x/y: constant calibration for ALL slate windows\n";
    o << "# (menu, gaze panel, drag overlay). If the cursor sits the same\n";
    o << "# distance beside the beam everywhere: null it here once.\n";
    o << "# Normalized units: 0.01 = 1%% of screen width/height.\n";
    o << "cursor_offset_x=0\n";
    o << "cursor_offset_y=0\n";
    o << "# per-window calibration, ADDED on top of the global pair:\n";
    o << "cursor_offset_menu_x=0\n";
    o << "cursor_offset_menu_y=0\n";
    o << "cursor_offset_panel_x=0\n";
    o << "cursor_offset_panel_y=0\n";
    o << "cursor_offset_drag_x=0\n";
    o << "cursor_offset_drag_y=0\n";
    o << "# EXPERIMENTAL window tilt (degrees). UEVR's public mod values\n";
    o << "# have no guaranteed slate-pitch entry; candidate names are tried\n";
    o << "# and silently ignored by nightlies that lack them. Generic\n";
    o << "# passthrough: uevr_mod=<ModName>,<value> (REPEATABLE) drives ANY\n";
    o << "# mod value you find in the profile's config.txt.\n";
    o << "drag_overlay_pitch=0\n";
    o << "ui_panel_pitch=0\n";
    o << "# drag_overlay_anchor: gaze = window at your view direction,\n";
    o << "# laser = window appears along the CONTROLLER aim of the drag\n";
    o << "# start - it opens right where you are dragging in the world.\n";
    o << "drag_overlay_anchor=gaze\n";
    o << "# world_hide_hud=1 (WORLD HIT-BOX FIX): widgets moved by Widget-\n";
    o << "# Tetris keep their screen hit-boxes even while invisible - a\n";
    o << "# world click could hit the invisible build bar (road tool!).\n";
    o << "# While the panel is closed they are collapsed (= no hit tests)\n";
    o << "# and restored exactly when the panel opens.\n";
    o << "world_hide_hud=1\n";
    o << "# SLATE ALIGNMENT - two selectable versions (pick ONE pair):\n";
    o << "#   slate_align=upright : UEVR 'UI auto adjust' OFF. The quad\n";
    o << "#     stands upright in the recenter frame (looks tilted when\n";
    o << "#     you gaze down at the map) - the classic, pixel-accurate\n";
    o << "#     original mapping.\n";
    o << "#   slate_align=view    : UEVR 'UI auto adjust' ON. The quad\n";
    o << "#     tilts to face your view (looks straight) - the cursor\n";
    o << "#     mapping billboards along and stays on the beam.\n";
    o << "# Applies to EVERY window (menu, panel, drag overlay).\n";
    o << "# slate_pitch adds a fixed extra tilt in degrees on top.\n";
    o << "slate_align=upright\n";
    o << "slate_pitch=0\n";
    o << "# hud_mode=1: 'the pure UI in front of your view' - classic\n";
    o << "# UEVR slate with UI_FollowView (only the widgets float, the\n";
    o << "# rest is transparent), the laser drives the ENGINE cursor and\n";
    o << "# clicks are delivered as window messages: the Windows mouse is\n";
    o << "# never touched. R3 still toggles slate/world. Overrides:\n";
    o << "# ui_hand=0, cursor_windows=0, click_postmessage=1.\n";
    o << "hud_mode=0\n";
    o << "# edge_scroll=1: classic RTS edge scrolling - in world mode the\n";
    o << "# cursor near a screen edge holds the matching pan key (the\n";
    o << "# lstick bindings). edge_margin = edge zone (0.02 = 2%%).\n";
    o << "edge_scroll=0\n";
    o << "edge_margin=0.02\n";
    o << "# uevr_mod=UI_Distance,1.2\n";
    o << "# drag_overlay_map: quad = cursor sits EXACTLY under the laser on\n";
    o << "# the overlay (laser x quad intersection, recommended),\n";
    o << "# world = keep the world projection (old behavior)\n";
    o << "drag_overlay_map=quad\n";
    o << "# widget_tint=<Property>,r,g,b,a  (0..1, REPEATABLE) - recolors a\n";
    o << "# widget via SetColorAndOpacity/SetBrushColor. Use it to tint the\n";
    o << "# game's selection rectangle: trigger 'hud_list' WHILE dragging,\n";
    o << "# find the rectangle's property (something like 'selection...'),\n";
    o << "# then e.g.: widget_tint=selectionBox,0.2,1.0,0.4,0.8\n";
    o << "#\n";
    o << "# ================================================================\n";
    o << "# EXPERIMENTAL (untested territory - here be dragons)\n";
    o << "# Everything below can misbehave per game. Off by default.\n";
    o << "# ================================================================\n";
    o << "# ui_only=1: mode for FIRST/THIRD person games - the plugin acts\n";
    o << "# as a pure UI mouse on the classic UEVR slate: no world\n";
    o << "# projection, no decoupled pitch, no popup watch, no panel\n";
    o << "# gymnastics. Laser -> slate cursor, buttons -> bindings. Done.\n";
    o << "ui_only=0\n";
    o << "# UI-ACCESS BUTTON (FPS/3rd person): press once -> the game's UI\n";
    o << "# key is tapped (menu/inventory) and, if ui_access_pause=1, the\n";
    o << "# pause key too. Press again -> closes + unpauses. 'none' = off.\n";
    o << "ui_access_button=none\n";
    o << "ui_access_key=ESC\n";
    o << "ui_access_pause=1\n";
    o << "ui_access_pause_key=SPACE\n";
    o << "#\n";
    o << "# safe_mode=1: crash isolation - disables EVERY subsystem that\n";
    o << "# touches game objects (popup watch, Widget-Tetris, widget fix,\n";
    o << "# overlay hiding, cvars) in one switch. If a crash disappears\n";
    o << "# with safe_mode=1, report which feature brings it back.\n";
    o << "safe_mode=0\n";
    o << "#\n";
    o << "# widget_space_fix=1: screen-space WidgetComponents (floating\n";
    o << "# resource icons etc.) render into ONE eye only in UEVR. This\n";
    o << "# scans every 5 s and flips them to World space: both eyes,\n";
    o << "# correct depth. widget_space_filter limits it to components\n";
    o << "# whose name/class contains the substring (safer than 'all').\n";
    o << "widget_space_fix=0\n";
    o << "widget_space_filter=\n";
    o << "#\n";
    o << "# cvar=<console command>  (REPEATABLE) - executes ANY Unreal\n";
    o << "# console command/cvar via reflection once the world is loaded.\n";
    o << "# cvar=r.ScreenPercentage 90\n";
    o << "# cvar=r.MotionBlurQuality 0\n";
    o << "# cvar=t.MaxFPS 90\n";
    o << "#\n";
    o << "# --- Quick-Action Wheel (blind radial menu) ---\n";
    o << "# wheel=1: HOLD wheel_button and flick the right stick into one of\n";
    o << "# 8 directions - a haptic tick marks each sector. RELEASE the\n";
    o << "# button -> the action of the current sector fires.\n";
    o << "# Sectors: wheel_1 = up, then clockwise (2=NE, 3=E, 4=SE, 5=S,\n";
    o << "# 6=SW, 7=W, 8=NW). Values: same as bindings.\n";
    o << "wheel=0\n";
    o << "wheel_button=l3\n";
    o << "wheel_1=none\n";
    o << "wheel_2=none\n";
    o << "wheel_3=none\n";
    o << "wheel_4=none\n";
    o << "wheel_5=none\n";
    o << "wheel_6=none\n";
    o << "wheel_7=none\n";
    o << "wheel_8=none\n";
    o << "# left_handed: 1 = laser/cursor on the LEFT controller\n";
    o << "left_handed=0\n";
    o << "# ui_restore: briefly set to 1 + save = restore UEVR's original\n";
    o << "# slate placement (set back to 0 afterwards)\n";
    o << "ui_restore=0\n";
    o << "#\n";
    o << "# --- Main UI panel ---\n";
    o << "# ui_hand=1: the game UI becomes a floating panel. Press the toggle\n";
    o << "# button -> panel appears where you look (gaze mode) and stays\n";
    o << "# world-fixed. Press again -> panel parks, laser works in the world.\n";
    o << "ui_hand=1\n";
    o << "# ui_auto_show: 1 = panel opens automatically after a left click in\n";
    o << "# the world (click a building -> info panel instantly visible)\n";
    o << "ui_auto_show=0\n";
    o << "# --- Click zones: click a building -> panel closes ---\n";
    o << "# ui_click_close=1: a left click inside a ui_click_zone closes the\n";
    o << "# panel automatically -> laser instantly back in the world to place.\n";
    o << "# ui_click_zone=x1,y1,x2,y2 (normalized: 0,0=top left, 1,1=bottom\n";
    o << "# right; REPEATABLE). Place zones only over BUILD clicks: the road\n";
    o << "# button and the building selection cards - NOT the tab buttons!\n";
    o << "# HOW TO MEASURE (important, because hud_move shifts positions):\n";
    o << "# set ui_click_log=1 + save -> in-game, click the road button and\n";
    o << "# the building cards -> the UEVR log shows 'Panel-Klick bei\n";
    o << "# x=0.412 y=0.573' -> define zones with some margin around those\n";
    o << "# values, set ui_click_log back to 0. All live via hot-reload!\n";
    o << "ui_click_close=1\n";
    o << "ui_click_log=0\n";
    o << "# Example zones (adapt to YOUR hud_move layout!):\n";
    o << "# ui_click_zone=0.30,0.50,0.36,0.58   <- road button\n";
    o << "# ui_click_zone=0.15,0.15,0.85,0.48   <- building selection cards\n";
    o << "ui_click_close_y=0.80\n";
    o << "ui_click_close_delay=0.25\n";
    o << "#\n";
    o << "# --- Popup watch: the game drives the panel ---\n";
    o << "# ui_popup_watch=1: the plugin observes the game's own UI. When the\n";
    o << "# game opens a window (building/event), the panel opens automatically\n";
    o << "# - and with ui_popup_close=1 it closes again when ALL windows are\n";
    o << "# closed. (Preset tuned for Manor Lords.)\n";
    o << "ui_popup_watch=1\n";
    o << "ui_popup_close=1\n";
    o << "popup_mainui_class=WidgetBlueprintGeneratedClass /Game/UI/HUD/MainUICPP.MainUICPP_C\n";
    o << "popup_containers=inventory_canvas,DynamicBigPanels\n";
    o << "# popup_pause: 1 = the game auto-pauses while a window is open\n";
    o << "popup_pause=1\n";
    o << "popup_pause_key=SPACE\n";
    o << "# popup_x_closes: 1 = the panel toggle button also closes the\n";
    o << "# game's window (otherwise it stays open invisibly and blocks the\n";
    o << "# next auto-open)\n";
    o << "popup_x_closes=1\n";
    o << "popup_close_key=ESC\n";
    o << "# --- Solo window: show ONLY the game's window on the panel ---\n";
    o << "# popup_solo: 1 = while a game window is open, the rest of the HUD\n";
    o << "# is hidden. Original visibility is restored exactly on close.\n";
    o << "# popup_solo_enforce: re-hide stubborn widgets every 0.3 s (the\n";
    o << "# game re-shows some of them, e.g. the build bar).\n";
    o << "# popup_solo_move: additionally shove stubborn widgets 9999 px\n";
    o << "# off-screen (SetVisibility gets reset by the game, the render\n";
    o << "# translation sticks). Restored to the hud_move position on close.\n";
    o << "popup_solo=0\n";
    o << "popup_solo_enforce=1\n";
    o << "popup_solo_move=1\n";
    o << "popup_hide=top_and_side_bars,playerLord,main_tabs_HB,TimeControls_HB,DateTimeHB\n";
    o << "popup_solo_hide=top_and_side_bars,C_Gameplay\n";
    o << "ui_pause=1\n";
    o << "ui_pause_key=SPACE\n";
    o << "# popup_offset_x/y: move the game's window inside the panel (px),\n";
    o << "# e.g. x=-600 pulls the right-docked building window to the center.\n";
    o << "popup_offset_x=0\n";
    o << "popup_offset_y=0\n";
    o << "# popup_vec2_double: 1 = UE5 (double vectors), 0 = UE4\n";
    o << "popup_vec2_double=1\n";
    o << "#\n";
    o << "# --- HAND-TETRIS (v33): rearrange the HUD live with the laser ---\n";
    o << "# tetris=1 + panel OPEN: d-pad left/right selects a widget (haptic\n";
    o << "# tick, selection is tinted yellow), HOLD the click finger = the\n";
    o << "# widget follows the laser, release = the position is written to\n";
    o << "# this file as a hud_move line automatically. Clicks/chord/d-pad\n";
    o << "# bindings are suspended while tetris is active. Widget list =\n";
    o << "# all hud_move + popup_hide names; override: tetris_widgets=a,b,c\n";
    o << "tetris=0\n";
    o << "tetris_tint=1\n";
    o << "#\n";
    o << "# --- HUD layout ('Tetris' for the gaze panel) ---\n";
    o << "# hud_move=<Property>,<dx>,<dy>   pixel offset (repeatable; live)\n";
    o << "# hud_scale=<Property>,<sx>,<sy>  scale (repeatable; live)\n";
    o << "# hud_move_enforce=1: re-apply offsets/scales every 0.3 s\n";
    o << "# hud_list: briefly set to 1 + save -> the plugin dumps EVERY\n";
    o << "#   widget property of the main UI to the UEVR log ONCE (name,\n";
    o << "#   class, visibility). Then set it back to 0.\n";
    o << "hud_list=0\n";
    o << "hud_move_enforce=1\n";
    o << "ui_hide_hud=0\n";
    o << "hud_container=top_and_side_bars\n";
    o << "#\n";
    o << "# ui_hand_mode: gaze = panel opens where you look (also with popup\n";
    o << "#   watch!) and then stays world-fixed. hand = upright panel at the\n";
    o << "#   gesture hand. view = permanently follows your gaze.\n";
    o << "ui_hand_mode=gaze\n";
    o << "ui_hand_size=0.45\n";
    o << "ui_hand_lift=0.12\n";
    o << "# Panel view angle via placement: side = lateral offset from body\n";
    o << "# center (Y-axis angle), forward = offset toward you.\n";
    o << "ui_hand_side=0.10\n";
    o << "ui_hand_forward=0.05\n";
    o << "# ui_hand_toggle: what opens/closes the panel.\n";
    o << "#   x/y/a/b/back/l3 = button (toggle; its normal binding is then\n";
    o << "#   inactive) or gesture = wrist rotation. Default: x\n";
    o << "ui_hand_toggle=x\n";
    o << "# (only relevant with ui_hand_toggle=gesture:)\n";
    o << "# ui_gesture: outward = rotate the wrist AWAY from you (default),\n";
    o << "#             inward = rotate toward your face (like a wristwatch)\n";
    o << "ui_gesture=outward\n";
    o << "# Gesture hysteresis: open above _on, close below _off,\n";
    o << "# _dwell = minimum seconds between state changes.\n";
    o << "ui_hand_on=0.68\n";
    o << "ui_hand_off=0.40\n";
    o << "ui_hand_dwell=0.30\n";
    o << "# gaze and view: distance in front of your face (+ height for view)\n";
    o << "ui_view_dist=0.50\n";
    o << "ui_view_y=-0.35\n";
    o << "#\n";
    o << "# --- Default bindings ---\n";
    o << "# NOTE: trigger/grip arrive on different XInput slots depending on\n";
    o << "# the UEVR build (the physical trigger often fires 'grip_r'). If\n";
    o << "# yours feel swapped: just swap the values.\n";
    o << "bind_grip_r=lmb\n";
    o << "bind_trigger_r=rmb\n";
    o << "bind_grip_l=mmb\n";
    o << "bind_trigger_l=key:SHIFT\n";
    o << "bind_a=key:SPACE\n";
    o << "bind_b=key:ESC\n";
    o << "bind_x=none\n";
    o << "bind_y=none\n";
    o << "bind_dpad_up=none\n";
    o << "bind_dpad_down=none\n";
    o << "bind_dpad_left=none\n";
    o << "bind_dpad_right=none\n";
    o << "bind_back=key:F10\n";
    o << "bind_l3=none\n";
    o << "bind_lstick_up=key:W\n";
    o << "bind_lstick_down=key:S\n";
    o << "bind_lstick_left=key:A\n";
    o << "bind_lstick_right=key:D\n";
    o << "bind_rstick_left=key:F\n";
    o << "bind_rstick_right=key:G\n";
    o << "\n";
    o << "[controller:quest]\n";
    o << "deadzone=8000\n";
    o << "trigger_threshold=30\n";
    o << "\n";
    o << "[controller:index]\n";
    o << "deadzone=8000\n";
    o << "trigger_threshold=60\n";
    o << "\n";
    o << "[controller:pimax]\n";
    o << "deadzone=9000\n";
    o << "trigger_threshold=60\n";
    o << "\n";
    o << "[controller:vive]\n";
    o << "deadzone=12000\n";
    o << "trigger_threshold=30\n";
    o << "\n";
    o << "[controller:wmr]\n";
    o << "deadzone=9000\n";
    o << "trigger_threshold=30\n";
    o << "\n";
    o << "# ================================================================\n";
    o << "# MANOR LORDS (UE5)\n";
    o << "# ================================================================\n";
    o << "[game:ManorLords-Win64-Shipping]\n";
    o << "bind_grip_r=lmb\n";
    o << "bind_trigger_r=rmb\n";
    o << "bind_grip_l=mmb\n";
    o << "bind_trigger_l=key:SHIFT\n";
    o << "bind_a=key:SPACE\n";
    o << "bind_b=key:ESC\n";
    o << "bind_x=key:B\n";
    o << "bind_y=key:M\n";
    o << "bind_dpad_up=key:1\n";
    o << "bind_dpad_down=key:2\n";
    o << "bind_dpad_left=key:Q\n";
    o << "bind_dpad_right=key:E\n";
    o << "# Chord: left grip + right trigger = drag the selection rectangle\n";
    o << "chord=1\n";
    o << "chord_trigger_r=lmb\n";
    o << "chord_grip=tap\n";
    o << "# If zoom stays silent with sendinput: try scroll_mode=postmessage\n";
    o << "scroll_mode=sendinput\n";
    o << "# --- HUD layout preset (1920x1080, in-game UI scale 1.3) ---\n";
    o << "# Widget names confirmed via hud_list dump:\n";
    o << "#   main_tabs_HB  = build bar at the bottom\n";
    o << "#   DateTimeHB    = date + season (season_icon, date_Month,\n";
    o << "#                   img_monthProgress all live inside it)\n";
    o << "#   TopCluster_VB = info/resource bar, playerLord = player portrait,\n";
    o << "#   TimeControls_HB = pause/speed, top_and_side_bars = whole HUD\n";
    o << "hud_move=TopCluster_VB,0,380\n";
    o << "hud_move=main_tabs_HB,0,-430\n";
    o << "hud_move=TimeControls_HB,-680,-620\n";
    o << "hud_move=playerLord,-420,360\n";
    o << "hud_move=DateTimeHB,-500,-600\n";
    o << "# the remaining known widgets, neutral (0,0) - slide via GUI:\n";
    o << "hud_move=Buildings_HB,0,0\n";
    o << "hud_move=building_categories_overlay,0,0\n";
    o << "hud_move=ArmyWindow_HB,0,0\n";
    o << "hud_move=unitCardUniformGrid,0,0\n";
    o << "hud_move=hiredMercenaryPanel,0,0\n";
    o << "# Solo window: all 5 persistent widgets (with the REAL names)\n";
    o << "popup_hide=top_and_side_bars,playerLord,main_tabs_HB,TimeControls_HB,DateTimeHB\n";
    o << "# Hover feedback: Manor Lords shows a tooltip when hovering\n";
    o << "# selectable things -> whiteTooltipBorder is the perfect detector\n";
    o << "hover_widget=whiteTooltipBorder\n";
    o << "# --- BUILDING SELECTION + UNITS (names from the hud_list dump) ---\n";
    o << "#   building_categories_overlay = category tabs of build selection\n";
    o << "#   Buildings_HB                = row of building cards\n";
    o << "#   ArmyWindow_HB               = units/army window\n";
    o << "#   unitCardUniformGrid         = unit card grid\n";
    o << "#   hiredMercenaryPanel         = mercenary panel\n";
    o << "# Examples (uncomment + adapt):\n";
    o << "# hud_move=Buildings_HB,0,-200\n";
    o << "# hud_scale=Buildings_HB,0.9,0.9\n";
    o << "# hud_scale=main_tabs_HB,0.85,0.85\n";
    o << "# --- Click zones: MEASURE with ui_click_log=1, then enter here.\n";
    o << "# ui_click_zone=0.30,0.50,0.36,0.58\n";
    o << "# ui_click_zone=0.15,0.15,0.85,0.48\n";
    o << "# --- Quick-Action Wheel preset (uncomment to enable) ---\n";
    o << "# wheel=1\n";
    o << "# wheel_button=l3\n";
    o << "# wheel_1=key:SPACE     # up:    pause\n";
    o << "# wheel_3=key:B         # east:  build menu\n";
    o << "# wheel_5=key:M         # south: map\n";
    o << "# wheel_7=key:ESC       # west:  escape\n";
    o << "\n";
    o << "# ================================================================\n";
    o << "# FROSTPUNK 2 (UE5, exe confirmed from log)\n";
    o << "# UI classes per log: BP_MainGameInstance_C with WBP_KBM_* widgets\n";
    o << "# under /Game/UI/ - popup watch stays OFF until the containers are\n";
    o << "# mapped. IMPORTANT: delete any leftover ml_ui_probe.lua from the\n";
    o << "# FP2 profile (it searched for the Manor Lords class in vain)!\n";
    o << "# ================================================================\n";
    o << "[game:Frostpunk2-Win64-Shipping]\n";
    o << "ui_popup_watch=0\n";
    o << "ui_click_close=0\n";
    o << "popup_vec2_double=1\n";
    o << "bind_grip_r=lmb\n";
    o << "bind_trigger_r=rmb\n";
    o << "bind_grip_l=mmb\n";
    o << "bind_trigger_l=key:SHIFT\n";
    o << "bind_a=key:SPACE\n";
    o << "bind_b=key:ESC\n";
    o << "bind_x=key:TAB\n";
    o << "bind_y=key:F\n";
    o << "bind_dpad_up=key:1\n";
    o << "bind_dpad_down=key:2\n";
    o << "bind_dpad_left=key:Q\n";
    o << "bind_dpad_right=key:E\n";
    o << "bind_lstick_up=key:W\n";
    o << "bind_lstick_down=key:S\n";
    o << "bind_lstick_left=key:A\n";
    o << "bind_lstick_right=key:D\n";
    o << "\n";
    o << "# ================================================================\n";
    o << "# HOMEWORLD 3\n";
    o << "# Verify the exe name: if the game starts and no matching section\n";
    o << "# exists, the plugin auto-creates [game:<correct EXE>] - copy these\n";
    o << "# values there.\n";
    o << "# ================================================================\n";
    o << "[game:Homeworld3-Win64-Shipping]\n";
    o << "ui_popup_watch=0\n";
    o << "ui_click_close=0\n";
    o << "# HW3: full 3D camera -> world_flat off, use full rotation\n";
    o << "world_flat=0\n";
    o << "bind_grip_r=lmb\n";
    o << "bind_trigger_r=rmb\n";
    o << "bind_grip_l=mmb\n";
    o << "bind_trigger_l=key:SHIFT\n";
    o << "bind_a=key:SPACE\n";
    o << "bind_b=key:ESC\n";
    o << "bind_dpad_up=key:1\n";
    o << "bind_dpad_down=key:2\n";
    o << "bind_dpad_left=key:Q\n";
    o << "bind_dpad_right=key:E\n";
    o << "\n";
    o << "# ================================================================\n";
    o << "# TEMPEST RISING (UE5)\n";
    o << "# ================================================================\n";
    o << "[game:TempestRising-Win64-Shipping]\n";
    o << "ui_popup_watch=0\n";
    o << "ui_click_close=0\n";
    o << "popup_vec2_double=1\n";
    o << "bind_grip_r=lmb\n";
    o << "bind_trigger_r=rmb\n";
    o << "bind_grip_l=mmb\n";
    o << "bind_trigger_l=key:SHIFT\n";
    o << "bind_a=key:SPACE\n";
    o << "bind_b=key:ESC\n";
    o << "# Control groups on the D-pad\n";
    o << "bind_dpad_up=key:1\n";
    o << "bind_dpad_down=key:2\n";
    o << "bind_dpad_left=key:3\n";
    o << "bind_dpad_right=key:4\n";
    o << "\n";
    o << "[game:Stormgate-Win64-Shipping]\n";
    o << "bind_a=key:SPACE\n";
    o << "bind_b=key:ESC\n";
    o.close();
}
