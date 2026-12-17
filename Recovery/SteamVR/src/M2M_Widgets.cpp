// ============================================================================
// M2M_Widgets.cpp  -  v31 "Chord"  -  WIDGET-WELT
// Popup-Watch (das Spiel steuert das Panel), Solo-Fenster, HUD-Tetris
// (hud_move/hud_scale/widget_tint), Widget-Dump (hud_list), Stereo-Widget-
// Fix, Welt-Hitbox-Fix und die UEVR-Mod-Werte (Slate-Platzierung).
// Gehoert zu: Motion2Mouse.h, Motion2Mouse.cpp, M2M_Input.cpp, M2M_Config.cpp
// ============================================================================

#include "pch.h"
#include "Motion2Mouse.h"
#include "Guarded.hpp"
#include "Diagnostics.h"

// ------------------------------------------------------------------
// WIDGET-WERKZEUGE (Reflection)
// ------------------------------------------------------------------
API::UObject* Motion2Mouse::panel_get_child(API::UObject* panel, int index) {
    auto fn = panel->get_class()->find_function(L"GetChildAt");
    if (fn == nullptr) return nullptr;
    auto p_idx = fn->find_property(L"Index");
    auto p_ret = fn->find_property(L"ReturnValue");
    if (p_idx == nullptr || p_ret == nullptr) return nullptr;

    std::array<uint8_t, 32> buf{};
    std::memcpy(buf.data() + p_idx->get_offset(), &index, sizeof(int));
    panel->call_function(L"GetChildAt", buf.data());

    API::UObject* child = nullptr;
    std::memcpy(&child, buf.data() + p_ret->get_offset(), sizeof(child));
    return child;
}

void Motion2Mouse::widget_set_visibility(API::UObject* w, uint8_t vis) {
    if (w == nullptr) return;
    auto fn = w->get_class()->find_function(L"SetVisibility");
    if (fn == nullptr) return;
    auto p = fn->find_property(L"InVisibility");
    if (p == nullptr) return;

    std::array<uint8_t, 16> buf{};
    buf[p->get_offset()] = vis;
    w->call_function(L"SetVisibility", buf.data());
}

int Motion2Mouse::widget_get_visibility(API::UObject* w) {
    if (w == nullptr) return -1;
    auto fn = w->get_class()->find_function(L"GetVisibility");
    if (fn == nullptr) return -1;
    auto pr = fn->find_property(L"ReturnValue");
    if (pr == nullptr) return -1;
    std::array<uint8_t, 16> buf{};
    w->call_function(L"GetVisibility", buf.data());
    return buf[pr->get_offset()];
}

void Motion2Mouse::widget_set_render_translation(API::UObject* w, float x, float y) {
    if (w == nullptr) return;
    auto fn = w->get_class()->find_function(L"SetRenderTranslation");
    if (fn == nullptr) return;
    auto p = fn->find_property(L"Translation");
    if (p == nullptr) return;

    std::array<uint8_t, 32> buf{};
    if (m_popup_vec2_double) {
        double v[2] = { (double)x, (double)y };
        std::memcpy(buf.data() + p->get_offset(), v, sizeof(v));
    }
    else {
        float v[2] = { x, y };
        std::memcpy(buf.data() + p->get_offset(), v, sizeof(v));
    }
    w->call_function(L"SetRenderTranslation", buf.data());
}

// UWidget::SetRenderScale(FVector2D) per Reflection - fuer hud_scale
void Motion2Mouse::widget_set_render_scale(API::UObject* w, float sx, float sy) {
    if (w == nullptr) return;
    auto fn = w->get_class()->find_function(L"SetRenderScale");
    if (fn == nullptr) return;
    auto p = fn->find_property(L"Scale");
    if (p == nullptr) return;

    std::array<uint8_t, 32> buf{};
    if (m_popup_vec2_double) {
        double v[2] = { (double)sx, (double)sy };
        std::memcpy(buf.data() + p->get_offset(), v, sizeof(v));
    }
    else {
        float v[2] = { sx, sy };
        std::memcpy(buf.data() + p->get_offset(), v, sizeof(v));
    }
    w->call_function(L"SetRenderScale", buf.data());
}

// v23: recolor a widget via reflection - tries SetColorAndOpacity
// (Image/UserWidget, FLinearColor) then SetBrushColor (Border).
void Motion2Mouse::widget_set_tint(API::UObject* w, float r, float g, float b, float a) {
    if (w == nullptr) return;

    const wchar_t* fn_names[2] = { L"SetColorAndOpacity", L"SetBrushColor" };
    const wchar_t* pn_names[2] = { L"InColorAndOpacity", L"InBrushColor" };

    for (int i = 0; i < 2; ++i) {
        auto fn = w->get_class()->find_function(fn_names[i]);
        if (fn == nullptr) continue;
        auto p = fn->find_property(pn_names[i]);
        if (p == nullptr) continue;

        std::array<uint8_t, 32> buf{};
        float col[4] = { r, g, b, a }; // FLinearColor: R,G,B,A floats
        std::memcpy(buf.data() + p->get_offset(), col, sizeof(col));
        w->call_function(fn_names[i], buf.data());
        return;
    }
}

// hud_move-Preset fuer ein Widget nachschlagen (fuer Solo-Restore)
bool Motion2Mouse::find_hud_move(const std::wstring& wprop, float& out_x, float& out_y) {
    for (const auto& mv : m_hud_moves) {
        if (widen(std::get<0>(mv)) == wprop) {
            out_x = std::get<1>(mv);
            out_y = std::get<2>(mv);
            return true;
        }
    }
    return false;
}

