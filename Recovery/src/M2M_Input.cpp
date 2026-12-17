// ============================================================================
// M2M_Input.cpp  -  v31 "Chord"  -  EINGABE & AUSGABE
// Bindings + Parser, Engine-Reflection/Projektion, Cursor-/Maus-/Tasten-
// Ausgabe, Spielfenster-Suche, Self-Turn-Mathe, Panel-Neuplatzierung,
// Konsolen-Kommandos (cvars) und die GUI-API-Zeile.
// Gehoert zu: Motion2Mouse.h, Motion2Mouse.cpp, M2M_Widgets.cpp, M2M_Config.cpp
// ============================================================================

#include "pch.h"
#include "Motion2Mouse.h"

// ------------------------------------------------------------------
// BINDINGS
// ------------------------------------------------------------------
void Motion2Mouse::set_default_bindings() {
    m_bind_grip_r = { BindType::MouseLeft,   0, false };
    m_bind_trigger_r = { BindType::MouseRight,  0, false };
    m_bind_grip_l = { BindType::MouseMiddle, 0, false };
    m_bind_trigger_l = { BindType::Key, 0x10, false };      // SHIFT
    m_bind_a = { BindType::Key, 0x20, false };      // SPACE
    m_bind_b = { BindType::Key, 0x1B, false };      // ESC
    m_bind_x = { BindType::Key, 'B',  false };
    m_bind_y = { BindType::Key, 'M',  false };
    m_bind_dpad_up = { BindType::Key, '1',  false };
    m_bind_dpad_down = { BindType::Key, '2',  false };
    m_bind_dpad_left = { BindType::Key, 'Q',  false };
    m_bind_dpad_right = { BindType::Key, 'E',  false };
    m_bind_back = { BindType::Key, VK_F10, false };
    m_bind_l3 = { BindType::None, 0, false };
    m_bind_lstick_up = { BindType::Key, 'W', false };
    m_bind_lstick_down = { BindType::Key, 'S', false };
    m_bind_lstick_left = { BindType::Key, 'A', false };
    m_bind_lstick_right = { BindType::Key, 'D', false };
    m_bind_rstick_left = { BindType::Key, 'F', false };
    m_bind_rstick_right = { BindType::Key, 'G', false };
    // v31: Chord-Aktion (linker Grip + rechter Trigger) = LMB halten
    m_bind_chord = { BindType::MouseLeft, 0, false };
}

// Execute a wheel action once (tap semantics)
void Motion2Mouse::exec_binding_tap(const Binding& b) {
    switch (b.type) {
    case BindType::Key:         tap_key(b.vk); return;
    case BindType::MouseLeftClick:
    case BindType::MouseLeft:   send_mouse_button(MouseBtn::Left, true);   send_mouse_button(MouseBtn::Left, false);   return;
    case BindType::MouseRight:  send_mouse_button(MouseBtn::Right, true);  send_mouse_button(MouseBtn::Right, false);  return;
    case BindType::MouseMiddle: send_mouse_button(MouseBtn::Middle, true); send_mouse_button(MouseBtn::Middle, false); return;
    default: return;
    }
}

WORD Motion2Mouse::parse_ui_toggle(std::string v) {
    v = to_lower(v);
    if (v.rfind("gesture", 0) == 0) return 0;
    if (v.rfind("a", 0) == 0 && v.size() == 1) return 0x1000;
    if (v.rfind("b", 0) == 0 && v.size() == 1) return 0x2000;
    if (v.rfind("x", 0) == 0) return 0x4000;
    if (v.rfind("y", 0) == 0) return 0x8000;
    if (v.rfind("back", 0) == 0) return 0x0020;
    if (v.rfind("l3", 0) == 0) return 0x0040;
    return 0x4000;
}

void Motion2Mouse::apply_binding(Binding& b, bool pressed) {
    if (!m_ext_bindings) pressed = false;
    if (pressed == b.held) return;
    b.held = pressed;
    switch (b.type) {
    case BindType::None:        return;
    case BindType::Key:         send_key(b.vk, pressed); return;
    case BindType::MouseLeft:   send_mouse_button(MouseBtn::Left, pressed); return;
    case BindType::MouseRight:  send_mouse_button(MouseBtn::Right, pressed); return;
    case BindType::MouseMiddle: send_mouse_button(MouseBtn::Middle, pressed); return;
    case BindType::MouseLeftClick:
        // Nur-Klick: beim LOSLASSEN einen kompletten Klick senden -
        // haelt nie, kann also nie ziehen oder box-selecten.
        if (!pressed) {
            send_mouse_button(MouseBtn::Left, true);
            send_mouse_button(MouseBtn::Left, false);
        }
        return;
    }
}

