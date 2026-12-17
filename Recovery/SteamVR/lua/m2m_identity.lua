-- Read-only. Never retain object wrappers or infer selection from hover.
local names={"Hit","bBlockingHit","bInitialOverlap","Time","Distance","Location","ImpactPoint","Normal","ImpactNormal","PhysMat","HitActor","HitComponent","HitBoneName","BoneName","HitItem","ElementIndex","FaceIndex","TraceStart","TraceEnd"}
local types={"Struct","Bool","Bool","Float","Float","Struct","Struct","Struct","Struct","Object","Object","Object","Name","Name","Int","Int","Int","Struct","Struct"}
local function schema()
    local fn=assert(Statics:get_class():find_function("BreakHitResult"),"BreakHitResult missing")
    local f=fn:get_child_properties()
    for i,key in ipairs(names) do
        assert(f,"missing "..key)
        local name,kind=f:get_fname():to_string(),f:get_class():get_name()
        assert(name:lower()==key:lower() and kind==types[i].."Property",key.." got "..name.."/"..kind)
        local p=fn:find_property(name)
        assert(p and p:is_param() and not p:is_return_param() and (i==1 or p:is_out_param()),"flags "..name)
        f=f:get_next()
    end
    assert(not f,"extra parameters")
    return fn
end
local function read(o,key,kind)
    if not o then return end
    local f=o:get_class():find_property(key)
    if f and f:get_class():get_name()==kind.."Property" then return o[key] end
end
local function obj(u,o,k)
    local v=read(o,k,"Object")
    if v then return u.getValid(v) end
end
local function label(o)
    if not o then return "-" end
    return o:get_class():get_fname():to_string().."/"..o:get_fname():to_string()
end
local function same(a,b)
    return a and b and a:get_address()==b:get_address() and "1" or "0"
end
local function squad(o,key)
    local ok,value=pcall(function()
        local h=read(o,key,"Struct")
        if h then return h.Value end
        return read(o,key,"Int")
    end)
    return ok and tostring(value or "-") or "?"
end
local function unpackHit(fn,u,h)
    local t={}
    for i=1,18 do t[i]={} end
    fn(Statics,h,table.unpack(t))
    assert(t[1].result and not t[2].result and math.abs(t[4].result-h.Distance)<0.1,"out mismatch")
    local a,c=t[10].result,t[11].result
    return a and u.getValid(a),c and u.getValid(c),t[14].result
end
local function collision(o)
    if not o then return "-" end
    local ok,v=pcall(function()
        local fn=o:get_class():find_function("GetCollisionProfileName")
        if not fn then return "-" end
        local f=fn:get_child_properties()
        if f and not f:get_next() and f:get_class():get_name()=="NameProperty" and
            fn:find_property(f:get_fname():to_string()):is_return_param() then
            return fn(o):to_string()
        end
        return "?"
    end)
    return ok and v or "?"
end
local function emit(s)
    uevr.params.functions.log_info(("[M2M2] "..s):gsub("%%","_"):gsub("[\r\n]"," ").."")
end
return function(id,flags,u,w,start,finish,ch,h)
    local fn=schema()
    local pawn=u.getValid(uevr.api:get_local_pawn(0))
    local b,part,unit=obj(u,pawn,"hitBuilding"),obj(u,pawn,"hitBuildingPart"),obj(u,pawn,"hoverUnit")
    local a,c,item
    if h then a,c,item=unpackHit(fn,u,h) end
    local master=obj(u,a,"BuildingMaster")
    local target=master or a
    local owner=obj(u,target,"ownerPawn")
    local key=string.format("id=%d flags=%d ",id,flags)
    emit("identity "..key.."channel="..ch.." actor="..label(a).." component="..label(c).." profile="..collision(c)
        .." outer="..label(c and u.getValid(c:get_outer())).." owner="..label(obj(u,a,"Owner")).." item="..tostring(item)
        .." master="..label(master).." module="..label(obj(u,target,"moduleMasterPtr")).." area="..label(obj(u,target,"areaMasterBld"))
        .." ownerPawn="..label(owner).." localOwner="..same(owner,pawn).." assigned="..squad(a,"assignedSquadID"))
    local root=obj(u,unit,"RootComponent")
    local instance=obj(u,root,"InstancedComponent")
    emit("resident "..key.."unit="..label(unit).." instance="..label(instance).." profile="..collision(instance)
        .." outer="..label(instance and u.getValid(instance:get_outer())).." hitComponentMatch="..same(c,instance))
    emit("context "..key.."building="..label(b).." part="..label(part).." unit="..label(unit).." root="..label(root)
        .." profile="..collision(root).." hoverSquad="..squad(pawn,"hoverSquadID").." unitSquad="..squad(unit,"assignedSquadID")
        .." matches="..same(target,b)..same(a,part)..same(a,unit).." road="..label(obj(u,pawn,"hoverRoad"))
        .." preview="..label(obj(u,pawn,"hoverBlueprint")).." build="..tostring(read(pawn,"placeBuilding","Int") or 0)
        .." roadmode="..tostring(read(pawn,"roadmode","Bool")==true))
    if flags & 8 ~= 0 then
        local begin=os.clock()
        local function position(o)
            if not o then return "-" end
            local ok,result=pcall(function()
                local fn=o:get_class():find_function("K2_GetActorLocation")
                local f=fn:get_child_properties()
                assert(f and not f:get_next() and f:get_class():get_name()=="StructProperty")
                assert(fn:find_property(f:get_fname():to_string()):is_return_param())
                local v=fn(o)
                assert(math.abs(v.X)<1e9 and math.abs(v.Y)<1e9 and math.abs(v.Z)<1e9)
                return string.format("%.1f,%.1f,%.1f",v.X,v.Y,v.Z)
            end)
            return ok and result or "unknown"
        end
        local bp,up=position(b),position(unit)
        local index=read(root,"InstanceIndex","Int")
        local count=-1
        if instance and index and index>=0 then
            local ok,n=pcall(function()
                local fn=instance:get_class():find_function("GetInstanceCount")
                local f=fn:get_child_properties()
                assert(f and not f:get_next() and f:get_class():get_name()=="IntProperty")
                assert(fn:find_property(f:get_fname():to_string()):is_return_param())
                return fn(instance)
            end)
            if ok and type(n)=="number" then count=n end
        end
        emit("instanceProbe "..key.."unit="..label(unit).." index="..tostring(index).." count="..count
            .." sameItem="..tostring(same(c,instance)=="1" and index and index>=0 and index<count and item==index))
        emit("hoverOrigin "..key.."building="..label(b).." xyz="..bp.." unit="..label(unit).." unitXYZ="..up
            .." source=cursor ms="..tostring((os.clock()-begin)*1000))
    end
    local function probe(channel,complex)
        local r=u.get_struct_object("ScriptStruct /Script/Engine.HitResult")
        local ok=kismet_system_library:LineTraceSingle(w,start,finish,channel,complex,{},0,r,true,zero_color,zero_color,0.0)
        local actor,component,index
        if ok and not r.bStartPenetrating and r.Distance>0.01 then actor,component,index=unpackHit(fn,u,r) end
        emit("collision "..key.."channel="..channel.." complex="..tostring(complex).." actor="..label(actor)
            .." component="..label(component).." item="..tostring(index).." dist="..tostring(r.Distance).." unitMatch="..same(actor,unit))
    end
    probe(ch,true)
    if ch==0 then probe(1,false) end
end
