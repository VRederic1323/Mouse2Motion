#include "pch.h"
#include "Motion2Mouse.h"
#include "Target.h"
#include "Diagnostics.h"
#include "../../../Original/UEVR_sourcecode/dependencies/openvr/headers/openvr.h"
#include <cstdio>
#include <cstring>
#include <atomic>
#include "PanelFrame.h"
#include "ResidentLabel.h"


namespace target {
using uevr::API;
bool enabled=false;
Gate gate{};
namespace {
struct State {
    Vec origin{},direction{},eye{},center{};
    ray::Point relative{};
    ray::Pair segment{};
    Vec trackF{},trackR{},trackU{};
    resident::Basis axes{};
    bool good{},isPanel{},hit{},localReady{},worldReady{},sample{};
    int edges{};
    float depth{},u{},v{},scale{},width{},height{},difference{-1};
    bool anchorReady{},map{},measured{},outside{},strict{},rotate{};
    Vec right{},up{},normal{};
    const char* mode="none";
    unsigned id{};
};
State s;
unsigned seq{},counts[6]{},missing{},stuck{},noPose{};
std::atomic<DWORD> tickThread{};
vr::IVROverlay* overlay{};
vr::VROverlayHandle_t dot{},beam{};
bool visibleDot{},visibleBeam{},waiting{},reported{},sentPanel{};
vr::VROverlayHandle_t namePlate{};
bool labelVisible{};
ULONGLONG retry{},hideReport{};

const char* lastMode="none";
using Handle=vr::VROverlayHandle_t;
static unsigned char pixels[64*64*4],strip[128*8*4];
bool acquireOwn(const char* key,Handle& h){
    const auto error=overlay->CreateOverlay(key,key,&h);
    if(!error)return true;
    const bool own=error==vr::VROverlayError_KeyInUse && !overlay->FindOverlay(key,&h) &&
        overlay->GetOverlayRenderingPid(h)==GetCurrentProcessId();
    const bool recovered=own && !overlay->HideOverlay(h) && !overlay->ClearOverlayTexture(h);
    API::get()->log_info("[M2M2] overlayKey key=%s error=%d recovered=%d",key,int(error),recovered);
    return recovered;
}
bool texture(Handle& handle,bool line){
    if(handle)return true;
    const auto key=line?"Motion2Mouse.ML.beam.1":"Motion2Mouse.ML.point.1";
    Handle h{};
    if(!acquireOwn(key,h))return false;
    auto data=line?strip:pixels;
    const int w=line?128:64,ht=line?8:64;
    for(int y=0;y<ht;y++)for(int x=0;x<w;x++){
        float a=(x+.5f)*2/w-1,b=(y+.5f)*2/ht-1;
        float r=line?b*b:a*a+b*b;
        const float glow=r>=1?0.f:std::exp(-4*r);
        auto p=data+4*(y*w+x);
        p[0]=static_cast<unsigned char>(60+195*std::exp(-30*r));
        p[1]=235;p[2]=255;
        p[3]=static_cast<unsigned char>(255*(std::min)(1.f,.72f*glow+std::exp(-32*r)));
    }
    if(overlay->SetOverlayInputMethod(h,vr::VROverlayInputMethod_None) ||
       overlay->SetOverlaySortOrder(h,line?50:51) ||
       overlay->SetOverlayRaw(h,data,w,ht,4)){
        overlay->DestroyOverlay(h);return false;
    }
    handle=h;return true;
}
// Sample the installed UEVR Slate quad, never the framework or dashboard overlay.

struct Transform {
    uint64_t generation{};
    Handle handle{};
    vr::HmdMatrix34_t pose{};
    ULONGLONG time{};
};
PanelFrame<Transform> frames;
std::atomic<uint64_t> published{},renderNs{},readNs{};
uint64_t generation{};
std::chrono::steady_clock::time_point dispatched;
using Clock=std::chrono::steady_clock;
std::atomic<unsigned> applied{},failed{};
bool submitted{};
bool slate(Vec& center,Vec& right,Vec& up,Vec& normal,float& width,float& height,bool rotate=false,bool strict=false){
    if(!overlay)return false;
    static Handle h{};
    const bool profile=diag::sampling() && diag::options.cpu;
    const auto t0=profile?Clock::now():Clock::time_point{};
    if(!h && overlay->FindOverlay("Slate",&h))return false;
    if(rotate){
        if(!++generation)++generation;
        frames.publish({generation,h,{{{right.x,up.x,normal.x,center.x},{right.y,up.y,normal.y,center.y},
            {right.z,up.z,normal.z,center.z}}},GetTickCount64()});
        submitted=true;
        published.store(generation,std::memory_order_release);
    }
    vr::HmdMatrix34_t t{};
    vr::ETrackingUniverseOrigin space{};
    float w{};
    uint32_t tx{},ty{};
    if(overlay->GetOverlayTransformAbsolute(h,&space,&t) || space!=vr::TrackingUniverseStanding ||
       overlay->GetOverlayWidthInMeters(h,&w) || overlay->GetOverlayTextureSize(h,&tx,&ty) ||
       !tx || !ty || !overlay->IsOverlayVisible(h)){
        h=0;return false;
    }
    const auto t1=profile?Clock::now():Clock::time_point{};
    auto col=[&](int i){return Vec{t.m[0][i],t.m[1][i],t.m[2][i]};};
    auto delta=v_sub(col(3),center);
    s.difference=std::sqrt(v_dot(delta,delta));
    // Reject a previous or parked panel during transitions.
    if(!(s.difference<.15f && w>width*.7f && w<width*1.3f && v_dot(normal,col(2))>.9f))return false;
    if(strict){
        vr::VRTextureBounds_t bounds{};
        float aspect{},curve{};
        if(overlay->GetOverlayTextureBounds(h,&bounds) || overlay->GetOverlayTexelAspect(h,&aspect) ||
           overlay->GetOverlayCurvature(h,&curve) || !(std::abs(curve)<.001f && std::abs(aspect-1)<.001f &&
           bounds.uMin==0 && bounds.vMin==0 && bounds.uMax==1 && bounds.vMax==1 &&
           v_dot(right,col(0))>.97f && v_dot(up,col(1))>.97f && v_dot(normal,col(2))>.97f &&
           s.difference<.06f && std::abs(w*float(ty)/float(tx)-height)<.04f))return false;
    }
    if(profile)API::get()->log_info("[M2M2] slateCost strict=%d rotate=%d transformUs=%.2f validationUs=%.2f",
        strict,rotate,std::chrono::duration<double,std::micro>(t1-t0).count(),
        std::chrono::duration<double,std::micro>(Clock::now()-t1).count());
    right=col(0);up=col(1);normal=col(2);center=col(3);
    width=w;height=w*float(ty)/float(tx);return true;
}
bool acquire(){
    if(dot && beam && overlay)return true;
    auto now=GetTickCount64();
    if(now<retry)return false;
    retry=now+5000;
    auto p=API::get()->param();
    if(!p->openvr || !p->openvr->get_vr_overlay || !p->vr->is_openvr())return false;
    overlay=reinterpret_cast<vr::IVROverlay*>(p->openvr->get_vr_overlay());
    bool ok=overlay && texture(dot,false) && texture(beam,true);
    if(!reported || ok)API::get()->log_info("[M2M2] overlay created=%d",ok);
    reported=true;
    return ok;
}
void hide(Handle h,bool& shown){
    if(overlay && h && shown){
        const auto err=overlay->HideOverlay(h);
        if(!err)shown=false;
        else if(GetTickCount64()>=hideReport){
            hideReport=GetTickCount64()+2000;
            API::get()->log_info("[M2M2] hideError dot=%d code=%d",h==dot,int(err));
        }
    }
}
void clear(){hide(dot,visibleDot);hide(beam,visibleBeam);}
bool place(Handle h,bool& visible,Vec pos,Vec x,Vec y,Vec z,float width,float alpha){
    vr::HmdMatrix34_t t{{{x.x,y.x,z.x,pos.x},{x.y,y.y,z.y,pos.y},{x.z,y.z,z.z,pos.z}}};
    if(overlay->SetOverlayTransformAbsolute(h,vr::TrackingUniverseStanding,&t) ||
       overlay->SetOverlayWidthInMeters(h,width) || overlay->SetOverlayAlpha(h,alpha))return false;
    if(!visible && overlay->ShowOverlay(h))return false;
    visible=true;return true;
}
bool draw(float depth,bool marker=true){
    if(!(depth>.005f && std::isfinite(depth)) || !acquire())return false;
    const auto hit=v_add(s.origin,v_scale(s.direction,depth));
    const auto toEye=v_sub(s.eye,hit);
    const auto dist=std::sqrt(v_dot(toEye,toEye));
    if(!(dist>.01f && std::isfinite(dist)))return false;
    auto z=v_norm(toEye);
    auto x=v_norm(v_cross(std::abs(z.y)>.98f?Vec{0,0,1}:Vec{0,1,0},z));
    auto y=v_cross(z,x);
    float size=std::clamp(dist*.022f,.006f,8.f);
    if(marker){
        if(!place(dot,visibleDot,hit,x,y,z,size,.68f))return false;
    }else hide(dot,visibleDot);
    if(!s.isPanel && !s.map){hide(beam,visibleBeam);return true;} // normal world uses the UE capsule
    if(!s.isPanel)depth=(std::min)(depth,2.0f); // direction only, never extend the hit position
    auto side=v_cross(z,s.direction);
    if(v_dot(side,side)<1e-8f){hide(beam,visibleBeam);return true;}
    auto by=v_norm(side);
    auto bz=v_cross(s.direction,by);
    auto mid=v_add(s.origin,v_scale(s.direction,depth*.5f));
    return !overlay->SetOverlayTexelAspect(beam,depth/(16*.003f)) &&
           place(beam,visibleBeam,mid,s.direction,by,bz,depth,.85f);
}
}
namespace {
struct Original {
    bool received{},armed{},hovered{};
    unsigned request{};
    char why[32]{};
    spatial::Sample sample{};
    bool query(API::UObject* ui,int kind){
        received=false;sample={};hovered=false;
        if(!ui || !API::UObjectHook::exists(ui))return false;
        if(!++request)++request;
        char data[80]{};
        std::snprintf(data,sizeof data,"%u %d %llu",request,kind,reinterpret_cast<uintptr_t>(ui));
        strcpy_s(why,"noReply");
        armed=true;
        try{API::get()->dispatch_lua_event("m2m2.bind",data);}catch(...){armed=false;return false;}
        armed=false;
        return received && sample.valid(kind==2);
    }
} original;
}
void binding(const char* data){
    auto& o=original;
    if(!data || tickThread.load()!=GetCurrentThreadId() || !o.armed || o.received)return;
    auto& a=o.sample;
    unsigned id{};int hovered{};
    if(sscanf_s(data,"%u %llu %llu %llu %d %lf %lf %lf %f %f %f %f %d %f %f %f %f %f",&id,&a.actor,&a.widget,&a.mesh,&a.index,
          &a.position[0],&a.position[1],&a.position[2],&a.x,&a.y,&a.w,&a.h,&hovered,&a.viewportW,&a.viewportH,&a.dpi,&a.absoluteX,&a.absoluteY)==18 && id==o.request){
        o.received=true;o.hovered=hovered==1;strcpy_s(o.why,"invalidSample");
    }else if(id==o.request)sscanf_s(data,"%*u %31[a-zA-Z]",o.why,unsigned(sizeof o.why));
}
// UEVR Mods.cpp orders VR::on_present (Slate submission) before PluginLoader.
void present(){
    const auto id=published.load(std::memory_order_acquire);
    if(!id)return;
    const bool sample=(id%32)==0;
    const auto start=sample?Clock::now():Clock::time_point{};
    auto copy=frames.read();
    if(copy.generation!=id || GetTickCount64()-copy.time>65)return;
    if(sample)readNs.store(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count());
    // Resolve from the host on the presenting thread. No API pointers in snapshots.
    auto param=API::get()->param();
    if(!param->openvr || !param->openvr->get_vr_overlay || !param->vr->is_openvr())return;
    auto current=reinterpret_cast<vr::IVROverlay*>(param->openvr->get_vr_overlay());
    if(!current || !current->IsOverlayVisible(copy.handle) || published.load(std::memory_order_acquire)!=id)return;
    if(current->SetOverlayTransformAbsolute(copy.handle,vr::TrackingUniverseStanding,&copy.pose))++failed;
    else ++applied;
    if(sample)renderNs.store(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count());
}
bool outside(){return s.outside;}
bool snapshot(Vec& c,Vec& r,Vec& u,Vec& n){
    if(!s.good || (!s.isPanel && !s.outside) || !acquire())return false;
    c=s.center;r=s.right;u=s.up;n=s.normal;
    float w=s.width,h=s.height;
    return slate(c,r,u,n,w,h,false,true);
}
bool currentPanel(){
    if(!s.strict)return true;
    auto c=s.center,r=s.right,u=s.up,n=s.normal;
    float w=s.width,h=s.height;
    if(!s.measured || !slate(c,r,u,n,w,h,false,true))return false;
    const auto check=intersect(s.origin,s.direction,c,r,u,n,w,h,true,s.outside);
    if(s.outside)return check.path==Surface::Outside;
    if(check.path!=Surface::UI || std::abs(check.u-s.u)>.001f || std::abs(check.v-s.v)>.001f)return false;
    return s.difference<.001f &&
        v_dot(n,s.normal)>.99999f && v_dot(r,s.right)>.99999f && std::abs(w-s.width)<.001f && std::abs(h-s.height)<.001f;
}
int slateVisible(){
    if(!acquire())return -1;
    Handle h{};
    if(overlay->FindOverlay("Slate",&h))return -1;
    return overlay->IsOverlayVisible(h)?1:0;
}
bool poseReady(){return s.good;}
unsigned nextRay(){return seq+1;}
double effectiveScale(){return s.scale;}
bool correctOutside(){return s.outside && s.worldReady && !s.map;}
bool rayReady(){return s.worldReady;}
bool panelHit(){return s.hit;}
const char* panelMode(){return s.mode;}
bool inPanel(){return enabled && s.isPanel;}
void leftEdge(bool down) noexcept {s.edges|=down?2:4;}
void begin() noexcept {
    tickThread.store(GetCurrentThreadId(),std::memory_order_relaxed);
    if(waiting){
        ++missing;
        if(s.sample)API::get()->log_info("[M2M2] impact missing id=%u",s.id);
        clear();
    }
    submitted=false;
    waiting=false;s={};gate.blocked=enabled;
    if(!enabled)clear();
}
void pose(Vec origin,Vec direction,Vec eye,bool valid){
    s.origin=origin;s.direction=direction;s.eye=eye;
    s.good=enabled && valid && std::isfinite(v_dot(origin,origin)) && v_dot(direction,direction)>.99f;
    gate.blocked=enabled && !s.good;
}
bool panel(const char* mode,Vec center,Vec right,Vec up,Vec normal,float width,float height,
           float& u,float& v,bool& hit,bool rotate,bool mixed){
    const auto start=std::chrono::steady_clock::now();
    const auto desiredCenter=center,desiredRight=right,desiredUp=up,desiredNormal=normal;
    const auto desiredW=width,desiredH=height;
    s.strict=rotate || mixed;s.rotate=rotate && s.good;
    if((s.strict || !std::strcmp(mode,"gaze")) && acquire() && s.good)
        s.measured=slate(center,right,up,normal,width,height,rotate,s.strict);
    s.right=right;s.up=up;s.normal=normal;
    s.mode=mode;s.center=center;s.isPanel=true;s.width=width;s.height=height;
    // Same physical plane as UEVR's uncurved standing-space Slate overlay.
    const auto measured=intersect(s.origin,s.direction,center,right,up,normal,width,height,
                                  s.good && (!s.strict || s.measured),mixed);
    const auto den=measured.den;
    s.depth=measured.depth;
    s.u=u=measured.u;
    s.v=v=measured.v;
    s.hit=measured.path==Surface::UI;
    // The next render pose must also be clear before forwarding a world action.
    s.outside=measured.path==Surface::Outside &&
        intersect(s.origin,s.direction,desiredCenter,desiredRight,desiredUp,desiredNormal,
                  desiredW,desiredH,true,mixed).path==Surface::Outside;
    if(diag::sampling())API::get()->log_info("[M2M2] geometry mode=%s rotate=%d mixed=%d measured=%d center=%.3f,%.3f,%.3f right=%.3f,%.3f,%.3f up=%.3f,%.3f,%.3f normal=%.3f,%.3f,%.3f size=%.3f,%.3f uv=%.3f,%.3f den=%.4f route=%s us=%.2f",
        mode,rotate,mixed,s.measured,center.x,center.y,center.z,right.x,right.y,right.z,up.x,up.y,up.z,normal.x,normal.y,normal.z,
        width,height,s.u,s.v,den,s.hit?"ui":s.outside?"world":"block",
        std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());
    if(s.outside){s.isPanel=false;s.mode="outside";u=v=.5f;}
    hit=s.hit;gate.blocked=!hit;
    return !s.outside;
}
double traceExtent(){return extent(s.map);}
void mapView(int state){
    static int previous=-2;
    s.map=state==1;
    if(diag::options.enabled && (state!=previous || diag::sampling()))
        API::get()->log_info("[M2M2] mapView mode=%d extent=%.0f pose=%d",state,traceExtent(),s.good);
    previous=state;
}
void local(double f,double r,double u,Vec forward,Vec right,Vec up){
    s.trackF=forward;s.trackR=right;s.trackU=up;
    if(!s.good)return;
    s.relative={f,r,u};s.localReady=true;
}
void world(const double* cam,const double* dir,const double* f,const double* r,const double* u,float meters){
    if(!s.localReady)return;
    float factor{};
    try{factor=API::VR::get_mod_value<float>("VR_WorldScale");}catch(...){return;}
    static float lastFactor{},lastMeters{};
    if(diag::options.enabled && (diag::sampling() || factor!=lastFactor || meters!=lastMeters)){
        API::get()->log_info("[M2M2] spatialScale meters=%.4f factor=%.4f effective=%.4f panel=%d",meters,factor,meters*factor,s.isPanel);
        lastFactor=factor;lastMeters=meters;
    }
    if(namesEnabled)for(int i=0;i<3;i++){
        s.axes.forward[i]=f[i];s.axes.right[i]=r[i];s.axes.up[i]=u[i];
    }
    s.scale=meters*factor;
    s.anchorReady=ray::make(s.segment,cam,dir,f,r,u,s.relative,s.scale,traceExtent());
    s.worldReady=s.anchorReady && !s.isPanel;
}
void updateLabel(API::UObject* ui,bool allowed) noexcept {
    static ULONGLONG next{};
    static uintptr_t current{};
    static resident::Content uploaded{},wanted{};
    static resident::Pixels pixels{};
    static resident::Options settings{};
    static ULONGLONG textDue{};
    auto off=[](){
        hide(namePlate,labelVisible);
        current=0;
    };
    if(!namesEnabled || !allowed || !enabled || !s.good || !s.worldReady || s.isPanel || s.map){
        if(labelVisible)off();
        next=0;
        return;
    }
    const auto now=GetTickCount64();
    if(now<next)return;
    next=now+40;
    try{
        diag::ResidentSample sample;
        if(!diag::sampleResident(ui,sample) || !acquire()){
            static ULONGLONG reportAt{};
            if(diag::options.enabled && now>=reportAt){
                API::get()->log_info("[M2M2] nameSkip stage=%s",sample.id?"overlay":sample.stage);
                reportAt=now+2000;
            }
            off();return;
        }
        if(!original.query(ui,0) || original.sample.actor!=sample.id){off();return;}
        static spatial::Sample lastBinding{};
        if(!lastBinding.same(original.sample))textDue=0;
        lastBinding=original.sample;
        resident::Point localPos{},actor=original.sample.position;
        if(!resident::relative(localPos,actor,s.segment.origin,s.axes,s.scale,labelLift)){off();return;}
        auto anchor=v_add(s.origin,v_add(v_scale(s.trackF,float(localPos[0])),
            v_add(v_scale(s.trackR,float(localPos[1])),v_scale(s.trackU,float(localPos[2])))));
        auto eye=v_sub(s.eye,anchor);
        float distance=std::sqrt(v_dot(eye,eye));
        if(!(distance>.20f && distance<1000.f && v_dot(eye,s.direction)<0)){off();return;}
        const bool changed=current!=sample.id;
        if(changed || now>=textDue || settings!=resident::settings){
            settings=resident::settings;
            textDue=now+250;
            try{wanted=diag::residentContent(ui,sample);}
            catch(...){
                diag::fault();
                wanted=resident::compose(sample.name,L"",L"",L"",{},settings);
                textDue=now+2000;
            }
        }
        if(wanted.empty()){off();next=now+150;return;}
        const bool refresh=wanted!=uploaded;
        if(refresh && !resident::raster(wanted,pixels)){uploaded={};off();next=now+500;return;}
        const float width=std::clamp(distance*.13f*labelSize,.20f,60.f)*pixels.width/384.f;
        anchor=v_add(anchor,v_scale(s.trackU,width*.5f*pixels.height/pixels.width));
        auto normal=v_norm(v_sub(s.eye,anchor));
        auto right=v_cross(s.trackU,normal);
        if(v_dot(right,right)<1e-6f)right=v_cross(s.trackF,normal);
        right=v_norm(right);
        const auto up=v_cross(normal,right);
        if(!namePlate){
            Handle h{};
            if(!acquireOwn("Motion2Mouse.ML.resident.1",h)){next=now+2000;return;}
            if(overlay->SetOverlayInputMethod(h,vr::VROverlayInputMethod_None) ||
               overlay->SetOverlaySortOrder(h,40)){
                overlay->DestroyOverlay(h);next=now+2000;return;
            }
            namePlate=h;
        }
        if(refresh){
            if(overlay->SetOverlayRaw(namePlate,pixels.data.data(),pixels.width,pixels.height,4)){
                uploaded={};off();next=now+500;return;
            }
            uploaded=wanted;
        }
        if(!place(namePlate,labelVisible,anchor,right,up,normal,width,1.f)){off();return;}
        current=sample.id;
        if(diag::options.enabled && (changed || refresh || diag::sampling()))
            API::get()->log_info("[M2M2] namePlate visible=%d changed=%d world=%.1f,%.1f,%.1f depth=%.3f width=%.3f refresh=%d pixels=%d,%d",
                overlay->IsOverlayVisible(namePlate),changed,actor[0],actor[1],actor[2],distance,width,refresh,pixels.width,pixels.height);
    }catch(...){off();diag::fault();next=now+1000;}
}
void finish(bool hover,int x,int y) noexcept {
    try{
        if(!submitted)published.store(0,std::memory_order_release);
        if(!enabled){clear();sentPanel=false;return;}
        auto& api=API::get();
        s.sample=diag::sampling();
        if(s.sample){
            if(diag::options.cpu){
                auto total=renderNs.exchange(0),sync=readNs.exchange(0);
                if(total)api->log_info("[M2M2] renderCost presentUs=%.3f snapshotUs=%.3f",total/1000.,sync/1000.);
            }
            const auto writes=applied.exchange(0),errors=failed.exchange(0);
            if(writes || errors || s.rotate)
                api->log_info("[M2M2] freePose applied=%u errors=%u measured=%d",writes,errors,s.measured);
            api->log_info("[M2M2] outcomes valid=%u miss=%u overlap=%u origin=%u invalid=%u reset=%u missing=%u stuck=%u noPose=%u",
                counts[0],counts[1],counts[2],counts[3],counts[4],counts[5],missing,stuck,noPose);
            for(auto& n:counts)n=0;
            missing=stuck=noPose=0;
        }
        if(lastMode!=s.mode && diag::options.enabled){
            lastMode=s.mode;
            api->log_info("[M2M2] panelMode mode=%s measured=%d",s.mode,s.measured);
        }
        if(s.isPanel){
            sentPanel=true;
            bool ok=s.hit && draw(s.depth);
            if(!ok)clear();
            if(api->param()->functions->dispatch_lua_event)
                api->dispatch_lua_event("m2m2.target",(!s.hit||ok)?"ui":"legacy");
            if(s.sample)api->log_info("[M2M2] target mode=%s valid=%d drawn=%d blocked=%d center=%.4f,%.4f,%.4f size=%.4f,%.4f t=%.4f uv=%.5f,%.5f pixel=%d,%d hover=%d measured=%d centerDelta=%.4f",
                s.mode,s.hit,ok,gate.blocked,s.center.x,s.center.y,s.center.z,s.width,s.height,s.depth,s.u,s.v,x,y,hover,s.measured,s.difference);
            return;
        }
        if(sentPanel){clear();sentPanel=false;}
        if(!s.worldReady || !api->param()->functions->dispatch_lua_event){
            clear();
            if(!s.good)++noPose;
            if(visibleDot)++stuck;
            if(s.sample)api->log_info("[M2M2] noRay pose=%d local=%d",s.good,s.localReady);
            if(api->param()->functions->dispatch_lua_event)api->dispatch_lua_event("m2m2.target","ui");
            return;
        }
        const int probe=diag::options.enabled && diag::options.raycast ? (int(s.sample)|s.edges|((s.sample||s.edges) && diag::hoverProbe?8:0)) : 0;
        s.id=++seq;
        const auto& a=s.segment.origin;const auto& b=s.segment.end;
        char data[320]{};
        auto n=std::snprintf(data,sizeof data,"%u %d %.5f %.5f %.5f %.5f %.5f %.5f",s.id,probe|(s.map?16:0),a[0],a[1],a[2],b[0],b[1],b[2]);
        if(n<=0||size_t(n)>=sizeof data){clear();return;}
        if(s.sample)dispatched=Clock::now();
        waiting=true;
        api->dispatch_lua_event("m2m2.target",data);
    }catch(...){clear();diag::fault();}
}
Reply receive(const char* name,const char* data) noexcept {
    if(!name||!data||std::strcmp(name,"m2m2.hit") ||
       tickThread.load(std::memory_order_relaxed)!=GetCurrentThreadId()||!waiting)return {};
    unsigned id{};double distance{};int reason{};
    if(std::sscanf(data,"%u %lf %d",&id,&distance,&reason)!=3 || id!=s.id)return {};
    waiting=false;
    try{
        if(s.sample && diag::options.cpu)API::get()->log_info("[M2M2] replyCost id=%u elapsedUs=%.2f",id,
            std::chrono::duration<double,std::micro>(Clock::now()-dispatched).count());
        if(reason==5 && labelVisible)hide(namePlate,labelVisible);
        bool valid=reason==0 && validReturn(s.id,id,distance,s.scale,s.map);
        bool shown=valid && draw(float(distance/s.scale));
        const bool guide=!shown && guidance(s.map,s.good,s.isPanel,reason) && draw(2.f,false);
        if(!shown && !guide)clear();
        if(s.map && (s.sample || (s.edges && diag::options.enabled)))
            API::get()->log_info("[M2M2] mapRay id=%u guide=%d beam=%d marker=%d valid=%d",id,
                guide,visibleBeam && overlay && overlay->IsOverlayVisible(beam),
                visibleDot && overlay && overlay->IsOverlayVisible(dot),valid);
        ++counts[valid?0:(reason>=1 && reason<=5?reason:4)];
        if(!shown && visibleDot)++stuck;
        if(s.sample || (s.edges && diag::options.enabled))API::get()->log_info("[M2M2] impact id=%u valid=%d drawn=%d candidate=0 bright=0 dist=%.3f scale=%.3f reason=%d edges=%d visible=%d",id,valid,shown,distance,s.scale,reason,s.edges,visibleDot);
        Reply answer{id,valid && shown};
        if(valid)for(int j=0;j<3;j++)
            answer.pos[j]=s.segment.origin[j]+(s.segment.end[j]-s.segment.origin[j])*distance/traceExtent();
        return answer;
    }catch(...){clear();return {};}
}
}
