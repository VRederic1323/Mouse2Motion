#pragma once
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <string_view>

namespace diag {
struct Options {
    bool enabled=false, tracking=true, projection=true, input=true, lua=true, cpu=true, explorer=true;
    bool raycast=false;
    int period=2000, exploreMs=200, detail=1;
    bool apply(std::string_view key, std::string_view val) {
        if (!key.starts_with("diag_")) return false;
        int n{};
        auto parsed=std::from_chars(val.data(),val.data()+val.size(),n);
        if(parsed.ec!=std::errc{} || parsed.ptr!=val.data()+val.size()) return true;
        if(key=="diag_ms") period=std::clamp(n,500,60000);
        else if(key=="diag_explore_ms") exploreMs=std::clamp(n,100,10000);
        else if(key=="diag_detail") detail=std::clamp(n,0,2);
        else if(n==0 || n==1) {
            if(key=="diag_enabled") enabled=n;
            if(key=="diag_ray") raycast=n;
            if(key=="diag_tracking") tracking=n;
            if(key=="diag_projection") projection=n;
            if(key=="diag_input") input=n;
            if(key=="diag_lua") lua=n;
            if(key=="diag_cpu") cpu=n;
            if(key=="diag_explorer") explorer=n;
        }
        return true;
    }
};
struct Window {
    uint64_t ticks{},cycles{},measured{},edges{},misses{},bridge{},errors{},faults{};
    uint64_t byKind[3][2]{};
    double micros{},peak{};
    void add(double us,uint64_t cost) {
        ++measured; micros+=us; peak=(std::max)(peak,us); cycles+=cost;
    }
    double mean() const { return measured? micros/measured:0; }
};
struct Gate {
    uint64_t next{};
    bool due(uint64_t ms,int interval) {
        if(ms<next) return false;
        next=ms+interval; return true; // don't catch up in bursts
    }
};
}
