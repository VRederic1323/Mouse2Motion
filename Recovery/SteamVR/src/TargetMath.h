#pragma once
#include <cmath>
namespace target {
inline bool inside(float u,float v,float depth){
    return u>=0 && u<=1 && v>=0 && v<=1 && depth>0.005f && std::isfinite(depth);
}
inline double extent(bool map){return map?500000.:100000.;}
inline bool guidance(bool map,bool pose,bool panel,int reason){
    return map && pose && !panel && reason==1;
}
inline bool validReturn(unsigned request,unsigned answer,double d,double scale,bool map=false){
    return request && request==answer && d>0.01 && d<=extent(map)+.01 && scale>0 && std::isfinite(scale);
}
template<class V,class Q>
V gripTurn(V v,Q initial,Q now,Q pitch){
    auto rotate=[](Q q,V a){
        V t{2*(q.y*a.z-q.z*a.y),2*(q.z*a.x-q.x*a.z),2*(q.x*a.y-q.y*a.x)};
        return V{a.x+q.w*t.x+q.y*t.z-q.z*t.y,a.y+q.w*t.y+q.z*t.x-q.x*t.z,
                 a.z+q.w*t.z+q.x*t.y-q.y*t.x};
    };
    initial.x=-initial.x;initial.y=-initial.y;initial.z=-initial.z;
    return rotate(now,rotate(initial,rotate(pitch,v)));
}
enum class Surface { Block, UI, Outside };
inline Surface classify(float den,float depth,float u,float v,bool measured,bool mixed){
    if(!measured || !std::isfinite(depth) || !std::isfinite(den) ||
       !std::isfinite(u) || !std::isfinite(v) || std::abs(den)<.0001f)return Surface::Block;
    if(den<0 && inside(u,v,depth))return Surface::UI;
    // Back faces and a narrow rim consume the ray too. Avoid click-through.
    if(!mixed || std::abs(depth)<=.005f)return Surface::Block;
    if(depth<0 || u<-.015f || u>1.015f || v<-.015f || v>1.015f)return Surface::Outside;
    return Surface::Block;
}
struct Intersection {
    float den{},depth{},u{},v{};
    Surface path=Surface::Block;
};
template<class V>
Intersection intersect(V origin,V dir,V center,V right,V up,V normal,
                       float width,float height,bool measured,bool mixed){
    auto dot=[](V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    Intersection hit;
    hit.den=dot(dir,normal);
    if(!measured || !(width>0 && height>0) || !std::isfinite(hit.den))return hit;
    const V rel{origin.x-center.x,origin.y-center.y,origin.z-center.z};
    const auto distance=dot(rel,normal);
    if(std::abs(hit.den)<=.0001f){
        // A parallel ray can only hit within the finite quad if it reaches
        // the plane before it leaves the sphere containing that quad.
        const float reach=std::sqrt(dot(rel,rel))+.5f*std::sqrt(width*width+height*height);
        if(mixed && std::isfinite(distance) && std::isfinite(reach) &&
            std::abs(distance)>.015f+std::abs(hit.den)*reach)hit.path=Surface::Outside;
        return hit;
    }
    hit.depth=-distance/hit.den;
    const V d{rel.x+dir.x*hit.depth,rel.y+dir.y*hit.depth,rel.z+dir.z*hit.depth};
    hit.u=.5f+dot(d,right)/width;
    hit.v=.5f-dot(d,up)/height;
    hit.path=classify(hit.den,hit.depth,hit.u,hit.v,true,mixed);
    return hit;
}
struct Gate {
    bool blocked{}, suppressed[3]{},forwarded[3]{};
    bool pass(int button,bool down){
        if(down){
            if(suppressed[button])return false;
            if(blocked){suppressed[button]=!forwarded[button];return false;}
            forwarded[button]=true;return true;
        }
        forwarded[button]=false;
        const bool skip=suppressed[button];suppressed[button]=false;
        return !skip; // always release a press forwarded before the panel opened
    }
};
}