// Solo-Modus: HUD-Liste ausblenden. enforce=true (v11) prueft und
// drueckt sie bei jedem Poll erneut weg - das Spiel zeigt z.B. main_tabs_HB
// beim Oeffnen des Baumenues von sich aus wieder an.
// v12: popup_solo_move schiebt die Widgets ZUSAETZLICH 9999 px aus dem
// Bild (SetRenderTranslation bleibt kleben, SetVisibility nicht - das
// Spiel setzt z.B. main_tabs_HB jede Frame wieder auf sichtbar).
int Motion2Mouse::hud_snapshot(API::UObject* w,int vis) const {
    const auto id=reinterpret_cast<uintptr_t>(w);
    for(int i=0;i<4;i++)if(id && id==m_savedWidget[i])
        return route::snapshot(vis,true,m_savedVisibility[i]);
    return vis;
}

void Motion2Mouse::solo_hide_widgets(bool first_time) {
    if (m_mainui == nullptr) return;
    if (first_time) m_popup_hide_saved.assign(m_popup_hide.size(), 255);

    for (size_t i = 0; i < m_popup_hide.size(); ++i) {
        auto w = read_optional<API::UObject*>(m_mainui, m_popup_hide[i].c_str());
        if (w == nullptr) continue;
        const int vis = widget_get_visibility(w);
        if (first_time && i < m_popup_hide_saved.size()) {
            m_popup_hide_saved[i] = (vis >= 0) ? (uint8_t)hud_snapshot(w,vis) : 255;
        }
        if (vis != 1) widget_set_visibility(w, 1); // 1 = Collapsed

        // Sturkoepfe (main_tabs_HB!) physisch aus dem Bild schieben -
        // Translation ueberschreibt das Spiel nicht.
        if (m_popup_solo_move) {
            float bx = 0.0f, by = 0.0f;
            find_hud_move(m_popup_hide[i], bx, by);
            widget_set_render_translation(w, bx, by + 9999.0f);
        }
    }
}

// Solo-Ende: Sichtbarkeit UND Position wiederherstellen (hud_move-
// Preset, falls vorhanden, sonst 0,0).
// v13: NIE auf Collapsed(1)/Hidden(2) zurueckstellen - wenn der
// gesicherte Wert fehlt oder "unsichtbar" ist (weil die Sicherung
// ein bereits verstecktes Widget erwischt hat), ist der Fallback
// SelfHitTestInvisible(4) = sichtbar. Ein HUD gehoert ins Bild.
void Motion2Mouse::solo_restore_widgets() {
    if (m_mainui == nullptr) return;
    for (size_t i = 0; i < m_popup_hide.size(); ++i) {
        auto w = read_optional<API::UObject*>(m_mainui, m_popup_hide[i].c_str());
        if (w == nullptr) continue;

        uint8_t vis = 4; // SelfHitTestInvisible
        if (i < m_popup_hide_saved.size()) {
            const uint8_t s = m_popup_hide_saved[i];
            if (s != 255 && s != 1 && s != 2) vis = s;
        }
        widget_set_visibility(w, vis);

        if (m_popup_solo_move) {
            float bx = 0.0f, by = 0.0f;
            find_hud_move(m_popup_hide[i], bx, by);
            widget_set_render_translation(w, bx, by);
        }
    }
}

// WIDGET-DUMP (v13): laeuft die Property-Liste der Haupt-UI-Klasse
// (inkl. Basisklassen) ab und loggt jede Object-Property, die auf ein
// lebendes UObject zeigt: Name, Klasse, Sichtbarkeit. Damit findest du
// die ECHTEN Namen der Bauleiste und des Jahreszeiten-Widgets fuer
// hud_move / hud_scale / popup_hide.
void Motion2Mouse::dump_mainui_widgets() {
    if (m_mainui == nullptr) return;
    API::get()->log_info("[Motion2Mouse] ===== HUD-LISTE (hud_list=1) =====");

    int found = 0;
    for (API::UStruct* st = m_mainui->get_class(); st != nullptr; st = st->get_super_struct()) {
        for (auto field = st->get_child_properties(); field != nullptr; field = field->get_next()) {
            auto fname = field->get_fname();
            if (fname == nullptr) continue;
            const std::wstring wname = fname->to_string();
            if (wname.empty()) continue;

            if (!field->get_class() || field->get_class()->get_name()!=L"ObjectProperty") continue;
            API::UObject* obj = read_optional<API::UObject*>(m_mainui, wname.c_str());
            if (obj == nullptr || !API::UObjectHook::exists(obj)) continue;

            auto ocls = obj->get_class();
            if (ocls == nullptr) continue;
            const std::wstring wcls = ocls->get_fname()->to_string();

            // Nur Widget-artige Objekte loggen (alles andere ist Rauschen)
            const std::string cls = narrow(wcls);
            if (cls.find("Widget") == std::string::npos &&
                cls.find("Panel") == std::string::npos &&
                cls.find("Canvas") == std::string::npos &&
                cls.find("Box") == std::string::npos &&
                cls.find("Overlay") == std::string::npos &&
                cls.find("Border") == std::string::npos &&
                cls.find("Button") == std::string::npos &&
                cls.find("Text") == std::string::npos &&
                cls.find("Image") == std::string::npos) continue;

            const int vis = widget_get_visibility(obj);
            API::get()->log_info("[Motion2Mouse]   %-36s  klasse=%-30s vis=%d",
                narrow(wname).c_str(), cls.c_str(), vis);
            ++found;
        }
    }
    API::get()->log_info("[Motion2Mouse] ===== HUD-LISTE ENDE (%d Widgets) - hud_list wieder auf 0 setzen =====", found);
}

