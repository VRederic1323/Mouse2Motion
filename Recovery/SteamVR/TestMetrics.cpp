#include "src/Metrics.h"
#include <cassert>
#include <thread>
#include <atomic>
#define NOMINMAX
#include "src/PanelFrame.h"
#include "src/SpatialAnchor.h"
#include "src/Ray.h"
#include "src/TargetMath.h"
#include "src/InputRoute.h"
#include "src/SelectionCheck.h"
#include "src/ResidentLabel.h"
#include "src/SpatialWidget.h"
int main(){
    {
        resident::Point local{};
        resident::Basis yaw90{{0,1,0},{-1,0,0},{0,0,1}};
        assert(resident::relative(local,{200,400,60},{300,100,10},yaw90,100,150));
        assert(local[0]==3 && local[1]==1 && local[2]==2);
        assert(!resident::relative(local,{NAN,0,0},{},yaw90,100,0));
        assert(!resident::relative(local,{},{},yaw90,0,0));
        resident::Pixels pixels;
        resident::Options opt;
        auto name=resident::compose(L"Ursel",L"Greta\nA",L"A",L"W",{L"S"},opt);
        assert(name.lines.empty() && resident::raster(name,pixels));
        auto first=pixels;
        assert(first.data[3]==0 && first.width<384 && first.height<96);
        int letters=0;
        for(size_t i=0;i<first.data.size();i+=4)if(first.data[i]>200 && first.data[i+3])++letters;
        assert(letters>60);
        std::wstring source=L"<b>Ursel</>\nA\nW\nS";
        auto all=resident::compose(L"Ursel",source,L"A",L"W",{L"S"},opt);
        assert(all.lines.size()==3 && resident::raster(all,pixels) && pixels.height>first.height);
        opt.activity=false;opt.status=false;opt.name=false;
        auto work=resident::compose(L"Ursel",source,L"A",L"W",{L"S"},opt);
        assert(work.name.empty() && work.lines.size()==1 && work.lines[0]==L"W");
        opt.workplace=false;
        assert(resident::compose(L"Ursel",source,L"A",L"W",{L"S"},opt).empty());
        auto alternate=all;alternate.style.rgb=0x40a0ff;alternate.style.shadow=false;
        assert(alternate!=all && resident::raster(alternate,pixels) && pixels.data!=first.data);
    }
    for(double factor:{1.,2.,5.,10.,2.,1.}){
        double worst=0;
        for(int i=0;i<360;++i){
            const auto theta=i*.017453292519943295,c=std::cos(theta),s=std::sin(theta);
            ray::Basis basis{{c,s,0},{-s,c,0},{0,0,1}};
            const ray::Point pos{81000.-i,-91000.+i,1337.},offset{.42,-.8,1.67};
            auto actor=ray::toWorld(pos.data(),basis.forward.data(),basis.right.data(),basis.up.data(),offset,100*factor);
            ray::Point back{};
            assert(ray::toLocal(back,actor,pos,basis,100*factor,0));
            for(int j=0;j<3;++j)worst=(std::max)(worst,std::abs(offset[j]-back[j]));
        }
        assert(worst<1e-10);
        std::printf("Roundtrip x%.0f max %.12g m\n",factor,worst);
    }
    {
        spatial::Sample sample{1,2,3,0,{1,2,3},.2f,.3f,.6f,.4f};
        assert(sample.valid(false));
        assert(std::abs(sample.physicalHeight(.6f,1920,1080)-.225f)<1e-6f);
        assert(sample.physicalHeight(.6f,0,1080)==0);
        float edgeX=0,edgeY=1;
        assert(sample.remap(edgeX,edgeY) && std::abs(edgeX-.2f)<1e-6f && std::abs(edgeY-.7f)<1e-6f);
        float x=.5f,y=.5f;
        assert(sample.remap(x,y) && std::abs(x-.5f)<.00001f && std::abs(y-.5f)<.00001f);
        auto other=sample;other.index=1;assert(!sample.same(other));
        other.index=-1;assert(!other.valid(false) && other.valid(true));
        other.w=.9f;assert(!other.valid(true));
        sample.position[1]=NAN;assert(!sample.valid(false));
    }
    using route::Popup;
    for(int i=0;i<128;++i){
        route::Button button;
        for(auto state:{route::classify(2,0,false,false,false),route::classify(1,0,true,false,false)}){
            assert(!route::autoPause(true,true) && !route::allowOutside(state,true,false,false));
        }
        auto next=route::classify(1,0,true,true,false);
        assert(!route::autoPause(true,true) && route::allowOutside(next,true,false,false));
        assert(button.queue() && button.commit(true));
        button.sent=true;
        assert(!button.queue());
        button.released(true);
        assert(!button.sent && !button.pending);
        assert(!route::allowOutside(route::classify(1,1,true,true,false),true,false,false));
        assert(!route::allowOutside(route::classify(1,0,true,true,true),true,false,false));
        assert(route::autoPause(true,false) && !route::autoPause(true,true));
        assert(route::hidden(1) && route::hidden(2) && !route::hidden(0) && !route::hidden(3) && !route::hidden(4));
        assert(route::allowOutside(route::classify(0,0,false,false,false),false,false,false));
    }
    for(int inventory=-1;inventory<=2;++inventory)for(int other=-1;other<=2;++other)
    for(bool known:{false,true})for(bool bound:{false,true})for(bool paused:{false,true}){
        const auto popup=route::classify(inventory,other,known,bound,paused);
        assert(route::allowOutside(popup,true,false,false)==
            (inventory==1 && other==0 && known && bound && !paused));
        assert(!route::allowOutside(popup,false,true,false));
        assert(!route::allowOutside(popup,false,false,true));
    }
    assert(route::allowOutside(Popup::None,false,false,false));
    assert(!route::allowOutside(Popup::None,true,false,false));
    {
        struct Snapshot {int* data; int count,capacity;};
        auto alive=[](int v){return v>0;};
        int actual[]{1,2},expected[]{1,2};
        Snapshot result{actual,2,2},borrowed{expected,2,2},empty{};
        assert(diag::compareSelected(result,borrowed,alive)==1);
        assert(diag::compareSelected(empty,empty,alive)==1);
        assert(diag::compareSelected(result,empty,alive)==0);
        actual[1]=3;
        assert(diag::compareSelected(result,borrowed,alive)==0);
        actual[1]=expected[1]=0;
        assert(diag::compareSelected(result,borrowed,alive)==0);
        result=borrowed;
        assert(diag::compareSelected(result,borrowed,alive)==-2 && !result.data && borrowed.data==expected);
        result={nullptr,1,1};
        assert(diag::compareSelected(result,borrowed,alive)==-2);
    }
    route::MouseProfile profile;
    for(int pass=0;pass<10;++pass){
        const auto hud=profile.effective(true), restored=profile.effective(false);
        assert(!hud.hand && hud.message && !hud.windows && hud.engine);
        assert(restored.hand && restored.windows && !restored.message && restored.engine);
    }
    profile.panelOnly=true;
    assert(profile.effective(false).panelOnly && !profile.effective(true).panelOnly);
    for(int vis=-1;vis<=4;vis++){
        assert(route::snapshot(vis,false,0)==vis);
        for(int prior:{0,4})assert(route::snapshot(vis,true,prior)==(vis==3?prior:vis));
        for(int slot=0;slot<4;slot++){
            assert(!route::recoverTabs(slot,vis,false));
            assert(route::recoverTabs(slot,vis,true)==(slot==1 && vis==3));
        }
    }
    struct V{float x,y,z;};
    struct Q{float w,x,y,z;};
    const Q neutral{1,0,0,0},yaw{.70710678f,0,.70710678f,0};
    auto rotated=target::gripTurn(V{0,0,1},neutral,yaw,neutral);
    assert(std::abs(rotated.x-1)<1e-5 && std::abs(rotated.z)<1e-5);
    assert(std::abs(target::gripTurn(V{0,0,1},yaw,yaw,neutral).z-1)<1e-5);
    assert(target::gripTurn(V{0,1,0},neutral,neutral,Q{0,1,0,0}).y==-1);
    using target::Surface;
    using target::classify;
    // Translate and rotate a known laser and panel together. UV must be invariant.
    for(Q q:{neutral,yaw,Q{.70710678f,.70710678f,0,0},Q{.70710678f,0,0,.70710678f},Q{.5f,.5f,.5f,.5f}}){
        auto turn=[&](V a){return target::gripTurn(a,neutral,q,neutral);};
        V center{1.25f,-2.f,.37f};
        auto ray=[&](V offset,V direction,bool mixed=true){
            V o=turn(offset);
            o.x+=center.x;o.y+=center.y;o.z+=center.z;
            return target::intersect(o,turn(direction),center,turn({1,0,0}),turn({0,1,0}),turn({0,0,1}),.8f,.45f,true,mixed);
        };
        auto h=ray({.2f,.1125f,.5f},{0,0,-1});
        assert(h.path==Surface::UI && std::abs(h.u-.75f)<.00001f && std::abs(h.v-.25f)<.00001f);
        assert(ray({.5f,0,.5f},{0,0,-1}).path==Surface::Outside);
        assert(ray({.5f,0,.5f},{0,0,-1},false).path==Surface::Block);
        assert(ray({0,0,-.5f},{0,0,1}).path==Surface::Block);
        assert(ray({0,0,.5f},{1,0,0}).path==Surface::Outside);
        assert(ray({0,0,0},{1,0,0}).path==Surface::Block);
    }
    {
    target::SpatialAnchor<V> pin;
    V center{2,.8f,-.5f},base{},r{1,0,0},up{0,1,0},n{0,0,1};
    assert(!pin.pin(center,r,r,n,base,1));
    assert(pin.pin(center,r,up,n,base,1));
    center.x=99;r.x=0; // Subsequent head/hand changes cannot change the snapshot.
    assert(pin.retain(base,1) && pin.center.x==2 && pin.right.x==1);
    assert(!pin.retain({.1f,0,0},1) && !pin.active);
    assert(pin.pin(center,{1,0,0},up,n,base,1) && !pin.retain(base,2));
    assert(!pin.pin({NAN,0,0},{1,0,0},up,n,base,1));
    }
    struct Packet{unsigned stamp,values[12];};
    target::PanelFrame<Packet> exchange;
    std::atomic<bool> ready=false;
    std::thread render([&]{
        ready.store(true);
        for(int i=0;i<100000;++i){
            auto frame=exchange.read();
            for(auto n:frame.values)assert(n==frame.stamp);
        }
    });
    while(!ready.load())std::this_thread::yield();
    for(unsigned i=1;i<=100000;++i){
        Packet packet{i};
        for(auto& n:packet.values)n=i;
        exchange.publish(packet);
    }
    render.join();
    assert(exchange.read().stamp==100000);
    exchange.publish({});
    assert(exchange.read().stamp==0);
    for(float den:{-1.f,-.3f,-.0002f}){
        assert(classify(den,.5f,0,1,true,true)==Surface::UI);
        assert(classify(den,.5f,.5f,.99f,true,false)==Surface::UI);
        assert(classify(den,.5f,1.001f,0,true,true)==Surface::Block);
        assert(classify(den,.5f,1.1f,0,true,true)==Surface::Outside);
        assert(classify(den,.5f,1.1f,0,true,false)==Surface::Block);
        assert(classify(den,.5f,1.1f,0,false,true)==Surface::Block);
        assert(classify(-den,.5f,.5f,.5f,true,true)==Surface::Block);
    }
    assert(classify(0,1,5,0,true,true)==Surface::Block);
    assert(classify(-1,1,NAN,0,true,true)==Surface::Block);
    using route::allowed;
    assert(allowed(true,true,true,true,false,true,0,1,0,1));
    assert(!allowed(true,true,true,false,true,true,.5f,.5f,.5f,.5f));
    assert(!allowed(false,true,true,true,true,true,.48f,2.73728f,.48f,.5f));
    assert(!allowed(false,true,true,true,true,true,.48f,.5f,.48f,.95f));
    assert(!allowed(false,true,true,true,false,true,.2f,.7f,.2f,.7f));
    assert(!allowed(false,true,true,true,true,false,.2f,.7f,.2f,.7f));
    assert(allowed(false,true,true,true,true,true,.2f,.7f,.2f,.7f));
    route::Trigger trig;
    assert(!trig.update(true,false) && !trig.update(true,true));
    assert(!trig.update(false,true) && trig.update(true,true) && trig.update(true,false));
    assert(!trig.update(false,false));
    for(int failure=0;failure<4;++failure){
        route::Button button;
        assert(button.queue() && !button.queue());
        button.sent=button.commit(true);
        assert(button.sent && !button.commit(true));
        bool permit=allowed(false,failure!=0,failure!=1,failure!=2,true,failure!=3,.3f,.6f,.3f,.6f);
        assert(!permit && button.cancel());
        button.sent=false;
        assert(!button.cancel());
        assert(button.queue() && !button.cancel() && !button.commit(true));
        assert(button.queue() && !button.commit(false));
    }
    // NT3 replay: no world data is required for a valid panel click.
    for(float y : {1.26660f,1.24979f,1.09449f,1.73813f})
        assert(!allowed(true,true,true,true,false,true,.5f,y,.5f,.5f));
    for(float y : {.88f,.93474f,.99f,1.f}){
        assert(allowed(true,true,true,true,false,true,.5f,y,-1,-1));
        assert(!allowed(false,true,true,true,true,true,.5f,y,.5f,.6f));
    }
    for(int key=0;key<3;key++){
        route::Button b;
        b.started=1000;b.ray=42;
        assert(b.queue() && !b.fresh(41,1001) && !b.fresh(42,1101));
        assert(b.fresh(42,1001));
        b.tap=true;
        assert(!b.cancel() && !b.tap && !b.fresh(42,1001) && !b.commit(true));
        int downs=0,ups=0;
        for(int change=0;change<8;++change){
            assert(b.queue());
            b.sent=b.commit(b.fresh(42,1005));
            if(b.sent)++downs;
            assert(!b.queue() && !b.commit(true));
            // No fresh hit is needed for release. One injected failure per key.
            if(b.cancel()){
                b.released(change!=0);
                if(b.retry){assert(!b.queue());b.released(true);}
                ++ups;
            }
            assert(!b.cancel() && !b.sent && !b.retry);
        }
        assert(downs==8 && ups==downs);
    }
    diag::Options o;
    assert(!o.enabled && !o.apply("world_engine","1"));
    assert(o.apply("diag_enabled","1") && o.enabled);
    for(auto invalid:{"0x","-1","", "2","9999999999999999"}){o.apply("diag_enabled",invalid);assert(o.enabled);}
    o.apply("diag_ms","0");o.apply("diag_detail","12");o.apply("diag_explore_ms","99999");
    assert(o.period==500 && o.detail==2 && o.exploreMs==10000);
    o.apply("diag_cpu","0");assert(!o.cpu && o.explorer);
    o.apply("diag_enabled","0");assert(!o.enabled);
    assert(!o.raycast);o.apply("diag_ray","1");assert(o.raycast);
    ray::Pair hits{};
    double cam[]={100,200,300},f[]={1,0,0},r[]={0,1,0},u[]={0,0,1},dir[]={2,0,0},bad[]={0,0,0};
    assert(ray::make(hits,cam,dir,f,r,u,{.5,-.25,1},100,8000));
    assert(hits.origin==ray::Point({150,175,400}) && hits.end[0]==8150 && hits.cameraEnd[0]==8100);
    assert(ray::make(hits,cam,r,r,f,u,{1,0,0},50,100));
    assert(hits.origin[1]==250 && hits.end[1]==350);
    assert(!ray::make(hits,cam,bad,f,r,u,{},100,10));
    assert(!ray::make(hits,cam,dir,f,r,u,{},0,10));
    assert(!ray::make(hits,cam,dir,f,r,u,{NAN,0,0},100,10));
    assert(target::inside(0,1,.5f) && !target::inside(-.01f,0,.5f));
    assert(!target::inside(.5f,.5f,-.5f) && !target::inside(.5f,NAN,.5f));
    assert(!target::validReturn(1,1,310000,100));
    assert(target::validReturn(1,1,310000,100,true));
    assert(!target::validReturn(1,1,500001,100,true));
    assert(!target::validReturn(1,2,310000,100,true));
    for(int reason=0;reason<=5;reason++){
        assert(target::guidance(true,true,false,reason)==(reason==1));
        assert(!target::guidance(true,true,true,reason));
        assert(!target::guidance(true,false,false,reason));
        assert(!target::guidance(false,true,false,reason));
    }
    assert(target::validReturn(1,1,100,100) && !target::validReturn(1,2,100,100));
    assert(!target::validReturn(1,1,0,100) && !target::validReturn(1,1,100,0));
    target::Gate buttons;
    buttons.blocked=true;assert(!buttons.pass(0,true));
    buttons.blocked=false;assert(!buttons.pass(0,false));
    assert(buttons.pass(1,true));buttons.blocked=true;assert(buttons.pass(1,false));
    diag::Gate g;
    assert(g.due(0,200)&&!g.due(199,200)&&g.due(200,200)&&g.due(5000,200)&&!g.due(5001,200));
    diag::Window w;
    assert(!w.mean());
    w.add(4,8);w.add(10,12);
    assert(w.mean()==7 && w.peak==10 && w.cycles==20 && w.measured==2);
}
