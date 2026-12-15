#pragma once
struct GroundProbe {
    surface::Point samples[39]{};
    Vector3 origin{},nose{};
    unsigned stamp=0;
    int count=0,nearRoad=0,farRoad=0;
    uint64_t a=0,b=0;
    static surface::Point read(Vector3 q){
        // On build 6af783d4 the last two SDK cells are separate output
        // pointers (material name hash and collision flags). World only.
        alignas(16) float z[4]{NAN};
        alignas(16) unsigned material[4]{},flags[4]{};
        q.z+=.65f;
        if(!vh::invoke<BOOL>(0x004F7197441A49C1ull,q,1,0,Any(z),Any(material),Any(flags))||
           !std::isfinite(z[0])||z[0]>q.z||q.z-z[0]>1.65f)return {};
        return {material[0],z[0],surface::classify(material[0]),true};
    }
    static bool close(Vector3 x,Vector3 y){
        return std::hypot(x.x-y.x,x.y-y.y)<.12f&&std::fabs(x.z-y.z)<.10f;
    }
    void update(Reading& r,const Vector3* points,int n,const Vector3* wide,int extra,bool full){
        const bool lane=r.nearMask>0||r.farMask>0||r.wideStreet;
        if(!r.driver||!r.stopped||r.speed>.15f||!r.wheels||r.water||n<9||
           !nativeExists(0x004F7197441A49C1ull)){count=0;return;}
        int total=full?n+extra:n;
        if(count!=total||r.time-stamp>=2500||a!=r.a||b!=r.b||nearRoad!=r.nearMask||
           farRoad!=r.farMask||!close(points[4],origin)||!close(points[1],nose)){
            count=total;stamp=r.time;origin=points[4];nose=points[1];a=r.a;b=r.b;
            nearRoad=r.nearMask;farRoad=r.farMask;
            for(int i=0;i<count;++i)samples[i]=read(i<n?points[i]:wide[i-n]);
            if(n==21){
                for(int side=0;side<2;++side)for(int row=0;row<3;++row){
                    int j=side*3+row,edge=row*3+side*2;
                    auto& mid=samples[1+3*row];
                    auto& inner=samples[9+j];auto& outer=samples[15+j];
                    if(((nearRoad|farRoad)&(1<<j))&&
                       (surface::raised(mid,samples[edge])||surface::raised(samples[edge],inner)||
                        surface::raised(inner,outer))&&surface::raised(mid,outer)&&mid.kind!=surface::Natural)
                        mid.kind=surface::Walk;
                    for(int i:{edge,9+j,15+j})
                        if(samples[i].kind!=surface::Natural&&surface::raised(samples[i],mid))
                            samples[i].kind=surface::Walk;
                }
            }
        }
        r.blockedSurface=surface::blocked(samples,lane,woodland::contains(r.x,r.y,r.z));
    }
};
inline GroundProbe groundProbe;