WORD Motion2Mouse::vk_from_name(std::string n) {
    std::transform(n.begin(), n.end(), n.begin(), ::toupper);

    if (n.size() == 1 && ((n[0] >= 'A' && n[0] <= 'Z') || (n[0] >= '0' && n[0] <= '9'))) {
        return (WORD)n[0];
    }
    if (n.rfind("0X", 0) == 0) {
        try { return (WORD)std::stoi(n.substr(2), nullptr, 16); }
        catch (...) { return 0; }
    }
    if (n.size() >= 2 && n[0] == 'F') {
        try {
            int f = std::stoi(n.substr(1));
            if (f >= 1 && f <= 12) return (WORD)(VK_F1 + f - 1);
        }
        catch (...) {}
    }
    if (n == "SPACE")                 return VK_SPACE;
    if (n == "ESC" || n == "ESCAPE")  return VK_ESCAPE;
    if (n == "ENTER" || n == "RETURN")return VK_RETURN;
    if (n == "TAB")                   return VK_TAB;
    if (n == "SHIFT" || n == "LSHIFT")return VK_SHIFT;
    if (n == "CTRL" || n == "LCTRL")  return VK_CONTROL;
    if (n == "ALT")                   return VK_MENU;
    if (n == "UP")                    return VK_UP;
    if (n == "DOWN")                  return VK_DOWN;
    if (n == "LEFT")                  return VK_LEFT;
    if (n == "RIGHT")                 return VK_RIGHT;
    if (n == "PGUP" || n == "PAGEUP") return VK_PRIOR;
    if (n == "PGDOWN" || n == "PAGEDOWN") return VK_NEXT;
    if (n == "HOME")                  return VK_HOME;
    if (n == "END")                   return VK_END;
    if (n == "INS" || n == "INSERT")  return VK_INSERT;
    if (n == "DEL" || n == "DELETE")  return VK_DELETE;
    if (n == "BACKSPACE")             return VK_BACK;
    if (n == "PLUS")                  return VK_OEM_PLUS;
    if (n == "MINUS")                 return VK_OEM_MINUS;
    if (n == "COMMA")                 return VK_OEM_COMMA;
    if (n == "PERIOD")                return VK_OEM_PERIOD;
    return 0;
}

Motion2Mouse::Binding Motion2Mouse::parse_binding(std::string v) {
    Binding b{};
    std::transform(v.begin(), v.end(), v.begin(), ::tolower);

    if (v == "none" || v.empty()) { b.type = BindType::None; return b; }
    if (v == "lmbclick" || v == "click:lmb") { b.type = BindType::MouseLeftClick; return b; }
    if (v == "lmb" || v == "mouse:left") { b.type = BindType::MouseLeft; return b; }
    if (v == "rmb" || v == "mouse:right") { b.type = BindType::MouseRight; return b; }
    if (v == "mmb" || v == "mouse:middle") { b.type = BindType::MouseMiddle; return b; }

    if (v.rfind("key:", 0) == 0) {
        WORD vk = vk_from_name(v.substr(4));
        if (vk != 0) { b.type = BindType::Key; b.vk = vk; return b; }
    }
    b.type = BindType::None;
    return b;
}

