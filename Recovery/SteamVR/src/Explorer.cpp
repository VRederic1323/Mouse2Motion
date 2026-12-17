#include "pch.h"
#include "Diagnostics.h"
#include "SelectionCheck.h"
#include "Target.h"
#include <string>

namespace diag {
using uevr::API;
using Obj=API::UObject;
namespace {
std::string narrow(std::wstring_view s) {
    std::string r;
    for(auto c:s.substr(0,100))r+=c>=32&&c<127?char(c):'?';
    return r;
}
bool live(Obj* o){return o && API::UObjectHook::exists(o) && o->get_class();}
std::wstring kind(Obj* o,const wchar_t* name) {
    auto p=o->get_class()->find_property(name);
    return p && p->get_class()?p->get_class()->get_name():L"";
}
Obj* child(Obj* o,const wchar_t* name){
    if(!live(o)||kind(o,name)!=L"ObjectProperty")return nullptr;
    auto slot=o->get_property_data<Obj*>(name);
    return slot && live(*slot)?*slot:nullptr;
}
std::string fields(API::UStruct* s,int limit) {
    std::string out;
    auto f=s->get_child_properties();
    for(int i=0;f && i<limit;++i,f=f->get_next()){
        if(!f->get_fname()||!f->get_class())break;
        out+=" "+narrow(f->get_fname()->to_string())+"="+narrow(f->get_class()->get_name());
    }
    if(f)out+=" ...";
    return out;
}
constexpr const wchar_t* panels[]={L"W_HUD_ArmyPanelV2",L"W_HUD_BuildingPanel",L"W_HUD_LordPanelV2",
    L"W_HUD_OverlayLegendV2",L"W_HUD_RegionPanelV2"};
constexpr const wchar_t* unresolved[]={L"ArmyWindow_HB",L"BuildingSelection_Shadow",L"Buildings_HB",
    L"DateTimeHB",L"TimeControls_HB",L"bottom_bar_border_1",L"building_categories_overlay",
    L"buildings_border",L"hiredMercenaryPanel",L"paperBG_buildingsExterior",L"paperBG_grad_img",
    L"playerLord",L"unitCardUniformGrid"};
constexpr const char* roles[]={"PC","Pawn","CameraManager","HUD","PlayerInput","PC.Input","Pawn.Input",
    "Master","Landscape","HitBuilding","Camera","Boom","MainUI","WidgetTree","RootWidget",
    "ArmyPanel","BuildingPanel","LordPanel","OverlayLegend","RegionPanel"};
Obj* resolve(size_t i,Obj* ui){
    auto& a=API::get();
    if(i==0)return a->get_player_controller(0);
    if(i>=2 && i<=5){
        constexpr const wchar_t* names[]={L"PlayerCameraManager",L"MyHUD",L"PlayerInput",L"InputComponent"};
        return child(a->get_player_controller(0),names[i-2]);
    }
    if(i<12){
        auto p=a->get_local_pawn(0);
        if(i==1)return p;
        if(i==8)return child(child(p,L"masterPtr"),L"LandscapeProxy");
        constexpr const wchar_t* names[]={L"InputComponent",L"masterPtr",nullptr,L"hitBuilding",L"Camera",L"Boom"};
        return child(p,names[i-6]);
    }
    if(i==12)return ui;
    if(i==13)return child(ui,L"WidgetTree");
    if(i==14)return child(child(ui,L"WidgetTree"),L"RootWidget");
    return child(ui,panels[i-15]);
}
// Borrowed engine memory only. Never copy or destroy the owning TArray.
using Objects=API::TArray<Obj*>;
const Objects* objects(Obj* o,const wchar_t* key){
    if(!live(o) || kind(o,key)!=L"ArrayProperty")return nullptr;
    auto prop=static_cast<API::FArrayProperty*>(o->get_class()->find_property(key));
    auto inner=prop?prop->get_inner():nullptr;
    if(!inner || !inner->get_class() || inner->get_class()->get_name()!=L"ObjectProperty")return nullptr;
    auto a=o->get_property_data<Objects>(key);
    return a && a->count>=0 && a->count<=a->capacity && a->capacity<=65536 &&
        (!a->count || a->data)?a:nullptr;
}
std::string nameOf(Obj* o){
    return live(o) && o->get_fname()?narrow(o->get_fname()->to_string()):"-";
}
struct Seen{uintptr_t id{};std::string label,state;bool known{};int level=-1;};
}
// Compare an owned getter result to a borrowed property only at mouse selection edges.
static int selectionReadback(Obj* p,const Objects* borrowed) noexcept {
    static bool stopped{};
    if(stopped || !borrowed || borrowed->count>64 || !live(p))return -1;
    try{
        auto fn=p->get_class()->find_function(L"getSelectedBuildings");
        if(!fn || fn->get_function_flags()!=0x14020401 || nameOf(fn->get_outer())!="PawnCPP" ||
           fn->get_properties_size()!=sizeof(Objects) || !API::FMalloc::get())return -1;
        auto f=fn->get_child_properties();
        if(!f || f->get_next() || !f->get_fname())return -1;
        auto prop=fn->find_property(f->get_fname()->to_string());
        if(!prop || prop!=f || !prop->is_return_param() || prop->get_offset()!=0 ||
           !prop->get_class() || prop->get_class()->get_name()!=L"ArrayProperty")return -1;
        auto inner=static_cast<API::FArrayProperty*>(prop)->get_inner();
        if(!inner || !inner->get_class() || inner->get_class()->get_name()!=L"ObjectProperty")return -1;
        Objects result{};
        p->call_function(L"getSelectedBuildings",&result);
        const auto check=compareSelected(result,*borrowed,live);
        if(check==-2)stopped=true;
        return check;
    }catch(...){stopped=true;fault();return -2;}
}
void audit(unsigned id,bool held){
    static unsigned pending{};
    static uintptr_t owner{};
    static ULONGLONG at{},released{};
    if(!options.enabled || !selectionProbe){pending=0;return;}
    if(!id && !pending)return;
    const auto now=GetTickCount64();
    if(!id && now-at<2500){
        if(held)return;
        if(!released)released=now;
        if(now-released<150)return;
    }
    ProbeTime timer("selection");
    auto begin=std::chrono::steady_clock::now();
    auto& api=API::get();
    auto p=api->get_local_pawn(0);
    auto addr=reinterpret_cast<uintptr_t>(p);
    if(pending && (owner!=addr || now-at>=2500 || id)){
        api->log_info("[M2M2] selection id=%u phase=expired",pending);
        pending=0;
        if(!id)return;
    }
    const auto a=objects(p,L"selectedBld");
    std::string list;
    if(a)for(int j=0;j<a->count && j<6;++j)list+=nameOf(a->data[j])+",";
    if(id){pending=id;owner=addr;at=now;released=0;}
    api->log_info("[M2M2] selection id=%u phase=%s path=mouse fn=none cursor=%s count=%d members=%s ageMs=%llu us=%.2f",
        pending,id?"before":"after",nameOf(child(p,L"hitBuilding")).c_str(),a?a->count:-1,list.empty()?"-":list.c_str(),now-at,
        std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count());
    const auto check=selectionReadback(p,a);
    api->log_info("[M2M2] buildingCheck id=%u phase=%s equal=%d part=%s cursorOwned=%d",
        pending,id?"before":"after",check,nameOf(child(p,L"hitBuildingPart")).c_str(),
        p && child(child(p,L"hitBuilding"),L"ownerPawn")==p);
    if(!id)pending=0;
}
void selection(unsigned long long id){
    auto& a=API::get();
    auto pawn=a->get_local_pawn(0);
    if(!live(pawn))return;
    auto label=[](Obj* o)->std::string {
        if(!o || !o->get_fname())return "-";
        return narrow(o->get_fname()->to_string());
    };
    auto b=label(child(pawn,L"hitBuilding")),part=label(child(pawn,L"hitBuildingPart"));
    auto unit=label(child(pawn,L"hoverUnit"));
    auto squad=narrow(kind(pawn,L"hoverSquadID"));
    auto road=kind(pawn,L"roadmode")==L"BoolProperty" && pawn->get_bool_property(L"roadmode");
    auto build=kind(pawn,L"placeBuilding")==L"IntProperty"?pawn->get_property_data<int32_t>(L"placeBuilding"):nullptr;
    a->log_info("[M2M2] candidate id=%llu cursorBuilding=%s part=%s cursorUnit=%s squadType=%s road=%d build=%d",
        id,b.c_str(),part.c_str(),unit.c_str(),squad.c_str(),road,build?*build:-1);
}
static int checkedVisibility(Obj* w){
    if(!live(w))return -1;
    auto visible=w->get_class()->find_function(L"GetVisibility");
    auto f=visible?visible->get_child_properties():nullptr;
    if(!f || f->get_next() || !f->get_fname() || !f->get_class() ||
       f->get_class()->get_name()!=L"EnumProperty" || visible->get_properties_size()!=1)return -1;
    auto vis=visible->find_property(f->get_fname()->to_string());
    if(!vis || !vis->is_return_param() || vis->get_offset()!=0)return -1;
    uint8_t value=255;
    w->call_function(L"GetVisibility",&value);
    return value<=4?value:-1;
}
// 1 drawn by its UMG visibility chain, 0 explicitly hidden, -1 unresolved.
static int visibleChain(Obj* widget){
    for(int depth=0;depth<16;++depth){
        const int v=checkedVisibility(widget);
        if(v<0)return -1;
        if(route::hidden(v))return 0;
        auto slot=child(widget,L"Slot");
        if(!slot)return 1;
        widget=child(slot,L"Parent");
        if(!widget)return -1;
    }
    return -1;
}
int visibleDialogs(Obj* canvas) noexcept {
    try{
        auto slots=objects(canvas,L"Slots");
        if(!slots || slots->count>16)return -1;
        int shown=0;
        for(int i=0;i<slots->count;++i){
            auto state=visibleChain(child(slots->data[i],L"Content"));
            if(state<0)return -1;
            shown+=state;
        }
        return shown;
    }catch(...){return -1;}
}
route::Popup popupState(Obj* ui,bool report) noexcept {
    using route::Popup;
    try{
        auto pawn=API::get()->get_local_pawn(0);
        if(!live(pawn) || !live(ui) || kind(pawn,L"bIsPlayerPaused")!=L"BoolProperty"){
            if(report && options.enabled)API::get()->log_info("[M2M2] popupCheck allowed=0 reason=missingContext");
            return Popup::Locked;
        }
        auto inventory=objects(child(ui,L"inventory_canvas"),L"Slots");
        auto canvas=child(ui,L"DynamicBigPanels");
        const int count=inventory?inventory->count:-1,others=visibleDialogs(canvas);
        auto slot=count==1?inventory->data[0]:nullptr;
        auto widget=child(slot,L"Content");
        const bool known=widget && widget->get_class()->get_fname() &&
            widget->get_class()->get_fname()->to_string()==L"Inventory_C";
        auto master=known?child(widget,L"building"):nullptr;
        auto selected=master?objects(pawn,L"selectedBld"):nullptr;
        const bool bound=selected && selected->count==1 && selected->data[0]==master;
        auto rename=child(ui,L"renameFullscreen");
        const int renameVis=rename?checkedVisibility(rename):1;
        auto border=child(ui,L"game_paused_border");
        const bool pawnPause=pawn->get_bool_property(L"bIsPlayerPaused");
        const int renameShown=rename && !route::hidden(renameVis)?visibleChain(rename):0;
        const int pauseShown=visibleChain(border);
        const bool paused=pawnPause || pauseShown==1;
        const auto result=paused ? Popup::Paused : renameShown!=0 || pauseShown<0 ? Popup::Locked :
            route::classify(count,others,known,bound,paused);
        if(report && options.enabled && options.input)
            API::get()->log_info("[M2M2] popupCheck inventory=%d other=%d class=%s master=%s bound=%d paused=%d allowed=%d pauseVis=%d renameVis=%d changing=%d pawnPause=%d pauseShown=%d renameShown=%d",
                count,others,widget?nameOf(widget->get_class()).c_str():"-",nameOf(master).c_str(),bound,paused,result==Popup::Building,checkedVisibility(border),renameVis,result==Popup::Changing,pawnPause,pauseShown,renameShown);
        return result;
    }catch(...){fault();return Popup::Locked;}
}
int mapState() noexcept {
    try{
        auto p=API::get()->get_local_pawn(0);
        if(live(p) && kind(p,L"mapViewMode")==L"BoolProperty")
            return p->get_bool_property(L"mapViewMode")?1:0;
    }catch(...){fault();}
    return -1;
}
void panelProbe(Obj* ui,unsigned input,unsigned phase){
    ProbeTime timer("panel");
    auto tab=child(ui,L"mainTabButton_1_Construction");
    auto button=child(tab,L"Button");
    auto building=child(ui,L"W_HUD_BuildingPanel");
    auto read=[](Obj* w,const wchar_t* key,bool visibility=false)->int{
        if(!live(w))return -1;
        auto fn=w->get_class()->find_function(key);
        auto first=fn?fn->get_child_properties():nullptr;
        auto p=first && first->get_fname()?fn->find_property(first->get_fname()->to_string()):nullptr;
        if(!p || !p->get_class() || fn->get_child_properties()!=p || p->get_next() ||
           !p->is_return_param() || p->get_offset()!=0 || fn->get_properties_size()!=1 ||
           p->get_class()->get_name()!=(visibility?L"EnumProperty":L"BoolProperty"))return -1;
        uint8_t value=255;
        if(visibility)w->call_function(L"GetVisibility",&value);
        else if(std::wstring_view(key)==L"IsHovered")w->call_function(L"IsHovered",&value);
        else if(std::wstring_view(key)==L"IsPressed")w->call_function(L"IsPressed",&value);
        return value<= (visibility?4:1) ? value : -1;
    };
    API::get()->log_info("[M2M2] construction input=%u sample=%u tabHover=%d buttonHover=%d pressed=%d buildVis=%d",
        input,phase,read(tab,L"IsHovered"),read(button,L"IsHovered"),read(button,L"IsPressed"),
        read(building,L"GetVisibility",true));
}
// Same borrowed FString representation as UEVR ScriptUtility.cpp, never destroy the field.
static std::string unitName(Obj* unit){
    if(kind(unit,L"DisplayName")!=L"StrProperty")return "-";
    const auto text=unit->get_property_data<API::TArray<wchar_t>>(L"DisplayName");
    if(!text || !text->data || text->count<2 || text->count>128 || text->capacity<text->count ||
       text->data[text->count-1]!=0)return "-";
    char utf8[512]{};
    const int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text->data,text->count-1,utf8,511,nullptr,nullptr);
    for(int i=0;i<n;++i)if((unsigned char)utf8[i]<=32 || utf8[i]=='%')utf8[i]='_';
    return n?std::string(utf8,n):"-";
}
bool sameAnchor(Obj* ui,uintptr_t actor,uintptr_t widget,bool building){
    auto pawn=API::get()->get_local_pawn(0);
    if(!live(pawn) || !live(ui) || !actor || !widget)return false;
    if(building){
        auto slots=objects(child(ui,L"inventory_canvas"),L"Slots");
        auto w=slots && slots->count==1?child(slots->data[0],L"Content"):nullptr;
        return reinterpret_cast<uintptr_t>(w)==widget && reinterpret_cast<uintptr_t>(child(w,L"building"))==actor;
    }
    auto border=child(ui,L"whiteTooltipBorder");
    return reinterpret_cast<uintptr_t>(child(pawn,L"hoverUnit"))==actor &&
        reinterpret_cast<uintptr_t>(border)==widget && checkedVisibility(border)==0;
}
bool sampleResident(Obj* ui,ResidentSample& out){
    auto pawn=API::get()->get_local_pawn(0);
    auto unit=child(pawn,L"hoverUnit");
    if(!unit || !unit->get_class()->get_fname() ||
       unit->get_class()->get_fname()->to_string()!=L"VAMP_DefaultUnit_C" ||
       kind(unit,L"dead")!=L"BoolProperty" || unit->get_bool_property(L"dead") ||
       kind(unit,L"DisplayName")!=L"StrProperty")return false;
    out.stage="tooltipBinding";
    auto text=child(ui,L"WhiteTooltipRT"),rim=child(ui,L"toltipBorder_ColoredRim");
    if(!rim || !text || child(child(text,L"Slot"),L"Parent")!=rim)return false;
    if(checkedVisibility(child(ui,L"whiteTooltipBorder"))!=0)return false;
    out.stage="displayName";
    const auto name=unit->get_property_data<API::TArray<wchar_t>>(L"DisplayName");
    if(!name || !name->data || name->count<2 || name->count>128 || name->capacity<name->count ||
       name->data[name->count-1]!=0)return false;
    out.name.assign(name->data,name->count-1);
    if(out.name==L"-" || out.name.find_first_not_of(L" ")==std::wstring::npos)return false;
    for(auto c:out.name)if(c<32)return false;
    if(pawn!=API::get()->get_local_pawn(0) || unit!=child(pawn,L"hoverUnit"))return false;
    out.id=reinterpret_cast<uintptr_t>(unit);
    return true;
}
void explore(Obj* ui,int detail){
    if(hoverProbe){
        static ULONGLONG due{};
        static unsigned next{};
        auto now=GetTickCount64();
        if(now>=due){
            due=now+400;
            auto start=std::chrono::steady_clock::now();
            auto p=API::get()->get_local_pawn(0);
            auto b=child(p,L"hitBuilding"),unit=child(p,L"hoverUnit");
            static uintptr_t oldUnit{},oldUi{},oldBuilding{};
            static ULONGLONG refresh{};
            const auto key=reinterpret_cast<uintptr_t>(unit),hud=reinterpret_cast<uintptr_t>(ui),
                building=reinterpret_cast<uintptr_t>(b);
            if(key!=oldUnit || hud!=oldUi || building!=oldBuilding || now>=refresh){
                if(oldUnit && (oldUnit!=key || oldUi!=hud))
                    API::get()->log_info("[M2M2] residentExit next=%s uiChanged=%d",nameOf(unit).c_str(),oldUi!=hud);
                oldUnit=key;oldUi=hud;oldBuilding=building;refresh=now+2000;
                auto a=objects(ui,L"floaterWidgets");
                Obj* match=nullptr;
                int matches=0;
                if(a && a->count && b){
                    // One bounded window. A partial window is never proof of uniqueness.
                    for(int j=0;j<a->count && j<64;++j){
                        auto w=a->data[next++%a->count];
                        if(child(w,L"building")==b){match=w;++matches;}
                    }
                }
                if(matches==1 && a && a->count<=64 && live(match)){
                    auto cls=match->get_class();
                    auto bind=cls->find_function(L"SetBuilding");
                    auto contents=cls->find_function(L"updateContents");
                    auto position=cls->find_function(L"updatePositionInViewport");
                    API::get()->log_info("[M2M2] floater widget=%s class=%s building=%s outer=%s bind=%s contents=%d viewportUpdate=%d",
                        nameOf(match).c_str(),nameOf(cls).c_str(),nameOf(b).c_str(),nameOf(match->get_outer()).c_str(),
                        bind?fields(bind,5).c_str():"missing",contents!=nullptr,position!=nullptr);
                }
                auto describe=[](Obj* w){
                    if(!live(w))return std::string("-");
                    auto tree=child(w,L"WidgetTree");
                    int vis=-1;
                    auto fn=w->get_class()->find_function(L"GetVisibility");
                    auto field=fn?fn->get_child_properties():nullptr;
                    if(field && !field->get_next() && field->get_fname() && field->get_class() &&
                       field->get_class()->get_name()==L"EnumProperty" && fn->get_properties_size()==1){
                        auto prop=fn->find_property(field->get_fname()->to_string());
                        if(prop && prop->is_return_param() && prop->get_offset()==0){
                            uint8_t value=255;
                            w->call_function(L"GetVisibility",&value);
                            vis=value;
                        }
                    }
                    return nameOf(w->get_class())+"/"+nameOf(w)+"/"+nameOf(child(tree,L"RootWidget"))+"/vis"+std::to_string(vis);
                };
                auto tip=describe(child(ui,L"whiteTooltipBorder")),squad=describe(child(ui,L"SquadTooltip"));
                if(live(unit) && live(ui)){
                    auto text=child(ui,L"WhiteTooltipRT");
                    auto parent=child(child(text,L"Slot"),L"Parent");
                    auto border=child(ui,L"whiteTooltipBorder");
                    auto grand=child(child(parent,L"Slot"),L"Parent");
                    auto status=unit->get_class()->find_function(L"getStatus");
                    auto task=unit->get_class()->find_function(L"getTaskLabel");
                    API::get()->log_info("[M2M2] residentBinding unit=%s display=%s grand=%s grandBorder=%d rimMatch=%d dead=%d statusSchema=%s taskSchema=%s",
                        nameOf(unit).c_str(),unitName(unit).c_str(),nameOf(grand).c_str(),grand && grand==border,
                        parent && parent==child(ui,L"toltipBorder_ColoredRim"),
                        kind(unit,L"dead")==L"BoolProperty"?int(unit->get_bool_property(L"dead")):-1,
                        status?fields(status,3).c_str():"-",task?fields(task,3).c_str():"-");
                    API::get()->log_info("[M2M2] residentText unit=%s ui=%s tree=%s text=%s parent=%s directBorder=%d displayType=%s translatedType=%s whiteFn=%d",
                        nameOf(unit).c_str(),nameOf(ui).c_str(),nameOf(child(ui,L"WidgetTree")).c_str(),
                        describe(text).c_str(),nameOf(parent).c_str(),parent && parent==border,
                        narrow(kind(unit,L"DisplayName")).c_str(),narrow(kind(ui,L"translatedTooltipText")).c_str(),
                        ui->get_class()->find_function(L"whiteTooltip")!=nullptr);
                }
                auto display=describe(match),actor=nameOf(b),resident=nameOf(unit);
                API::get()->log_info("[M2M2] hover building=%s unit=%s tooltip=%s squad=%s floaters=%d matchesInWindow=%d widget=%s render=original us=%.2f",
                    actor.c_str(),resident.c_str(),tip.c_str(),squad.c_str(),a?a->count:-1,matches,display.c_str(),
                    std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());
            }
        }
    }
    static Seen seen[std::size(roles)];
    static size_t cursor{};
    static bool warned{};
    auto& a=API::get();
    if(API::UObjectHook::is_disabled()){
        if(!warned)a->log_info("[M2M2] explorer unavailable hook disabled");
        warned=true;return;
    }
    warned=false;
    const auto i=cursor++%std::size(roles);
    auto& old=seen[i];
    auto o=resolve(i,ui);
    if(!live(o)){
        if(!old.known || old.id)a->log_info("[M2M2] %s %s",roles[i],old.id?"lost":"unresolved");
        old={};old.known=true;return;
    }
    auto c=o->get_class();
    if(!c->get_fname()||!o->get_fname())return;
    auto label=narrow(c->get_fname()->to_string())+"/"+narrow(o->get_fname()->to_string());
    auto id=reinterpret_cast<uintptr_t>(o);
    bool changed=old.id!=id || old.label!=label || old.level!=detail;
    if(changed)a->log_info("[M2M2] %s %s %s",roles[i],!old.id?"acquired":old.id!=id?"replaced":"refresh",label.c_str());
    std::string state;
    if(detail && i==1){
        for(auto n:{L"placeBuilding",L"roadmode",L"roadStarted",L"roadPoints",L"selectedSquads",L"selectedBld",L"cursorMode",L"placeBuilding_isSnapped",L"placeBuilding_snapVariation",L"draggingRoadPointID"}){
            auto k=kind(o,n); state+=" "+narrow(n)+"="+(k.empty()?"?":narrow(k));
            if(k==L"BoolProperty")state+=o->get_bool_property(n)?"(1)":"(0)";
            if(k==L"IntProperty"){auto v=o->get_property_data<int32_t>(n);if(v)state+="("+std::to_string(*v)+")";}
        }
    }
    if(detail && i==4){
        for(auto n:{L"AppliedInputContexts",L"EnhancedActionMappings",L"ActionInstanceData"}){
            auto k=kind(o,n);
            state+=" "+narrow(n)+"="+(k.empty()?"?":narrow(k));
        }
    }
    if(detail && i==7)state=" roads="+narrow(kind(o,L"roads"))+" LandscapeProxy="+narrow(kind(o,L"LandscapeProxy"));
    if(detail && i>=12){
        state=" legacyProperties";
        for(auto n:unresolved){
            auto k=kind(o,n);
            if(!k.empty()){
                state+=" "+narrow(n)+"="+narrow(k);
                if(auto widget=child(o,n)){
                    auto name=widget->get_class()->get_fname();
                    if(name)state+="/"+narrow(name->to_string());
                }
            }
        }
        if(state==" legacyProperties")state+=" none";
    }
    if(!state.empty()&&(changed||old.state!=state))a->log_info("[M2M2] %s%s",roles[i],state.c_str());
    if(changed && detail){
        auto probe=[&](const wchar_t* n){
            auto fn=c->find_function(n);
            if(i==1 && fn && selectionProbe){
                std::string layout;
                int left=12;
                for(auto f=fn->get_child_properties();f && left-- && f->get_fname();f=f->get_next()){
                    auto key=f->get_fname()->to_string();
                    auto prop=fn->find_property(key);
                    if(!prop || !prop->get_class())break;
                    layout+=" "+narrow(key)+"@"+std::to_string(prop->get_offset())+
                        (prop->is_return_param()?":return":prop->is_out_param()?":out":prop->is_param()?":in":":local");
                    if(prop->get_class()->get_name()==L"ObjectProperty")
                        layout+="/pointerBytes="+std::to_string(sizeof(Obj*));
                    if(prop->get_class()->get_name()==L"BoolProperty")
                        layout+="/bytes="+std::to_string(static_cast<API::FBoolProperty*>(prop)->get_field_size());
                    if(prop->get_class()->get_name()==L"ArrayProperty"){
                        auto inner=static_cast<API::FArrayProperty*>(prop)->get_inner();
                        if(inner && inner->get_class())layout+="/"+narrow(inner->get_class()->get_name());
                    }
                }
                a->log_info("[M2M2] schema fn=%s owner=%s flags=0x%X propertiesBytes=%d%s",
                    narrow(n).c_str(),nameOf(fn->get_outer()).c_str(),fn->get_function_flags(),fn->get_properties_size(),layout.c_str());
            }
            a->log_info("[M2M2] %s fn=%s %s",roles[i],narrow(n).c_str(),fn?("present"+fields(fn,12)).c_str():"unresolved");
        };
        if(i==0)for(auto n:{L"ProjectWorldLocationToScreen",L"DeprojectScreenPositionToWorld",L"GetHitResultUnderCursorByChannel"})probe(n);
        if(i==1)for(auto n:{L"setBuildingSelected",L"selectBuildingSilent",L"deselectBuilding",L"deselect_buildings",L"getSelectedBuildings",L"selectHoveredBuilding",L"selectSquad",L"selectBuildingMode",L"updatePlacebuildingMesh",L"setRoadMode",L"removeLastRoadPoint"})probe(n);
        if(i==5 || i==6)probe(L"GetBoundActionValue");
        if(i>=12 && i!=13){probe(L"GetCachedGeometry");probe(L"GetVisibility");}
        if(i==1)probe(L"findNearestRoadpoint");
        if(i==2){probe(L"GetCameraLocation");probe(L"GetCameraRotation");}
        if(detail==2)a->log_info("[M2M2] %s fields%s",roles[i],fields(c,24).c_str());
    }
    old={id,label,state,true,detail};
}
#include "HudProbe.inl"
#include "ResidentRead.inl"
}
