// Included inside diag in Explorer.cpp. Borrow data only for this engine callback.
namespace hud8 {
struct Rows {
    const API::TArray<unsigned char>* data{};
    API::UScriptStruct* type{};
    int stride{};
    std::string element{"-"};
    int count() const{return data?data->count:-1;}
    template<class T> bool read(int index,API::FProperty* p,T& out) const {
        if(!type || !p || index<0 || index>=count() || !stride)return false;
        int offset=p->get_offset();
        if(offset<0 || offset>stride || sizeof(T)>size_t(stride-offset))return false;
        std::memcpy(&out,data->data+size_t(index)*stride+offset,sizeof(T));
        return true;
    }
};
Rows rows(Obj* owner,const wchar_t* key){
    Rows r;
    if(!live(owner) || kind(owner,key)!=L"ArrayProperty")return r;
    auto inner=static_cast<API::FArrayProperty*>(owner->get_class()->find_property(key))->get_inner();
    if(!inner || !inner->get_class())return r;
    auto a=owner->get_property_data<API::TArray<unsigned char>>(key);
    if(!a || a->count<0 || a->capacity<a->count || a->capacity>65536 || (a->count && !a->data))return r;
    r.data=a;
    r.element=narrow(inner->get_class()->get_name());
    if(r.element=="StructProperty"){
        auto t=static_cast<API::FStructProperty*>(inner)->get_struct();
        if(!live(t))return r;
        const int size=t->get_properties_size(),align=t->get_min_alignment();
        r.element=nameOf(t);
        if(size>0 && size<=4096 && align>0 && align<=64 && size%align==0){
            r.type=t;r.stride=size;
        }
    }
    return r;
}
std::string value(const Rows& r,int index){
    if(!r.type || index>=r.count())return "-";
    std::string msg;
    int left=16;
    for(auto f=r.type->get_child_properties();f && left-->0;f=f->get_next()){
        if(!f->get_class() || !f->get_fname())break;
        auto name=f->get_fname()->to_string();
        auto p=r.type->find_property(name);
        if(!p || p!=f)continue;
        auto k=f->get_class()->get_name();
        msg+=narrow(name)+":";
        if(k==L"ObjectProperty"){
            Obj* obj{};
            if(r.read(index,p,obj))msg+=nameOf(obj);
        }else if(k==L"FloatProperty"){
            float n{};if(r.read(index,p,n))msg+=std::to_string(n);
        }else if(k==L"IntProperty"){
            int n{};if(r.read(index,p,n))msg+=std::to_string(n);
        }else if(k==L"StructProperty"){
            auto st=static_cast<API::FStructProperty*>(p)->get_struct();
            if(!live(st))break;
            const auto type=nameOf(st);
            msg+=type;
            const int size=st->get_properties_size();
            if(type=="Vector" || type=="Vector2D" || type=="Color"){
                const int components=type=="Color"?4:type=="Vector"?3:2;
                const wchar_t* names[]={L"X",L"Y",L"Z",nullptr};
                const wchar_t* rgba[]={L"R",L"G",L"B",L"A"};
                if(size<=0 || size>64 || p->get_offset()<0 || p->get_offset()>r.stride-size)continue;
                for(int i=0;i<components;++i){
                    auto prop=st->find_property(type=="Color"?rgba[i]:names[i]);
                    if(!prop || !prop->get_class() || prop->get_offset()<0)break;
                    auto ptr=r.data->data+size_t(index)*r.stride+p->get_offset();
                    const auto off=prop->get_offset();
                    auto cls=prop->get_class()->get_name();
                    if(cls==L"DoubleProperty" && off<=size-8){double v;std::memcpy(&v,ptr+off,8);msg+=","+std::to_string(v);}
                    else if(cls==L"FloatProperty" && off<=size-4){float v;std::memcpy(&v,ptr+off,4);msg+=","+std::to_string(v);}
                    else if(cls==L"ByteProperty" && off<size)msg+=","+std::to_string(ptr[off]);
                }
            }
        }else msg+=narrow(k);
        msg+="|";
    }
    return msg;
}
Obj* member(const Rows& r,int index,const wchar_t* name){
    auto p=r.type?r.type->find_property(name):nullptr;
    Obj* obj{};
    return p && p->get_class() && p->get_class()->get_name()==L"ObjectProperty" &&
        r.read(index,p,obj) && live(obj)?obj:nullptr;
}
std::string ids(Obj* owner,const wchar_t* name){
    auto r=rows(owner,name);
    if(r.element!="IntProperty")return r.element;
    std::string result;
    for(int i=0;i<r.count() && i<12;++i){
        int n{};std::memcpy(&n,r.data->data+i*sizeof(n),sizeof(n));result+=std::to_string(n)+",";
    }
    return result.empty()?"-":result;
}
std::string location(Obj* actor){
    if(!live(actor))return "-";
    auto fn=actor->get_class()->find_function(L"K2_GetActorLocation");
    auto p=fn?fn->find_property(L"ReturnValue"):nullptr;
    ray::Point pos{};
    if(!p || fn->get_child_properties()!=p || p->get_next() || !p->is_return_param() ||
       p->get_offset()!=0 || fn->get_properties_size()!=sizeof(pos) || !p->get_class() ||
       p->get_class()->get_name()!=L"StructProperty")return "-";
    auto vec=static_cast<API::FStructProperty*>(p)->get_struct();
    if(!live(vec) || nameOf(vec)!="Vector" || vec->get_properties_size()!=sizeof(pos))return "-";
    actor->call_function(L"K2_GetActorLocation",pos.data());
    if(!ray::finite(pos))return "-";
    char xyz[100]{};
    std::snprintf(xyz,sizeof xyz,"%.2f,%.2f,%.2f",pos[0],pos[1],pos[2]);
    return xyz;
}
std::string people(const Rows& r,int row){
    auto p=r.type->find_property(L"familyMembers");
    if(!p || !p->get_class() || p->get_class()->get_name()!=L"ArrayProperty")return "-";
    auto inner=static_cast<API::FArrayProperty*>(p)->get_inner();
    if(!inner || !inner->get_class() || inner->get_class()->get_name()!=L"ObjectProperty")return "-";
    struct Borrowed {Obj** data;int count,capacity;};
    static_assert(sizeof(Borrowed)==sizeof(Objects));
    Borrowed m{};
    if(!r.read(row,p,m) || !m.data || m.count<1 || m.count>m.capacity || m.capacity>1024)return "-";
    std::string list;
    for(int i=0;i<m.count && i<8;++i){
        auto unit=m.data[i];
        if(!live(unit) || kind(unit,L"workerFamilyID")!=L"IntProperty")continue;
        auto id=unit->get_property_data<int>(L"workerFamilyID");
        if(id)list+=nameOf(unit)+"/"+std::to_string(*id)+",";
    }
    return list.empty()?"-":list;
}
void families(Obj* building,unsigned seq){
    if(!live(building))return;
    auto region=child(building,L"Region");
    auto r=rows(region,L"workerFamilies");
    if(!r.type || r.element!="WorkerFamily" || r.count()<=0)return;
    static unsigned cursor{};
    for(int i=0;i<r.count() && i<48;++i){
        int slot=cursor++%r.count();
        auto work=member(r,slot,L"assignedTo"),home=member(r,slot,L"familyHome");
        auto stall=member(r,slot,L"familyStall");
        if(work!=building && home!=building && stall!=building)continue;
        API::get()->log_info("[M2M2] familyLink seq=%u region=%s row=%d work=%s home=%s stall=%s selected=%s workXYZ=%s homeXYZ=%s stallXYZ=%s people=%s",
            seq,nameOf(region).c_str(),slot,nameOf(work).c_str(),nameOf(home).c_str(),nameOf(stall).c_str(),nameOf(building).c_str(),
            location(work).c_str(),location(home).c_str(),location(stall).c_str(),people(r,slot).c_str());
        break;
    }
}
}
void hudProbe(Obj* ui,bool post) noexcept {
    if(!options.enabled || (!arcs && !icons))return;
    static DWORD thread{};
    static ULONGLONG due{};
    static bool paired{};
    static unsigned sequence{};
    if(post){
        if(!paired || thread!=GetCurrentThreadId())return;
        paired=false;
    }else{
        thread=GetCurrentThreadId();paired=false;
        auto now=GetTickCount64();
        if(now<due)return;
        due=now+250;paired=true;++sequence;
    }
    ProbeTime timer("hud8");
    try{
        using namespace hud8;
        auto& api=API::get();
        auto pawn=api->get_local_pawn(0);
        auto hud=child(api->get_player_controller(0),L"MyHUD");
        if(!live(pawn) || !live(hud))return;
        const auto phase=post?"post":"pre";
        auto selection=objects(pawn,L"selectedBld");
        auto b=selection && selection->count==1 && live(selection->data[0])?selection->data[0]:nullptr;
        if(arcs){
            auto list=rows(hud,L"drawArcs");
            int active=b && kind(b,L"bDrawPeopleConnections")==L"BoolProperty"?int(b->get_bool_property(L"bDrawPeopleConnections")):-1;
            if(b || list.count()>0 || sequence%8==1){
                api->log_info("[M2M2] arcFrame seq=%u phase=%s hud=%s building=%s people=%d assigned=%s occupants=%s count=%d inner=%s canvas=%s rayScale=%.3f",
                    sequence,phase,nameOf(hud).c_str(),nameOf(b).c_str(),active,ids(b,L"assignedFamilyIDs").c_str(),
                    ids(b,L"occupantFamilyIDs").c_str(),list.count(),list.element.c_str(),nameOf(child(hud,L"Canvas")).c_str(),target::effectiveScale());
                for(int i=0;i<list.count() && i<3;++i)
                    api->log_info("[M2M2] arcData seq=%u phase=%s index=%d fields=%s",sequence,phase,i,value(list,i).c_str());
                if(post)families(b,sequence);
                if(!post && sequence%4==1){
                    auto signature=[](Obj* o,const wchar_t* n){
                        auto f=live(o)?o->get_class()->find_function(n):nullptr;
                        return f?nameOf(f->get_outer())+"/"+std::to_string(f->get_function_flags())+fields(f,8):"-";
                    };
                    api->log_info("[M2M2] arcSchema seq=%u people=%s market=%s arc=%s hud=%s",
                        sequence,signature(b,L"drawPeopleArcs").c_str(),signature(b,L"drawMarketArcs").c_str(),
                        signature(hud,L"drawArc").c_str(),signature(hud,L"DrawHUD").c_str());
                }
            }
        }
        if(icons && (sequence%4==1 || sequence%4==3)){
            auto list=rows(hud,L"drawList");
            auto squad=rows(pawn,L"squadIconDrawList");
            auto floating=rows(ui,L"floaterWidgets");
            api->log_info("[M2M2] iconFrame seq=%u phase=%s hud=%s count=%d inner=%s squads=%d floaters=%d floaterType=%s table=%s resource=%s warning=%s progress=%s unit=%s size=%.2f height=%.1f face=%d",
                sequence,phase,nameOf(hud).c_str(),list.count(),list.element.c_str(),squad.count(),floating.count(),
                floating.element.c_str(),nameOf(child(hud,L"DT_HudIcons")).c_str(),nameOf(child(hud,L"resIron")).c_str(),
                nameOf(child(hud,L"problem_storage")).c_str(),nameOf(child(hud,L"buildProgress")).c_str(),nameOf(child(hud,L"squadRibbon")).c_str(),iconSize,iconHeight,iconFace);
            for(int i=0;i<list.count() && i<4;++i){
                auto index=int((sequence/2*4+i)%unsigned(list.count()));
                api->log_info("[M2M2] iconData seq=%u phase=%s index=%d fields=%s",sequence,phase,index,value(list,index).c_str());
            }
        }
    }catch(...){fault();}
}
