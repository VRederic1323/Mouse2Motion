// ============================================================================
// Motion2Mouse.cpp  -  v31 "Chord"  -  KERN
// Initialisierung, XInput-Abgriff, Crash-Guard, der komplette Tick
// (Cursor-Mathe, Chord-Layer, Wheel, Self-Turn, Mausrad) + Plugin-Export.
// Gehoert zu: Motion2Mouse.h, M2M_Input.cpp, M2M_Widgets.cpp, M2M_Config.cpp
// ============================================================================

#include "pch.h"
#define M2M_PLUGIN_BOOTSTRAP
#include "Motion2Mouse.h"
#include "Guarded.hpp"
#include "Diagnostics.h"
#include "Target.h"


void Motion2Mouse::on_pre_calculate_stereo_view_offset(UEVR_StereoRenderingDeviceHandle,int,float meters,
        UEVR_Vector3f*,UEVR_Rotatorf*,bool) {
    diag::setScale(meters);
}

void Motion2Mouse::on_initialize() {
    API::UObjectHook::activate();

    // Pak-Trios (z.B. vrhand_P.pak/.utoc/.ucas) aus dem UEVR-Profil-
    // ordner automatisch nach <Spiel>\Content\Paks\~mods installieren.
    // Automatic asset installation disabled for the isolated test.

    m_smoothing_tau = 0.04f;
    m_stick_deadzone = 8000;
    m_scroll_speed = 1.5f;
    m_world_fov_deg = 100.0f;
    m_use_engine_projection = true;

    m_cursor_windows = true;
    m_cursor_engine = true;
    m_click_postmessage = false;

    m_ui_hand_enabled = true;

    set_default_bindings();
    load_plugin_config();
    diag::initialize();

    // v36: Spiel-Info fuer die Lua-GUI in den Profil-data-Ordner
    // schreiben (json.load_file liest von dort) - die GUI beschriftet
    // ihre Sektionen damit und zeigt spielgerechte Widget-Hinweise.
    {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path profile = fs::path(plugin_dir_file("x")).parent_path().parent_path();
        const fs::path data_dir = profile / "data";
        fs::create_directories(data_dir, ec);
        std::ofstream inf((data_dir / "motion2mouse_info.json").string(), std::ios::trunc);
        if (inf.good()) inf << "{\"game\":\"" << get_exe_stem() << "\"}";
    }

    m_cfg_timer = 99.0f;
    m_buttons = 0;
    m_ltrig = 0;
    m_rtrig = 0;
    m_have_smooth = false;
    m_world_mode = false;
    m_r3_was_pressed = false;
    m_hand_ui_shown = false;
    m_hand_ui_parked = false;
    m_game_hwnd = nullptr;
    m_last_client_x = 0;
    m_last_client_y = 0;
    m_last_engine_x = -1;
    m_last_engine_y = -1;
}

void Motion2Mouse::on_xinput_get_state(uint32_t* retval, uint32_t user_index, XINPUT_STATE* state) {
    if (user_index == 0) {
        m_buttons = state->Gamepad.wButtons;
        m_ltrig = state->Gamepad.bLeftTrigger;
        m_rtrig = state->Gamepad.bRightTrigger;
        m_thumb_lx = state->Gamepad.sThumbLX;
        m_thumb_ly = state->Gamepad.sThumbLY;
        m_thumb_rx = state->Gamepad.sThumbRX;
        m_thumb_ry = state->Gamepad.sThumbRY;

        // ============================================================
        // XINPUT-BLOCK (v32): dem Spiel einen LEEREN Controller geben.
        // Wir haben den Status oben fuer unsere Bindings gesichert -
        // das Spiel selbst darf ihn NICHT sehen, sonst schaltet es in
        // den Gamepad-Modus und kaempft mit seinem eigenen Zielkreuz-
        // Cursor jeden Frame gegen unseren (Strassenbau-Versatz!).
        // Abschaltbar per Config: xinput_block=0
        // ============================================================
        if (m_xinput_block) {
            state->Gamepad.wButtons = 0;
            state->Gamepad.bLeftTrigger = 0;
            state->Gamepad.bRightTrigger = 0;
            state->Gamepad.sThumbLX = 0;
            state->Gamepad.sThumbLY = 0;
            state->Gamepad.sThumbRX = 0;
            state->Gamepad.sThumbRY = 0;
        }
    }
}

// CRASH-GUARD (v11): FP2-Log zeigte eine Exception im Tick-Callback
// (Reflection auf halb geladenem PlayerController beim Levelwechsel).
// Ein Fehler in EINEM Frame darf nie wieder als Plugin-Fehler bei
// UEVR aufschlagen - Frame ueberspringen, einmal loggen, weiter.
void Motion2Mouse::on_present(){target::present();}

void Motion2Mouse::on_post_engine_tick(API::UGameEngine*,float){
    if(m_mlGuard && !m_menu_mode)diag::hudProbe(m_mainui,true);
}

void Motion2Mouse::on_pre_engine_tick(API::UGameEngine* engine, float delta) {
    diag::Tick timing;
    target::begin();
    m_routed=false;
    if(m_mlGuard){
        retry_releases();
        const auto reset=m_reset.load();
        if(reset!=m_seenReset){
            m_seenReset=reset;
            m_armed=false;
            m_waitNeutral=true;
            cancel_mouse("window");
        }
    }
    if(m_replyDue)cancel_mouse("missingReply");
    try {
        diag::audit(0,m_routes[0].sent);
        tick_impl(engine, delta);
    }
    catch (const std::exception& e) {
        m_routed=false;
        diag::fault();
        if (!m_tick_err_logged) {
            m_tick_err_logged = true;
            API::get()->log_info("[Motion2Mouse] Tick-Exception abgefangen: %s (Frame uebersprungen)", e.what());
        }
    }
    catch (...) {
        m_routed=false;
        diag::fault();
        if (!m_tick_err_logged) {
            m_tick_err_logged = true;
            API::get()->log_info("[Motion2Mouse] Unbekannte Tick-Exception abgefangen (Frame uebersprungen)");
        }
    }
    if(m_mlGuard){
        if(!m_routed){m_routeOK=false;m_armed=false;cancel_mouse("noTick");}
        m_replyDue=m_routed && target::rayReady();
    }
    const bool measure=diag::sampling() && diag::options.cpu;
    using Clock=std::chrono::steady_clock;
    const auto t=measure?Clock::now():Clock::time_point{};
    target::updateLabel(m_mainui,m_mlGuard && m_routed && m_routeOK && m_focus && !m_menu_mode &&
        !m_any_open_last && !m_drag_overlay_active && !m_build && !m_road);
    if(m_mlGuard && !m_menu_mode)diag::hudProbe(m_mainui,false);
    target::finish(m_hovering,m_last_client_x,m_last_client_y);
    const auto d=measure?Clock::now():Clock::time_point{};
    diag::finish(m_mainui,m_last_client_x,m_last_client_y,m_refl_ready,m_refl_failed);
    if(measure)API::get()->log_info("[M2M2] stageCost targetFinishUs=%.2f diagnosticsUs=%.2f",
        std::chrono::duration<double,std::micro>(d-t).count(),
        std::chrono::duration<double,std::micro>(Clock::now()-d).count());
}

