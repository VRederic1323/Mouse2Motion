// ============================================================================
// M2M_Input.cpp  -  v31 "Chord"  -  EINGABE & AUSGABE
// Bindings + Parser, Engine-Reflection/Projektion, Cursor-/Maus-/Tasten-
// Ausgabe, Spielfenster-Suche, Self-Turn-Mathe, Panel-Neuplatzierung,
// Konsolen-Kommandos (cvars) und die GUI-API-Zeile.
// Gehoert zu: Motion2Mouse.h, Motion2Mouse.cpp, M2M_Widgets.cpp, M2M_Config.cpp
// ============================================================================

#include "pch.h"
#include "Motion2Mouse.h"
#include "Guarded.hpp"
#include "Diagnostics.h"
#include "Target.h"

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

void Motion2Mouse::mouse_tap(MouseBtn btn){
    auto& button=m_routes[static_cast<int>(btn)];
    if(m_mlGuard && (button.sent || button.pending))return;
    send_mouse_button(btn,true);
    if(m_mlGuard && button.pending)button.tap=true;
    else send_mouse_button(btn,false);
}

// Execute a wheel action once (tap semantics)
void Motion2Mouse::exec_binding_tap(const Binding& b) {
    switch (b.type) {
    case BindType::Key:         tap_key(b.vk); return;
    case BindType::MouseLeftClick:
    case BindType::MouseLeft:   mouse_tap(MouseBtn::Left);   return;
    case BindType::MouseRight:  mouse_tap(MouseBtn::Right);  return;
    case BindType::MouseMiddle: mouse_tap(MouseBtn::Middle); return;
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
            mouse_tap(MouseBtn::Left);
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

    auto pcm = read_optional<API::UObject*>(pc, L"PlayerCameraManager");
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

    if(!project_point(far_pt,out_nx,out_ny))return false;
    diag::world(cam_loc,dir,fwd_w,right_w,up_w);
    return true;
}
bool Motion2Mouse::project_point(const double* point,float& out_nx,float& out_ny){
    auto pc=API::get()->get_player_controller(0);
    if(!pc || !API::UObjectHook::exists(pc))return false;
    std::array<uint8_t,256> buf{};
    write_vec3(buf.data(), m_off_world, point);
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

// Only the two confirmed construction subtrees. Preserve hidden/collapsed game state.
bool Motion2Mouse::shield_build_menu(bool protect){
    if(!protect && !m_savedWidget[0] && !m_savedWidget[1] && !m_savedWidget[2] && !m_savedWidget[3] && !m_savedWidget[4] && !diag::sampling() && target::inPanel()==m_prevPanel &&
        !(m_buttons&0x200) && m_rtrig<=m_trigger_threshold)return false;
    if(!m_mainui || !API::UObjectHook::exists(m_mainui) || !m_mainui->get_class()){
        for(auto& widget:m_savedWidget)widget=0;
        m_vis[0]=m_vis[1]=-1;
        return false;
    }
    const wchar_t* names[]={L"W_HUD_BuildingPanel",L"main_tabs_HB",L"top_and_side_bars",L"TopCluster_VB",L"inventory_canvas"};
    bool safe=true;
    for(int i=0;i<5;++i){
        m_vis[i]=-1;
        const bool block=protect && (i<2 || (target::outside() && (i!=4 || m_popupState==route::Popup::Building)));
        if(i>=2 && !block && !m_savedWidget[i])continue;
        auto prop=m_mainui->get_class()->find_property(names[i]);
        if(!prop || !prop->get_class() || prop->get_class()->get_name()!=L"ObjectProperty"){safe=false;continue;}
        auto slot=m_mainui->get_property_data<API::UObject*>(names[i]);
        auto w=slot?*slot:nullptr;
        if(!w || !API::UObjectHook::exists(w) || !w->get_class()){safe=false;continue;}
        auto id=reinterpret_cast<uintptr_t>(w);
        if(m_savedWidget[i]!=id)m_savedWidget[i]=0;
        auto getter=w->get_class()->find_function(L"GetVisibility");
        auto setter=w->get_class()->find_function(L"SetVisibility");
        auto g=getter?getter->find_property(L"ReturnValue"):nullptr;
        auto p=setter?setter->find_property(L"InVisibility"):nullptr;
        auto single=[](API::UFunction* fn,API::FProperty* field){
            return field && field->get_class() && field->get_class()->get_name()==L"EnumProperty" &&
                fn->get_child_properties()==field && !field->get_next() &&
                fn->get_properties_size()<=16 && unsigned(field->get_offset())<16;
        };
        if(!single(getter,g) || !single(setter,p) || !g->is_return_param() || !p->is_param()){
            safe=false;continue;
        }
        auto vis=widget_get_visibility(w);
        if(block && (vis==0 || vis==4)){
            m_savedWidget[i]=id;
            m_savedVisibility[i]=vis;
            widget_set_visibility(w,3); // ESlateVisibility::HitTestInvisible, including descendants
            vis=widget_get_visibility(w);
            safe=false; // let Slate rebuild its hit grid before accepting a press
        }else if(!block && m_savedWidget[i]){
            if(vis==3)widget_set_visibility(w,static_cast<uint8_t>(m_savedVisibility[i]));
            vis=widget_get_visibility(w);
            if(vis!=3)m_savedWidget[i]=0; // retry if the restoration did not take
        }
        // Only the visible gameplay tab container. Never expose a hidden panel or popup.
        if(route::recoverTabs(i,vis,target::inPanel() && !protect && m_hand_ui_shown &&
             !m_menu_mode && !m_popup_solo_active && !m_drag_overlay_active && !m_world_hidden && !m_savedWidget[i])){
            widget_set_visibility(w,4);
            vis=widget_get_visibility(w);
            if(diag::options.enabled && diag::options.input && diag::sampling())
                API::get()->log_info("[M2M2] tabsRecovery before=3 after=%d",vis);
        }
        m_vis[i]=vis;
        if(block && (vis<1 || vis>3))safe=false;
        if(!block && m_savedWidget[i])safe=false;
    }
    return safe;
}

void Motion2Mouse::route_report(const char* action,int button,unsigned id,const double* xyz,const char* why){
    if(!diag::options.enabled || !diag::options.input)return;
    const auto* key=button>=0?&m_routes[button]:nullptr;
    const auto age=GetTickCount64();
    const auto clamp=[](float v){return std::clamp(v,0.f,1.f);};
    API::get()->log_info("[M2M2] route action=%s button=%d id=%u mode=%s build=%d road=%d panel=%s shown=%d overlay=%d slate=%d uiHit=%d worldHit=%d xyz=%.2f,%.2f,%.2f raw=%.5f,%.5f limited=%.5f,%.5f clamped=%d projected=%d smooth=%.5f,%.5f pixel=%d,%d hud=%d,%d shield=%d focus=%d pose=%d swap=%d input=%u physical=%s logical=%s reason=%s panelAgeMs=%lld worldAgeMs=%lld heldMs=%lld path=%s trigger=%d grip=%d modifier=%d",

        action,button,id,m_menu_mode?"menu":m_road==1?"road":m_build>0?"build":m_build==0?"select":"unknown",
        m_build,m_road,target::panelMode(),m_hand_ui_shown,m_drag_overlay_active,m_slate,target::panelHit(),
        xyz?1:(id?0:-1),xyz?xyz[0]:0.,xyz?xyz[1]:0.,xyz?xyz[2]:0.,
        m_rawX,m_rawY,clamp(m_rawX),clamp(m_rawY),!route::viewport(m_rawX,m_rawY),m_projected,
        m_smooth_x,m_smooth_y,m_last_client_x,m_last_client_y,m_vis[0],m_vis[1],m_hudSafe,m_focus,target::poseReady(),m_swap,
        key?key->input:0,key?key->source:"-",button==0?"left":button==1?"right":button==2?"middle":"-",
        why?why:action,target::panelHit()?static_cast<long long>(age-m_sampleAt):-1LL,
        id?static_cast<long long>(age-m_sampleAt):-1LL,key?static_cast<long long>(age-key->started):-1LL,
        m_click_postmessage?"message":"sendInput",m_rtrig>m_trigger_threshold,(m_buttons&0x200)!=0,(m_buttons&0x100)!=0);
}

// The window callback may run without engine ticks. Only claim SendInput
// releases here. Route state and diagnostics remain owned by the game thread.
namespace {
bool mouse_up(int index){
    static constexpr DWORD flags[]={MOUSEEVENTF_LEFTUP,MOUSEEVENTF_RIGHTUP,MOUSEEVENTF_MIDDLEUP};
    INPUT event{};
    event.type=INPUT_MOUSE;
    event.mi.dwFlags=flags[index];
    return SendInput(1,&event,sizeof event)==1;
}
}
bool Motion2Mouse::on_message(HWND window,UINT msg,WPARAM wp,LPARAM lp){
    // WndProc observes only. Last coordinate per edge, never retain an engine object.
    if(msg>=WM_LBUTTONDOWN && msg<=WM_MBUTTONDBLCLK && window==m_guardWindow.load()){
        const unsigned offset=msg-WM_LBUTTONDOWN;
        const auto slot=(offset/3)*2+(offset%3==1);
        m_windowEdges[slot].store((static_cast<unsigned long long>(msg)<<32)|static_cast<unsigned>(lp));
    }
    if(window==m_guardWindow.load() && (msg==WM_KILLFOCUS || msg==WM_CLOSE ||
         msg==WM_DESTROY || (msg==WM_ACTIVATEAPP && !wp))){
        ++m_reset;
        for(int i=0;i<3;i++){
            const unsigned mask=1u<<i;
            if((m_osHeld.fetch_and(~mask)&mask) && !mouse_up(i))m_osHeld.fetch_or(mask);
        }
    }
    return true;
}
void Motion2Mouse::retry_releases(){
    for(int j=0;j<3;j++){
        auto& b=m_routes[j];
        if(!b.retry)continue;
        b.released(emit_button(static_cast<MouseBtn>(j),false));
        if(!b.retry)route_report("retryUp",j);
    }
}
void Motion2Mouse::cancel_mouse(const char* reason){
    m_replyDue=false;
    for(int j=0;j<3;++j){
        auto& b=m_routes[j];
        const bool active=b.pending||b.sent;
        if(!active || b.retry)continue;
        if(b.cancel())b.released(emit_button(static_cast<MouseBtn>(j),false));
        route_report(b.sent?"releaseFailed":"cancel",j,0,nullptr,reason);
    }
}

void Motion2Mouse::prepare_route(bool projected,float x,float y){
    if(!m_mlGuard)return;
    const auto routeStart=std::chrono::steady_clock::now();
    m_routed=true;
    const bool panel=target::inPanel();
    if(panel!=m_prevPanel)m_have_smooth=false;
    m_rawX=x;m_rawY=y;m_projected=projected;
    const auto window=get_game_window();
    m_guardWindow.store(window);
    if(diag::options.enabled && diag::options.input){
        for(auto& edge:m_windowEdges){
            if(!edge.load())continue;
            const auto v=edge.exchange(0);
            API::get()->log_info("[M2M2] windowEdge msg=%u pixel=%d,%d",
                unsigned(v>>32),int(short(LOWORD(v))),int(short(HIWORD(v))));
        }
        if(m_probeTicks){
            if(m_probeTicks==12 || m_probeTicks==9 || m_probeTicks==1)
                diag::panelProbe(m_mainui,m_probeInput,13-m_probeTicks);
            --m_probeTicks;
        }
    }
    m_focus=window && GetForegroundWindow()==window;
    const auto ui=API::get()->param()->functions->is_drawing_ui;
    m_frameworkUI=ui && ui();
    if(panel || m_prevPanel || diag::sampling())m_slate=target::slateVisible();
    if(diag::sampling())API::get()->log_info("[M2M2] panelState mode=%s logical=%d shown=%d overlay=%d slate=%d hit=%d",
        target::panelMode(),panel,m_hand_ui_shown,m_drag_overlay_active,m_slate,target::panelHit());
    m_hudSafe=shield_build_menu(!panel && !m_menu_mode && target::enabled) && !panel;
    if(m_mixed && !panel && !target::outside() && m_any_open_last)m_hudSafe=false;
    if(diag::sampling() && m_mixed && m_any_open_last)
        API::get()->log_info("[M2M2] inventoryRoute outside=%d inventoryVis=%d fromPopup=%d solo=%d pause=%d safe=%d",
            target::outside(),m_vis[4],m_panel_from_popup,m_popup_solo_active,m_paused_by_popup||m_paused_by_panel,m_hudSafe);
    m_build=m_road=-1;
    auto pawn=API::get()->get_local_pawn(0);
    if(pawn && API::UObjectHook::exists(pawn) && pawn->get_class() &&
        pawn->get_class()->get_fname()->to_string()==L"MyPawnCPP_BP3_C"){
        auto k=pawn->get_class();
        auto build=k->find_property(L"placeBuilding"),road=k->find_property(L"roadmode");
        if(build && build->get_class() && build->get_class()->get_name()==L"IntProperty"){
            auto p=pawn->get_property_data<int32_t>(L"placeBuilding");
            if(p)m_build=*p;
        }
        if(road && road->get_class() && road->get_class()->get_name()==L"BoolProperty")
            m_road=pawn->get_bool_property(L"roadmode")?1:0;
    }
    auto key=reinterpret_cast<uintptr_t>(pawn);
    const bool changed=std::strcmp(m_surface,target::panelMode())!=0;
    const bool pawnChanged=key!=m_lastPawn;
    if(pawnChanged && m_spatial.active){
        m_spatial.release();m_auto_hide_req=true;m_anchor_valid=false;m_calibrated=false;
    }
    bool stable=m_armed && !changed && !pawnChanged;
    m_surface=target::panelMode();
    m_armed=m_focus && target::poseReady() && !m_frameworkUI;
    if(!m_armed || pawnChanged || changed){
        m_waitNeutral=m_rtrig>m_trigger_threshold || (m_buttons&0x300)!=0;
        m_chord_used=true;
        m_gd_was=false;
    }else if(m_rtrig<=m_trigger_threshold && !(m_buttons&0x300))m_waitNeutral=false;
    m_lastPawn=key;m_prevPanel=panel;
    bool valid=panel?(target::panelHit() && m_slate!=0):
        (target::rayReady() && m_build>=0 && m_road>=0 && !(m_build && m_road) && !m_menu_mode && (!m_hand_ui_shown || target::outside()));
    m_reason=m_frameworkUI?"frameworkUI":!m_focus?"focus":!target::poseReady()?"tracking":
        pawnChanged?"pawnChange":changed?"panelChange":!target::enabled || !m_ext_cursor?"disabled":
        panel && m_slate==0?"slateHidden":!projected?(panel?"panelMiss":"projection"):
        route::rejection(panel,m_focus,target::poseReady(),valid,m_hudSafe,stable,x,y,m_smooth_x,m_smooth_y);
    m_routeOK=std::strcmp(m_reason,"ok")==0;
    target::gate.blocked=!m_routeOK;
    if(!m_routeOK){
        if(m_chord_was)m_chord_used=true;
        cancel_mouse(m_reason);
        m_have_smooth=false;
        m_last_client_x=m_last_client_y=-1;
    }
    if(diag::sampling() && diag::options.cpu)API::get()->log_info("[M2M2] router outside=%d extraHud=%d,%d us=%.2f",
        target::outside(),m_vis[2],m_vis[3],std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-routeStart).count());
    if(diag::sampling())route_report(m_routeOK?"ready":"guard",-1,0,nullptr,m_reason);
}

void Motion2Mouse::send_mouse_button(MouseBtn btn, bool down) {
    const auto j=static_cast<int>(btn);
    if(m_mlGuard && down)m_slate=target::slateVisible();
    if(!m_mlGuard){
        if(target::gate.pass(j,down))emit_button(btn,down);
        return;
    }
    auto& b=m_routes[j];
    if(btn==MouseBtn::Left)target::leftEdge(down);
    if(!down){
        if(b.pending){b.cancel();route_report("cancel",j,0,nullptr,"upBeforeReply");return;}
        if(!b.sent){route_report("ignoredUp",j);return;}
        b.released(emit_button(btn,false));
        if(btn==MouseBtn::Left && b.input==m_probeInput && m_probeInput && diag::options.enabled && diag::options.input)
            m_probeTicks=1;
        route_report(b.sent?"releaseFailed":"up",j);
        return;
    }
    if(b.sent || b.pending){route_report("duplicate",j);return;}
    b.input=++m_sequence;
    b.started=GetTickCount64();
    b.source=btn==MouseBtn::Middle?"gripL-tap":
        btn==MouseBtn::Left && m_chord_enabled && (m_buttons&0x100) && m_rtrig>m_trigger_threshold?"gripL+triggerR":
        ((btn==MouseBtn::Left)!=m_swap?"triggerR":"gripR");
    b.ray=target::inPanel()?0:target::nextRay();
    const char* reason=!m_routed?"noTick":!m_routeOK?m_reason:
        m_reset.load()!=m_seenReset || GetForegroundWindow()!=get_game_window()?"focus":
        target::inPanel() && m_slate==0?"slateHidden":m_waitNeutral?"neutral":
        b.started-m_sampleAt>100?"stalePose":!target::currentPanel()?"moved":nullptr;
    if(reason){route_report("blocked",j,0,nullptr,reason);return;}
    b.queue();
    if(target::inPanel()){
        if(diag::options.enabled && diag::options.input && btn==MouseBtn::Left){
            m_probeInput=b.input;m_probeTicks=12;
            diag::panelProbe(m_mainui,b.input,0);
        }
        b.commit(true);
        b.sent=emit_button(btn,true);
        route_report(b.sent?"uiDown":"failed",j);
    }else route_report("queue",j);
}

void Motion2Mouse::on_custom_event(const char* name,const char* data){
    if(name && !std::strcmp(name,"m2m2.bound")){target::binding(data);return;}
    auto r=target::receive(name,data);
    if(!r.id || !m_mlGuard)return;
    try{
    m_replyDue=false;
    if(!r.valid || !m_routeOK || m_reset.load()!=m_seenReset || GetForegroundWindow()!=get_game_window()){
        for(int j=0;j<3;j++)if(m_routes[j].pending)route_report("rejected",j,r.id,r.valid?r.pos.data():nullptr);
        cancel_mouse(!r.valid?"invalidWorld":!m_routeOK?m_reason:"focus");return;
    }
    if(m_projectImpact){
        m_projectImpact=false;
        float x{},y{};
        if(!target::correctOutside() || GetTickCount64()-m_sampleAt>100 || !target::currentPanel() ||
           !project_point(r.pos.data(),x,y) || !route::safe(x,y)){
            cancel_mouse("impactProjection");return;
        }
        if(diag::sampling())API::get()->log_info("[M2M2] outsideImpact id=%u scale=%.3f far=%.6f,%.6f hit=%.6f,%.6f",
            r.id,target::effectiveScale(),m_smooth_x,m_smooth_y,x,y);
        output_cursor(x,y);
    }
    for(int j=0;j<3;++j){
        auto& b=m_routes[j];
        if(!b.pending)continue;
        if(!b.fresh(r.id,GetTickCount64()) || GetTickCount64()-m_sampleAt>100){
            b.cancel();route_report("expired",j,r.id,r.pos.data());continue;
        }
        POINT pt{};
        auto hwnd=get_game_window();
        bool aligned=m_click_postmessage || (hwnd && GetCursorPos(&pt) && ScreenToClient(hwnd,&pt)
            && std::abs(pt.x-m_last_client_x)<=3 && std::abs(pt.y-m_last_client_y)<=3);
        auto pawn=API::get()->get_local_pawn(0);
        auto build=pawn && API::UObjectHook::exists(pawn) && reinterpret_cast<uintptr_t>(pawn)==m_lastPawn
            ?pawn->get_property_data<int32_t>(L"placeBuilding"):nullptr;
        if(!build || *build!=m_build || int(pawn->get_bool_property(L"roadmode"))!=m_road){
            b.cancel();route_report("modeChanged",j,r.id,r.pos.data());continue;
        }
        if(target::outside()){
            const auto checked=diag::popupState(m_mainui,true);
            if(checked!=m_popupState || !route::allowOutside(checked,m_any_open_last || m_popup_solo_active || m_panel_from_popup,
                    m_paused_by_panel || m_paused_by_popup,m_menu_mode)){
                b.cancel();route_report("popupChanged",j,r.id,r.pos.data());continue;
            }
        }
        const bool current=target::currentPanel();
        if(!b.commit(aligned && current && shield_build_menu(true))){
            route_report(!current?"panelMoved":aligned?"hudBlocked":"cursorMismatch",j,r.id,r.pos.data());continue;
        }
        if(j==0 && !m_build && !m_road)diag::audit(r.id);
        b.sent=emit_button(static_cast<MouseBtn>(j),true);
        route_report(b.sent?"worldDown":"failed",j,r.id,r.pos.data());
        if(b.tap && b.sent)send_mouse_button(static_cast<MouseBtn>(j),false);
        b.tap=false;
    }
    }catch(...){diag::fault();cancel_mouse("callbackFault");}
}

bool Motion2Mouse::emit_button(MouseBtn btn, bool down) {
    diag::edge(0,static_cast<int>(btn),down);
    const auto index=static_cast<int>(btn);
    const unsigned mask=1u<<index;
    if(down)m_postedTo[index]=nullptr;
    if (down?m_click_postmessage:m_postedTo[index]!=nullptr) {
        HWND hwnd = down?get_game_window():m_postedTo[index];
        if (hwnd != nullptr) {
            UINT msg = 0;
            WPARAM wp = 0;
            switch (btn) {
            case MouseBtn::Left:   msg = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; wp = down ? MK_LBUTTON : 0; break;
            case MouseBtn::Right:  msg = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; wp = down ? MK_RBUTTON : 0; break;
            case MouseBtn::Middle: msg = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; wp = down ? MK_MBUTTON : 0; break;
            }
            const bool ok=PostMessageA(hwnd,msg,wp,MAKELPARAM(m_last_client_x,m_last_client_y))!=0;
            if(ok)m_postedTo[index]=down?hwnd:nullptr;
            return ok;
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
    if(!down && !(m_osHeld.fetch_and(~mask)&mask))return true;
    const bool ok=SendInput(1,&input,sizeof(INPUT))==1;
    if((down && ok) || (!down && !ok))m_osHeld.fetch_or(mask); // down succeeded or release needs retry
    if(down && ok && m_mlGuard && m_reset.load()!=m_seenReset &&
       (m_osHeld.fetch_and(~mask)&mask) && !mouse_up(index))m_osHeld.fetch_or(mask);
    return ok;
}

void Motion2Mouse::send_key(WORD vk, bool down) {
    diag::edge(1,vk,down);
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
