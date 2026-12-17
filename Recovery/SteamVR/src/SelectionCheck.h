#pragma once
namespace diag {
// Compare the exact order. Never let a borrowed pointer reach the return array destructor.
template<class Array,class Live>
int compareSelected(Array& result,const Array& current,Live live){
    if((result.data && result.data==current.data) || result.count<0 ||
       result.capacity<result.count || result.capacity>65536 || (result.count && !result.data)){
        result.data=nullptr;
        return -2;
    }
    if(current.count<0 || current.count>64 || current.capacity<current.count ||
       (current.count && !current.data))return -1;
    if(result.count!=current.count)return 0;
    for(int i=0;i<result.count;++i)
        if(!live(result.data[i]) || result.data[i]!=current.data[i])return 0;
    return 1;
}
}
