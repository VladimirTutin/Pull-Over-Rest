#include "../src/parking/parking.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
constexpr bool FALSE=false;
using Any=uintptr_t;
struct Entity{int id;bool operator==(Entity b)const{return id==b.id;}};
struct Vector3{float x,y,z;};
bool nativeExists(uint64_t){return true;}
namespace ENTITY {Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Entity,Vector3 v){return v;}}
int probes=0;
bool raised=false,missing=false,both=false;
namespace PATHFIND {bool IS_POINT_ON_ROAD(Vector3 v,Entity){++probes;return v.x<-3.5f||(both&&v.x>3.5f);}}
namespace SHAPETEST {
Vector3 loc;
int START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(Vector3 from,Vector3,int mask,Entity,int){
    assert(mask==1);loc=from;return missing?0:1;
}
int GET_SHAPE_TEST_RESULT(int,Any hit,Any pt,Any,Any,bool){
    *(uint64_t*)hit=1;
    ((Vector3*)pt)->z=raised&&loc.x<-2.f?-.16f:0.f;
    return 2;
}
}
#include "../src/parking/wideStreet.h"
int main(){
    WideStreet w;Reading s;s.nearMask=0;s.farMask=3;
    auto run=[&](){return w.test(s,{1},{0,0,.7f},{-1,-2,-.7f},{1,2,1});};
    assert(run()&&w.outer==7&&w.inner==3);
    int calls=probes;
    for(int mask:{0,1,2,4,5,8,16,32,40,9,63}){
        s.farMask=mask;
        assert(!run()&&calls==probes);
    }
    Reading walk{};
    walk.x=1849.409f;walk.y=1254.352f;walk.z=2.791f;
    walk.parking=locate(walk.x,walk.y,walk.z);
    walk.stopped=walk.driver=walk.seated=walk.wheels=true;
    walk.grade=.0231f;walk.nearMask=0;walk.farMask=4;
    walk.wideStreet=continuousGrade(.029f)&&besideLane(4,7);
    assert(walk.wideStreet);
    Detector sidewalk;
    for(int i=0;i<=8;i++){
        walk.time=i*250;assert(sidewalk.update(walk)==NoBay);
    }
    puts("PASS: 19:18 sidewalk veto despite 2.9 cm step and distant 4/7 lane");
    s.farMask=3;
    s.time+=250;assert(run()&&calls==probes);
    s.time+=2000;raised=true;assert(!run());
    s.time+=2000;raised=false;missing=true;assert(!run());
    s.time+=2000;missing=false;both=true;assert(!run());
    both=false;
    assert(needsStreetCheck(0,7)&&needsStreetCheck(0,56)&&needsStreetCheck(0,3));
    assert(!needsStreetCheck(0,9)&&!needsStreetCheck(-1,-1)&&!needsStreetCheck(4,7));
    s.x=1851.397f;s.y=1273.200f;s.z=2.619f;
    s.parking=locate(s.x,s.y,s.z);s.grade=.0117f;
    assert(s.parking.area==Unmapped&&s.parking.distance>=5.f);
    s.stopped=s.driver=s.seated=s.wheels=true;
    s.nearMask=0;s.farMask=7;calls=probes;
    Detector d;
    for(int i=0;i<=4;i++){
        s.time+=250;s.wideStreet=run();
        assert(s.wideStreet&&w.pointCount==0&&w.inner==0&&w.outer==7);
        assert(d.update(s)==(i==4?Parallel:Waiting));
    }
    s.mask=1;assert(d.update(s)==Road);s.mask=0;
    s.farMask=56;assert(run()&&SHAPETEST::loc.x>0&&probes==calls);
    s.farMask=7;raised=true;assert(!run()&&w.step>.075f);
    s.time+=2000;raised=false;missing=true;assert(!run());
    missing=false;s.farMask=3;assert(run()&&w.pointCount==6);
    puts("PASS: 18:37 curb sample with flat ground, mirrored lane, partial band, curb and missing ground veto");
    puts("PASS: extended lane, cached checks, sidewalk, missing ground, conflicting lanes");
}


