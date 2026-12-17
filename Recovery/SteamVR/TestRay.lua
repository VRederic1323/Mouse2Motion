-- Pure test doubles. No game or UEVR code runs.
local compare=assert(loadfile("lua/m2m_ray.lua"))()
local function vec(x,y,z) return {X=x,Y=y,Z=z} end
local u={get_world=function()return {}end,vector=vec,get_struct_object=function()return {}end,getValid=function(c)return c end}
local mode="hit"
local pc={GetHitResultUnderCursorByChannel=function(_,ch,complex,out)
    assert(ch==0 and not complex)
    out.Distance=8;out.Location=vec(8,4,0);return true
end}
uevr={api={get_player_controller=function()return pc end}}
zero_color={}
local calls=0
kismet_system_library={LineTraceSingle=function(_,w,p,q,ch,complex,ignore,draw,out,selfIgnore)
    calls=calls+1
    assert(draw==0 and selfIgnore and #ignore==0)
    out.Location=vec(8,p.Y,p.Z);out.Distance=mode=="overlap" and 0 or 8
    if mode=="map" then out.Location.X=310000;out.Distance=310000 end
    out.bStartPenetrating=mode=="inside"
    out.bBlockingHit=mode~="miss"
    if mode=="bad" then out.Location.X=0/0 end
    return mode~="miss"
end}
local laser={K2_GetComponentLocation=function()return vec(0,1,0)end,GetForwardVector=function()return vec(1,0,0)end}
local payload="1 100 960 540 0 1 0 100 1 0 0 0 0 100 0 0"
local s=compare(payload,u,laser,0,80)
assert(calls==3 and s:find("handCursor=3.00 handCamera=1.00 handLaser=0.00 angleDeg=0.000",1,true))
assert(compare(payload,u,nil,1,80):find("handCursor=na"))
mode="miss";assert(compare(payload,u,nil,0,80):find("hand=miss"))
mode="overlap";assert(compare(payload,u,laser,0,80):find("hand=overlap"))
assert(not pcall(compare,"broken",u,laser,0,80))
print("Ray adapter: 5 scenarios passed")
local worldID=1
u.get_world=function()return {get_address=function()return worldID end}end
package.preload["libs/m2m_identity"]=assert(loadfile("lua/m2m_identity.lua"))
local records={}
uevr.params={functions={log_info=function(s)records[#records+1]=s end}}
uevr.api.get_local_pawn=function()return nil end
local t=assert(loadfile("lua/m2m_target.lua"))()
local payload="42 0 0 1 0 100 1 0"
t.push(payload);t.push("ui")
assert(t.take()=="ui" and t.take()==nil)
local before=calls
assert(t.resolve("ui",u,0)=="ui" and t.resolve(nil,u,0)=="legacy")
assert(t.resolve("42 0 bad",u,0)=="invalid" and calls==before)
local reply
uevr.api.dispatch_custom_event=function(_,event,msg) assert(event=="m2m2.hit");reply=msg end
mode="hit"
assert(t.resolve(payload,u,0)=="miss" and reply=="42 0.00000 5")
local kind,origin,location=t.resolve(payload,u,0)
assert(kind=="world" and location.X==8 and origin.Y==1 and reply=="42 8.00000 0")
assert(t.resolve(payload,u,1)=="world" and reply=="42 8.00000 0")
mode="map"
local far="52 16 0 1 0 500000 1 0"
local kind,_,p,map=t.resolve(far,u,0)
assert(kind=="world" and map and p.X==310000 and reply=="52 310000.00000 0")
assert(t.resolve("53 0 0 1 0 500000 1 0",u,0)=="miss" and reply=="53 0.00000 4")
mode="miss"
assert(t.resolve(far,u,0)=="miss" and reply=="52 0.00000 1")
assert(t.resolve("ui",u,0)=="ui")
mode="hit"
local normal,_,_,stillMap=t.resolve(payload,u,0)
assert(normal=="world" and not stillMap and reply=="42 8.00000 0")
mode="miss";assert(t.resolve(payload,u,0)=="miss" and reply=="42 0.00000 1")
for name,code in pairs({overlap=3,inside=2,bad=4}) do
    mode=name
    assert(t.resolve(payload,u,0)=="miss" and reply=="42 0.00000 "..code)
end
mode="hit"
worldID=2
assert(t.resolve(payload,u,0)=="miss" and reply=="42 0.00000 5")
local sample="43 3 0 1 0 100 1 0"
assert(t.resolve(sample,u,0)=="world" and records[1]:find("identityError"))
local fields={}
local kinds={"Struct","Bool","Bool","Float","Float","Struct","Struct","Struct","Struct","Object","Object","Object","Name","Name","Int","Int","Int","Struct","Struct"}
for key in ("Hit bBlockingHit bInitialOverlap Time Distance Location ImpactPoint Normal ImpactNormal PhysMat HitActor HitComponent HitBoneName BoneName HitItem ElementIndex FaceIndex TraceStart TraceEnd"):gmatch("%S+") do
    local i=#fields+1
    fields[i]={get_next=function()return fields[i+1] end,get_fname=function()return {to_string=function()return key end}end,
        get_class=function()return {get_name=function()return kinds[i].."Property" end}end}
end
local fn=setmetatable({get_child_properties=function()return fields[1]end,
    find_property=function()return {is_param=function()return true end,is_return_param=function()return false end,is_out_param=function()return true end}end},
    {__call=function(_,self,h,...)
        local args={...}
        assert(#args==18)
        args[1].result=true;args[2].result=false;args[4].result=h.Distance;args[14].result=17
    end})
Statics={get_class=function()return {find_function=function()return fn end}end}
assert(t.resolve(sample,u,0)=="world" and records[2]:find("item=17") and records[6]:find("channel=1"))
kinds[11]="Int"
before=calls
assert(t.resolve(sample,u,0)=="world" and calls==before+1 and records[#records]:find("identityError"))
print("World change, NaN, penetration, probe isolation, 19-field schema and mismatch passed")
local floater=assert(loadfile("BuildingFloater.lua"))()
local top={X=10,Y=20,Z=30}
local eye={X=10,Y=20,Z=1000}
local x,y,z,dx,dy,dz,width=floater.pose(top,eye,100,.2,.3,true)
assert(x==10 and y==20 and z==60 and dz==940 and width==40)
assert(not pcall(floater.pose,top,eye,0,.2,.3,true))
local uMock={getValid=function(o)return o end,vector=function(...)return {...} end,get_struct_object=function()return {} end}
local function noop()end
local comp={SetCollisionEnabled=noop,SetGenerateOverlapEvents=noop,SetWidgetSpace=noop,GetWidgetSpace=function()return 7 end,
 SetWidget=function(self,w)self.widget=w end,GetWidget=function(self)return self.widget end,SetDrawSize=noop,
 SetVisibility=noop,SetWorldScale3D=noop,K2_SetWorldLocationAndRotation=noop,GetRenderTarget=function()return {} end}
local created,destroyed=0,0
uMock.create_component_of_class=function()created=created+1;return comp end
uMock.destroyComponent=function()destroyed=destroyed+1 end
local pawn,bld={},{}
local original={building=bld,get_class=function()return {get_fname=function()return {to_string=function()return "BuildingFloater_C" end}end} end,
 GetOwningPlayerPawn=function()return pawn end,GetDesiredSize=function()return {X=128,Y=64} end,opacity=.8,
 GetRenderOpacity=function(self)return self.opacity end,SetRenderOpacity=function(self,v)self.opacity=v end}
local tick=floater.new(uMock,{Create=function()return {GetOwningPlayerPawn=original.GetOwningPlayerPawn,SetBuilding=function(self,b)self.building=b end} end},{Conv_VectorToRotator=noop})
local a={enabled=true,verified=true,visible=true,tracked=true,unique=true,original=original,building=bld,hover=bld,
 pawn=pawn,world={},worldSpace=7,top=top,eye=eye,uu=100,size=.2,height=.3}
assert(tick(a) and tick(a) and created==1 and original.opacity==0)
a.tracked=false
assert(not tick(a) and original.opacity==.8 and destroyed==1)
a.tracked=true
comp.GetRenderTarget=noop
assert(not tick(a) and original.opacity==.8 and destroyed==2)
print("Floater mock: scale, reuse, tracking loss, fallback OK")
print("Native target: queue, UI priority, bad packet, hit, channel, miss, overlap OK")
dofile("TestSpatial.lua")
