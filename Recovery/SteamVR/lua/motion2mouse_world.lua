-- ============================================================================
-- Motion2Mouse World (motion2mouse_world.lua)  -  v2.0 "Game Decal"
-- AUTHOR: Frederic1323
--
-- GROUND SELECTION RECTANGLE USING THE GAME'S OWN TOOL: instead of a 3D
-- cube slab, this spawns a DECAL that projects onto the terrain - the
-- same technique Manor Lords uses for fields, work areas and market
-- plots. The decal MATERIAL is borrowed live from the game's own RTS
-- engine (RTSMultiEngineCPP: workDecalMat, M_marketDecalMat, ...), so
-- the rectangle looks native and follows every hill and dip.
--
-- HOW IT WORKS:
--   Hold the LEFT MOUSE BUTTON in world mode (trigger or the chord:
--   left grip + right trigger) and drag. The plugin (v32+) broadcasts
--   the LMB state to data/motion2mouse_chord.json; this script reads it and
--   stretches the decal between the drag corners on the ground.
--
-- REQUIREMENTS: plugin v32+, libs/uevr_utils (laser pointer pack).
-- INSTALL: into the profile's scripts folder (NOT scripts/libs).
-- ============================================================================

local uevrUtils = require("libs/uevr_utils")

local SAVE_NAME = "motion2mouse_world.json"
local eventSeen = false
local VERSION = "v2.6 Game Decal"

-- game engine class that owns the decal materials
local RTS_CLASS = "Class /Script/ManorLords.RTSMultiEngineCPP"

-- v2.2: ALL diagnostics live in the Script UI - print() from Lua never
-- reaches the UEVR log file, so the UI is the only reliable window.
local st_bridge = "waiting..."
local st_rts    = "not checked yet"
local st_mat    = "not checked yet"
local st_decal  = "none"
local st_ground = "not tried yet"
local st_error  = ""

-- selectable materials (property names on the RTS engine instance)
local MATS = {
    { name = "work area (blue)",   prop = "workDecalMat" },
    { name = "market plot",        prop = "M_marketDecalMat" },
    { name = "region bounds",      prop = "boundsDecalMatRoadsOK" },
    { name = "market field",       prop = "marketfieldMat" },
    { name = "vegetable field",    prop = "vegetableFieldMat" },
    { name = "plague circle",      prop = "plagueDecalMat" },
}

local function log(msg)
    pcall(function() print("[M2M-World] " .. tostring(msg)) end)
end

-- ---------------------------------------------------------------------------
-- settings
-- ---------------------------------------------------------------------------
local cfg = nil
local function load_cfg()
    local ok, data = pcall(function() return json.load_file(SAVE_NAME) end)
    cfg = (ok and type(data) == "table") and data or {}
end
local function save_cfg()
    pcall(function() json.dump_file(SAVE_NAME, cfg, 4) end)
end
local function getb(k, d) local v = cfg[k] if v == nil then return d end return v ~= false and tostring(v) ~= "0" end
local function getn(k, d) return tonumber(cfg[k]) or d end

-- ---------------------------------------------------------------------------
-- input: plugin v32 broadcasts "1"/"0" (LMB held in world mode)
-- ---------------------------------------------------------------------------
local held = false
local poll_t = 0.0
local file_seen = false

-- v2.1: UEVRs Lua-io ist auf den PROFILORDNER gesandboxt - die alte txt
-- im Spiel-CWD war fuer uns unsichtbar ("bridge not seen"). Das Plugin
-- (v34+) schreibt jetzt <profil>/data/motion2mouse_chord.json, und
-- json.load_file liest genau von dort (derselbe Kanal wie die GUI).
local function poll_chord_file(delta)
    poll_t = poll_t + delta
    if poll_t < (eventSeen and 2.0 or 0.05) then return end
    poll_t = 0.0

    local ok, data = pcall(function() return json.load_file("motion2mouse_chord.json") end)
    if ok and type(data) == "table" and data.held ~= nil then
        held = (data.held == 1 or data.held == true)
        if not file_seen then
            file_seen = true
            st_bridge = "OK (data/motion2mouse_chord.json)"
            log("plugin bridge OK (data/motion2mouse_chord.json)")
        end
        return
    end

end

-- ---------------------------------------------------------------------------
-- the decal
-- ---------------------------------------------------------------------------
local decal = nil            -- DecalComponent
local decal_mat_idx = -1     -- material it was spawned with
local hit = nil
local sweep_hit = nil        -- out-param for K2_SetWorldLocation
local size_v = nil           -- reusable FVector for DecalSize
local loc_v = nil            -- reusable FVector for spawn location
local rot_s = nil            -- reusable FRotator
local dragging = false
pcall(function()
    uevr.sdk.callbacks.on_lua_event(function(name,data)
        if name == "m2m2.chord" and (data == "1" or data == "0") then
            held, eventSeen, file_seen, poll_t = data == "1", true, true, 0
            st_bridge = "UEVR event"
        end
        if name == "m2m2.sample" then
            uevr.params.functions.log_info("[M2M2] lua world seen="..tostring(file_seen).." held="..tostring(held).." dragging="..tostring(dragging).." lastBridge="..tostring(st_bridge).." lastGround="..tostring(st_ground))
        end
    end)
end)
local drag_t = 0.0
local sx, sy, sz = 0, 0, 0
local warned = false

