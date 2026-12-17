#include "pch.h"
#include "Diagnostics.h"
#include <cmath>
#include <cstdio>
#include <atomic>
#include "Ray.h"
#include "Target.h"

namespace diag {
using uevr::API;
// Owned by the engine tick. No UObject access or logging on the XInput callback.
Options options;
static Gate reports,objects;
static Window stats;
static bool sample=false, mapped=false, slate=false, hit=false, projected=false;
static float nx{},ny{};
static double cam[3]{},ray[3]{};
static char events[192]{};
static size_t used{};
static bool held{};
static std::atomic<float> meters{};
static ::ray::Point local{};
static ::ray::Pair pair{};
static bool aimed{},ready{};
static double worldScale{};
static unsigned long long sequence{};
float rawMeters() noexcept{return meters.load(std::memory_order_relaxed);}
void setScale(float value) noexcept {
    if(meters.load(std::memory_order_relaxed)!=value)meters.store(value,std::memory_order_relaxed);
}
void controller(double f,double r,double u) noexcept {local={f,r,u};aimed=true;}
void initialize() noexcept {
    if(!options.enabled)return;
    try {
        auto p=API::get()->param();
        auto v=p->version;
        API::get()->log_info("[M2M2] init phase=2 build=native-target-8 api=%d.%d.%d vr=%d hookDisabled=%d period_ms=%d",
            v?v->major:-1,v?v->minor:-1,v?v->patch:-1,p->vr!=nullptr,
            API::UObjectHook::is_disabled(),options.period);
    }catch(...){options.enabled=false;}
}
// Engine thread only. Non-nested diagnostic sections, separate from VR routing.
static double probeUs{},windowProbe{},windowOther{};
static unsigned windowTicks{};
ProbeTime::ProbeTime(const char* label) noexcept:stage(label) {
    if(options.enabled && options.cpu)start=std::chrono::steady_clock::now();
}
ProbeTime::~ProbeTime() noexcept {
    if(start.time_since_epoch().count()){
        const double elapsed=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        probeUs+=elapsed;
        static ULONGLONG next{};
        if(elapsed>5000 && GetTickCount64()>=next){
            next=GetTickCount64()+2000;
            API::get()->log_info("[M2M2] slowProbe stage=%s us=%.2f",stage,elapsed);
        }
    }
}
Tick::Tick() noexcept:timed(options.enabled && options.cpu) {
    probeUs=0;
    sample=false;
    if(!options.enabled)return;
    ++stats.ticks;
    sample=reports.due(GetTickCount64(),options.period);
    mapped=projected=aimed=ready=false;
    if(timed){
        start=std::chrono::steady_clock::now();
        if(!QueryThreadCycleTime(GetCurrentThread(),&cycles))cycles=0;
    }
}
Tick::~Tick() noexcept {
    if(!timed)return;
    unsigned long long end{};
    auto ok=QueryThreadCycleTime(GetCurrentThread(),&end);
    auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
    windowProbe+=probeUs;
    windowOther+=(std::max)(0.,us-probeUs);
    ++windowTicks;
    stats.add(us,ok && cycles && end>=cycles?end-cycles:0);
}
bool sampling() noexcept {return options.enabled && sample;}
void fault() noexcept {if(options.enabled)++stats.faults;}
void edge(int kind,int code,bool down) noexcept {
    if(!options.enabled || !options.input)return;
    ++stats.edges;
    ++stats.byKind[kind][down];
    if(kind==2)return; // wheel bursts are counted, not formatted per detent
    if(used+24>=sizeof events){++stats.misses;return;}
    auto n=std::snprintf(events+used,sizeof events-used,"%c%d%c ",kind==0?'M':kind==1?'K':'W',code,down?'+':'-');
    if(n>0 && size_t(n)<sizeof events-used)used+=n;
}
void bridge(bool state,bool ok) noexcept {
    if(!options.enabled || !options.lua)return;
    held=state; ++stats.bridge; if(!ok)++stats.errors;
}
void world(const double* position,const double* dir,const double* forward,const double* right,const double* up) noexcept {
    if(target::enabled)target::world(position,dir,forward,right,up,meters.load(std::memory_order_relaxed));
    if(!options.enabled || !sample || !(options.projection||options.raycast))return;
    std::copy_n(position,3,cam);std::copy_n(dir,3,ray);projected=true;
    if(!options.raycast || !aimed || !options.lua)return;
    try{
        worldScale=target::enabled?float(target::effectiveScale()):meters.load(std::memory_order_relaxed)*API::VR::get_mod_value<float>("VR_WorldScale");
        ready=::ray::make(pair,cam,dir,forward,right,up,local,worldScale,target::traceExtent());
    }catch(...){ready=false;}
}
static void compare(int x,int y){
    auto& a=API::get();
    if(!ready){a->log_info("[M2M2] compare skipped=scale_or_geometry");return;}
    auto pawn=a->get_local_pawn(0);
    if(!pawn||API::UObjectHook::is_disabled()||!API::UObjectHook::exists(pawn))return;
    auto c=pawn->get_class();
    if(!c||!c->get_fname()||c->get_fname()->to_string()!=L"MyPawnCPP_BP3_C")return;
    const auto id=++sequence;
    const auto& p=pair.origin;const auto& q=pair.end;const auto& t=pair.cameraEnd;
    char data[600]{};
    auto n=std::snprintf(data,sizeof data,"%llu %.6f %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f",
        id,worldScale,x,y,p[0],p[1],p[2],q[0],q[1],q[2],cam[0],cam[1],cam[2],t[0],t[1],t[2]);
    if(n<=0||size_t(n)>=sizeof data)return;
    selection(id);
    a->dispatch_lua_event("m2m2.ray",data);
}
void projection(bool isSlate,bool got,float x,float y) noexcept {
    if(!options.enabled || !sample || !options.projection)return;
    mapped=true;slate=isSlate; hit=got; nx=x; ny=y;
}
static void pose(const char* role,int index) {
    auto vr=API::get()->param()->vr;
    if(index<0){API::get()->log_info("[M2M2] pose %s unavailable",role);return;}
    UEVR_Vector3f p{}; UEVR_Quaternionf q{};
    vr->get_aim_pose(index,&p,&q);
    const auto norm=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    const bool sane=std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&norm>0.8f&&norm<1.2f;
    API::get()->log_info("[M2M2] pose %s index=%d sane=%d xyz=%.4f,%.4f,%.4f xyzw=%.4f,%.4f,%.4f,%.4f",
        role,index,sane,p.x,p.y,p.z,q.x,q.y,q.z,q.w);
}
void finish(API::UObject* ui,int x,int y,bool reflection,bool failed) noexcept {
    if(!options.enabled)return;
    ProbeTime timer("finish");
    try {
        if(options.explorer && objects.due(GetTickCount64(),options.exploreMs)) explore(ui,options.detail);
        if(!sample)return;
        auto& api=API::get(); auto vr=api->param()->vr;
        if(options.projection){
            auto raw=API::VR::get_mod_value<std::string>("VR_WorldScale");
            api->log_info("[M2M2] scaleSetting raw=%s meters=%.4f",raw.c_str(),rawMeters());
        }
        if(options.tracking && vr && vr->is_openvr && vr->is_using_controllers && vr->get_aim_pose && vr->get_left_controller_index && vr->get_right_controller_index){
            api->log_info("[M2M2] tracking openvr=%d controller_activity=%d",vr->is_openvr(),vr->is_using_controllers());
            pose("L",vr->get_left_controller_index());pose("R",vr->get_right_controller_index());
        }
        if(options.projection){
            api->log_info("[M2M2] mapping=%s target=%d rawUV=%.5f,%.5f lastClient=%d,%d reflection=%d failed=%d",
              !mapped?"none":slate?"slate":projected?"world":"fallback",mapped&&hit,mapped?nx:0,mapped?ny:0,x,y,reflection,failed);
            if(projected)api->log_info("[M2M2] cameraUE=%.2f,%.2f,%.2f projectDir=%.5f,%.5f,%.5f",
                cam[0],cam[1],cam[2],ray[0],ray[1],ray[2]);
        }
        if(options.input)api->log_info("[M2M2] input edges=%llu dropped=%llu mouse+/-=%llu/%llu key+/-=%llu/%llu wheel+/-=%llu/%llu %s",
            stats.edges,stats.misses,stats.byKind[0][1],stats.byKind[0][0],stats.byKind[1][1],stats.byKind[1][0],stats.byKind[2][1],stats.byKind[2][0],events);
        if(options.lua){
            api->log_info("[M2M2] bridge writes=%llu errors=%llu lastHeld=%d",stats.bridge,stats.errors,held);
            if(api->param()->functions->dispatch_lua_event){
                api->dispatch_lua_event("m2m2.sample","1");
                if(options.raycast && aimed && projected && vr && vr->is_using_controllers && vr->is_using_controllers())compare(x,y);
            }
        }
        if(options.cpu && windowTicks)
            api->log_info("[M2M2] splitCost ticks=%u explicitProbesUs=%.2f remainingTickUs=%.2f",
                windowTicks,windowProbe/windowTicks,windowOther/windowTicks);
        windowProbe=windowOther=0;windowTicks=0;
        if(options.cpu)api->log_info("[M2M2] tick n=%llu wall_avg_us=%.2f wall_max_us=%.2f avg_thread_cycles=%llu exceptions=%llu",
            stats.measured,stats.mean(),stats.peak,stats.measured?stats.cycles/stats.measured:0,stats.faults);
        stats={};used=0;events[0]=0;
    } catch(...) {
        options.enabled=false;
        try{API::get()->log_info("[M2M2] diagnostics disabled after exception");}catch(...){}
    }
}
}
