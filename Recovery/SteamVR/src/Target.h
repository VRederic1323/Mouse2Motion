#pragma once
#include "TargetMath.h"
#include "Ray.h"
#include "SpatialWidget.h"
#include "uevr/API.hpp"
namespace target {
using Vec=UEVR_Vector3f;
extern bool enabled;
extern Gate gate;
void leftEdge(bool down) noexcept;
void begin() noexcept;
void pose(Vec origin,Vec direction,Vec eye,bool valid);
void present();
void binding(const char* data);
bool outside();
bool currentPanel();
bool snapshot(Vec& center,Vec& right,Vec& up,Vec& normal);
bool panel(const char* mode,Vec center,Vec right,Vec up,Vec normal,float width,float height,
           float& u,float& v,bool& hit,bool rotate,bool mixed);
double traceExtent();
void mapView(int state);
inline bool namesEnabled=false;
inline float labelSize=1.f,labelLift=220.f;
void updateLabel(uevr::API::UObject* ui,bool allowed) noexcept;
void local(double f,double r,double u,Vec forward,Vec right,Vec up);
void world(const double* camera,const double* dir,const double* forward,const double* right,const double* up,float meters);
void finish(bool hover,int x,int y) noexcept;
struct Reply {unsigned id{}; bool valid{}; ray::Point pos{};};
int slateVisible();
bool poseReady();
bool rayReady();
double effectiveScale();
bool correctOutside();
unsigned nextRay();
bool panelHit();
const char* panelMode();
Reply receive(const char* name,const char* data) noexcept;
bool inPanel();

}
