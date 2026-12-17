// Engine thread only. No raw internal task identifiers are drawn.
namespace details {
using TextArray=API::TArray<wchar_t>;
API::FProperty* resultOf(Obj* o,const wchar_t* key,const wchar_t* type,int size){
    if(!live(o))return nullptr;
    auto fn=o->get_class()->find_function(key);
    if(!fn || fn->get_properties_size()!=size)return nullptr;
    const auto flags=fn->get_function_flags();
    if((flags&0x14020401u)!=0x14020401u)return nullptr; // public native BlueprintPure getter
    auto f=fn->get_child_properties();
    if(!f || f->get_next() || !f->get_fname())return nullptr;
    auto p=fn->find_property(f->get_fname()->to_string());
    return p && p==f && p->is_return_param() && !p->is_reference_param() && p->get_offset()==0 &&
        p->get_class() && p->get_class()->get_name()==type?p:nullptr;
}
std::wstring keyOf(Obj* o,const wchar_t* name){
    if(std::wcscmp(name,L"getTaskLabel") && std::wcscmp(name,L"getDisplayNameKey"))return {};
    if(!resultOf(o,name,L"NameProperty",sizeof(API::FName)))return {};
    API::FName result{};
    o->call_function(name,&result);
    return result.comparison_index?result.to_string():L"";
}
// Borrow the reflected, const FText parameter for this synchronous conversion only.
// The output FString has independent storage released through UEVR's TArray.
std::wstring localized(Obj* owner,const wchar_t* property,Obj* rich){
    if(!live(owner) || !live(rich) || kind(owner,property)!=L"TextProperty" || !API::FMalloc::get())return {};
    static auto cls=API::get()->find_uobject<API::UClass>(L"Class /Script/Engine.KismetTextLibrary");
    if(!live(cls))return {};
    auto lib=cls->get_class_default_object();
    auto fn=cls->find_function(L"Conv_TextToString");
    auto getter=rich->get_class()->find_function(L"GetText");
    if(!live(lib) || !fn || !getter || (fn->get_function_flags()&0x14022401u)!=0x14022401u)return {};
    int size=getter->get_properties_size();
    if(size<=0 || size>64 || !resultOf(rich,L"GetText",L"TextProperty",size))return {};
    auto in=fn->find_property(L"InText"),ret=fn->find_property(L"ReturnValue");
    if(!in || !ret || !in->get_class() || !ret->get_class() ||
       fn->get_child_properties()!=in || in->get_next()!=ret || ret->get_next() ||
       !in->is_param() || in->is_return_param() || !in->is_reference_param() || !(in->get_property_flags()&2u) ||
       in->get_class()->get_name()!=L"TextProperty" || in->get_offset()!=0 ||
       !ret->is_return_param() || ret->get_class()->get_name()!=L"StrProperty" ||
       ret->get_offset()!=size || fn->get_properties_size()!=size+sizeof(TextArray))return {};
    auto source=owner->get_property_data<unsigned char>(property);
    if(!source)return {};
    alignas(16) unsigned char args[64+sizeof(TextArray)]{};
    std::memcpy(args,source,size);
    lib->call_function(L"Conv_TextToString",args);
    TextArray text{};
    std::memcpy(&text,args+ret->get_offset(),sizeof text);
    if(!text.data || text.count<2 || text.count>4096 || text.capacity<text.count || text.data[text.count-1])return {};
    return {text.data,size_t(text.count-1)};
}
}
resident::Content residentContent(Obj* ui,const ResidentSample& sample){
    auto pawn=API::get()->get_local_pawn(0);
    auto unit=child(pawn,L"hoverUnit"),rich=child(ui,L"WhiteTooltipRT");
    if(!unit || reinterpret_cast<uintptr_t>(unit)!=sample.id || !rich)return {};
    const auto& opt=resident::settings;
    if(!opt.activity && !opt.workplace && !opt.status)return resident::compose(sample.name,L"",L"",L"",{},opt);
    auto text=details::localized(rich,L"Text",rich);
    auto lines=resident::plain(text);
    if(lines.empty() || lines.front()!=sample.name)text=details::localized(ui,L"translatedTooltipText",rich);
    auto task=details::keyOf(unit,L"getTaskLabel");
    Obj* work{};
    if(details::resultOf(unit,L"getWorkplace",L"ObjectProperty",sizeof work))
        unit->call_function(L"getWorkplace",&work);
    auto workplace=details::keyOf(work,L"getDisplayNameKey");
    std::vector<std::wstring> values;
    std::string inner="-";
    using Names=API::TArray<API::FName>;
    if(auto ret=details::resultOf(unit,L"getStatus",L"ArrayProperty",sizeof(Names))){
        auto prop=static_cast<API::FArrayProperty*>(ret)->get_inner();
        if(prop && prop->get_class())inner=narrow(prop->get_class()->get_name());
        if(inner=="NameProperty" && API::FMalloc::get()){
            Names statuses{};
            unit->call_function(L"getStatus",&statuses);
            if(statuses.data && statuses.count>=0 && statuses.count<=32 && statuses.capacity>=statuses.count){
                for(int i=0;i<statuses.count;++i)values.push_back(statuses.data[i].to_string());
            }
        }
    }
    if(unit!=child(pawn,L"hoverUnit") || rich!=child(ui,L"WhiteTooltipRT"))return {};
    auto display=resident::compose(sample.name,text,task,workplace,values,opt);
    static ULONGLONG report{};
    auto now=GetTickCount64();
    if(options.enabled && now>=report){
        report=now+1000;
        API::get()->log_info("[M2M2] residentInfo unit=%s sourceChars=%u taskKey=%s workplace=%s statusInner=%s statuses=%u detailLines=%u",
            nameOf(unit).c_str(),unsigned(text.size()),narrow(task).c_str(),nameOf(work).c_str(),inner.c_str(),
            unsigned(values.size()),unsigned(display.lines.size()));
    }
    return display;
}