local BASE = 100.0           -- spawn half-extent; scaling maps meters onto it

local function get_material(idx)
    local rts = uevrUtils.find_first_of(RTS_CLASS, false)
    if rts == nil then
        st_rts = "NOT FOUND (menu? wrong class?)"
        return nil
    end
    st_rts = "found"
    local entry = MATS[idx] or MATS[1]
    local mat = nil
    local ok = pcall(function() mat = rts[entry.prop] end)
    if not ok then
        st_mat = entry.prop .. ": PROPERTY READ FAILED"
        return nil
    end
    if mat == nil then
        local avail = ""
        for i = 1, #MATS do
            local m2 = nil
            pcall(function() m2 = rts[MATS[i].prop] end)
            if m2 ~= nil then avail = avail .. i .. " " end
        end
        st_mat = entry.prop .. " = nil (available: " .. (avail == "" and "NONE" or avail) .. ")"
        return nil
    end
    st_mat = entry.prop .. " OK"
    return mat
end

local function destroy_decal()
    if decal ~= nil then
        pcall(function() uevrUtils.detachAndDestroyComponent(decal, true) end)
    end
    decal = nil
    decal_mat_idx = -1
end

local function ensure_decal(mat_idx, x, y, z)
    if decal ~= nil and decal_mat_idx == mat_idx then
        if uevrUtils.getValid(decal) ~= nil then return true end
        decal = nil -- died (level change)
        st_decal = "died - respawning"
    end
    if decal ~= nil then destroy_decal() end

    local mat = get_material(mat_idx)
    if mat == nil then return false end

    local pc = uevr.api:get_player_controller(0)
    if pc == nil then st_error = "no player controller" return false end
    if Statics == nil then st_error = "GameplayStatics missing (uevr_utils init?)" return false end

    -- get_struct_object liefert bereits fertige StructObjects; ohne
    -- 'reuseable' sind es EIGENE Instanzen - wichtig, weil DecalSize
    -- und Location im selben Aufruf stecken (kein Aliasing!)
    if size_v == nil then
        size_v = uevrUtils.get_struct_object("ScriptStruct /Script/CoreUObject.Vector")
    end
    if loc_v == nil then
        loc_v = uevrUtils.get_struct_object("ScriptStruct /Script/CoreUObject.Vector")
    end
    if rot_s == nil then
        rot_s = uevrUtils.get_struct_object("ScriptStruct /Script/CoreUObject.Rotator")
    end

    -- DecalSize: X = projection depth, Y/Z = footprint half extents.
    -- Rotation pitch -90 -> the decal projects straight DOWN onto the
    -- terrain, exactly like the game's own field/work-area decals.
    size_v.X = 600.0   -- generous depth: covers slopes/hills
    size_v.Y = BASE
    size_v.Z = BASE
    loc_v.X = x
    loc_v.Y = y
    loc_v.Z = z + 100.0
    rot_s.Pitch = -90.0
    rot_s.Yaw = 0.0
    rot_s.Roll = 0.0

    local ok, err = pcall(function()
        decal = Statics:SpawnDecalAtLocation(pc, mat, size_v, loc_v, rot_s, 0.0)
    end)
    if not ok then
        st_error = "SpawnDecal: " .. tostring(err)
        decal = nil
        return false
    end
    if decal == nil then
        st_error = "SpawnDecal returned nil"
        return false
    end
    decal_mat_idx = mat_idx
    st_decal = "SPAWNED (" .. (MATS[mat_idx] or MATS[1]).prop .. ")"
    st_error = ""
    log("decal spawned")
    return true
end

local function ground_under_cursor()
    local pc = uevr.api:get_player_controller(0)
    if pc == nil then st_ground = "no player controller" return nil end
    if hit == nil then
        hit = uevrUtils.get_reuseable_struct_object("ScriptStruct /Script/Engine.HitResult")
        if hit == nil then st_ground = "HitResult struct FAILED" return nil end
    end
    local ok, blocked = pcall(function()
        return pc:GetHitResultUnderCursorByChannel(0, false, hit)
    end)
    if not ok then st_ground = "call FAILED: " .. tostring(blocked) return nil end
    if not blocked then st_ground = "NO HIT (cursor not over ground?)" return nil end
    local loc = hit.Location or hit.ImpactPoint
    if loc == nil then st_ground = "hit but Location nil" return nil end
    st_ground = string.format("HIT %.0f %.0f %.0f", loc.X, loc.Y, loc.Z)
    return loc.X, loc.Y, loc.Z
end

