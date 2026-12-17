#pragma once
#include "Metrics.h"
#include "ResidentLabel.h"
#include "InputRoute.h"
#include "uevr/API.hpp"
#include <chrono>
#include <string>
namespace diag {
extern Options options;
inline bool arcs{},icons{},iconFace=true;
inline float iconSize=1,iconHeight=100;
void hudProbe(uevr::API::UObject* ui,bool post) noexcept;
inline bool selectionProbe{},hoverProbe{};
void audit(unsigned id=0,bool held=false);
void initialize() noexcept;
int visibleDialogs(uevr::API::UObject* canvas) noexcept;
route::Popup popupState(uevr::API::UObject* ui,bool report=false) noexcept;
int mapState() noexcept;
struct ResidentSample {
    const char* stage="hoverUnit";
    std::wstring name;
    uintptr_t id{};

};
bool sameAnchor(uevr::API::UObject* ui,uintptr_t actor,uintptr_t widget,bool building);
resident::Content residentContent(uevr::API::UObject* ui,const ResidentSample& sample);
bool sampleResident(uevr::API::UObject* ui,ResidentSample& out);
void panelProbe(uevr::API::UObject* ui,unsigned input,unsigned phase);
void explore(uevr::API::UObject* ui, int detail);
void edge(int kind, int code, bool down) noexcept;
void bridge(bool held,bool ok) noexcept;
float rawMeters() noexcept;
void setScale(float value) noexcept;
void controller(double f,double r,double u) noexcept;
void world(const double*,const double*,const double*,const double*,const double*) noexcept;
void selection(unsigned long long id);
void projection(bool slate,bool hit,float x,float y) noexcept;
void fault() noexcept;
bool sampling() noexcept;
void finish(uevr::API::UObject* ui,int x,int y,bool reflection,bool failed) noexcept;
struct ProbeTime {
    std::chrono::steady_clock::time_point start{};
    const char* stage;
    explicit ProbeTime(const char* label) noexcept;
    ~ProbeTime() noexcept;
};
class Tick {
    bool timed;
    unsigned long long cycles{};
    std::chrono::steady_clock::time_point start;
public:
    Tick() noexcept;
    ~Tick() noexcept;
};
}