// ------------------------------------------------------------------
// STEREO WIDGET FIX (v19): screen-space UWidgetComponents (floating
// resource icons over buildings etc.) are drawn after UEVR's stereo
// split and end up in ONE eye only. Scan every 5 s and flip
// Space=Screen(1) -> World(0) via SetWidgetSpace - they then render
// as real 3D widgets at the building: both eyes, correct depth.
// ------------------------------------------------------------------
void Motion2Mouse::update_widget_space_fix(float delta) {
    if (!m_wspace_fix) return;

    m_wspace_timer += delta;
    if (m_wspace_timer < 5.0f) return;
    m_wspace_timer = 0.0f;

    auto cls = API::get()->find_uobject<API::UClass>(L"Class /Script/UMG.WidgetComponent");
    if (cls == nullptr) return;

    auto objs = cls->get_objects_matching<API::UObject>(false);
    int flipped = 0;

    // v37: EINMAL Bestandsaufnahme loggen - auch wenn nichts geflippt
    // wird. Vorher war der Fix stumm, wenn er nichts fand, und man
    // wusste nie, ob er ueberhaupt lief oder was es zu sehen gibt.
    if (!m_wspace_scan_logged) {
        m_wspace_scan_logged = true;
        int total = 0, screen = 0;
        for (auto* w : objs) {
            if (w == nullptr || !API::UObjectHook::exists(w)) continue;
            ++total;
            if (read_optional<uint8_t>(w, L"Space") == 1) {
                ++screen;
                if (screen <= 20) {
                    std::string nm = narrow(w->get_fname()->to_string());
                    std::string cn = "?";
                    auto widget = read_optional<API::UObject*>(w, L"Widget");
                    if (widget != nullptr && API::UObjectHook::exists(widget)) {
                        cn = narrow(widget->get_class()->get_fname()->to_string());
                    }
                    API::get()->log_info("[Motion2Mouse] Widget-Scan: screen-space '%s' (widget=%s)",
                        nm.c_str(), cn.c_str());
                }
            }
        }
        API::get()->log_info("[Motion2Mouse] Widget-Scan: %d WidgetComponents insgesamt, %d davon screen-space",
            total, screen);
    }

    for (auto* w : objs) {
        if (w == nullptr || !API::UObjectHook::exists(w)) continue;

        // optional filter: only touch components whose name or widget
        // class contains the substring (widget_space_filter)
        if (!m_wspace_filter.empty()) {
            std::string nm = narrow(w->get_fname()->to_string());
            std::transform(nm.begin(), nm.end(), nm.begin(), ::tolower);
            bool hit = nm.find(m_wspace_filter) != std::string::npos;
            if (!hit) {
                auto widget = read_optional<API::UObject*>(w, L"Widget");
                if (widget != nullptr && API::UObjectHook::exists(widget)) {
                    std::string cn = narrow(widget->get_class()->get_fname()->to_string());
                    std::transform(cn.begin(), cn.end(), cn.begin(), ::tolower);
                    hit = cn.find(m_wspace_filter) != std::string::npos;
                }
            }
            if (!hit) continue;
        }

        // Space: EWidgetSpace (uint8) - 0 = World, 1 = Screen
        const uint8_t space = read_optional<uint8_t>(w, L"Space");
        if (space != 1) continue;

        if (!m_wspace_refl_ready) {
            auto fn = w->get_class()->find_function(L"SetWidgetSpace");
            if (fn == nullptr) { m_wspace_fix = false; return; }
            auto p = fn->find_property(L"NewSpace");
            if (p == nullptr) { m_wspace_fix = false; return; }
            m_wspace_param_off = p->get_offset();
            m_wspace_refl_ready = true;
        }

        std::array<uint8_t, 16> buf{};
        buf[m_wspace_param_off] = 0; // EWidgetSpace::World
        w->call_function(L"SetWidgetSpace", buf.data());
        ++flipped;
    }

    if (flipped > 0) {
        m_wspace_flipped += flipped;
        API::get()->log_info("[Motion2Mouse] Stereo-Widget-Fix: %d screen-space widget(s) -> world space (total %d)",
            flipped, m_wspace_flipped);
    }
}

// Generic hide/restore for an arbitrary widget list (v22): visibility
// to Collapsed + shove off-screen; restore to saved vis (never to a
// hidden state) and the hud_move preset position.
void Motion2Mouse::list_hide(const std::vector<std::wstring>& names, std::vector<uint8_t>& saved) {
    if (m_mainui == nullptr) return;
    saved.assign(names.size(), 255);
    for (size_t i = 0; i < names.size(); ++i) {
        auto w = read_optional<API::UObject*>(m_mainui, names[i].c_str());
        if (w == nullptr) continue;
        const int vis = widget_get_visibility(w);
        saved[i] = (vis >= 0) ? (uint8_t)hud_snapshot(w,vis) : 255;
        widget_set_visibility(w, 1);
        float bx = 0.0f, by = 0.0f;
        find_hud_move(names[i], bx, by);
        widget_set_render_translation(w, bx, by + 9999.0f);
    }
}

void Motion2Mouse::list_restore(const std::vector<std::wstring>& names, const std::vector<uint8_t>& saved) {
    if (m_mainui == nullptr) return;
    for (size_t i = 0; i < names.size(); ++i) {
        auto w = read_optional<API::UObject*>(m_mainui, names[i].c_str());
        if (w == nullptr) continue;
        uint8_t vis = 4;
        if (i < saved.size()) {
            const uint8_t s = saved[i];
            if (s != 255 && s != 1 && s != 2) vis = s;
        }
        widget_set_visibility(w, vis);
        float bx = 0.0f, by = 0.0f;
        find_hud_move(names[i], bx, by);
        widget_set_render_translation(w, bx, by);
    }
}