// ------------------------------------------------------------------
// ENGINE-REFLECTION (SetMouseLocation + Projektion)
// ------------------------------------------------------------------
bool Motion2Mouse::resolve_reflection(API::UObject* pc, API::UObject* pcm) {
    if (m_refl_ready) return true;
    if (m_refl_failed) return false;

    auto pc_class = pc->get_class();
    auto pcm_class = pcm->get_class();
    if (pc_class == nullptr || pcm_class == nullptr) { m_refl_failed = true; return false; }

    auto fn_proj = pc_class->find_function(L"ProjectWorldLocationToScreen");
    auto fn_loc = pcm_class->find_function(L"GetCameraLocation");
    auto fn_rot = pcm_class->find_function(L"GetCameraRotation");
    if (fn_proj == nullptr || fn_loc == nullptr || fn_rot == nullptr) { m_refl_failed = true; return false; }

    auto p_world = fn_proj->find_property(L"WorldLocation");
    auto p_screen = fn_proj->find_property(L"ScreenLocation");
    auto p_ret = fn_proj->find_property(L"ReturnValue");
    auto p_locret = fn_loc->find_property(L"ReturnValue");
    auto p_rotret = fn_rot->find_property(L"ReturnValue");
    if (!p_world || !p_screen || !p_ret || !p_locret || !p_rotret) { m_refl_failed = true; return false; }

    m_off_world = p_world->get_offset();
    m_off_screen = p_screen->get_offset();
    m_off_projret = p_ret->get_offset();
    m_off_locret = p_locret->get_offset();
    m_off_rotret = p_rotret->get_offset();

    auto p_rel = fn_proj->find_property(L"bPlayerViewportRelative");
    m_off_rel = (p_rel != nullptr) ? p_rel->get_offset() : -1;

    m_is_double = (m_off_screen - m_off_world) >= 24;

    auto fn_sml = pc_class->find_function(L"SetMouseLocation");
    if (fn_sml != nullptr) {
        auto p_x = fn_sml->find_property(L"X");
        auto p_y = fn_sml->find_property(L"Y");
        if (p_x != nullptr && p_y != nullptr) {
            m_off_sml_x = p_x->get_offset();
            m_off_sml_y = p_y->get_offset();
            m_has_set_mouse_location = true;
        }
    }

    m_refl_ready = true;
    return true;
}

void Motion2Mouse::read_vec3(const uint8_t* buf, int off, double out[3]) const {
    if (m_is_double) {
        double v[3]; std::memcpy(v, buf + off, sizeof(v));
        out[0] = v[0]; out[1] = v[1]; out[2] = v[2];
    }
    else {
        float v[3]; std::memcpy(v, buf + off, sizeof(v));
        out[0] = v[0]; out[1] = v[1]; out[2] = v[2];
    }
}

void Motion2Mouse::write_vec3(uint8_t* buf, int off, const double in[3]) const {
    if (m_is_double) {
        double v[3] = { in[0], in[1], in[2] };
        std::memcpy(buf + off, v, sizeof(v));
    }
    else {
        float v[3] = { (float)in[0], (float)in[1], (float)in[2] };
        std::memcpy(buf + off, v, sizeof(v));
    }
}

bool Motion2Mouse::engine_project(float r, float u, float f, float& out_nx, float& out_ny) {
    auto pc = API::get()->get_player_controller(0);
    if (pc == nullptr) return false;

    auto pcm = pc->get_property<API::UObject*>(L"PlayerCameraManager");
    if (pcm == nullptr) return false;

    if (!resolve_reflection(pc, pcm)) return false;

    std::array<uint8_t, 256> buf{};

    buf.fill(0);
    pcm->call_function(L"GetCameraLocation", buf.data());
    double cam_loc[3];
    read_vec3(buf.data(), m_off_locret, cam_loc);

    buf.fill(0);
    pcm->call_function(L"GetCameraRotation", buf.data());
    double rot[3];
    read_vec3(buf.data(), m_off_rotret, rot);

    const double d2r = 0.017453292519943295;
    const double cY = std::cos(rot[1] * d2r), sY = std::sin(rot[1] * d2r);

    double fwd_w[3], right_w[3], up_w[3];

    if (m_world_flat) {
        fwd_w[0] = cY;  fwd_w[1] = sY;  fwd_w[2] = 0.0;
        right_w[0] = -sY; right_w[1] = cY; right_w[2] = 0.0;
        up_w[0] = 0.0;  up_w[1] = 0.0;  up_w[2] = 1.0;
    }
    else {
        const double cP = std::cos(rot[0] * d2r), sP = std::sin(rot[0] * d2r);
        const double cR = std::cos(rot[2] * d2r), sR = std::sin(rot[2] * d2r);

        fwd_w[0] = cP * cY;                fwd_w[1] = cP * sY;                fwd_w[2] = sP;
        right_w[0] = sR * sP * cY - cR * sY; right_w[1] = sR * sP * sY + cR * cY; right_w[2] = -sR * cP;
        up_w[0] = -(cR * sP * cY + sR * sY); up_w[1] = cY * sR - cR * sP * sY; up_w[2] = cR * cP;
    }

    double dir[3];
    for (int i = 0; i < 3; ++i) {
        dir[i] = (double)f * fwd_w[i] + (double)r * right_w[i] + (double)u * up_w[i];
    }

    const double FAR_DIST = 1000000.0;
    double far_pt[3] = {
        cam_loc[0] + dir[0] * FAR_DIST,
        cam_loc[1] + dir[1] * FAR_DIST,
        cam_loc[2] + dir[2] * FAR_DIST
    };

    buf.fill(0);
    write_vec3(buf.data(), m_off_world, far_pt);
    if (m_off_rel >= 0) buf[m_off_rel] = 0;
    pc->call_function(L"ProjectWorldLocationToScreen", buf.data());

    if (buf[m_off_projret] == 0) return false;

    double scr_x, scr_y;
    if (m_is_double) {
        double s[2]; std::memcpy(s, buf.data() + m_off_screen, sizeof(s));
        scr_x = s[0]; scr_y = s[1];
    }
    else {
        float s[2]; std::memcpy(s, buf.data() + m_off_screen, sizeof(s));
        scr_x = s[0]; scr_y = s[1];
    }

    HWND hwnd = get_game_window();
    RECT rc{};
    if (hwnd == nullptr || !GetClientRect(hwnd, &rc) || rc.right <= 0 || rc.bottom <= 0) return false;

    out_nx = (float)(scr_x / (double)rc.right);
    out_ny = (float)(scr_y / (double)rc.bottom);
    return true;
}

