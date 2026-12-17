-- One request per pre-tick, consumed at most once in the post-tick.
-- Keep no UObject, FHitResult or world reference across callbacks.
local M={}
local pending,lastWorld,errors=nil,nil,0
local loaded,inspect=pcall(require,'libs/m2m_identity')
function M.push(text)
    pending=text
end
function M.take()
    local request=pending
    pending=nil
    return request
end
local function vec(utils,a,i)
    return utils.vector(a[i],a[i+1],a[i+2])
end
function M.resolve(request,utils,channel)
    if request=="ui" then return "ui" end
    if not request or request=="legacy" then return "legacy" end
    local a={}
    for token in request:gmatch("%S+") do
        local n=tonumber(token)
        if not n or n~=n or math.abs(n)>1e12 or #a>=8 then return "invalid" end
        a[#a+1]=n
    end
    if #a~=8 or a[1]~=math.floor(a[1]) or a[1]<=0 then return "invalid" end
    if a[2]~=math.floor(a[2]) or a[2]<0 or a[2]>31 then return "invalid" end
    local map=(a[2] & 16)~=0
    a[2]=a[2] & 15
    local start,finish=vec(utils,a,3),vec(utils,a,6)
    local function reply(distance,reason)
        uevr.api:dispatch_custom_event("m2m2.hit",string.format("%d %.5f %d",a[1],distance,reason))
    end
    local world=utils.get_world()
    local key=world and world:get_address()
    if not key or lastWorld~=key or not kismet_system_library or not zero_color then
        lastWorld=key
        errors=0
        reply(0,5)
        return "miss"
    end
    local hit=utils.get_struct_object("ScriptStruct /Script/Engine.HitResult")
    local watch=(a[2] & 8)~=0 and os.clock()
    local ok=kismet_system_library:LineTraceSingle(world,start,finish,channel,false,{},0,hit,true,zero_color,zero_color,0.0)
    local rayTime=watch and os.clock()-watch
    local d=hit.Distance
    local p,reason=nil,1
    if hit.bStartPenetrating then reason=2
    elseif ok and hit.bBlockingHit then
        reason=4
        if d<=0.01 then reason=3
        elseif d<=(map and 500000.01 or 100000.01) then
            local loc=hit.Location
            local x,y,z=finish.X-start.X,finish.Y-start.Y,finish.Z-start.Z
            local length=math.sqrt(x*x+y*y+z*z)
            local t=d/length
            if length>0 and d<=length+0.01 and
               (loc.X-start.X-x*t)^2+(loc.Y-start.Y-y*t)^2+(loc.Z-start.Z-z*t)^2<0.25 then
                p={X=loc.X,Y=loc.Y,Z=loc.Z}
                reason=0
            end
        end
    end
    reply(p and d or 0,reason)
    if watch then uevr.params.functions.log_info(string.format("[M2M2] traceCost id=%d ms=%.3f",a[1],rayTime*1000)) end
    if a[2]>0 and errors<3 then
        local begin=os.clock()
        local pass,msg=pcall(inspect,a[1],a[2],utils,world,start,finish,channel,p and hit)
        if not pass then
            errors=errors+1
            uevr.params.functions.log_info("[M2M2] identityError id="..a[1].." "..tostring(loaded and msg or inspect):sub(1,180):gsub("%%","_"))
        else
            uevr.params.functions.log_info(string.format("[M2M2] probeTime id=%d ms=%.3f",a[1],1000*(os.clock()-begin)))
        end
    end
    if not p then return "miss" end
    return "world",start,p,map
end
return M
