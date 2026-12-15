#pragma once
#include <cmath>
#include "areas.h"
#include "painted.h"
#include <cstdint>
#include <initializer_list>
#include "surface.h"
enum State { Foot, InvalidReading, Passenger, Moving, Unstable, Wanted, Light, Road, Waiting, Candidate, NoBay, Steep, LocalBay, Parallel, UnsupportedRide, EndBay, ParkedLine, PaintReady, PaintOutside, Grass, Sidewalk };
constexpr const char* names[] = {"On foot","Invalid readings","Passenger","Moving","Unstable / water",
 "Wanted","Traffic light","Road overlap","Settling","Mapped parking row","No mapped bay","Steep slope","Confirmed parking spot","Possible parallel bay","Unsupported vehicle","Inferred end bay","Aligned parked cars","Painted bay","Align between stripes","Grass / dirt","Sidewalk / curb"};
// Three points along each side at two clearances. A lane should run along
// only one side and continue outward, with no road under the vehicle.
inline bool besideLane(int nearMask,int farMask){
    if(nearMask<0||farMask<0||nearMask>63||farMask>63)return false;
    for(int side : {7,56}){
        int n=nearMask&side;
        if(n!=0&&(farMask&side)==side&&((nearMask|farMask)&(63^side))==0)return true;
    }
    return false;
}
// With no close hits, a one-sided far band can already be the lane.
inline bool needsStreetCheck(int nearMask,int farMask){
    // Center plus at least one end at 1.85 m, on exactly one side.
    // Distant traffic alone can be visible from a level sidewalk.
    return nearMask==0&&(farMask==3||farMask==6||farMask==7||
                         farMask==24||farMask==48||farMask==56);
}
inline bool continuousGrade(float step){return step>=0&&step<=.075f;}
struct Reading {
    surface::Kind blockedSurface=surface::Unknown;
    bool wideStreet=false;
    PaintMatch paint{};
    Match parking{}; float grade=0;
    bool excludedRide=false;
    bool seated=false, driver=false, stopped=false, wheels=false, water=false, light=false;
    int wanted=0, mask=0,nearMask=-1,farMask=-1;
    float speed=0, x=0, y=0, z=0;
    uint64_t a=0,b=0;
    uint32_t time=0;
};
// Only infer a line when the map and both road bands give no evidence.
inline bool lineCandidate(const Reading& s){
    return s.seated&&s.driver&&!s.excludedRide&&s.stopped&&s.speed>=0&&s.speed<=.15f&&
        s.wheels&&!s.water&&!s.wanted&&!s.light&&s.grade<=.085f&&
        s.parking.area==Unmapped&&s.parking.distance>=5.f&&!s.mask&&!s.nearMask&&!s.farMask;
}
struct LineEvidence {
    float distances[32]{};
    int count=0;
    bool pair=false,closeParked=false;
    float nearest=100,offset=-1;
    int kind=-1;
    void add(float x,float y,float z,float fx,float fy,float vx,float vy,int population=-1){
        float a=std::hypot(fx,fy),b=std::hypot(vx,vy);
        if(!std::isfinite(x+y+z+a+b)||a<.5f||b<.5f||count>=32)return;
        float along=(x*fx+y*fy)/a,d=std::fabs(along);
        // Allow slight steering error but stay close to the parked car's axis.
        if(d<3.3f||d>22||std::fabs(z)>1||std::fabs(fx*vx+fy*vy)<.94f*a*b||
           std::fabs(x*fy-y*fx)>(.85f+.08f*d)*a||std::fabs(x*vy-y*vx)>.95f*b)return;
        float lateral=std::fabs(x*vy-y*vx)/b;
        if(d<nearest){nearest=d;offset=lateral;kind=population;}
        // A single vehicle needs stronger evidence than two independent matches.
        if(population==6&&d>=4&&d<=10&&lateral<=.8f&&std::fabs(z)<=.6f&&
           std::fabs(fx*vx+fy*vy)>=.978f*a*b)closeParked=true;
        for(int i=0;i<count;i++)
            if(std::fabs(along-distances[i])>3&&(d<=10||std::fabs(distances[i])<=10))pair=true;
        distances[count++]=along;
    }
};
inline void matchPaint(Reading& s,float fx,float fy){
    s.paint=findPaint(s.x,s.y,s.z,fx,fy);
    // Leave the original mapped classification intact for population refresh.
    if(s.paint.matched>=0&&s.parking.area==Unmapped)s.parking.area=Painted;
}
struct Detector {
    static constexpr unsigned settleMs=1000;
    Reading anchor{};
    bool tracking=false;
    unsigned elapsed=0, last=0;
    State update(const Reading& r) {
        State verdict=Waiting;
        if(!r.seated) verdict=Foot;
        else if(!std::isfinite(r.speed)||r.speed<0||!std::isfinite(r.x)||!std::isfinite(r.y)||
                !std::isfinite(r.z)||r.wanted<0||r.mask<0||r.mask>511) verdict=InvalidReading;
        else if(r.excludedRide) verdict=UnsupportedRide;
        else if(!r.driver) verdict=Passenger;
        else if(!r.stopped || r.speed>0.15f) verdict=Moving;
        else if(!r.wheels||r.water) verdict=Unstable;
        else if(r.wanted) verdict=Wanted;
        else if(r.light) verdict=Light;
        else if(r.mask) verdict=Road;
        else if(r.blockedSurface==surface::Natural) verdict=Grass;
        else if(r.blockedSurface==surface::Walk) verdict=Sidewalk;
        else if(!std::isfinite(r.grade)||r.grade>0.085f) verdict=Steep;
        else if(r.paint.inside&&r.paint.matched<0&&r.parking.area!=Confirmed)verdict=PaintOutside;
        else if(r.parking.area==Unmapped && (r.parking.distance<5.f || (!(r.wideStreet&&needsStreetCheck(r.nearMask,r.farMask))&&!besideLane(r.nearMask,r.farMask)))) verdict=NoBay;
        if(verdict!=Waiting) { tracking=false; elapsed=0; return verdict; }
        float dx=r.x-anchor.x,dy=r.y-anchor.y,dz=r.z-anchor.z;
        if(!tracking||r.paint.matched!=anchor.paint.matched||r.parking.area!=anchor.parking.area||r.a!=anchor.a||r.b!=anchor.b||r.time-last>800||dx*dx+dy*dy+dz*dz>0.09f)
            anchor=r;
        tracking=true;
        last=r.time;
        elapsed=r.time-anchor.time;
        return elapsed<settleMs ? Waiting : r.paint.matched>=0 ? PaintReady : r.parking.area==InferredLine ? ParkedLine : r.parking.area==InferredEnd ? EndBay : r.parking.area==Confirmed ? LocalBay : r.parking.area==Mapped ? Candidate : Parallel;
    }
};

