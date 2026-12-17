-- Offline NT6 prototype, not loaded by the profile. A verified adapter must
-- supply the unique visible original, its exact building, World enum, bounds
-- and HMD midpoint each update. No guessed EWidgetSpace value.
local M={}
function M.pose(top,eye,uu,size,height,distanceScaling)
    assert(uu>0 and uu<1e6 and size>=.04 and size<=1 and height>=0 and height<=5)
    local x,y,z=top.X,top.Y,top.Z+height*uu
    local dx,dy,dz=eye.X-x,eye.Y-y,eye.Z-z
    local d=math.sqrt(dx*dx+dy*dy+dz*dz)
    assert(d>.01 and d<1e9)
    local scale=distanceScaling and math.max(.75,math.min(2,d/(2*uu))) or 1
    return x,y,z,dx,dy,dz,size*uu*scale
end
function M.new(u,library,mathlib)
    local state={}
    local function valid(o)
        return o and u.getValid(o)
    end
    local function release()
        local old=state
        state={}
        if valid(old.component) then
            pcall(function() old.component:SetVisibility(false,false) end)
            pcall(u.destroyComponent,old.component,true,true)
        end
        if valid(old.original) and old.opacity then
            pcall(function()
                if old.original:GetRenderOpacity()==0 then old.original:SetRenderOpacity(old.opacity) end
            end)
        end
    end
    local function update(a)
        if not a or not a.enabled or not a.verified or not a.unique or not a.visible or not a.tracked then release();return false end
        local o,b=valid(a.original),valid(a.building)
        assert(o and b and a.worldSpace~=nil and valid(a.world) and valid(a.pawn))
        assert(o:get_class():get_fname():to_string()=="BuildingFloater_C")
        assert(o.building==b and o:GetOwningPlayerPawn()==a.pawn and a.hover==b)
        if state.original~=o or state.world~=a.world or state.building~=b then
            release()
            local clone=assert(library:Create(a.world,o:get_class(),a.controller))
            assert(clone~=o and clone:GetOwningPlayerPawn()==a.pawn)
            clone:SetBuilding(b)
            assert(clone.building==b)
            local component=assert(u.create_component_of_class("Class /Script/UMG.WidgetComponent"))
            state={component=component,clone=clone,world=a.world,building=b,original=o}
            component:SetCollisionEnabled(0)
            component:SetGenerateOverlapEvents(false)
            component:SetWidgetSpace(a.worldSpace)
            assert(component:GetWidgetSpace()==a.worldSpace)
            component:SetWidget(clone)
            assert(component:GetWidget()==clone)
            local size=o:GetDesiredSize()
            assert(size.X>0 and size.X<=2048 and size.Y>0 and size.Y<=2048)
            component:SetDrawSize(size)
            state.width=size.X
            state.hit=u.get_struct_object("ScriptStruct /Script/Engine.HitResult")
            component:SetVisibility(false,false)
        end
        local c=assert(valid(state.component))
        assert(valid(state.clone) and state.clone.building==b)
        local x,y,z,dx,dy,dz,w=M.pose(a.top,a.eye,a.uu,a.size,a.height,a.distanceScaling)
        local scale=w/state.width
        c:SetWorldScale3D(u.vector(scale,scale,scale))
        c:K2_SetWorldLocationAndRotation(u.vector(x,y,z),mathlib:Conv_VectorToRotator(u.vector(dx,dy,dz)),false,state.hit,false)
        if not state.opacity then
            state.opacity=o:GetRenderOpacity()
            assert(state.opacity>0)
            c:SetVisibility(true,false)
            -- Until a valid render target exists the caller must keep the original.
            assert(valid(c:GetRenderTarget()))
            o:SetRenderOpacity(0)
        end
        assert(o:GetRenderOpacity()==0)
        return true
    end
    return function(a)
        local ok,shown=pcall(update,a)
        if not ok then release();return false,shown end
        return shown
    end
end
return M