// ------------------------------------------------------------------
// POPUP-WATCH: das Spiel oeffnet ein Fenster -> Panel auf; alle
// Fenster zu -> Panel zu. Plus Solo-Modus, HUD-Tetris-Enforce,
// Welt-Hitbox-Fix und der Widget-Dump.
// ------------------------------------------------------------------
void Motion2Mouse::update_popup_watch(float delta) {
    if (m_ui_only) { m_menu_mode = false; return; } // UI-only: classic slate
    if (m_safe_mode) { m_menu_mode = false; return; } // v22: crash isolation
    if (!m_popup_watch || !m_ui_hand_enabled || m_popup_disabled) {
        m_menu_mode = false;
        return;
    }

    m_popup_timer += delta;
    if (m_popup_timer < 0.3f) return;
    m_popup_timer = 0.0f;

    if (m_mainui != nullptr && !API::UObjectHook::exists(m_mainui)) {
        m_mainui = nullptr;
        m_world_hidden=false;
        m_world_saved.clear();
        for(auto& widget:m_savedWidget)widget=0;
    }

    if (m_mainui == nullptr) {
        m_menu_mode = true;

        m_popup_find_cd -= 0.3f;
        if (m_popup_find_cd > 0.0f) return;
        m_popup_find_cd = 5.0f;

        auto cls = API::get()->find_uobject<API::UClass>(widen(m_popup_class));
        if (cls == nullptr) return;

        // v22: only count attempts while a WORLD is up (a player
        // controller exists) - sitting on the title screen for two
        // minutes must never disable the watch for the whole session
        if (API::get()->get_player_controller(0) == nullptr) return;

        if (++m_popup_find_tries > 24) {
            m_popup_disabled = true;
            API::get()->log_info("[Motion2Mouse] Popup-Watch: Klasse da, aber keine Instanz - deaktiviert");
            return;
        }

        auto objs = cls->get_objects_matching<API::UObject>(false);
        if (objs.empty()) return;

        m_mainui = objs[0];
        m_popup_refl_ready = false;
        m_popup_find_tries = 0;
        m_hud_moves_dirty = true;
        API::get()->log_info("[Motion2Mouse] Popup-Watch aktiv");
    }

    m_menu_mode = (m_mainui == nullptr);
    if (m_menu_mode) return;

    if ((m_hud_moves_dirty || m_hud_enforce) && !m_safe_mode) {
        m_hud_moves_dirty = false;
        for (const auto& mv : m_hud_moves) {
            auto w = read_optional<API::UObject*>(m_mainui, widen(std::get<0>(mv)).c_str());
            if (w != nullptr) {
                widget_set_render_translation(w, std::get<1>(mv), std::get<2>(mv));
            }
        }
        // HUD-Tetris (v12): hud_scale=<Property>,<sx>,<sy>
        for (const auto& sc : m_hud_scales) {
            auto w = read_optional<API::UObject*>(m_mainui, widen(std::get<0>(sc)).c_str());
            if (w != nullptr) {
                widget_set_render_scale(w, std::get<1>(sc), std::get<2>(sc));
            }
        }
        // v23: widget tints (drag rectangle recolor etc.)
        for (const auto& t : m_widget_tints) {
            auto w = read_optional<API::UObject*>(m_mainui, widen(std::get<0>(t)).c_str());
            if (w != nullptr) {
                widget_set_tint(w, std::get<1>(t), std::get<2>(t), std::get<3>(t), std::get<4>(t));
            }
        }
    }

    // v23: overlay enforce - some widgets re-show themselves the moment
    // we hide them (same trick the game plays with the build bar). While
    // the drag overlay is up, push the whole overlay_hide list back out
    // on every poll. Does NOT touch the saved states.
    if (m_drag_overlay_active && m_overlay_hid) {
        for (const auto& name : m_overlay_hide) {
            auto w = read_optional<API::UObject*>(m_mainui, name.c_str());
            if (w == nullptr) continue;
            if (widget_get_visibility(w) != 1) widget_set_visibility(w, 1);
            float bx = 0.0f, by = 0.0f;
            find_hud_move(name, bx, by);
            widget_set_render_translation(w, bx, by + 9999.0f);
        }
    }

    sync_world_hud();

    // NOHIT-ENFORCE (v44): gelistete Widgets klick-transparent machen.
    // Visible (0) -> SelfHitTestInvisible (4): das Widget selbst faengt
    // keine Hit-Tests mehr, KINDER bleiben klickbar (Border/Image-
    // Hintergruende werden durchlaessig, Buttons darin funktionieren).
    // Andere Zustaende (Collapsed/Hidden/HitTestInvisible) werden NICHT
    // angefasst - wir machen nie etwas KLICKBARER als das Spiel es will.
    // nohit = immer; popup_nohit = nur bei geschlossenem Gaze-Panel.
    {
        auto apply_nohit = [&](const std::vector<std::wstring>& list) {
            for (const auto& name : list) {
                auto w = read_optional<API::UObject*>(m_mainui, name.c_str());
                if (w == nullptr) continue;
                if (widget_get_visibility(w) == 0) widget_set_visibility(w, 4);
            }
        };
        apply_nohit(m_nohit);
        if (!m_hand_ui_shown) apply_nohit(m_popup_nohit);
    }

    // WIDGET-DUMP (v13): hud_list=1 -> alle Widget-Properties der
    // Haupt-UI EINMAL ins Log (Name, Klasse, Sichtbarkeit).
    if (m_hud_list_req) {
        m_hud_list_req = false;
        dump_mainui_widgets();
    }

    if (m_popup_counts.size() != m_popup_containers.size()) {
        m_popup_counts.assign(m_popup_containers.size(), 0);
        m_popup_src = -1;
    }

    // PRO CONTAINER zaehlen. Kante (Anstieg) = neues Fenster -> oeffnen.
    // v13: OFFEN gilt, solange IRGENDEIN Container Kinder hat - erst
    // wenn ALLE leer sind, wird geschlossen/restauriert. (Vorher konnte
    // z.B. eine Produktions-Meldung in DynamicBigPanels den Quell-Slot
    // kapern -> Restore feuerte nie -> TopCluster/playerLord blieben weg.)
    int open_idx = -1;
    API::UObject* open_canvas = nullptr;
    bool any_open = false;

    for (size_t i = 0; i < m_popup_containers.size(); ++i) {
        auto canvas = read_optional<API::UObject*>(m_mainui, m_popup_containers[i].c_str());
        if (canvas == nullptr) continue;

        if (!m_popup_refl_ready) {
            auto fn = canvas->get_class()->find_function(L"GetChildrenCount");
            if (fn == nullptr) { m_popup_disabled = true; return; }
            auto pr = fn->find_property(L"ReturnValue");
            if (pr == nullptr) { m_popup_disabled = true; return; }
            m_popup_ret_off = pr->get_offset();
            m_popup_refl_ready = true;
        }

        std::array<uint8_t, 16> buf{};
        canvas->call_function(L"GetChildrenCount", buf.data());
        int cnt = 0;
        std::memcpy(&cnt, buf.data() + m_popup_ret_off, sizeof(int));

        if(cnt>0 && m_mlGuard && m_mixed && m_popup_containers[i]==L"DynamicBigPanels"){
            const int shown=diag::visibleDialogs(canvas);
            if(shown>=0)cnt=shown;
        }
        if (cnt > 0) any_open = true;

        const int last = m_popup_counts[i];
        if (cnt > last && open_idx < 0) {
            open_idx = (int)i;
            open_canvas = canvas;
        }
        m_popup_counts[i] = cnt;
    }

    // FENSTER AUF
    if (open_idx >= 0) {
        m_popup_src = open_idx;

        if (!m_hand_ui_shown) {
            m_auto_show_req = true;
            m_panel_from_popup = true;
        }

        widget_set_render_translation(panel_get_child(open_canvas, 0),
            m_popup_offset_x, m_popup_offset_y);

        if (m_popup_solo && !m_popup_solo_active) {
            solo_hide_widgets(true);
            m_popup_solo_active = true;
        }

        if(m_mlGuard && m_mixed)m_popupState=diag::popupState(m_mainui,true);
        if (m_popup_pause && !m_paused_by_popup && route::autoPause(m_mlGuard,m_mixed)) {
            tap_key(m_popup_pause_vk);
            m_paused_by_popup = true;
        }
    }

    // SOLO-ENFORCE (v11): main_tabs_HB & Co. tauchen beim Baumenue von
    // selbst wieder auf -> bei jedem Poll erneut wegdruecken.
    if (m_popup_solo_active && m_popup_solo_enforce && any_open) {
        solo_hide_widgets(false);
    }

    // ALLE FENSTER ZU (v13): erst wenn KEIN Container mehr Kinder hat
    if (m_any_open_last && !any_open) {
        m_popup_src = -1;

        if (m_hand_ui_shown && m_panel_from_popup && m_popup_close) {
            m_auto_hide_req = true;
            API::get()->log_info("[Motion2Mouse] Panel schliesst: Grund=Popup-Watch (alle Spiel-Fenster zu)");
        }
        m_panel_from_popup = false;

        if (m_paused_by_popup) {
            tap_key(m_popup_pause_vk);
            m_paused_by_popup = false;
        }

        if (m_popup_solo_active) {
            solo_restore_widgets();
            m_popup_solo_active = false;
            // v13: Restore ~1 s lang wiederholen - das Spiel erzeugt
            // Widgets (z.B. nach Einheiten-Produktion) gern NEU, und
            // die frische Instanz braucht das Restore ebenfalls.
            m_solo_restore_polls = 4;
        }
    }
    m_any_open_last = any_open;

    // Nach-Restore-Wache (v13): frisch neu erzeugte Instanzen einfangen
    if (!m_popup_solo_active && m_solo_restore_polls > 0) {
        --m_solo_restore_polls;
        solo_restore_widgets();
    }

    if (m_ui_hide_hud) {
        const int desired = m_hand_ui_shown ? 4 : 1;
        if (desired != m_hud_vis_state) {
            if (set_widget_visibility(m_hud_container.c_str(), desired)) {
                m_hud_vis_state = desired;
            }
        }
    }
}

