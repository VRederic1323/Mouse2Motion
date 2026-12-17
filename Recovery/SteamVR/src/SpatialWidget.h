#pragma once
#include "Ray.h"
#include <cstdint>
namespace spatial {
struct Options {bool enabled=false,face=true;float size=.32f,height=.15f;};
inline bool textureTest{};
inline Options tips{},buildings{false,true,.58f,.18f};
struct Sample{
    unsigned long long actor{},widget{},mesh{};
    int index{-1};
    ray::Point position{};
    float x{},y{},w{},h{};
    float viewportW{},viewportH{},dpi{},absoluteX{},absoluteY{};
    float physicalHeight(float width,unsigned tx,unsigned ty)const{
        if(!tx || !ty || !(w>0 && h>0 && width>0))return 0;
        return width*(h*ty)/(w*tx);
    }
    bool valid(bool building)const{
        return actor && widget && (building || (mesh && index>=0)) && ray::finite(position) &&
           x>=0 && y>=0 && w>.002f && h>.002f && x+w<=1.00001f && y+h<=1.00001f &&
           w<=1 && h<=1;
    }
    bool same(const Sample& b)const{
        return actor==b.actor && widget==b.widget && mesh==b.mesh && index==b.index;
    }
    bool remap(float& u,float& v)const{
        if(!(u>=0 && u<=1 && v>=0 && v<=1))return false;
        u=x+w*u;v=y+h*v;
        return u>=0 && u<=1 && v>=0 && v<=1;
    }
};
}