void Motion2Mouse::tick_impl(API::UGameEngine* engine, float delta) {
    auto vr = API::get()->param()->vr;

    // Linkshaender-Modus: Aim-/Cursor-Hand und Gesten-Hand tauschen
    int aim_idx = m_left_handed ? vr->get_left_controller_index() : vr->get_right_controller_index();
    int gesture_idx = m_left_handed ? vr->get_right_controller_index() : vr->get_left_controller_index();
    if (aim_idx == -1){m_waitNeutral=m_mlGuard;return;}

    // UEVR-UI-Werte live lesen (nur wenn wir sie nicht selbst steuern)
    m_cfg_timer += delta;
    if (m_cfg_timer > 0.5f) {
        m_cfg_timer = 0.0f;
        if (!m_ui_hand_enabled || m_menu_mode) {
            read_uevr_ui_settings_live();
        }
        check_config_hot_reload();

        // v20: GUI json watcher (same cadence)
        check_gui_json();

        // v26: generic mod-value passthrough
        apply_uevr_mods();
    }

    // Original-UI-Werte EINMAL sichern, bevor wir sie anfassen
    if(!m_mlGuard || (!m_triggerPath.held && !(m_buttons & 0x0200) && !m_routes[0].sent && !m_routes[1].sent && !m_routes[2].sent)){
        if(m_mlGuard && (!m_requestGuard || !target::enabled))shield_build_menu(false);
        m_mlGuard=m_requestGuard && target::enabled;
        m_swap=m_requestedSwap;
        // Pure HUD overrides delivery only while selected. Never change a held pair.
        if(!m_routes[0].pending && !m_routes[1].pending && !m_routes[2].pending){
            m_hud_mode_push=m_requestHud && !m_hud_mode;
            m_hud_mode=m_requestHud;
            const auto mouse=m_configMouse.effective(m_hud_mode);
            m_ui_hand_enabled=mouse.hand;
            m_cursor_windows=mouse.windows;
            m_cursor_windows_panel_only=mouse.panelOnly;
            m_click_postmessage=mouse.message;
            m_cursor_engine=mouse.engine;
        }
    }
    if(m_mlGuard){
        // Assign logical roles exactly once, independent of JSON and txt precedence.
        m_bind_trigger_r.type=m_swap?BindType::MouseRight:BindType::MouseLeft;
        m_bind_grip_r.type=m_swap?BindType::MouseLeft:BindType::MouseRight;
        m_ground_rect_src=m_swap?SrcSel::Grip:SrcSel::Trigger;
        m_overlay_src=m_swap?SrcSel::Trigger:SrcSel::Grip;
    }
    if (!m_orig_captured) {
        m_orig_distance = API::VR::get_mod_value<float>("UI_Distance");
        m_orig_size = API::VR::get_mod_value<float>("UI_Size");
        m_orig_x = API::VR::get_mod_value<float>("UI_X_Offset");
        m_orig_y = API::VR::get_mod_value<float>("UI_Y_Offset");
        m_orig_follow = API::VR::get_mod_value<bool>("UI_FollowView");
        if (m_orig_size <= 0.05f || m_orig_distance <= 0.35f) {
            m_orig_distance = 2.0f; m_orig_size = 2.0f;
            m_orig_x = 0.0f; m_orig_y = 0.0f; m_orig_follow = false;
        }
        m_orig_captured = true;
    }

    // v30: HUD mode wants UEVR's own follow-view slate
    if (m_hud_mode_push) {
        m_hud_mode_push = false;
        API::VR::set_mod_value("UI_FollowView", true);
    }

    if (!m_ui_only && m_decoupled_pitch && !m_decoupled_set) {
        API::VR::set_decoupled_pitch_enabled(true);
        m_decoupled_set = true;
    }

    // Spiel-Fenster beobachten -> Panel automatisch auf/zu
    update_popup_watch(delta);
    m_popupState=route::Popup::None;
    if(m_mlGuard && m_mixed && !m_menu_mode && (m_hand_ui_shown || m_auto_show_req || m_any_open_last)){
        auto started=std::chrono::steady_clock::now();
        m_popupState=diag::popupState(m_mainui,diag::sampling());
        if(diag::sampling() && diag::options.cpu)API::get()->log_info("[M2M2] popupCost us=%.2f",
            std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-started).count());
    }

    if (!m_safe_mode) {
        // Screen-space widgets (one-eye bug) -> world space (EXPERIMENTAL)
        update_widget_space_fix(delta);

        // v38: Canvas-HUD-Schalter durchsetzen (Ein-Auge-Marker)
        m_chud_timer += delta;
        if (m_chud_timer > 0.5f) {
            m_chud_timer = 0.0f;
            update_canvas_hud();
        }

        // Experimental cvars once the world is up
        update_cvars();
    }

    // Lua-Steuer-API: motion2mouse_cmd.txt alle 0.15 s pruefen
    m_cmd_timer += delta;
    if (m_cmd_timer > 0.15f) {
        m_cmd_timer = 0.0f;
        check_command_file();
    }

    // KLICK-SCHLIESST-PANEL (v11): verzoegertes Auto-Hide nach Bauen-Klick
    if (m_click_close_pending) {
        m_click_close_t += delta;
        if (m_click_close_t >= m_click_close_delay) {
            m_click_close_pending = false;
            if (m_hand_ui_shown) {
                m_auto_hide_req = true;
                m_panel_from_popup = false;
                API::get()->log_info("[Motion2Mouse] Panel schliesst: Grund=ui_click_close (Klick in Zone)");
            }
        }
    }

    // ============================================================
    // POSEN
    // ============================================================
    UEVR_Vector3f hand_pos{};
    UEVR_Quaternionf hand_q{};
    vr->get_aim_pose(aim_idx, &hand_pos, &hand_q);
    const auto aimSq=hand_q.x*hand_q.x+hand_q.y*hand_q.y+hand_q.z*hand_q.z+hand_q.w*hand_q.w;
    hand_q = q_normalize(hand_q);
    const UEVR_Vector3f fwd = v_norm(q_rotate(hand_q, { 0.0f, 0.0f, -1.0f }));

    UEVR_Vector3f hmd_pos{};
    UEVR_Quaternionf hmd_q{};
    vr->get_pose(0, &hmd_pos, &hmd_q);
    const auto hmdNorm=hmd_q.w*hmd_q.w+hmd_q.x*hmd_q.x+hmd_q.y*hmd_q.y+hmd_q.z*hmd_q.z;
    hmd_q = q_normalize(hmd_q);

    UEVR_Quaternionf rot_offset{};
    vr->get_rotation_offset(&rot_offset);

    // Start-Rotation-Offset EINMAL sichern - rotate_reset stellt genau
    // diesen Zustand wieder her ("alles wie vorher")
    if (!m_init_ro_captured) {
        m_init_ro = rot_offset;
        m_init_ro_captured = true;
    }

    // rotate_reset (Hot-Reload) oder recenter (Lua-API): Original-
    // Rotation wiederherstellen und offenes Panel neu einrechnen
    if (m_rotate_reset_now) {
        m_spatial.release();
        m_rotate_reset_now = false;
        vr->set_rotation_offset(&m_init_ro);
        rot_offset = m_init_ro;
        m_have_smooth = false;
        replace_panel_static();
        API::get()->log_info("[Motion2Mouse] Rotation zurueckgesetzt (rotate_reset)");
    }

    const UEVR_Quaternionf qref = q_conjugate(q_normalize(rot_offset));
    const UEVR_Vector3f axis_right = q_rotate(qref, { 1.0f, 0.0f, 0.0f });
    const UEVR_Vector3f axis_up = q_rotate(qref, { 0.0f, 1.0f, 0.0f });
    const UEVR_Vector3f axis_z = q_rotate(qref, { 0.0f, 0.0f, 1.0f });

    UEVR_Vector3f standing_origin{};
    vr->get_standing_origin(&standing_origin);
    const auto spatialCmd=std::exchange(m_spatialCommand,std::string{});
    const bool spatialAllowed=m_mlGuard && !m_menu_mode && m_ui_hand_enabled && !m_ui_only;
    if(m_spatial.active && (spatialCmd=="release" || !spatialAllowed ||
         !m_spatial.retain(standing_origin,m_lastPawn))){
        m_spatial.release();m_anchor_valid=false;m_calibrated=false;m_armed=false;
        if(m_hand_ui_shown && !m_menu_mode)m_auto_hide_req=true;
        API::get()->log_info("[M2M2] spatial released");
    }
    if(spatialCmd=="face" && spatialAllowed && hmdNorm>.8f && hmdNorm<1.2f){
        auto n=q_rotate(hmd_q,{0,0,1});
        auto c=v_sub(hmd_pos,v_scale(n,std::clamp(m_ui_view_dist,.35f,2.f)));
        if(m_spatial.pin(c,q_rotate(hmd_q,{1,0,0}),q_rotate(hmd_q,{0,1,0}),n,standing_origin,m_lastPawn)){
            m_hand_center=c;m_armed=false;
            if(m_hand_ui_shown)replace_panel_static();
            API::get()->log_info("[M2M2] spatial face");
        }
    }

    if (m_ui_hand_enabled && m_menu_mode && !m_menu_restored) {
        restore_ui_originals();
        m_menu_restored = true;
    }
    if (!m_menu_mode) m_menu_restored = false;

    // ============================================================
    // HAND-UI mit Geste - Hysterese + Mindesthaltezeit gegen Flattern.
    // ============================================================
    bool use_slate_mapping;
    UEVR_Vector3f plane_center{};
    UEVR_Vector3f p_ar = axis_right, p_au = axis_up, p_az = axis_z;
    bool anchorReady=true;
    bool rotate=false;
    UEVR_Quaternionf gripNow{};
    UEVR_Vector3f pivot{};
    float plane_w = 1.0f, plane_h = 1.0f;

    if (!m_ui_only && m_ui_hand_enabled && !m_menu_mode) {
        m_gesture_timer += delta;

        float g = -1.0f;
        UEVR_Vector3f left_pos{};
        UEVR_Quaternionf left_q{};
        bool aimValid=false;
        auto goodPose=[](const UEVR_Vector3f& p,const UEVR_Quaternionf& q){
            const auto n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
            return n>0.8f && n<1.2f && std::isfinite(v_dot(p,p));
        };
        if (gesture_idx != -1) {
            vr->get_aim_pose(gesture_idx, &left_pos, &left_q);
            aimValid=goodPose(left_pos,left_q);
            left_q = q_normalize(left_q);
            const UEVR_Vector3f ctrl_up = q_rotate(left_q, { 0.0f, 1.0f, 0.0f });
            const UEVR_Vector3f to_hmd = v_norm(v_sub(hmd_pos, left_pos));
            g = v_dot(ctrl_up, to_hmd);
            if (m_ui_gesture_outward) g = -g;
        }

        bool want = m_hand_ui_shown;

        if (m_auto_show_req) {
            m_auto_show_req = false;
            if (!m_hand_ui_shown) { want = true; m_gesture_timer = m_ui_hand_dwell; }
        }
        if (m_auto_hide_req) {
            m_auto_hide_req = false;
            if (m_hand_ui_shown) { want = false; m_gesture_timer = m_ui_hand_dwell; }
        }

        if (m_ui_toggle_mask == 0) {
            if (!m_hand_ui_shown && g > m_ui_hand_on)  want = true;
            if (m_hand_ui_shown && g < m_ui_hand_off) want = false;
        }
        else {
            const bool pressed = (m_buttons & m_ui_toggle_mask) != 0;
            if (pressed && !m_ui_toggle_was) {
                const bool closing_popup = m_hand_ui_shown && m_panel_from_popup;
                want = !m_hand_ui_shown;
                if (m_hand_ui_shown) {
                    API::get()->log_info("[Motion2Mouse] Panel schliesst: Grund=Toggle-Button");
                }
                m_panel_from_popup = false;

                if (closing_popup) {
                    if (m_popup_x_closes) tap_key(m_popup_close_vk);
                    if (m_paused_by_popup) {
                        tap_key(m_popup_pause_vk);
                        m_paused_by_popup = false;
                    }
                }
            }
            m_ui_toggle_was = pressed;
            m_gesture_timer = m_ui_hand_dwell;
        }

        if (want != m_hand_ui_shown && m_gesture_timer >= m_ui_hand_dwell) {
            if(m_mlGuard){
                // Release at the old coordinates before changing the receiving surface.
                cancel_mouse("panelSwitch");
                if(want && m_overlay_hid){
                    list_restore(m_overlay_hide,m_overlay_saved);
                    m_overlay_hid=false;
                }
            }
            m_hand_ui_shown = want;
            if(m_mlGuard && !m_popup_solo_active){
                // Never let the slow poll save our own HitTestInvisible state.
                if(!want)shield_build_menu(false);
                sync_world_hud();
                if(want)shield_build_menu(false);
            }
            m_gesture_timer = 0.0f;
            m_have_smooth = false;
            m_click_close_pending = false; // Zustandswechsel bricht Pending ab

            if (m_hand_ui_shown) {
                if(m_spatial.active){
                    m_hand_center=m_spatial.center;
                    replace_panel_static();
                }
                else if (m_panel_mode == PanelMode::Gaze) {
                    const UEVR_Vector3f gaze = v_norm(q_rotate(hmd_q, { 0.0f, 0.0f, -1.0f }));
                    UEVR_Vector3f c = v_add(hmd_pos, v_scale(gaze, m_ui_view_dist));
                    const UEVR_Vector3f d = v_sub(c, standing_origin);
                    push_ui_mod_values(false, -v_dot(d, axis_z), m_ui_hand_size, v_dot(d, axis_right), v_dot(d, axis_up));
                    m_hand_center = c;
                }
                else if (m_panel_mode == PanelMode::View) {
                    push_ui_mod_values(true, m_ui_view_dist, m_ui_hand_size, 0.0f, m_ui_view_y);
                }
                else {
                    m_calibrated=false;m_anchor_valid=false; // resolve below, also after temporarily losing tracking
                }
                m_hand_ui_parked = false;
            }
            else {
                push_ui_mod_values(false, m_park_dist, m_park_size, m_park_x, m_park_y);
                m_hand_ui_parked = true;
            }

            // v39 KONFLIKT-FIX: Wenn der Popup-Watch schon pausiert hat
            // (popup_pause=1), darf der Panel-Oeffner NICHT nochmal SPACE
            // tippen - zwei Taps = Pause sofort wieder aufgehoben, und
            // beide Besitz-Flags gerieten beim Schliessen ueber Kreuz.
            // Es pausiert immer nur EINER: der Popup-Watch hat Vorrang.
            if (m_ui_pause && !m_paused_by_popup) {
                if (m_hand_ui_shown && m_panel_from_popup && route::autoPause(m_mlGuard,m_mixed)) {
                    send_key(m_ui_pause_vk, true); send_key(m_ui_pause_vk, false);
                    m_paused_by_panel = true;
                }
                else if (!m_hand_ui_shown && m_paused_by_panel) {
                    send_key(m_ui_pause_vk, true); send_key(m_ui_pause_vk, false);
                    m_paused_by_panel = false;
                }
            }
            else if (m_ui_pause && !m_hand_ui_shown && m_paused_by_panel) {
                // Aufraeumpfad: Panel-Pause zuruecknehmen, auch wenn der
                // Popup-Watch inzwischen selbst pausiert hat
                send_key(m_ui_pause_vk, true); send_key(m_ui_pause_vk, false);
                m_paused_by_panel = false;
            }

            if (m_haptics && m_panel_haptics) {
                const auto left_src = m_left_handed ? vr->get_right_joystick_source() : vr->get_left_joystick_source();
                if (m_hand_ui_shown) {
                    vr->trigger_haptic_vibration(0.0f, 0.08f, 200.0f, 0.6f, left_src);
                }
                else {
                    vr->trigger_haptic_vibration(0.0f, 0.04f, 150.0f, 0.3f, left_src);
                }
            }

            // v26: optional panel tilt (experimental, see set_slate_pitch)
            if (m_panel_pitch != 0.0f) {
                set_slate_pitch(m_hand_ui_shown ? m_panel_pitch : 0.0f);
            }
        }

        use_slate_mapping = m_hand_ui_shown;

        if (use_slate_mapping) {
            if(!m_spatial.active && m_panel_mode==PanelMode::Hand){
                UEVR_Vector3f grip{}; UEVR_Quaternionf gripQ{};
                if(gesture_idx!=-1 && vr->get_grip_pose)vr->get_grip_pose(gesture_idx,&grip,&gripQ);
                const bool valid=goodPose(grip,gripQ);
                anchorReady=valid || aimValid;
                rotate=m_freeHand && m_mlGuard && target::enabled;
                if(rotate){
                    anchorReady=valid;
                    if(valid){
                        gripNow=q_normalize(gripQ);
                        pivot=grip;
                        if(!m_calibrated){m_gripZero=gripNow;m_calibrated=true;}
                    }
                }else m_calibrated=false;
                // OpenVR slate uses standing origin plus inverse rotation offset.
                // Keep it upright. One shared center for render and cursor plane.
                if(valid || aimValid){
                    auto d=v_sub(valid?grip:left_pos,standing_origin);
                    UEVR_Vector3f local{v_dot(d,axis_right)+(m_left_handed?-m_ui_hand_side:m_ui_hand_side),
                        v_dot(d,axis_up)+m_ui_hand_lift+m_ui_hand_size*0.5f,v_dot(d,axis_z)-m_ui_hand_forward};
                    auto diff=v_sub(local,m_panel_local);
                    if(!m_anchor_valid || v_dot(diff,diff)>0.000004f){
                        push_ui_mod_values(false,-local.z,m_ui_hand_size,local.x,local.y);
                        m_panel_local=local;
                        m_anchor_valid=true;
                    }
                }
                if(m_anchor_valid){
                    m_hand_center=v_add(standing_origin,q_rotate(qref,m_panel_local));
                }else{
                    // No usable controller at open: keep the panel reachable until tracking returns.
                    m_hand_center=v_sub(hmd_pos,v_scale(axis_z,m_ui_view_dist));
                    auto d=v_sub(m_hand_center,standing_origin);
                    push_ui_mod_values(false,-v_dot(d,axis_z),m_ui_hand_size,v_dot(d,axis_right),v_dot(d,axis_up));
                }
                if(diag::sampling() && diag::options.tracking)
                    API::get()->log_info("[M2M2] panel index=%d anchor=%s grip=%.3f,%.3f,%.3f aim=%.3f,%.3f,%.3f center=%.3f,%.3f,%.3f size=%.3f",
                      gesture_idx,valid?"grip":aimValid?"aim":m_anchor_valid?"hold":"fallback",grip.x,grip.y,grip.z,left_pos.x,left_pos.y,left_pos.z,
                      m_hand_center.x,m_hand_center.y,m_hand_center.z,m_ui_hand_size);
            }
            plane_h = m_ui_hand_size;
            plane_w = m_ui_hand_size * get_game_aspect();

            if (m_panel_mode == PanelMode::View) {
                p_ar = q_rotate(hmd_q, { 1.0f, 0.0f, 0.0f });
                p_au = q_rotate(hmd_q, { 0.0f, 1.0f, 0.0f });
                p_az = q_rotate(hmd_q, { 0.0f, 0.0f, 1.0f });
                plane_center = hmd_pos;
                plane_center = v_sub(plane_center, v_scale(p_az, m_ui_view_dist));
                plane_center = v_add(plane_center, v_scale(p_au, m_ui_view_y));
            }
            else {
                plane_center = m_hand_center;
            }
        }
    }
    else {
        bool r3_pressed = (m_buttons & 0x0080) != 0;
        if (m_ui_only) r3_pressed = false; // UI-only: never leave slate mode
        if (r3_pressed && !m_r3_was_pressed) {
            m_world_mode = !m_world_mode;
            m_have_smooth = false;
        }
        m_r3_was_pressed = r3_pressed;
        use_slate_mapping = !m_world_mode;

        if (use_slate_mapping) {
            UEVR_Vector3f base_pos{};
            if (m_ui_follows_view) {
                p_ar = q_rotate(hmd_q, { 1.0f, 0.0f, 0.0f });
                p_au = q_rotate(hmd_q, { 0.0f, 1.0f, 0.0f });
                p_az = q_rotate(hmd_q, { 0.0f, 0.0f, 1.0f });
                base_pos = hmd_pos;
            }
            else {
                base_pos = standing_origin;
            }

            plane_center = base_pos;
            plane_center = v_sub(plane_center, v_scale(p_az, m_ui_distance));
            plane_center = v_add(plane_center, v_scale(p_ar, m_ui_x_offset));
            plane_center = v_add(plane_center, v_scale(p_au, m_ui_y_offset));

            plane_h = m_ui_size;
            plane_w = m_ui_size * get_game_aspect();
        }
    }

    // ============================================================
    // DRAG-OVERLAY-MAPPING (v23): waehrend das Rechteck-Overlay steht,
    // trifft der Laser eine FLACHE Quad-Flaeche - die Welt-Projektion
    // (Spielkamera) und die Quad-Geometrie sind aber verschieden ->
    // der Cursor sass neben dem Strahl. drag_overlay_map=quad (Standard)
    // schaltet das Ziel-Mapping auf Laser x Overlay-Quad um: der Cursor
    // klebt exakt unter dem Strahl. drag_overlay_map=world behaelt die
    // alte Welt-Projektion bei.
    // ============================================================
    if (m_drag_overlay_active && m_drag_map_quad) {
        use_slate_mapping = true;
        // static quad: recenter axes (the slate always faces recenter-
        // forward) + the center stored at drag start
        p_ar = axis_right;
        p_au = axis_up;
        p_az = axis_z;
        plane_center = m_ov_center;
        plane_h = m_drag_overlay_size;
        plane_w = m_drag_overlay_size * get_game_aspect();
    }

    // ============================================================
    // TILTED-SLATE AWARENESS (v28): if UEVR tilts the quad (auto
    // adjust) or the user set a fixed pitch, rebuild the mapping
    // plane's axes so laser x plane matches the VISIBLE quad again -
    // on every slate window (menu, panel, overlay).
    // ============================================================
    if (use_slate_mapping && !rotate) {
        if (m_slate_face_hmd) {
            UEVR_Vector3f n = v_sub(hmd_pos, plane_center);
            const float nl = std::sqrt(v_dot(n, n));
            if (nl > 1e-4f) {
                n = v_scale(n, 1.0f / nl);
                UEVR_Vector3f r = v_cross(p_au, n);
                const float rl = std::sqrt(v_dot(r, r));
                if (rl > 1e-4f) {
                    r = v_scale(r, 1.0f / rl);
                    p_az = n;
                    p_ar = r;
                    p_au = v_norm(v_cross(p_az, p_ar));
                }
            }
        }
        if (m_slate_pitch != 0.0f) {
            const float h = m_slate_pitch * 0.0174532925f * 0.5f;
            const float s = std::sin(h), c = std::cos(h);
            const UEVR_Quaternionf q{ c, p_ar.x * s, p_ar.y * s, p_ar.z * s };
            p_au = q_rotate(q, p_au);
            p_az = q_rotate(q, p_az);
        }
    }

    // ============================================================
    // ZIELBERECHNUNG
    // ============================================================
    bool got_target = false;
    float nx = 0.5f, ny = 0.5f;

    if(rotate && anchorReady){
        const float h=m_ntPitch*.00872664626f;
        const UEVR_Quaternionf pitch{std::cos(h),p_ar.x*std::sin(h),p_ar.y*std::sin(h),p_ar.z*std::sin(h)};
        auto turn=[&](UEVR_Vector3f a){
            return target::gripTurn(a,m_gripZero,gripNow,pitch);
        };
        // Use the unsmoothed Grip translation. The old upright anchor has a
        // dead band and must not affect the pivot while the hand is turning.
        const auto offset=v_add(v_scale(p_ar,m_left_handed?-m_ui_hand_side:m_ui_hand_side),
            v_sub(v_scale(p_au,m_ui_hand_lift+m_ui_hand_size*.5f),v_scale(p_az,m_ui_hand_forward)));
        plane_center=v_add(pivot,turn(offset));
        p_ar=turn(p_ar);p_au=turn(p_au);p_az=turn(p_az);
        if(diag::sampling() && diag::options.tracking)
            API::get()->log_info("[M2M2] gripPose xyz=%.4f,%.4f,%.4f wxyz=%.5f,%.5f,%.5f,%.5f det=%.5f",
                pivot.x,pivot.y,pivot.z,gripNow.w,gripNow.x,gripNow.y,gripNow.z,v_dot(v_cross(p_ar,p_au),p_az));
    }
    const bool fixed=m_spatial.active && use_slate_mapping && m_hand_ui_shown && !m_drag_overlay_active;
    if(fixed){
        plane_center=m_spatial.center;p_ar=m_spatial.right;p_au=m_spatial.up;p_az=m_spatial.normal;
        anchorReady=hmdNorm>.8f && hmdNorm<1.2f;
    }
    m_sampleAt=GetTickCount64();
    target::pose(hand_pos,fwd,hmd_pos,anchorReady && aimSq>0.8f && aimSq<1.2f);
    if(target::enabled)target::mapView(m_menu_mode?-1:diag::mapState());
    if(target::enabled && use_slate_mapping && !m_drag_overlay_active){
        const bool mixed=m_mlGuard && m_mixed && m_hand_ui_shown && !m_tetris_active_now &&
            m_panel_mode!=PanelMode::View && route::allowOutside(m_popupState,
                m_panel_from_popup || m_popup_solo_active || m_any_open_last,
                m_paused_by_panel || m_paused_by_popup,m_menu_mode);
        use_slate_mapping=target::panel(fixed?"spatial":m_hand_ui_shown?(m_panel_mode==PanelMode::Hand?"hand":m_panel_mode==PanelMode::Gaze?"gaze":"view"):"menu",
            plane_center,p_ar,p_au,p_az,plane_w,plane_h,nx,ny,got_target,rotate || fixed,mixed);
        if(spatialCmd=="pin" && spatialAllowed && m_hand_ui_shown && !m_panel_from_popup &&
           m_panel_mode!=PanelMode::View){
            UEVR_Vector3f c{},r{},up{},n{};
            bool ok=target::snapshot(c,r,up,n) && m_spatial.pin(c,r,up,n,standing_origin,m_lastPawn);
            if(ok){m_hand_center=c;m_armed=false;}
            API::get()->log_info("[M2M2] spatial capture=%d",ok);
        }
    }
    else if (use_slate_mapping) {
        const float denom = v_dot(fwd, p_az);
        if (denom < -1e-4f) {
            const float t = v_dot(v_sub(plane_center, hand_pos), p_az) / denom;
            if (t > 0.0f) {
                const UEVR_Vector3f hit = v_add(hand_pos, v_scale(fwd, t));
                const UEVR_Vector3f local = v_sub(hit, plane_center);

                nx = 0.5f + v_dot(local, p_ar) / plane_w;
                ny = 0.5f - v_dot(local, p_au) / plane_h;
                got_target = true;
            }
        }
    }
    if(!use_slate_mapping){
        const float f = -v_dot(fwd, axis_z);
        const float r = v_dot(fwd, axis_right);
        const float u = v_dot(fwd, axis_up);

        if (f > 1e-4f) {
            if((target::enabled || (diag::sampling() && diag::options.raycast)) && !m_menu_mode && (!m_hand_ui_shown || target::outside()) &&
               (!m_drag_overlay_active || (m_mlGuard && !m_drag_map_quad)) && aimSq>0.8f && aimSq<1.2f){
                auto relative=v_sub(hand_pos,standing_origin);
                target::local(-v_dot(relative,axis_z),v_dot(relative,axis_right),v_dot(relative,axis_up),
                              v_scale(axis_z,-1.f),axis_right,axis_up);
                diag::controller(-v_dot(relative,axis_z),v_dot(relative,axis_right),v_dot(relative,axis_up));
            }
            if (m_use_engine_projection && engine_project(r, u, f, nx, ny)) {
                got_target = true;
            }
            else {
                const float aspect = get_game_aspect();
                const float tan_h = std::tan(m_world_fov_deg * 3.1415926535f / 180.0f * 0.5f);
                const float tan_v = tan_h / aspect;
                nx = 0.5f + (r / f) / (2.0f * tan_h);
                ny = 0.5f - (u / f) / (2.0f * tan_v);
                got_target = true;
            }
        }
    }

    // ============================================================
    got_target=got_target && std::isfinite(nx) && std::isfinite(ny);
    const auto rawX=nx,rawY=ny;
    diag::projection(use_slate_mapping,got_target,nx,ny);
    // HOVER-EINRASTEN + HAPTIK (v14): Das Spiel meldet selbst, wenn
    // der Cursor etwas Auswaehlbares trifft - in Manor Lords erscheint
    // dann der Tooltip (whiteTooltipBorder). Wir beobachten dessen
    // Sichtbarkeit: wird er sichtbar -> kurzer Haptik-Puls am Laser-
    // Controller ("eingerastet"), und solange er sichtbar ist, wird
    // der Cursor traege/klebrig (cursor_snap) - er rastet weich auf
    // dem Ziel ein statt darueber hinwegzurutschen.
    // ============================================================
    m_hover_timer += delta;
    if (m_hover_timer > 0.08f) {
        m_hover_timer = 0.0f;
        bool hovering = false;
        if (m_hover_haptics || m_cursor_snap) {
            if (m_mainui != nullptr && API::UObjectHook::exists(m_mainui) && !m_hover_widget.empty()) {
                auto hw = read_optional<API::UObject*>(m_mainui, m_hover_widget.c_str());
                if (hw != nullptr) {
                    const int vis = widget_get_visibility(hw);
                    hovering = (vis == 0 || vis == 3 || vis == 4); // Visible-Varianten
                }
            }
        }
        if (hovering && !m_hovering && m_hover_haptics && m_haptics &&
            (m_panel_haptics || !m_hand_ui_shown)) {
            // Einrast-Puls am Laser-Controller (kurz und knackig)
            const auto src = m_left_handed ? vr->get_left_joystick_source() : vr->get_right_joystick_source();
            vr->trigger_haptic_vibration(0.0f, 0.03f, 250.0f, m_hover_strength, src);
        }
        m_hovering = hovering;
    }

    // ============================================================
    // SMOOTHING + CURSOR-AUSGABE
    // ============================================================
    const bool safeProjection=!m_mlGuard || target::inPanel() || route::safe(nx,ny);
    if(!safeProjection || !got_target)m_have_smooth=false;
    if (got_target && safeProjection) {
        // v25/v26: calibration offsets - the global pair applies to all
        // slate windows, PLUS the per-window pair for the active context
        if (use_slate_mapping && !target::inPanel()) {
            nx += m_cur_off_x;
            ny += m_cur_off_y;
            if (m_drag_overlay_active) {
                nx += m_off_drag_x;  ny += m_off_drag_y;
            }
            else if (m_hand_ui_shown) {
                nx += m_off_panel_x; ny += m_off_panel_y;
            }
            else {
                nx += m_off_menu_x;  ny += m_off_menu_y;
            }
        }

        nx = (std::max)(0.0f, (std::min)(1.0f, nx));
        ny = (std::max)(0.0f, (std::min)(1.0f, ny));

        // cursor_snap: ueber einem Ziel wird der Cursor "schwerer"
        // (Zeitkonstante x Faktor) -> weiches Einrasten. Gilt nur im
        // Weltmodus - im Panel soll der Cursor flink bleiben.
        float tau = m_smoothing_tau;
        if (m_cursor_snap && m_hovering && !m_hand_ui_shown) {
            tau *= m_cursor_snap_factor;
        }
        // Drag-/box-select assist (v17): while LMB is held, the cursor
        // gets steadier (tau x drag_smooth) so the selection rectangle
        // does not jitter with your hand.
        if (m_drag_assist && m_lmb_held) {
            tau *= m_drag_smooth;
        }

        if (target::inPanel() || !m_have_smooth || tau <= 0.0001f) {
            m_smooth_x = nx;
            m_smooth_y = ny;
            m_have_smooth = true;
        }
        else {
            const float alpha = 1.0f - std::exp(-delta / tau);
            m_smooth_x += (nx - m_smooth_x) * alpha;
            m_smooth_y += (ny - m_smooth_y) * alpha;
        }

        // Drag-assist click lock (v17): freeze the cursor for the first
        // drag_lock_ms after LMB down - hand jitter can no longer turn a
        // click into an accidental micro-drag.
        if (!target::inPanel() && m_drag_assist&& m_lmb_held&& m_drag_t < m_drag_lock) {
            m_smooth_x = m_drag_sx;
            m_smooth_y = m_drag_sy;
        }

    }
    prepare_route(got_target,rawX,rawY);
    m_projectImpact=m_mlGuard && got_target && m_ext_cursor && m_routeOK && target::correctOutside()
        && !m_lmb_held && !m_routes[0].sent;
    if (!m_projectImpact && got_target && m_ext_cursor && (!m_mlGuard || m_routeOK)) output_cursor(m_smooth_x, m_smooth_y);

    // v33: Hand-Tetris (setzt m_tetris_active_now und bewegt Widgets)
    update_tetris();

    // ============================================================
    // BINDINGS
    // ============================================================
    const SHORT dz = m_stick_deadzone;

    const bool p_trig_r = m_rtrig > m_trigger_threshold;
    const bool p_grip_r = (m_buttons & 0x0200) != 0;
    m_trig_r_now = p_trig_r; // v45: fuer ground_rect_source / overlay_source
    m_grip_r_now = p_grip_r;
    const bool p_grip_l = (m_buttons & 0x0100) != 0;

    // ============================================================
    // CHORD-LAYER (v31): LINKER GRIP gehalten = zweite Ebene.
    // Linker Grip + rechter Trigger -> m_bind_chord (Standard: lmb,
    // GEHALTEN solange der Trigger gedrueckt ist) = Auswahlrechteck
    // ziehen. Waehrend der Grip gehalten wird, ist der rechte
    // Trigger von seiner Normalbelegung (rmb) getrennt.
    //   chord_grip=tap  (Standard): kurzer Grip-Tap OHNE Chord
    //       feuert beim Loslassen die Grip-Belegung (mmb) als Tap.
    //   chord_grip=pass: Grip-Belegung (mmb) bleibt voll gehalten.
    //   chord_grip=off : Grip-Belegung waehrend Chord komplett aus.
    // ============================================================
    bool chord_lmb = false;
    bool trig_r_blocked = false;
    bool grip_l_blocked = false;
    if (m_chord_enabled) {
        if (p_grip_l) {
            if (!m_chord_was) { m_chord_t = 0.0f; m_chord_used = false; }
            m_chord_t += delta;
            trig_r_blocked = true;                  // Trigger gehoert dem Chord
            if (m_chord_grip_mode != 1) grip_l_blocked = true; // ausser 'pass'
            if (p_trig_r) {
                chord_lmb = true;
                m_chord_used = true;
            }
        }
        else if (m_chord_was) {
            // Grip losgelassen: kurzer Tap ohne Chord-Aktion ->
            // die eigentliche Grip-Belegung (mmb) als Tap nachreichen
            if (!m_waitNeutral && m_chord_grip_mode == 0 && !m_chord_used && m_chord_t < m_chord_tap) {
                exec_binding_tap(m_bind_grip_l);
            }
        }
        m_chord_was = p_grip_l;
    }

    // ============================================================
    // GRIP-DRAG (v35): physischer rechter Grip (Slot trigger_r)
    // doppelt belegt - kurzer Tap = normale Belegung (rmb/Info),
    // HALTEN ab grip_drag_ms = LMB gehalten = Rechteck ziehen.
    // Der Trigger bleibt komplett frei fuer normale Klicks.
    // Pausiert, solange der Chord den Slot beansprucht (linker
    // Grip gehalten) oder Hand-Tetris aktiv ist.
    // ============================================================
    if(m_mlGuard){
        // A modifier change must not convert an existing press into a second click.
        // NT2 gives the modifier immediate priority. Both paths own the same
        // logical LMB in that layout, so a hand-off never emits another press.
        bool latched=m_triggerPath.update(p_trig_r,m_chord_enabled && p_grip_l);
        if(m_swap)chord_lmb=latched;
        trig_r_blocked=chord_lmb;
        if(chord_lmb && m_swap)m_trig_r_now=false;
    }
    bool gd_lmb = false;
    bool grip_r_blocked = false;
    if (m_grip_drag && !(m_chord_enabled && p_grip_l) && !m_tetris_active_now) {
        // v41: Weiche liegt wahlweise auf Slot trigger_r ODER grip_r
        // (grip_drag_slot=trigger|grip) - je nachdem, auf welchem Slot
        // der physische Grip beim jeweiligen UEVR-Mapping ankommt.
        const bool src_pressed = m_gd_on_grip ? p_grip_r : p_trig_r;
        if (m_gd_on_grip) grip_r_blocked = true;
        else              trig_r_blocked = true;

        if (src_pressed) {
            if (!m_gd_was) m_gd_t = 0.0f;
            m_gd_t += delta;
            if (m_gd_t >= m_gd_hold) gd_lmb = true;
        }
        else if (m_gd_was) {
            if (m_gd_t < m_gd_hold) {
                // kurzer Tap -> die normale Belegung des Slots (z.B. rmb)
                if(!m_waitNeutral)exec_binding_tap(m_gd_on_grip ? m_bind_grip_r : m_bind_trigger_r);
            }
        }
        m_gd_was = src_pressed;
    }
    else {
        m_gd_was = false;
    }

    // LMB-Kante (steigende Flanke) EINMAL bestimmen - genutzt fuer
    // Auto-Show (Welt) und Klick-schliesst-Panel (Slate).
    // v31: Chord-LMB (Grip+Trigger) zaehlt als linke Maustaste.
    const bool lmb_edge = !(m_mlGuard && m_primary.held) && (
        (m_bind_trigger_r.type == BindType::MouseLeft && !trig_r_blocked && p_trig_r && !m_bind_trigger_r.held) ||
        (m_bind_grip_r.type == BindType::MouseLeft && !grip_r_blocked && p_grip_r && !m_bind_grip_r.held) ||
        (m_bind_chord.type == BindType::MouseLeft && chord_lmb && !m_bind_chord.held) ||
        (m_bind_gdrag.type == BindType::MouseLeft && gd_lmb && !m_bind_gdrag.held));

    // Drag-assist state (v17) - v31: Chord-LMB haelt Drag-Assist +
    // Drag-Overlay am Leben (Rechteck ziehen mit Grip+Trigger)
    {
        const bool lmb_now =
            (m_bind_trigger_r.type == BindType::MouseLeft && !trig_r_blocked && p_trig_r) ||
            (m_bind_grip_r.type == BindType::MouseLeft && !grip_r_blocked && p_grip_r) ||
            (m_bind_chord.type == BindType::MouseLeft && chord_lmb) ||
            (m_bind_gdrag.type == BindType::MouseLeft && gd_lmb);
        if (lmb_now && !m_lmb_held) {
            m_drag_sx = m_smooth_x;
            m_drag_sy = m_smooth_y;
            m_drag_t = 0.0f;
        }
        if (lmb_now) m_drag_t += delta;
        m_lmb_held = lmb_now;
    }

    // ============================================================
    // LMB-BROADCAST (v32): Zustand fuer motion2mouse_world.lua in
    // eine Datei schreiben (nur bei AENDERUNG - kein Datei-Spam).
    // Grund: xinput_block nullt den Gamepad-Status, das Lua-Skript
    // kann Grip+Trigger nicht mehr selbst lesen. "1" = linke Maus-
    // taste wird im WELTMODUS gehalten (Trigger ODER Chord) ->
    // das 3D-Bodenrechteck darf zeichnen. Panel/Menue senden "0".
    // ============================================================
    {
        // v45: das Bodenrechteck folgt der konfigurierten Quelle
        // (ground_rect_source) - Standard lmb = altes Verhalten.
        const bool rect_held =
            (m_ground_rect_src == SrcSel::Trigger) ? m_trig_r_now :
            (m_ground_rect_src == SrcSel::Grip)    ? m_grip_r_now : m_lmb_held;
        static bool startedOnUI=false;
        if(!rect_held)startedOnUI=false;
        else if(target::inPanel() || target::gate.blocked)startedOnUI=true;
        const bool world_lmb = rect_held && (!m_mlGuard || m_routes[0].sent) && !startedOnUI && !m_hand_ui_shown && !m_menu_mode;
        if (world_lmb != m_lmb_file_state) {
            m_lmb_file_state = world_lmb;

            // UEVRs Lua-io ist auf den PROFILORDNER gesandboxt - eine
            // Datei im Spiel-CWD sieht das Skript nie (bewiesen durch
            // 'bridge not seen'). Der data-Ordner des Profils ist der
            // Kanal, der nachweislich funktioniert (json.load_file).
            if (m_chord_bcast_path.empty()) {
                namespace fs = std::filesystem;
                std::error_code ec;
                const fs::path profile = fs::path(plugin_dir_file("x")).parent_path().parent_path();
                const fs::path data_dir = profile / "data";
                fs::create_directories(data_dir, ec);
                m_chord_bcast_path = (data_dir / "motion2mouse_chord.json").string();
                API::get()->log_info("[Motion2Mouse] LMB-Bridge: %s", m_chord_bcast_path.c_str());
            }
            std::ofstream j(m_chord_bcast_path, std::ios::trunc);
            if (j.good()) j << (world_lmb ? "{\"held\":1}" : "{\"held\":0}");
            j.close(); diag::bridge(world_lmb,j.good());

            if (API::get()->param()->functions->dispatch_lua_event) {
                try { API::get()->dispatch_lua_event("m2m2.chord",world_lmb?"1":"0"); }
                catch (...) { diag::fault(); } // JSON fallback remains available
            }
        }
    }

    // DRAG OVERLAY (v18): show the game's selection rectangle in the
    // world. It is drawn on the UI layer (= slate), which is parked in
    // world mode. Once a REAL drag starts (LMB held past the click
    // lock + visible movement), un-park the slate as a follow-view
    // fullscreen overlay; re-park it the moment LMB is released.
    if (m_drag_overlay && m_ui_hand_enabled && !m_menu_mode && !m_hand_ui_shown) {
        // v45: Overlay-Quelle waehlbar (overlay_source=lmb|trigger|grip).
        // lmb (Standard): wie bisher - echter Drag noetig (Haltezeit +
        // sichtbare Bewegung). trigger/grip: eigener Halte-Timer, KEINE
        // Bewegungsbedingung - der Knopf ist dann ein reiner
        // "Info-Overlay an/aus"-Halteknopf.
        const bool ov_held = (!m_mlGuard || (m_armed && !m_waitNeutral)) && (
            (m_overlay_src == SrcSel::Trigger) ? m_trig_r_now :
            (m_overlay_src == SrcSel::Grip)    ? m_grip_r_now : m_lmb_held);
        bool dragging;
        if (m_overlay_src == SrcSel::Lmb) {
            const float dxm = m_smooth_x - m_drag_sx;
            const float dym = m_smooth_y - m_drag_sy;
            dragging = m_lmb_held && m_drag_t > m_drag_lock &&
                (dxm * dxm + dym * dym) > 0.0004f; // ~2% of screen moved
        }
        else {
            m_ov_src_t = ov_held ? (m_ov_src_t + delta) : 0.0f;
            dragging = ov_held && m_ov_src_t > m_drag_lock;
        }
        if (dragging && !m_drag_overlay_active) {
            // v24: place the overlay like the GAZE PANEL - world-fixed
            // at the view direction of the drag start. UEVR's FollowView
            // lags behind the head (smoothed), so a follow-view quad and
            // our instantaneous math drifted apart -> the cursor seemed
            // to move with the head. A static quad + the proven gaze
            // math keeps the cursor exactly under the beam.
            // v27: anchor at head gaze (default) or at the CONTROLLER
            // aim direction of the drag start - the window then appears
            // right where you are dragging in the world.
            const UEVR_Vector3f dir = m_drag_anchor_laser
                ? fwd
                : v_norm(q_rotate(hmd_q, { 0.0f, 0.0f, -1.0f }));
            const UEVR_Vector3f base = m_drag_anchor_laser ? hand_pos : hmd_pos;
            m_ov_center = v_add(base, v_scale(dir, m_drag_overlay_dist));
            const UEVR_Vector3f d = v_sub(m_ov_center, standing_origin);
            push_ui_mod_values(false, -v_dot(d, axis_z), m_drag_overlay_size,
                v_dot(d, axis_right), v_dot(d, axis_up));
            m_drag_overlay_active = true;
            if (m_drag_pitch != 0.0f) set_slate_pitch(m_drag_pitch);

            // v22: a COMPLETELY empty overlay - hide the broad
            // overlay_hide list (quest messages, region panel, cards,
            // tutorials ... everything) while the rectangle is up
            if (m_drag_overlay_clean && !m_popup_solo_active && !m_safe_mode) {
                list_hide(m_overlay_hide, m_overlay_saved);
                m_overlay_hid = true;
            }
        }
        if (!ov_held && m_drag_overlay_active) {
            push_ui_mod_values(false, m_park_dist, m_park_size, m_park_x, m_park_y); // park again
            m_drag_overlay_active = false;
            if (m_drag_pitch != 0.0f) set_slate_pitch(0.0f);

            if (m_overlay_hid) {
                list_restore(m_overlay_hide, m_overlay_saved);
                m_overlay_hid = false;
            }
        }
    }
    else if (m_drag_overlay_active && (m_hand_ui_shown || m_menu_mode)) {
        // v27: FULL cleanup when the panel/menu takes over mid-drag -
        // previously the hidden widgets and a set pitch leaked into the
        // main UI ("the panel cursor felt worse than before").
        m_drag_overlay_active = false;
        if (m_overlay_hid) {
            list_restore(m_overlay_hide, m_overlay_saved);
            m_overlay_hid = false;
        }
        if (m_drag_pitch != 0.0f) set_slate_pitch(0.0f);
    }

    // Auto-Show: Linksklick im WELTMODUS oeffnet das Panel
    if (m_ui_auto_show && m_ui_hand_enabled && !m_hand_ui_shown && lmb_edge && !m_tetris_active_now) {
        m_auto_show_req = true;
    }

    // KLICK-SCHLIESST-PANEL (v12: freie Zonen): Linksklick innerhalb
    // einer ui_click_zone (oder legacy: unterhalb ui_click_close_y)
    // -> Panel schliesst nach kurzer Verzoegerung, damit der Klick noch
    // registriert wird. Zonen so legen, dass NUR "Bau-Klicks" treffen:
    // Strassen-Button im main_tabs_HB + die aufploppenden Gebaeude-Fenster.
    if (!target::outside() && !target::gate.blocked && m_ui_hand_enabled && m_hand_ui_shown && lmb_edge && !m_tetris_active_now) {
        // KLICK-LOGGER: ui_click_log=1 -> Koordinaten jedes Panel-Klicks
        // ins UEVR-Log (normalisiert 0..1) -> Zonen live selbst vermessen
        if (m_click_log) {
            API::get()->log_info("[Motion2Mouse] Panel-Klick bei x=%.3f y=%.3f",
                m_smooth_x, m_smooth_y);
        }

        if (m_click_close) {
            bool hit = false;
            if (!m_click_zones.empty()) {
                for (const auto& z : m_click_zones) {
                    if (m_smooth_x >= z[0] && m_smooth_y >= z[1] &&
                        m_smooth_x <= z[2] && m_smooth_y <= z[3]) {
                        hit = true;
                        break;
                    }
                }
            }
            else {
                hit = (m_smooth_y >= m_click_close_y); // legacy-Fallback
            }

            if (hit) {
                m_click_close_pending = true;
                m_click_close_t = 0.0f;
            }
        }
    }

    if(m_mlGuard && m_bind_chord.type==BindType::MouseLeft && m_bind_gdrag.type==BindType::MouseLeft){
        // Combine chord and primary button as a single held action.
        apply_binding(m_primary,m_lmb_held && !m_tetris_active_now);
        m_bind_chord.held=chord_lmb;
        m_bind_gdrag.held=gd_lmb;
        auto& primary=m_swap?m_bind_grip_r:m_bind_trigger_r;
        primary.held=m_swap?(p_grip_r && !grip_r_blocked):(p_trig_r && !trig_r_blocked);
        auto& secondary=m_swap?m_bind_trigger_r:m_bind_grip_r;
        secondary.held=m_swap?(p_trig_r && !trig_r_blocked):(p_grip_r && !grip_r_blocked);
        apply_binding(m_secondary,secondary.held && !m_tetris_active_now);
    }else{
    apply_binding(m_bind_chord, chord_lmb && !m_tetris_active_now);
    apply_binding(m_bind_gdrag, gd_lmb && !m_tetris_active_now);
    apply_binding(m_bind_trigger_r, p_trig_r && !trig_r_blocked && !m_tetris_active_now);
    apply_binding(m_bind_grip_r, p_grip_r && !grip_r_blocked && !m_tetris_active_now);
    }
    apply_binding(m_bind_trigger_l, m_ltrig > m_trigger_threshold);
    apply_binding(m_bind_grip_l, p_grip_l && !grip_l_blocked);
    apply_binding(m_bind_a, (m_buttons & 0x1000) != 0 && !ui_toggle_uses(0x1000) && !wheel_uses(0x1000) && !uiacc_uses(0x1000));
    apply_binding(m_bind_b, (m_buttons & 0x2000) != 0 && !ui_toggle_uses(0x2000) && !wheel_uses(0x2000) && !uiacc_uses(0x2000));
    apply_binding(m_bind_x, (m_buttons & 0x4000) != 0 && !ui_toggle_uses(0x4000) && !wheel_uses(0x4000) && !uiacc_uses(0x4000));
    apply_binding(m_bind_y, (m_buttons & 0x8000) != 0 && !ui_toggle_uses(0x8000) && !wheel_uses(0x8000) && !uiacc_uses(0x8000));
    apply_binding(m_bind_dpad_up, (m_buttons & 0x0001) != 0);
    apply_binding(m_bind_dpad_down, (m_buttons & 0x0002) != 0);
    apply_binding(m_bind_dpad_left, (m_buttons & 0x0004) != 0 && !m_tetris_active_now);
    apply_binding(m_bind_dpad_right, (m_buttons & 0x0008) != 0 && !m_tetris_active_now);
    apply_binding(m_bind_back, (m_buttons & 0x0020) != 0 && !ui_toggle_uses(0x0020) && !wheel_uses(0x0020) && !uiacc_uses(0x0020));
    apply_binding(m_bind_l3, (m_buttons & 0x0040) != 0 && !ui_toggle_uses(0x0040) && !wheel_uses(0x0040) && !uiacc_uses(0x0040));

    // v28: classic RTS edge scrolling - in world mode, the cursor near
    // a screen edge holds the matching pan key (same keys as the stick)
    bool eg_l = false, eg_r = false, eg_u = false, eg_d = false;
    if (m_edge_scroll && !use_slate_mapping && !m_menu_mode && m_have_smooth) {
        eg_l = m_smooth_x <= m_edge_margin;
        eg_r = m_smooth_x >= 1.0f - m_edge_margin;
        eg_u = m_smooth_y <= m_edge_margin;
        eg_d = m_smooth_y >= 1.0f - m_edge_margin;
    }

    apply_binding(m_bind_lstick_up, (m_thumb_ly > dz) || eg_u);
    apply_binding(m_bind_lstick_down, (m_thumb_ly < -dz) || eg_d);
    apply_binding(m_bind_lstick_left, (m_thumb_lx < -dz) || eg_l);
    apply_binding(m_bind_lstick_right, (m_thumb_lx > dz) || eg_r);

    // ============================================================
    // UI-ACCESS BUTTON (v22, FPS/3rd person): one press taps the
    // game's UI key (menu/inventory) and optionally pauses; the next
    // press taps it again (closing) and unpauses.
    // ============================================================
    if (m_uiacc_mask != 0) {
        const bool apressed = (m_buttons & m_uiacc_mask) != 0;
        if (apressed && !m_uiacc_was) {
            tap_key(m_uiacc_vk);
            if (m_uiacc_pause) tap_key(m_uiacc_pause_vk);
            m_uiacc_open = !m_uiacc_open;
            if (m_haptics) {
                vr->trigger_haptic_vibration(0.0f, 0.05f, 200.0f, 0.5f,
                    m_left_handed ? vr->get_right_joystick_source() : vr->get_left_joystick_source());
            }
        }
        m_uiacc_was = apressed;
    }

    // ============================================================
    // QUICK-ACTION WHEEL (v17): hold wheel_button + flick the right
    // stick into one of 8 directions. Release the button -> the
    // action of the current sector fires (wheel_1 = up, clockwise).
    // ============================================================
    bool wheel_blocks_stick = false;
    if (m_wheel_enabled) {
        const bool wpressed = (m_buttons & m_wheel_mask) != 0;
        if (wpressed) {
            wheel_blocks_stick = true;
            const float wx = (float)m_thumb_rx;
            const float wy = (float)m_thumb_ry;
            const float mag = std::sqrt(wx * wx + wy * wy);
            int sector = m_wheel_sector;
            if (mag > 16000.0f) {
                float deg = std::atan2(wx, wy) * 57.29578f; // 0 = up, cw
                if (deg < 0.0f) deg += 360.0f;
                sector = (int)((deg + 22.5f) / 45.0f) % 8;
            }
            if (sector != m_wheel_sector) {
                m_wheel_sector = sector;
                if (m_haptics && sector >= 0) {
                    vr->trigger_haptic_vibration(0.0f, 0.02f, 300.0f, 0.35f,
                        m_left_handed ? vr->get_left_joystick_source() : vr->get_right_joystick_source());
                }
            }
            m_wheel_active = true;
        }
        else if (m_wheel_active) {
            if (m_wheel_sector >= 0 && m_wheel_sector < 8) {
                exec_binding_tap(m_wheel[m_wheel_sector]);
                if (m_haptics) {
                    vr->trigger_haptic_vibration(0.0f, 0.05f, 200.0f, 0.6f,
                        m_left_handed ? vr->get_left_joystick_source() : vr->get_right_joystick_source());
                }
            }
            m_wheel_active = false;
            m_wheel_sector = -1;
        }
    }

    // ============================================================
    // SELF-TURN (v11 ausgebaut): rechter Stick X dreht die VR-Sicht
    // um die eigene Achse statt Spiel-Orbit-Tasten zu senden.
    // ============================================================
    if (wheel_blocks_stick) {
        apply_binding(m_bind_rstick_left, false);
        apply_binding(m_bind_rstick_right, false);
    }
    else if (m_rotate_self && (m_rotate_self_in_panel || !m_hand_ui_shown)) {
        float in = 0.0f;
        const SHORT rdz = (m_rotate_self_deadzone > 0) ? m_rotate_self_deadzone : dz;
        if (m_thumb_rx > rdz) in = (float)(m_thumb_rx - rdz) / (float)(32767 - rdz);
        if (m_thumb_rx < -rdz) in = -(float)(-m_thumb_rx - rdz) / (float)(32767 - rdz);

        apply_binding(m_bind_rstick_left, false);
        apply_binding(m_bind_rstick_right, false);

        const float dir = m_rotate_self_invert ? -1.0f : 1.0f;

        if (m_rotate_self_snap_mode) {
            // Snap-Turn: ein Rastschritt pro Ausschlag, Stick muss
            // erst wieder in die Mitte, bevor der naechste kommt.
            if (in == 0.0f) {
                m_snap_ready = true;
            }
            else if (m_snap_ready && std::fabs(in) > 0.5f) {
                m_snap_ready = false;
                rotate_view_yaw(dir * (in > 0.0f ? 1.0f : -1.0f) * m_rotate_self_snap);
                if (m_haptics) {
                    vr->trigger_haptic_vibration(0.0f, 0.03f, 180.0f, 0.4f,
                        m_left_handed ? vr->get_left_joystick_source() : vr->get_right_joystick_source());
                }
            }
        }
        else if (in != 0.0f) {
            rotate_view_yaw(dir * in * m_rotate_self_speed * delta);
        }

        if (!m_rotate_self_logged) {
            m_rotate_self_logged = true;
            API::get()->log_info("[Motion2Mouse] Self-Turn aktiv (mode=%s, order=%d, pivot=%d)",
                m_rotate_self_snap_mode ? "snap" : "smooth",
                m_rotate_self_order ? 1 : 0, m_rotate_self_pivot ? 1 : 0);
        }
    }
    else {
        apply_binding(m_bind_rstick_left, m_thumb_rx < -dz);
        apply_binding(m_bind_rstick_right, m_thumb_rx > dz);
    }

    // ============================================================
    // MAUSRAD (v11 FIX): Akkumulator + saubere WHEEL_DELTA-Raster.
    // Manor Lords (und andere UE-Spiele) ignorieren krumme Deltas
    // wie 37 - es kommen nur noch Vielfache von 120 raus.
    // ============================================================
    if (m_ext_bindings && !wheel_blocks_stick && std::abs((int)m_thumb_ry) > dz) {
        const float dir = m_scroll_invert ? 1.0f : -1.0f;
        const float norm = (float)m_thumb_ry / 32768.0f;
        // frame-normalisiert (delta*60), damit die Rate bei 60/72/90 Hz gleich ist
        m_scroll_accum += dir * norm * 120.0f * m_scroll_speed * delta * 60.0f;
    }

    while (std::fabs(m_scroll_accum) >= 120.0f) {
        const int step = (m_scroll_accum > 0.0f) ? 120 : -120;
        m_scroll_accum -= (float)step;
        send_wheel(step);
    }
}