uevr.sdk.callbacks.on_pre_engine_tick(function(engine, delta)
    local ok, err = pcall(function()
        if cfg == nil then load_cfg() end
        if not getb("rect_enabled", true) then
            if dragging then dragging = false destroy_decal() end
            return
        end

        poll_chord_file(delta)

        local mat_idx = math.floor(getn("rect_material", 1))
        if mat_idx < 1 or mat_idx > #MATS then mat_idx = 1 end

        if held and not dragging then
            local x, y, z = ground_under_cursor()
            if x ~= nil then
                dragging = true
                drag_t = 0.0
                sx, sy, sz = x, y, z
            end
        elseif held and dragging then
            drag_t = drag_t + delta
            if drag_t >= getn("rect_delay", 0.12) then
                local x, y, z = ground_under_cursor()
                if x ~= nil and ensure_decal(mat_idx, (sx + x) * 0.5, (sy + y) * 0.5, math.max(sz, z)) then
                    local cx, cy = (sx + x) * 0.5, (sy + y) * 0.5
                    local dx = math.max(math.abs(x - sx) * 0.5, 40)
                    local dy = math.max(math.abs(y - sy) * 0.5, 40)
                    -- decal local axes after pitch -90: Y stays world Y,
                    -- Z lands on world X. rect_swap_axes flips if a game
                    -- update ever changes that.
                    local sy_scale = dy / BASE
                    local sz_scale = dx / BASE
                    if getb("rect_swap_axes", false) then
                        sy_scale, sz_scale = sz_scale, sy_scale
                    end
                    if sweep_hit == nil then
                        sweep_hit = uevrUtils.get_struct_object("ScriptStruct /Script/Engine.HitResult")
                    end
                    local uok, uerr = pcall(function()
                        -- SceneComponent-Positionsfunktionen heissen per
                        -- Reflection K2_...: SetWorldLocation existiert
                        -- nicht (genau das war der stille v1.0-Slab-Bug!)
                        decal:K2_SetWorldLocation(uevrUtils.vector(cx, cy, math.max(sz, z) + 100.0), false, sweep_hit, false)
                        decal:SetWorldScale3D(uevrUtils.vector(1.0, sy_scale, sz_scale))
                        decal:SetVisibility(true, false)
                    end)
                    if uok then
                        st_decal = string.format("VISIBLE %.0fx%.0f m", dx * 2 / 100, dy * 2 / 100)
                    else
                        st_error = "update: " .. tostring(uerr)
                    end
                end
            end
        elseif not held and dragging then
            dragging = false
            pcall(function()
                if decal ~= nil then decal:SetVisibility(false, false) end
            end)
        end
    end)
    if not ok then
        st_error = "tick: " .. tostring(err)
        decal = nil
        dragging = false
    end
end)

-- ---------------------------------------------------------------------------
-- Script UI
-- ---------------------------------------------------------------------------
uevr.sdk.callbacks.on_draw_ui(function()
    local ok, err = pcall(function()
        if cfg == nil then load_cfg() end

        -- v2.6: eigener einklappbarer Abschnitt. Faellt die imgui-Funktion
        -- in einer UEVR-Version anders aus, zeigen wir notfalls flach an.
        local open = true
        local hok, hres = pcall(function() return imgui.collapsing_header("Motion2Mouse  -  World / Rechteck") end)
        if hok then open = hres end
        if not open then return end

        imgui.text(VERSION)
        imgui.text("Plugin signal: " .. (held and "LMB HELD" or "idle"))
        imgui.text("Bridge:   " .. (file_seen and st_bridge or "NOT SEEN YET (needs plugin v34+)"))
        imgui.text("RTS:      " .. st_rts)
        imgui.text("Material: " .. st_mat)
        imgui.text("Ground:   " .. st_ground)
        imgui.text("Decal:    " .. st_decal)
        if st_error ~= "" then imgui.text("ERROR:    " .. st_error) end
        imgui.text("Draw: hold LMB in world mode, drag on the ground")
        local dirty = false
        local c, v

        c, v = imgui.checkbox("Ground rectangle enabled", getb("rect_enabled", true))
        if c then cfg["rect_enabled"] = v dirty = true end

        local mat_idx = math.floor(getn("rect_material", 1))
        c, v = imgui.slider_int("Material 1=work 2=market 3=bounds 4=mfield 5=veg 6=plague", mat_idx, 1, 6)
        if c then cfg["rect_material"] = v dirty = true destroy_decal() end

        c, v = imgui.slider_float("Start delay (s)", getn("rect_delay", 0.12), 0.0, 0.5)
        if c then cfg["rect_delay"] = v dirty = true end

        c, v = imgui.checkbox("Swap axes (if rect is rotated 90)", getb("rect_swap_axes", false))
        if c then cfg["rect_swap_axes"] = v dirty = true end

        if dirty then save_cfg() end
    end)
    if not ok then
        imgui.text("Motion2Mouse World error:")
        imgui.text(tostring(err))
    end
end)