bool Motion2Mouse::set_widget_visibility(const wchar_t* prop_name, int vis) {
    if (m_mainui == nullptr) return false;

    auto w = read_optional<API::UObject*>(m_mainui, prop_name);
    if (w == nullptr) return false;

    if (!m_vis_refl_ready) {
        auto fn = w->get_class()->find_function(L"SetVisibility");
        if (fn == nullptr) return false;
        auto pr = fn->find_property(L"InVisibility");
        if (pr == nullptr) return false;
        m_vis_param_off = pr->get_offset();
        m_vis_refl_ready = true;
    }

    std::array<uint8_t, 16> buf{};
    buf[m_vis_param_off] = static_cast<uint8_t>(vis);
    w->call_function(L"SetVisibility", buf.data());
    return true;
}

// ------------------------------------------------------------------
// UEVR-Mod-Werte lesen/schreiben (Slate-Platzierung)
// ------------------------------------------------------------------
// v26: try to pitch the slate via candidate mod names (harmless no-op
// on nightlies that do not expose one)
void Motion2Mouse::set_slate_pitch(float degrees) {
    static const char* candidates[] = {
        "UI_Pitch", "UI_Rotation_Pitch", "UI_PitchOffset", "UI_Pitch_Offset"
    };
    for (const char* n : candidates) {
        API::VR::set_mod_value(n, degrees);
    }
}

