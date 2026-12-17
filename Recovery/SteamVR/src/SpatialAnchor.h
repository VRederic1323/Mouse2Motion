#pragma once
#include <cmath>
#include <cstdint>
namespace target {
// Game thread only. Standing-space values, no engine object ownership.
template<class V> struct SpatialAnchor {
    V center{},right{},up{},normal{},origin{};
    uintptr_t pawn{};
    bool active{};
    void release(){active=false;}
    bool retain(V current,uintptr_t owner){
        const auto x=current.x-origin.x,y=current.y-origin.y,z=current.z-origin.z;
        return active=active && owner && owner==pawn && x*x+y*y+z*z<.000025f;
    }
    bool pin(V c,V r,V u,V n,V base,uintptr_t owner){
        auto dot=[](V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;};
        V cross{r.y*u.z-r.z*u.y,r.z*u.x-r.x*u.z,r.x*u.y-r.y*u.x};
        if(!owner || !std::isfinite(dot(c,c)+dot(base,base)) ||
           !(std::abs(dot(r,r)-1)<.002f && std::abs(dot(u,u)-1)<.002f &&
             std::abs(dot(n,n)-1)<.002f && dot(cross,n)>.998f &&
             std::abs(dot(r,u))+std::abs(dot(u,n))+std::abs(dot(r,n))<.005f))return false;
        center=c;right=r;up=u;normal=n;origin=base;pawn=owner;
        return active=true;
    }
};
}
