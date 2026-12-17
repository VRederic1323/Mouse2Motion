#pragma once
#include <cmath>
#include <cstring>
namespace route {
enum class Popup { None, Building, Changing, Locked, Paused };
// Modal protection is independent of SPACE. Never synthesize a pause in Outside mode.
inline bool autoPause(bool guarded,bool outside){return !(guarded && outside);}
inline bool hidden(int visibility){return visibility==1 || visibility==2;}
inline Popup classify(int inventory,int other,bool inventoryClass,bool bound,bool paused){
    if(paused)return Popup::Paused;
    if(inventory==0 && other==0)return Popup::None;
    // A changing inventory owns the input shield, but never SPACE.
    if(inventory>0 && other==0)
        return inventory==1 && inventoryClass && bound ? Popup::Building : Popup::Changing;
    return Popup::Locked;
}
inline bool allowOutside(Popup state,bool popupFlags,bool pause,bool menu){
    return !menu && !pause && (state==Popup::Building || (state==Popup::None && !popupFlags));
}
struct MouseProfile {
    bool hand=true, windows=true, panelOnly=false, message=false, engine=true;
    MouseProfile effective(bool hud) const {
        return hud ? MouseProfile{false,false,false,true,true} : *this;
    }
};
inline int snapshot(int vis, bool owned, int prior){
    return vis==3 && owned && (prior==0 || prior==4) ? prior : vis;
}
inline bool recoverTabs(int index,int vis,bool interactive){
    return interactive && index==1 && vis==3;
}
inline bool viewport(float x,float y){return x>=0 && x<=1 && y>=0 && y<=1;}
inline bool safe(float x,float y){
    // Guard band for the original bottom bar. Never redirect a click to its boundary.
    return x>.002f && x<.998f && y>.002f && y<.88f;
}
inline const char* rejection(bool panel,bool focus,bool pose,bool hit,bool protectedHud,
    bool stable,float x,float y,float sx,float sy){
    if(!focus)return "focus";
    if(!pose)return "tracking";
    if(!stable)return "transition";
    if(!hit)return panel?"panelMiss":"noRay";
    if(panel)return viewport(x,y)?"ok":"outsidePanel";
    if(!protectedHud)return "hud";
    if(!viewport(x,y))return "offscreen";
    if(!safe(x,y))return "edge";
    return safe(sx,sy)?"ok":"smoothEdge";
}
inline bool allowed(bool panel,bool focus,bool pose,bool hit,bool protectedHud,
                    bool stable,float x,float y,float sx,float sy){
    return std::strcmp(rejection(panel,focus,pose,hit,protectedHud,stable,x,y,sx,sy),"ok")==0;
}
struct Trigger {
    bool held{},chord{};
    bool update(bool down,bool modifier){
        if(!held)chord=modifier;
        held=down;
        return down && chord;
    }
};
struct Button {
    bool pending{},tap{},sent{},retry{};
    unsigned input{},ray{};
    unsigned long long started{};
    const char* source="-";
    bool fresh(unsigned reply,unsigned long long now)const{
        return pending && reply && reply==ray && now>=started && now-started<=100;
    }
    void released(bool ok){sent=retry=!ok;}
    bool cancel(){
        pending=tap=false;
        return sent;
    }
    bool queue(){
        if(pending || sent)return false;
        pending=true;
        return true;
    }
    bool commit(bool valid){
        if(!pending)return false;
        pending=false;
        if(!valid)tap=false;
        return valid;
    }
};
}