// v26: generic UEVR mod-value passthrough (uevr_mod=Name,Value)
void Motion2Mouse::apply_uevr_mods() {
    if (!m_uevr_mods_dirty) return;
    m_uevr_mods_dirty = false;
    for (const auto& m : m_uevr_mods) {
        const std::string v = to_lower(m.second);
        if (v == "true" || v == "false") {
            API::VR::set_mod_value(m.first.c_str(), v == "true");
        }
        else {
            try { API::VR::set_mod_value(m.first.c_str(), std::stof(m.second)); }
            catch (...) {}
        }
    }
    if (!m_uevr_mods.empty()) {
        API::get()->log_info("[Motion2Mouse] uevr_mod passthrough applied (%zu entries)", m_uevr_mods.size());
    }
}

void Motion2Mouse::read_uevr_ui_settings_live() {
    m_ui_distance = API::VR::get_mod_value<float>("UI_Distance");
    m_ui_size = API::VR::get_mod_value<float>("UI_Size");
    m_ui_x_offset = API::VR::get_mod_value<float>("UI_X_Offset");
    m_ui_y_offset = API::VR::get_mod_value<float>("UI_Y_Offset");
    m_ui_follows_view = API::VR::get_mod_value<bool>("UI_FollowView");

    if (m_ui_distance <= 0.01f) m_ui_distance = 2.0f;
    if (m_ui_size <= 0.01f) m_ui_size = 2.0f;
}

void Motion2Mouse::push_ui_mod_values(bool follow_view, float dist, float size, float x_off, float y_off) {
    API::VR::set_mod_value("UI_FollowView", follow_view);
    API::VR::set_mod_value("UI_Distance", dist);
    API::VR::set_mod_value("UI_Size", size);
    API::VR::set_mod_value("UI_X_Offset", x_off);
    API::VR::set_mod_value("UI_Y_Offset", y_off);
}

void Motion2Mouse::restore_ui_originals() {
    if (m_hud_vis_state != 4) {
        set_widget_visibility(m_hud_container.c_str(), 4);
        m_hud_vis_state = 4;
    }
    if (!m_orig_captured) return;
    API::VR::set_mod_value("UI_FollowView", m_orig_follow);
    API::VR::set_mod_value("UI_Distance", m_orig_distance);
    API::VR::set_mod_value("UI_Size", m_orig_size);
    API::VR::set_mod_value("UI_X_Offset", m_orig_x);
    API::VR::set_mod_value("UI_Y_Offset", m_orig_y);
    m_hand_ui_shown = false;
    m_hand_ui_parked = false;
}