void Motion2Mouse::send_wheel(int delta_120) {
    diag::edge(2,delta_120,delta_120>0);
    if (m_scroll_postmessage) {
        HWND hwnd = get_game_window();
        if (hwnd != nullptr) {
            POINT pt{ m_last_client_x, m_last_client_y };
            ClientToScreen(hwnd, &pt);
            // WM_MOUSEWHEEL erwartet SCREEN-Koordinaten im lParam
            PostMessageA(hwnd, WM_MOUSEWHEEL,
                MAKEWPARAM(0, (SHORT)delta_120),
                MAKELPARAM(pt.x, pt.y));
            return;
        }
    }
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_WHEEL;
    input.mi.mouseData = static_cast<DWORD>(static_cast<LONG>(delta_120));
    SendInput(1, &input, sizeof(INPUT));
}

// ------------------------------------------------------------------
// PAK-AUTOINSTALL + Pfad-Helfer
// ------------------------------------------------------------------
std::string Motion2Mouse::plugin_dir_file(const char* name) {
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(&Motion2Mouse::module_anchor), &hm) && hm != nullptr) {
        char p[MAX_PATH]{};
        if (GetModuleFileNameA(hm, p, MAX_PATH) != 0) {
            return (std::filesystem::path(p).parent_path() / name).string();
        }
    }
    return name;
}