void Motion2Mouse::set_engine_mouse(int px, int py) {
    if (!m_has_set_mouse_location) return;
    if (px == m_last_engine_x && py == m_last_engine_y) return;

    auto pc = API::get()->get_player_controller(0);
    if (pc == nullptr) return;

    std::array<uint8_t, 64> buf{};
    std::memcpy(buf.data() + m_off_sml_x, &px, sizeof(int));
    std::memcpy(buf.data() + m_off_sml_y, &py, sizeof(int));
    pc->call_function(L"SetMouseLocation", buf.data());

    m_last_engine_x = px;
    m_last_engine_y = py;
}

// ------------------------------------------------------------------
// Spielfenster / Ausgabe
// ------------------------------------------------------------------
BOOL CALLBACK Motion2Mouse::enum_windows_proc(HWND hwnd, LPARAM lparam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == GetCurrentProcessId() && IsWindowVisible(hwnd) && GetWindow(hwnd, GW_OWNER) == nullptr) {
        *reinterpret_cast<HWND*>(lparam) = hwnd;
        return FALSE;
    }
    return TRUE;
}

HWND Motion2Mouse::get_game_window() {
    if (m_game_hwnd != nullptr && IsWindow(m_game_hwnd)) return m_game_hwnd;
    HWND found = nullptr;
    EnumWindows(enum_windows_proc, reinterpret_cast<LPARAM>(&found));
    m_game_hwnd = found;
    return m_game_hwnd;
}

float Motion2Mouse::get_game_aspect() {
    HWND hwnd = get_game_window();
    if (hwnd != nullptr) {
        RECT rc{};
        if (GetClientRect(hwnd, &rc) && rc.right > 0 && rc.bottom > 0) {
            return (float)rc.right / (float)rc.bottom;
        }
    }
    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);
    return (sh > 0) ? (float)sw / (float)sh : (16.0f / 9.0f);
}

void Motion2Mouse::output_cursor(float nx, float ny) {
    HWND hwnd = get_game_window();
    RECT rc{};
    int cw = GetSystemMetrics(SM_CXSCREEN);
    int ch = GetSystemMetrics(SM_CYSCREEN);
    int left = 0, top = 0;

    if (hwnd != nullptr && GetClientRect(hwnd, &rc) && rc.right > 0 && rc.bottom > 0) {
        POINT tl{ 0, 0 };
        ClientToScreen(hwnd, &tl);
        left = tl.x; top = tl.y;
        cw = rc.right; ch = rc.bottom;
    }

    const int client_x = static_cast<int>(nx * (cw - 1));
    const int client_y = static_cast<int>(ny * (ch - 1));

    if (client_x == m_last_client_x && client_y == m_last_client_y) return;
    m_last_client_x = client_x;
    m_last_client_y = client_y;

    if (m_cursor_engine) {
        set_engine_mouse(client_x, client_y);
    }

    if (m_cursor_windows && (!m_cursor_windows_panel_only || m_hand_ui_shown)) {
        const int target_x = left + client_x;
        const int target_y = top + client_y;

        const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
        const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        const int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        const int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        if (vw <= 1 || vh <= 1) return;

        INPUT input = {};
        input.type = INPUT_MOUSE;
        input.mi.dx = static_cast<LONG>((target_x - vx) * 65535LL / (vw - 1));
        input.mi.dy = static_cast<LONG>((target_y - vy) * 65535LL / (vh - 1));
        input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
        SendInput(1, &input, sizeof(INPUT));
    }

    if (m_click_postmessage && hwnd != nullptr) {
        PostMessageA(hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(client_x, client_y));
    }
}