// ------------------------------------------------------------------
// HAND-TETRIS (v33): Widgets live mit dem Laser verschieben.
// Aktiv nur bei tetris=1 UND offenem Panel UND gefundener Haupt-UI.
//   D-Pad links/rechts : Widget waehlen (Haptik-Tick, gelbe Toenung)
//   Klick-Finger HALTEN: Widget folgt dem Laser (Pixel = Cursor-Delta
//                        mal Fenstergroesse)
//   Loslassen          : Position wird als hud_move in die Config
//                        geschrieben (persistiert + Hot-Reload-fest)
// Waehrend Tetris aktiv ist, sind Klicks/Chord/D-Pad-Bindings aus -
// nichts wird versehentlich im Spiel angeklickt.
// ------------------------------------------------------------------
void Motion2Mouse::update_tetris() {
    m_tetris_active_now = m_tetris && m_hand_ui_shown && !m_menu_mode &&
        m_mainui != nullptr && API::UObjectHook::exists(m_mainui);

    if (!m_tetris_active_now) {
        if (m_tetris_was_active) {
            // Toenung der Auswahl zuruecksetzen
            if (m_tetris_tint && m_tetris_sel >= 0 && m_tetris_sel < (int)m_tetris_widgets.size()
                && m_mainui != nullptr && API::UObjectHook::exists(m_mainui)) {
                auto w = read_optional<API::UObject*>(m_mainui, m_tetris_widgets[m_tetris_sel].c_str());
                if (w != nullptr) widget_set_tint(w, 1.0f, 1.0f, 1.0f, 1.0f);
            }
            m_tetris_drag = false;
        }
        m_tetris_was_active = false;
        return;
    }

    auto vr = API::get()->param()->vr;

    // Beim Aktivieren: Widget-Liste aus hud_move + popup_hide aufbauen
    if (!m_tetris_was_active) {
        m_tetris_widgets.clear();
        for (const auto& mv : m_hud_moves) {
            m_tetris_widgets.push_back(widen(std::get<0>(mv)));
        }
        for (const auto& n : m_popup_hide) {
            bool dup = false;
            for (const auto& e : m_tetris_widgets) if (e == n) { dup = true; break; }
            if (!dup) m_tetris_widgets.push_back(n);
        }
        if (m_tetris_sel >= (int)m_tetris_widgets.size()) m_tetris_sel = 0;
        m_tetris_was_active = true;
        m_tetris_drag = false;
        API::get()->log_info("[Motion2Mouse] Hand-Tetris AKTIV (%zu Widgets, D-Pad waehlt, Klick-Finger zieht)",
            m_tetris_widgets.size());
        if (m_tetris_tint && !m_tetris_widgets.empty()) {
            auto w = read_optional<API::UObject*>(m_mainui, m_tetris_widgets[m_tetris_sel].c_str());
            if (w != nullptr) widget_set_tint(w, 1.0f, 0.85f, 0.2f, 1.0f);
        }
    }
    if (m_tetris_widgets.empty()) return;

    // ---- Auswahl per D-Pad (Flanken) ----
    const bool dpl = (m_buttons & 0x0004) != 0;
    const bool dpr = (m_buttons & 0x0008) != 0;
    int step = 0;
    if (dpl && !m_tetris_dpl_was) step = -1;
    if (dpr && !m_tetris_dpr_was) step = +1;
    m_tetris_dpl_was = dpl;
    m_tetris_dpr_was = dpr;

    if (step != 0 && !m_tetris_drag) {
        // alte Auswahl enttoenen
        if (m_tetris_tint) {
            auto w = read_optional<API::UObject*>(m_mainui, m_tetris_widgets[m_tetris_sel].c_str());
            if (w != nullptr) widget_set_tint(w, 1.0f, 1.0f, 1.0f, 1.0f);
        }
        const int n = (int)m_tetris_widgets.size();
        m_tetris_sel = (m_tetris_sel + step + n) % n;

        auto w = read_optional<API::UObject*>(m_mainui, m_tetris_widgets[m_tetris_sel].c_str());
        if (m_tetris_tint && w != nullptr) widget_set_tint(w, 1.0f, 0.85f, 0.2f, 1.0f);
        API::get()->log_info("[Motion2Mouse] Tetris-Auswahl: %s (%d/%d)%s",
            narrow(m_tetris_widgets[m_tetris_sel]).c_str(), m_tetris_sel + 1, n,
            (w == nullptr) ? " [nicht gefunden!]" : "");
        if (m_haptics) {
            vr->trigger_haptic_vibration(0.0f, 0.03f, 220.0f, 0.5f,
                m_left_handed ? vr->get_right_joystick_source() : vr->get_left_joystick_source());
        }
    }

    // ---- Ziehen mit dem Klick-Finger (physischer rechter Trigger = Slot 0x0200) ----
    const bool grab = (m_buttons & 0x0200) != 0;
    const std::wstring& name = m_tetris_widgets[m_tetris_sel];

    if (grab && !m_tetris_grab_was) {
        m_tetris_drag = true;
        m_tetris_gx = m_smooth_x;
        m_tetris_gy = m_smooth_y;
        float bx = 0.0f, by = 0.0f;
        find_hud_move(name, bx, by);
        m_tetris_wx = bx;
        m_tetris_wy = by;
        m_tetris_cx = bx;
        m_tetris_cy = by;
        if (m_haptics) {
            vr->trigger_haptic_vibration(0.0f, 0.05f, 180.0f, 0.6f,
                m_left_handed ? vr->get_left_joystick_source() : vr->get_right_joystick_source());
        }
    }

    if (m_tetris_drag && grab) {
        float w = 1920.0f, h = 1080.0f;
        HWND hwnd = get_game_window();
        RECT rc{};
        if (hwnd != nullptr && GetClientRect(hwnd, &rc) && rc.right > 0 && rc.bottom > 0) {
            w = (float)rc.right;
            h = (float)rc.bottom;
        }
        m_tetris_cx = m_tetris_wx + (m_smooth_x - m_tetris_gx) * w;
        m_tetris_cy = m_tetris_wy + (m_smooth_y - m_tetris_gy) * h;

        auto wdg = read_optional<API::UObject*>(m_mainui, name.c_str());
        if (wdg != nullptr) widget_set_render_translation(wdg, m_tetris_cx, m_tetris_cy);

        // live in die hud_move-Tabelle, damit der 0.3-s-Enforce das
        // Widget nicht mitten im Zug zurueckschnappt
        const std::string nname = narrow(name);
        bool found = false;
        for (auto& mv : m_hud_moves) {
            if (std::get<0>(mv) == nname) {
                std::get<1>(mv) = m_tetris_cx;
                std::get<2>(mv) = m_tetris_cy;
                found = true;
                break;
            }
        }
        if (!found) m_hud_moves.emplace_back(nname, m_tetris_cx, m_tetris_cy);
    }

    if (!grab && m_tetris_grab_was && m_tetris_drag) {
        m_tetris_drag = false;
        tetris_save(name, m_tetris_cx, m_tetris_cy);
        if (m_haptics) {
            vr->trigger_haptic_vibration(0.0f, 0.06f, 200.0f, 0.7f,
                m_left_handed ? vr->get_left_joystick_source() : vr->get_right_joystick_source());
        }
    }
    m_tetris_grab_was = grab;
}

// Position dauerhaft machen: hud_move-Zeile in der Config-Datei der
// Spiel-Sektion ersetzen (oder anlegen). Der Hot-Reload liest danach
// dieselben Werte zurueck - Tabelle und Datei bleiben synchron.
void Motion2Mouse::tetris_save(const std::wstring& wname, float x, float y) {
    const std::string name = narrow(wname);

    std::ifstream in(config_path());
    if (!in.good()) return;
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    in.close();

    char buf[160];
    snprintf(buf, sizeof(buf), "hud_move=%s,%.0f,%.0f", name.c_str(), x, y);

    const std::string section = to_lower("[game:" + get_exe_stem() + "]");
    const std::string prefix = "hud_move=" + name + ",";

    int sec_start = -1;
    int sec_end = (int)lines.size();
    for (int i = 0; i < (int)lines.size(); ++i) {
        std::string t = lines[i];
        const size_t st = t.find_first_not_of(" \t");
        if (st == std::string::npos) continue;
        t = t.substr(st);
        if (sec_start < 0) {
            if (to_lower(t) == section) sec_start = i;
            continue;
        }
        if (t[0] == '[') { sec_end = i; break; }
    }

    bool replaced = false;
    if (sec_start >= 0) {
        for (int i = sec_start + 1; i < sec_end; ++i) {
            std::string t = lines[i];
            const size_t st = t.find_first_not_of(" \t");
            if (st == std::string::npos) continue;
            t = t.substr(st);
            if (t.rfind(prefix, 0) == 0) {
                lines[i] = buf;
                replaced = true;
                break;
            }
        }
        if (!replaced) lines.insert(lines.begin() + sec_end, buf);
    }
    else {
        lines.push_back("");
        lines.push_back("[game:" + get_exe_stem() + "]");
        lines.push_back(buf);
    }

    std::ofstream out(config_path(), std::ios::trunc);
    if (!out.good()) return;
    for (const auto& l : lines) out << l << "\n";
    out.close();

    API::get()->log_info("[Motion2Mouse] Tetris gespeichert: %s", buf);
}

