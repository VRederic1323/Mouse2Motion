-- Run only the isolated adapter. No game, renderer or real objects.
local file=assert(io.open("lua/interaction.lua","r"))
local code=file:read("a")
file:close()
local part=assert(code:match("(local cachedUI, retryAt.-)local targetFailures="))
local result
local function obj(n)
    return {get_address=function() return n end,GetVisibility=function() return 0 end,
        get_class=function(self) return {get_fname=function() return {to_string=function() return self.class end} end} end}
end
local ui,pawn,person,mesh,root,border,rim,text,inventory,building=table.unpack((function()
    local t={} for i=1,10 do t[i]=obj(i) end return t
end)())
local api={get_local_pawn=function() return pawn end,dispatch_custom_event=function(_,event,msg)
    assert(event=="m2m2.bound") result=msg end}
local env=setmetatable({uevr={api=api}},{__index=_G})
local apply=assert(load(part.." return spatial","adapter","t",env))()
local lib={GetViewportScale=function() return 1.5 end,LocalToAbsolute=function()return {X=321,Y=456}end,
    GetLocalSize=function()return {X=200,Y=160}end,
    GetViewportSize=function()return {X=1000,Y=800}end,
    LocalToViewport=function(_,_,_,v,p)p.X=100+v.X;p.Y=80+v.Y end}
local u={getValid=function(o)return o end,find_all_instances=function()return {ui}end,
    find_default_instance=function()return lib end,get_struct_object=function()return {}end}
pawn.hoverUnit=person
person.class="VAMP_DefaultUnit_C"
person.RootComponent=root
root.InstancedComponent=mesh
root.InstanceIndex=0
mesh.GetInstanceCount=function()return 1 end
mesh.GetInstanceTransform=function(_,i,t,world) assert(i==0 and world) t.Translation={X=1,Y=2,Z=3} return true end
ui.whiteTooltipBorder=border
ui.WhiteTooltipRT=text
ui.toltipBorder_ColoredRim=rim
text.Slot={Parent=rim}
rim.Slot={Parent=border}
border.GetCachedGeometry=function()return {}end
inventory.GetCachedGeometry=border.GetCachedGeometry
inventory.class="Inventory_C"
inventory.building=building
inventory.IsHovered=function() return true end
building.GetActorBounds=function(_,_,p,e)p.X,p.Y,p.Z=4,5,6;e.X,e.Y,e.Z=10,10,20 end
ui.inventory_canvas={GetChildrenCount=function()return 1 end,GetChildAt=function()return inventory end}
local function query(kind)
    result=nil
    apply(u,"7 "..kind.." 1")
    return assert(result)
end
assert(query(1):find("7 3 6 4 0 1.00000000 2.00000000 3.00000000",1,true))
assert(query(1):find("0.10000000 0.10000000 0.20000000 0.20000000 0 1000.00 800.00 1.5000 321.00 456.00",1,true))
root.InstanceIndex=1
assert(query(1)=="7 instance")
root.InstanceIndex=0
rim.Slot.Parent=inventory
assert(query(1)=="7 ancestry")
pawn.hoverUnit=nil
assert(query(1)=="7 hover")
assert(query(2):find("7 10 9 0 -1 4.00000000 5.00000000 26.00000000",1,true))
inventory.building=nil
assert(query(2)=="7 inventory")
print("Spatial mock: instance, ancestry, hover loss, bounds and invalidation OK")
