#pragma once
#include <cmath>
// Two measured stripe centerlines, each stored as midpoint and half-vector.
struct Stripe {float x,y,z,dx,dy;};
struct PaintedBay {Stripe left,right;bool parallel=false;};
#include <vector>
#include <iterator>
#ifdef CARREST_TEST_MAP
inline constexpr PaintedBay paintBays[]={
#include "painted.inc"
#include "parallel.inc"
#include "garage.inc"
#include "world.inc"
};
#else
inline std::vector<PaintedBay> paintBays;
#endif
// A 16 m search can reach only four 32 m query cells from any bay
// center. Store the bay in all four so lookups traverse a single list.
// Wrap distant cells into the same buckets; exact distance and floor
// checks below still apply. Reverse insertion preserves the bay ID order.
struct PaintIndex {
    int heads[256*256];
    std::vector<int> links;
    static unsigned bucket(int x,int y){
        return (unsigned(x)&255u)+256u*(unsigned(y)&255u);
    }
    PaintIndex(){ rebuild(); }
    void rebuild(){
        int count=int(std::size(paintBays));
        links.resize(4*count);
        for(int& head:heads)head=-1;
        for(int i=count-1;i>=0;--i){
            const auto& b=paintBays[i];
            int x=int(std::floor((b.left.x+b.right.x)/64.f));
            int y=int(std::floor((b.left.y+b.right.y)/64.f));
            for(int k=0;k<4;++k){
                int& head=heads[bucket(x+(k&1),y+(k>>1))];
                links[4*i+k]=head;
                head=4*i+k;
            }
        }
    }
    int first(float x,float y)const{
        if(!(std::fabs(x)<1e9f&&std::fabs(y)<1e9f))return -1;
        return heads[bucket(int(std::floor(x/32.0+.5)),int(std::floor(y/32.0+.5)))];
    }
};
inline PaintIndex paintIndex;
struct PaintMatch {
    int closest=-1,matched=-1;
    float distance=16;
    bool inside=false;
};
inline PaintMatch findPaint(float x,float y,float z,float fx,float fy){
    PaintMatch hit;
    float len=std::hypot(fx,fy);
    for(int link=paintIndex.first(x,y);link>=0;link=paintIndex.links[link]){
        int i=link/4;
        const auto& b=paintBays[i];
        const auto& l=b.left;const auto& r=b.right;
        float dx=x-(l.x+r.x)*.5f,dy=y-(l.y+r.y)*.5f;
        if(!(std::fabs(z-(l.z+r.z)*.5f)<=1.4f&&dx*dx+dy*dy<256))continue;
        float dist=std::hypot(dx,dy);
        if(dist<hit.distance){hit.closest=i;hit.distance=dist;}
        if(dist>5.5f)continue;
        // Resolve a sheared bay in the stripe and across-row directions.
        float ax=(l.dx+r.dx)*.5f,ay=(l.dy+r.dy)*.5f;
        float bx=r.x-l.x,by=r.y-l.y,det=ax*by-ay*bx;
        if(std::fabs(det)<1)continue;
        float along=(dx*by-dy*bx)/det,across=(ax*dy-ay*dx)/det;
        if(std::fabs(along)>1||std::fabs(across)>.51f)continue;
        hit.inside=true;
        // In curb bays the stripes are end bars. The vehicle follows their gap.
        if(b.parallel){ax=bx;ay=by;}
        float half=std::hypot(ax,ay);
        // Keep the center clear of the stripe and curb. Accept either direction.
        if(std::fabs(along)>.64f||std::fabs(across)>.32f||!(len>.5f)||
           !(std::fabs(fx*ax+fy*ay)>=(b.parallel?.9396926f:.8660254f)*len*half))continue;
        hit.closest=hit.matched=i;hit.distance=dist;break;
    }
    return hit;
}