void Motion2Mouse::send_mouse_button(MouseBtn btn, bool down) {
    if (m_click_postmessage) {
        HWND hwnd = get_game_window();
        if (hwnd != nullptr) {
            UINT msg = 0;
            WPARAM wp = 0;
            switch (btn) {
            case MouseBtn::Left:   msg = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; wp = down ? MK_LBUTTON : 0; break;
            case MouseBtn::Right:  msg = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; wp = down ? MK_RBUTTON : 0; break;
            case MouseBtn::Middle: msg = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; wp = down ? MK_MBUTTON : 0; break;
            }
            PostMessageA(hwnd, msg, wp, MAKELPARAM(m_last_client_x, m_last_client_y));
            return;
        }
    }

    DWORD flags = 0;
    switch (btn) {
    case MouseBtn::Left:   flags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;   break;
    case MouseBtn::Right:  flags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;  break;
    case MouseBtn::Middle: flags = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP; break;
    }
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flags;
    SendInput(1, &input, sizeof(INPUT));
}

void Motion2Mouse::send_key(WORD vk, bool down) {
    INPUT input = {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = vk;
    input.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &input, sizeof(INPUT));
}

// Offenes Panel (Gaze/Hand: statisch platziert) aus seiner gespeicherten
// Tracking-Space-Position in den AKTUELLEN Recenter-Rahmen umrechnen.
// Noetig nach jeder Self-Turn-Drehung und nach rotate_reset - die
// UI_X/Y/Distance-Offsets sind relativ zum Rahmen gespeichert; dreht
// sich der Rahmen, wuerde das Panel sonst "mitwandern" (v11-Bug).
void Motion2Mouse::replace_panel_static() {
    if (!m_hand_ui_shown) {
        if (m_hand_ui_parked) push_ui_mod_values(false, m_park_dist, m_park_size, m_park_x, m_park_y);
        return;
    }
    if (m_panel_mode == PanelMode::View) return; // FollowView regelt sich selbst

    auto vr = API::get()->param()->vr;
    UEVR_Quaternionf ro{};
    vr->get_rotation_offset(&ro);
    const UEVR_Quaternionf qr = q_conjugate(q_normalize(ro));
    const UEVR_Vector3f ar = q_rotate(qr, { 1.0f, 0.0f, 0.0f });
    const UEVR_Vector3f au = q_rotate(qr, { 0.0f, 1.0f, 0.0f });
    const UEVR_Vector3f az = q_rotate(qr, { 0.0f, 0.0f, 1.0f });

    UEVR_Vector3f so{};
    vr->get_standing_origin(&so);

    const UEVR_Vector3f d = v_sub(m_hand_center, so);
    push_ui_mod_values(false, -v_dot(d, az), m_ui_hand_size, v_dot(d, ar), v_dot(d, au));
}

// VR-Sicht (Recenter-Rahmen) um die Hochachse drehen.
// rotate_self_order=1 kippt die Quaternion-Multiplikationsreihenfolge -
// je nach UEVR-Version/Aim-Method wirkt der Rotation-Offset in die
// andere Richtung ("Drehung greift nicht" -> order umschalten!).
void Motion2Mouse::rotate_view_yaw(float degrees) {
    auto vr = API::get()->param()->vr;

    UEVR_Quaternionf ro{};
    vr->get_rotation_offset(&ro);

    const float h = degrees * 0.0174532925f * 0.5f;
    const UEVR_Quaternionf yaw{ std::cos(h), 0.0f, std::sin(h), 0.0f };

    UEVR_Quaternionf nro = m_rotate_self_order
        ? q_normalize(q_mul(ro, yaw))   // order=1: Offset zuerst
        : q_normalize(q_mul(yaw, ro));  // order=0: Yaw zuerst (Standard)
    vr->set_rotation_offset(&nro);

    if (m_rotate_self_pivot) {
        UEVR_Vector3f origin{};
        vr->get_standing_origin(&origin);
        UEVR_Vector3f hmd{};
        UEVR_Quaternionf hq{};
        vr->get_pose(0, &hmd, &hq);

        UEVR_Vector3f rel = v_sub(origin, hmd);
        rel = q_rotate(q_conjugate(yaw), rel);
        UEVR_Vector3f no = v_add(hmd, rel);
        vr->set_standing_origin(&no);
    }

    // v12: Panel bleibt stehen - Position in den neuen Rahmen umrechnen
    // (auch das geparkte Mini-Panel, sonst rueckt es langsam ins Bild)
    m_have_smooth = false;
    replace_panel_static();
}

