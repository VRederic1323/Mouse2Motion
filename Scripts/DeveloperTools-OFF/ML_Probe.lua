-- Separate developer inspection only. No action bindings, no writes.
local armed,pending=false,false
local function log(s)
    uevr.params.functions.log_info("[M2M2] dev "..tostring(s):gsub("%%","_"):sub(1,800))
end
local function live(o)
    if o and UEVR_UObjectHook.exists(o) then return o end
end
local function child(o,key)
    if not o then return end
    local f=o:get_class():find_property(key)
    if f and f:get_class():get_name()=="ObjectProperty" then return live(o[key]) end
end
local function name(o)
    return o and o:get_full_name() or "-"
end
local function inspect(tag,o,names)
    log(tag.."="..name(o))
    if not o then return end
    for key in names:gmatch("%S+") do
        local fn=o:get_class():find_function(key)
        local fields={}
        if fn then
            local f=fn:get_child_properties()
            while f and #fields<32 do
                local k=f:get_fname():to_string()
                local p=fn:find_property(k)
                fields[#fields+1]=k.."/"..f:get_class():get_name()..(p and (p:is_return_param() and "/ret" or p:is_out_param() and "/out" or "/in") or "/?")
                f=f:get_next()
            end
        end
        log(tag.."."..key.." "..(fn and "("..table.concat(fields,",")..")" or "missing"))
    end
end
local function once()
    local pc=assert(live(uevr.api:get_player_controller(0)),"no PC")
    local pawn=assert(live(uevr.api:get_local_pawn(0)),"no pawn")
    local manager=child(pc,"CheatManager")
    local outer=manager and live(manager:get_outer())
    log("pc="..name(pc).." outer="..name(outer).." pcOuter="..tostring(outer~=nil and outer:get_address()==pc:get_address()))
    inspect("cheat",manager,"SpawnTestSquadByCount testsquad spawnTestSquad SpawnBanditSquad SpawnRaidersOfType raidersElite bandits brigandSquad raiders")
    inspect("pawn",pawn,"InitializeEmptyRetinueSquad canAddNewMilitiaSquad addMilitiaSquad selectHoveredBuilding")
    log("region="..name(child(pawn,"regionUnderCursor")))
    local rts=child(pawn,"masterPtr")
    inspect("rts",rts,"spawnCompleteUnit spawnArmy hireMercs spawnRaiders")
    inspect("squads",child(rts,"SquadComponent"),"IsValidSquad GetUnitSquad GetSquadHandle GetSquad GetNumSquads GetSquadUnitCount GetSquadLeader")
end
uevr.sdk.callbacks.on_draw_ui(function()
    if not armed then
        if imgui.button("ML DEV - isolierten Teststand bestaetigen") then armed=true end
    elseif imgui.button("ML DEV - einmal nur Metadaten lesen") then
        pending=true
        armed=false
    end
end)
uevr.sdk.callbacks.on_post_engine_tick(function()
    if not pending then return end
    pending=false
    local ok,err=pcall(once)
    if not ok then log("error "..tostring(err)) end
end)