// ------------------------------------------------------------------
// CANVAS-HUD (v38): Manor Lords zeichnet die schwebenden Marker
// (Ressourcen-Icons, Squad-Banner, Zeiger-Boegen -> HudCPP::drawIcon/
// drawArc) ueber den klassischen AHUD-Canvas-Pfad. Der laeuft in UEVR
// NACH dem Stereo-Split -> alles landet nur in einem Auge. Stereo-
// faehig ist dieser Pfad nicht; canvas_hud=0 setzt bShowHUD=false am
// HUD-Actor, die Engine ruft DrawHUD dann gar nicht mehr auf. Wird
// jede halbe Sekunde durchgesetzt und ist live umschaltbar.
// ------------------------------------------------------------------
void Motion2Mouse::update_canvas_hud() {
    if (m_hud_actor != nullptr && !API::UObjectHook::exists(m_hud_actor)) {
        m_hud_actor = nullptr;
    }

    if (m_hud_actor == nullptr) {
        if (m_canvas_hud) return; // Standardzustand - nichts anfassen
        auto cls = API::get()->find_uobject<API::UClass>(widen(m_canvas_hud_class));
        if (cls == nullptr) return;
        auto objs = cls->get_objects_matching<API::UObject>(false);
        if (objs.empty()) return;
        m_hud_actor = objs[0];
        API::get()->log_info("[Motion2Mouse] Canvas-HUD-Actor gefunden (%s)",
            m_canvas_hud_class.c_str());
    }

    auto p = (bool*)m_hud_actor->get_property_data(L"bShowHUD");
    if (p == nullptr) {
        API::get()->log_info("[Motion2Mouse] Canvas-HUD: bShowHUD nicht gefunden - deaktiviert");
        m_hud_actor = nullptr;
        m_canvas_hud = true;
        return;
    }
    if (*p != m_canvas_hud) {
        *p = m_canvas_hud;
        API::get()->log_info("[Motion2Mouse] Canvas-HUD %s (bShowHUD, Ein-Auge-Marker)",
            m_canvas_hud ? "AN" : "AUS");
    }
}

void Motion2Mouse::sync_world_hud() {
    if(!m_mainui || !API::UObjectHook::exists(m_mainui))return;
    // WELT-HITBOX-FIX (v27): Panel zu -> persistente Widgets collapsen
    // (keine Hit-Tests), Panel auf -> exakt restaurieren. Enforce jede
    // Poll-Runde, weil das Spiel einzelne Widgets selbst wieder zeigt.
    if (m_world_hide) {
        const bool want_hide = !m_hand_ui_shown;
        // v34: SetVisibility allein reicht NICHT - das Spiel setzt einzelne
        // Widgets zwischen den 0.3-s-Polls selbst wieder sichtbar, und in
        // diesem Fenster fangen sie Klicks ("versteckte Buttons klickbar").
        // Bewaehrte Solo-Loesung auch hier: RenderTranslation bleibt kleben
        // -> Widgets zusaetzlich 9999 px aus dem Bild schieben. Hitbox
        // wandert mit. Beim Panel-Oeffnen exakt auf hud_move-Position zurueck.
        if (want_hide && !m_world_hidden) {
            m_world_saved.assign(m_popup_hide.size(), 255);
            for (size_t i = 0; i < m_popup_hide.size(); ++i) {
                auto w = read_optional<API::UObject*>(m_mainui, m_popup_hide[i].c_str());
                if (w == nullptr) continue;
                const int vis = widget_get_visibility(w);
                const int prior=hud_snapshot(w,vis);
                m_world_saved[i] = (prior >= 0) ? (uint8_t)prior : 255;
                widget_set_visibility(w, 1);
                float bx = 0.0f, by = 0.0f;
                find_hud_move(m_popup_hide[i], bx, by);
                widget_set_render_translation(w, bx, by + 9999.0f);
            }
            m_world_hidden = true;
        }
        else if (want_hide && m_world_hidden) {
            for (const auto& name : m_popup_hide) {
                auto w = read_optional<API::UObject*>(m_mainui, name.c_str());
                if (w == nullptr) continue;
                if (widget_get_visibility(w) != 1) widget_set_visibility(w, 1);
                float bx = 0.0f, by = 0.0f;
                find_hud_move(name, bx, by);
                widget_set_render_translation(w, bx, by + 9999.0f);
            }
        }
        else if (!want_hide && m_world_hidden) {
            for (size_t i = 0; i < m_popup_hide.size(); ++i) {
                auto w = read_optional<API::UObject*>(m_mainui, m_popup_hide[i].c_str());
                if (w == nullptr) continue;
                uint8_t vis = 4;
                if (i < m_world_saved.size()) {
                    const uint8_t s = m_world_saved[i];
                    if (s != 255 && s != 1 && s != 2) vis = s;
                }
                widget_set_visibility(w, vis);
                float bx = 0.0f, by = 0.0f;
                find_hud_move(m_popup_hide[i], bx, by);
                widget_set_render_translation(w, bx, by);
            }
            m_world_hidden = false;
        }
    }

}
