#define NOMINMAX
#include "../src/parking/parkingData.h"
#include <cstdio>
#include <chrono>
#include <cassert>
#ifdef CR_COMPARE_ROWS
static const Row expected[]={
#include "rows.inc"
};
#endif
int wmain(int argc,wchar_t** argv){
    assert(argc>=2);
    auto t=std::chrono::steady_clock::now();
    assert(parkingData::standard(argv[1]));
    printf("Standard %zu rows in %.3f ms\n",rows.size(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
    assert(rows.size()==9434);
#ifdef CR_COMPARE_ROWS
    assert(rows.size()==std::size(expected));
#endif
    int spaces=0;
    for(size_t i=0;i<rows.size();i++){
        auto& r=rows[i];spaces+=r.spaces;
#ifdef CR_COMPARE_ROWS
        auto& e=expected[i];
        assert(r.spaces==e.spaces && fabs(r.x-e.x)<.001 && fabs(r.y-e.y)<.001 && fabs(r.z-e.z)<.001);
        assert(fabs(r.c-e.c)<.00001 && fabs(r.s-e.s)<.00001 && fabs(r.width-e.width)<.0001 && fabs(r.depth-e.depth)<.0001 && fabs(r.angle-e.angle)<.00001);
#endif
    }
    assert(spaces==39508);
    printf("PASS: %d mapped spaces\n",spaces);
    assert(paintIndex.first(1,1)==-1);
    assert(!parkingData::enhanced(argv[1]) && paintBays.empty());
    if(argc>2){
        assert(parkingData::enhanced(argv[2]));
        int extra=0,hits=0;
        for(auto& b:paintBays){
            auto l=b.left,r=b.right;
            float x=(l.x+r.x)/2,y=(l.y+r.y)/2,z=(l.z+r.z)/2;
            if(locate(x,y,z).area==Unmapped)extra++;
            if(findPaint(x,y,z,b.parallel?r.x-l.x:l.dx,b.parallel?r.y-l.y:l.dy).matched>=0)hits++;
        }
        printf("Enhanced %zu bays, %d outside mapped rows, %d center hits\n",paintBays.size(),extra,hits);
        assert(hits==int(paintBays.size()));
    }
}
