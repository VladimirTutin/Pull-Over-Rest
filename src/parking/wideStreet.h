#pragma once
// Look for a continuous lane beyond a wide shoulder. Only run on unmapped stops.
struct WideStreet {
    Entity car{};
    Vector3 origin{};
    unsigned checked=0;
    Vector3 points[18]{};int pointCount=0,hits=0;
    int inner=-1,outer=-1,cachedFar=-1;
    float step=-1;
    bool accepted=false;
    bool test(const Reading& s,Entity v,Vector3 pos,Vector3 lo,Vector3 hi){
        if(!needsStreetCheck(s.nearMask,s.farMask))return false;
        if(car==v&&cachedFar==s.farMask&&s.time-checked<2000&&std::hypot(pos.x-origin.x,pos.y-origin.y)<.15f&&
           std::abs(pos.z-origin.z)<.1f)return accepted;
        car=v;cachedFar=s.farMask;origin=pos;checked=s.time;accepted=false;step=-1;pointCount=hits=0;
        // Reuse the 1.85 m samples when they already show a full lane.
        bool full=s.farMask==7||s.farMask==56;
        inner=full?s.nearMask:s.farMask;outer=-1;
        int band=full?1:2;
        {
            float gap=.85f+band;
            outer=band==1?s.farMask:0;
            if(band!=1)for(int i=0;i<6;++i){
                float x=i<3?lo.x-gap:hi.x+gap;
                float y=hi.y-(hi.y-lo.y)*(.15f+.35f*(i%3));
                auto q=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,{x,y,lo.z+.12f});
                if(!std::isfinite(q.x+q.y+q.z)||std::hypot(q.x-pos.x,q.y-pos.y)>15.f)return false;
                points[pointCount]=q;
                if(PATHFIND::IS_POINT_ON_ROAD(q,v)){outer|=1<<i;hits|=1<<pointCount;}
                ++pointCount;
            }
            if((outer&7)&&(outer&56))return false;
            if(band==1||besideLane(inner,outer)){
                if(!nativeExists(0x5CE1AA79C886F927ull)||!nativeExists(0xAEF704E212175383ull))return false;
                // World geometry only. Reject a raised sidewalk or any missing ground.
                float x=outer==7?lo.x-gap:hi.x+gap;
                int steps=int(std::ceil(std::fabs(x)/.65f));
                float last=0;
                step=0;
                for(int i=0;i<=steps;++i){
                    auto from=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,{x*i/steps,0,0});
                    from.z=pos.z+1;
                    auto to=from;to.z-=3;
                    int h=SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(from,to,1,v,7);
                    alignas(16) uint64_t hit[2]{},normal[2]{};
                    alignas(16) Entity entity{};
                    alignas(16) Vector3 ground{};
                    if(!h||SHAPETEST::GET_SHAPE_TEST_RESULT(h,Any(hit),Any(&ground),Any(normal),Any(&entity),FALSE)!=2||
                       !(hit[0]&255)||!std::isfinite(ground.z)||ground.z<to.z||ground.z>from.z){step=-1;return false;}
                    if(i)step=std::max(step,std::abs(ground.z-last));
                    last=ground.z;
                }
                return accepted=continuousGrade(step);
            }

        }
        return false;
    }
};