const std::string& Motion2Mouse::config_path() {
    if (m_cfg_path.empty()) m_cfg_path = plugin_dir_file("motion2mouse_config.txt");
    return m_cfg_path;
}

void Motion2Mouse::install_paks_from_profile() {
    namespace fs = std::filesystem;
    std::error_code ec;

    HMODULE hm = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(&Motion2Mouse::module_anchor), &hm)) return;
    char dll_path[MAX_PATH]{};
    if (GetModuleFileNameA(hm, dll_path, MAX_PATH) == 0) return;

    const fs::path plugin_dir = fs::path(dll_path).parent_path();
    const fs::path profile_dir = plugin_dir.parent_path();

    char exe_path[MAX_PATH]{};
    if (GetModuleFileNameA(nullptr, exe_path, MAX_PATH) == 0) return;
    const fs::path mods_dir = fs::path(exe_path).parent_path().parent_path().parent_path()
        / "Content" / "Paks" / "~mods";

    for (const fs::path& src_dir : { plugin_dir, profile_dir }) {
        if (!fs::exists(src_dir, ec)) continue;
        for (const auto& entry : fs::directory_iterator(src_dir, ec)) {
            if (ec) break;
            const fs::path p = entry.path();
            std::string ext = to_lower(p.extension().string());
            if (ext != ".pak" && ext != ".utoc" && ext != ".ucas") continue;

            fs::create_directories(mods_dir, ec);
            const fs::path dst = mods_dir / p.filename();

            const bool need_copy = !fs::exists(dst, ec) ||
                fs::file_size(dst, ec) != fs::file_size(p, ec);
            if (need_copy && fs::copy_file(p, dst, fs::copy_options::overwrite_existing, ec)) {
                API::get()->log_info("[Motion2Mouse] Pak installiert: %s -> ~mods (aktiv ab naechstem Start)",
                    p.filename().string().c_str());
            }
        }
    }
}

// ------------------------------------------------------------------
// PLUGIN-EXPORT (genau EINMAL im ganzen Projekt!)
// ------------------------------------------------------------------
std::unique_ptr<Motion2Mouse> g_plugin{ new Motion2Mouse() };

extern "C" __declspec(dllexport) uevr::Plugin* create_plugin() {
    return g_plugin.get();
}
