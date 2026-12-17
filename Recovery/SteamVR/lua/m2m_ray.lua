-- C++ provides the two world segments. UEVR marshals reflected Unreal structs.
-- No state is shared with the existing laser, mouse or ground decal.
local function point(v) return {X=v.X,Y=v.Y,Z=v.Z} end
local function xyz(p)
    if type(p)~="table" then return p or "missing" end
    return string.format("%.2f,%.2f,%.2f",p.X,p.Y,p.Z)
end
local function distance(a,b)
    if type(a)~="table" or type(b)~="table" then return "na" end
    return string.format("%.2f",math.sqrt((a.X-b.X)^2+(a.Y-b.Y)^2+(a.Z-b.Z)^2))
end
local function result(hit,info)
    if not hit then return "miss" end
    if not (info.Distance>0.01) then return "overlap" end
    return point(info.Location)
end
local function compare(data,utils,component,channel,length)
    local a={}
    for s in data:gmatch("%S+") do
        local n=tonumber(s)
        assert(n and n==n and math.abs(n)<1e12,"bad ray")
        a[#a+1]=n
    end
    assert(#a==16 and a[2]>0,"ray schema")
    local world=utils.get_world()
    local pc=uevr.api:get_player_controller(0)
    if not world or not pc or not kismet_system_library or not zero_color then return "unavailable id="..a[1] end
    local function vector(i) return utils.vector(a[i],a[i+1],a[i+2]) end
    local start,finish,cam,target=vector(5),vector(8),vector(11),vector(14)
    local function info() return assert(utils.get_struct_object("ScriptStruct /Script/Engine.HitResult")) end
    local function trace(p,q)
        local out=info()
        local ok=kismet_system_library:LineTraceSingle(world,p,q,channel,false,{},0,out,true,zero_color,zero_color,0.0)
        return result(ok,out)
    end
    local hand=trace(start,finish)
    local camera=trace(cam,target)
    local mouse=info()
    local cursor=result(pc:GetHitResultUnderCursorByChannel(0,false,mouse),mouse)
    local laser,angle,offset="missing","na","na"
    if utils.getValid(component) and length>0 then
        local pos=component:K2_GetComponentLocation()
        local dir=component:GetForwardVector()
        local dest=utils.vector(pos.X+dir.X*length,pos.Y+dir.Y*length,pos.Z+dir.Z*length)
        laser=trace(pos,dest)
        local dx,dy,dz=finish.X-start.X,finish.Y-start.Y,finish.Z-start.Z
        local norm=math.sqrt((dx*dx+dy*dy+dz*dz)*(dir.X^2+dir.Y^2+dir.Z^2))
        if norm>0 then
            local dot=(dx*dir.X+dy*dir.Y+dz*dir.Z)/norm
            angle=string.format("%.3f",math.deg(math.acos(math.max(-1,math.min(1,dot)))))
        end
        offset=distance(point(start),point(pos))
    end
    return string.format("id=%d scale=%.3f px=%d,%d channel=%d start=%s end=%s hand=%s camera=%s cursor=%s laser=%s handCursor=%s handCamera=%s handLaser=%s angleDeg=%s originDelta=%s",
        a[1],a[2],a[3],a[4],channel,xyz(point(start)),xyz(point(finish)),xyz(hand),xyz(camera),xyz(cursor),xyz(laser),
        channel==0 and distance(hand,cursor) or "na",distance(hand,camera),distance(hand,laser),angle,offset)
end
return compare
