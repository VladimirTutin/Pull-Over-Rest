#pragma once
#include <cmath>
struct Row {float x,y,z,c,s,width,depth;int spaces;float angle;};
#include <iterator>
#ifdef CARREST_TEST_MAP
inline constexpr Row rows[]={
#include "rows.inc"
};
#else
#include <vector>
inline std::vector<Row> rows;
#endif
enum Area { Unmapped, Mapped, Confirmed, InferredEnd, InferredLine, Painted };
// Keep inferred parking separate from the map used for traffic refresh.
inline float endLength(const Row& r){
    if(r.spaces<3||r.depth<2.35f||r.depth>3.8f)return 0;
    float pitch=2*r.width/r.spaces;
    return pitch>=2.4f&&pitch<=4.2f?pitch:0;
}
// Opposing angled rows use mirrored spacing_a values. Compare unsigned
// headings so reversing into a space gives the same result.
inline bool angledRow(const Row& r){return r.angle>=.35f&&r.angle<=.90f;}
inline int endCount(const Row& r){return angledRow(r)&&r.spaces>=8?2:1;}
inline float parkingAngle(const Row& r,float fx,float fy){
    if(!(std::hypot(fx,fy)>.5f))return -1;
    return std::atan2(std::fabs(fx*r.c+fy*r.s),std::fabs(fy*r.c-fx*r.s));
}
inline float endHalfDepth(const Row& r){return std::fmin(1.45f,r.depth*.45f);}
inline bool endSpace(const Row& r,float x,float y,float z,float forwardX,float forwardY){
    float length=endLength(r);
    if(!length||std::fabs(z-r.z)>1.4f)return false;
    float dx=x-r.x,dy=y-r.y;
    float past=std::fabs(dx*r.c+dy*r.s)-r.width;
    float cross=std::fabs(dy*r.c-dx*r.s);
    if(!(past>0&&past<=length*endCount(r)&&cross<=endHalfDepth(r)))return false;
    float angle=parkingAngle(r,forwardX,forwardY);
    if(angle<0)return false;
    if(past<=length&&angle<=.6435011f)return true;
    return angledRow(r)&&std::fabs(angle-r.angle)<=.31416f;
}
// Estimated parking strip across the four woodland terrain tiles. The
// western edge drops away and the track access is to the east.
namespace woodland {
inline constexpr float west=-5824.25f,east=-5817.4f,south=3570.5f,north=3590.23f;
inline float ground(float x,float y){
    return 85.76f+.06f*(x+5821.f)-.05f*std::fmax(0.f,y-3582.f);
}
inline bool contains(float x,float y,float z){
    return x>=west&&x<=east&&y>=south&&y<=north&&std::fabs(z-ground(x,y)-.36f)<=.85f;
}
}
struct Match {Area area=Unmapped; float distance=100; int row=-1;};
inline Match locate(float x,float y,float z){
    Match m;
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))return m;
    for(int i=0;i<int(std::size(rows));i++){
        auto& r=rows[i];
        float dx=x-r.x,dy=y-r.y;
        if(std::fabs(z-r.z)>1.4f || std::fabs(dx)>r.width+r.depth+10 ||
           std::fabs(dy)>r.width+r.depth+10)continue;
        float u=std::fabs(dx*r.c+dy*r.s)-r.width;
        float v=std::fabs(dy*r.c-dx*r.s)-r.depth;
        float dist=std::hypot(std::fmax(u,0.f),std::fmax(v,0.f));
        if(dist<m.distance){m.distance=dist;m.row=i;}
        if(dist==0){m.area=Mapped;break;}
    }
    // User-confirmed parallel bays, independent of the game's parked-car rows.
    if(std::hypot(x-1900.716f,y-1539.743f)<1.1f&&std::fabs(z-4.574f)<.85f)m.area=Confirmed;
    if(std::hypot(x-1963.717f,y-1538.958f)<1.1f&&std::fabs(z-4.138f)<.85f)m.area=Confirmed;
    if(woodland::contains(x,y,z))m.area=Confirmed;
    return m;
}