// ------------------------------------------------------------------
// EXPERIMENTAL (v21): execute an Unreal console command / cvar via
// reflection: KismetSystemLibrary::ExecuteConsoleCommand. FString is
// passed as {data, num, max} pointing at our wide buffer.
// ------------------------------------------------------------------
bool Motion2Mouse::exec_console(const std::string& cmd) {
    if (m_cvar_refl_failed) return false;

    auto pc = API::get()->get_player_controller(0);
    if (pc == nullptr) return false;

    auto kis = API::get()->find_uobject<API::UClass>(L"Class /Script/Engine.KismetSystemLibrary");
    if (kis == nullptr) { m_cvar_refl_failed = true; return false; }
    auto cdo = kis->get_class_default_object();
    if (cdo == nullptr) { m_cvar_refl_failed = true; return false; }

    auto fn = kis->find_function(L"ExecuteConsoleCommand");
    if (fn == nullptr) { m_cvar_refl_failed = true; return false; }
    auto p_ctx = fn->find_property(L"WorldContextObject");
    auto p_cmd = fn->find_property(L"Command");
    auto p_ply = fn->find_property(L"SpecificPlayer");
    if (p_ctx == nullptr || p_cmd == nullptr) { m_cvar_refl_failed = true; return false; }

    const std::wstring w = widen(cmd);
    struct FStr { const wchar_t* data; int32_t num; int32_t max; };
    FStr s{ w.c_str(), (int32_t)w.size() + 1, (int32_t)w.size() + 1 };

    std::array<uint8_t, 128> buf{};
    std::memcpy(buf.data() + p_ctx->get_offset(), &pc, sizeof(pc));
    std::memcpy(buf.data() + p_cmd->get_offset(), &s, sizeof(s));
    if (p_ply != nullptr) std::memcpy(buf.data() + p_ply->get_offset(), &pc, sizeof(pc));

    cdo->call_function(L"ExecuteConsoleCommand", buf.data());
    return true;
}

// apply pending cvar= lines once the player controller exists
void Motion2Mouse::update_cvars() {
    if (!m_cvars_dirty || m_cvars.empty()) { m_cvars_dirty = false; return; }
    if (API::get()->get_player_controller(0) == nullptr) return;

    int ok = 0;
    for (const auto& c : m_cvars) {
        if (exec_console(c)) ++ok;
    }
    m_cvars_dirty = false;
    API::get()->log_info("[Motion2Mouse] Experimental cvars executed: %d/%zu", ok, m_cvars.size());
}

// GUI API line: k=v pairs like the Lua command file, plus tap= / exec=
void Motion2Mouse::run_api_line(const std::string& line) {
    const size_t eq = line.find('=');
    if (eq == std::string::npos) return;
    const std::string k = to_lower(line.substr(0, eq));
    const std::string v = line.substr(eq + 1);
    const std::string vl = to_lower(v);

    if (k == "bindings")      m_ext_bindings = (vl != "0");
    else if (k == "cursor")   m_ext_cursor = (vl != "0");
    else if (k == "haptics")  m_haptics = (vl != "0");
    else if (k == "recenter") m_rotate_reset_now = true;
    else if (k == "panel") {
        if (vl == "open") { m_auto_show_req = true; m_panel_from_popup = false; }
        else if (vl == "close") { m_auto_hide_req = true; m_panel_from_popup = false; }
        else { if (m_hand_ui_shown) m_auto_hide_req = true; else m_auto_show_req = true; m_panel_from_popup = false; }
    }
    else if (k == "tap") {
        const WORD vk = vk_from_name(v);
        if (vk != 0) tap_key(vk);
    }
    else if (k == "exec") {
        exec_console(v);
    }
}
