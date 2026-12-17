#pragma once
#include <array>
#include <cmath>

namespace ray {
using Point=std::array<double,3>;
struct Basis {Point forward,right,up;};
inline Point toWorld(const double* camera,const double* f,const double* r,const double* u,
                     const Point& local,double scale){
    Point out{};
    for(int i=0;i<3;i++)out[i]=camera[i]+scale*(local[0]*f[i]+local[1]*r[i]+local[2]*u[i]);
    return out;
}
inline bool toLocal(Point& local,const Point& object,const Point& origin,const Basis& axes,double scale,double lift){
    if(!(scale>0 && scale<1e6))return false;
    local={};
    for(int i=0;i<3;i++){
        const double delta=(object[i]-origin[i]+(i==2?lift:0.))/scale;
        local[0]+=delta*axes.forward[i];
        local[1]+=delta*axes.right[i];
        local[2]+=delta*axes.up[i];
    }
    return std::isfinite(local[0]) && std::isfinite(local[1]) && std::isfinite(local[2]);
}
struct Pair {
    Point origin{},end{},cameraEnd{};
};
inline bool finite(const Point& v){
    return std::isfinite(v[0])&&std::isfinite(v[1])&&std::isfinite(v[2]);
}
// 'local' is ordered forward/right/up in metres, not XYZ in tracking space.
inline bool make(Pair& out,const double* camera,const double* direction,
                 const double* forward,const double* right,const double* up,
                 const Point& local,double scale,double extent){
    if(!finite(local)||!(scale>0 && scale<1e6 && extent>0 && extent<=1e7))return false;
    double length=std::sqrt(direction[0]*direction[0]+direction[1]*direction[1]+direction[2]*direction[2]);
    if(!std::isfinite(length)||length<1e-6)return false;
    out.origin=toWorld(camera,forward,right,up,local,scale);
    for(int i=0;i<3;i++){
        const auto displacement=extent*(direction[i]/length);
        out.end[i]=out.origin[i]+displacement;
        out.cameraEnd[i]=camera[i]+displacement;
    }
    return finite(out.origin)&&finite(out.end)&&finite(out.cameraEnd);
}
}
