#pragma once
// Use the same world samples as the detector. ViceHook draws only screen-space rectangles.
struct ParkingGuide {
    Vector3 probes[21]{},wide[18]{};
    int count=0,wideCount=0,wideHits=0;
    struct Pixel {float x,y;bool visible;};
    static Pixel project(Vector3 p){
        alignas(16) float x[4]{},y[4]{};
        bool on=GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(p,Any(x),Any(y))!=0;
        return {x[0],y[0],on&&x[0]>=0&&x[0]<=1&&y[0]>=0&&y[0]<=1};
    }
    static void dot(Pixel p,unsigned color,float size){
        if(!p.visible)return;
        drawRect(p.x-size*.28f,p.y-size*.5f,size*.56f,size,color);
    }
    int budget=0;
    void edge(Vector3 a,Vector3 b,unsigned color,int depth=0){
        if(budget<=0)return;
        auto u=project(a),v=project(b);
        if(!u.visible||!v.visible){
            if(depth<2){
                Vector3 mid{(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f};
                edge(a,mid,color,depth+1);edge(mid,b,color,depth+1);
            }
            return;
        }
        int n=std::clamp(int(std::hypot((u.x-v.x)*1.78f,u.y-v.y)*95),2,20);
        for(int i=0;i<n&&budget>0;i++,--budget){
            float t=float(i)/n;
            dot({u.x+(v.x-u.x)*t,u.y+(v.y-u.y)*t,true},color,.004f);
        }
    }
    void row(const Reading& s){
        if(s.parking.row<0||s.parking.distance>10.f)return;
        const auto& r=rows[s.parking.row];
        if(r.width<=0||r.depth<=0)return;
        float along=(s.x-r.x)*r.c+(s.y-r.y)*r.s;
        auto corner=[&](float x,float y){return Vector3{r.x+x*r.c-y*r.s,r.y+x*r.s+y*r.c,r.z+.08f};};
        constexpr unsigned cyan=0x35e3ffff;
        float extension=endLength(r);
        if(extension>0&&std::abs(along)>=r.width-2*extension){
            constexpr unsigned amber=0xffb342ff;
            float x=along<0?-r.width:r.width;
            float delta=std::copysign(extension,x),h=endHalfDepth(r);
            float tip=x+delta*endCount(r);
            if(endCount(r)==2)edge(corner(x+delta,-h),corner(x+delta,h),amber);
            edge(corner(x,-h),corner(tip,-h),amber);
            edge(corner(tip,-h),corner(tip,h),amber);
            edge(corner(tip,h),corner(x,h),amber);
        }
        int spaces=std::max(1,r.spaces);
        float span=2*r.width/spaces;
        int center=std::clamp(int((along+r.width)/span),0,spaces-1);
        int first=std::max(0,center-2),last=std::min(spaces,center+3);
        for(int i=first;i<=last;i++){
            float x=-r.width+i*span;
            auto a=corner(x,-r.depth),b=corner(x,r.depth);
            edge(a,b,i==0||i==spaces?cyan:0xc3eaf5bb);
            if(i<last){
                edge(a,corner(x+span,-r.depth),cyan);
                edge(b,corner(x+span,r.depth),cyan);
            }
        }
    }
    void painted(const Reading& s){
        budget=230;
        const Stripe* drawn[32]{};
        int used=0;
        auto drawBay=[&](int i){
            const auto& b=paintBays[i];
            auto tip=[](const Stripe& t,float sign){
                return Vector3{t.x+sign*t.dx,t.y+sign*t.dy,t.z+.06f};
            };
            bool selected=i==s.paint.matched;
            unsigned color=selected?0x54f9a6ff:0x35e3ffff;
            for(auto t:{&b.left,&b.right}){
                bool duplicate=false;
                for(int j=0;j<used;++j)
                    if(drawn[j]->x==t->x&&drawn[j]->y==t->y){duplicate=true;break;}
                if(duplicate||used>=32)continue;
                drawn[used++]=t;
                edge(tip(*t,-1),tip(*t,1),color);
            }
            if(selected)for(float sign:{-1.f,1.f})edge(tip(b.left,sign),tip(b.right,sign),color);
        };
        int nearest=s.paint.closest;
        drawBay(nearest);
        for(int link=paintIndex.first(s.x,s.y);link>=0&&budget>0;link=paintIndex.links[link]){
            int i=link/4;
            if(i==nearest)continue;
            const auto& b=paintBays[i];
            float dx=(b.left.x+b.right.x)*.5f-s.x,dy=(b.left.y+b.right.y)*.5f-s.y;
            if(dx*dx+dy*dy<196&&std::fabs(b.left.z-s.z)<1.5f)drawBay(i);
        }
    }
    void draw(const Reading& s,bool ready){
        if(count<9||s.mask<0||s.speed>3.f||!nativeExists(0x3374F13934AF2850ull))return;
        budget=230;
        bool woods=s.paint.closest<0&&std::fabs(s.x+5821.f)<15&&std::fabs(s.y-3580.f)<22&&std::fabs(s.z-86.f)<4;
        if(woods){
            using namespace woodland;
            auto point=[](float x,float y){return Vector3{x,y,ground(x,y)+.08f};};
            unsigned color=contains(s.x,s.y,s.z)?0x54f9a6ff:0x35e3ffff;
            for(float x:{west,east}){
                edge(point(x,south),point(x,3582.f),color);
                edge(point(x,3582.f),point(x,north),color);
            }
            for(float y:{south,north})edge(point(west,y),point(east,y),color);
        }else if(s.paint.closest>=0)painted(s);else row(s);
        Pixel footprint[9]{};
        for(int i=0;i<count+wideCount;i++){
            bool hit=i<9?(s.mask&(1<<i)):i<21?((i<15?s.nearMask:s.farMask)&(1<<((i-9)%6))):(wideHits&(1<<(i-21)));
            auto p=project(i<21?probes[i]:wide[i-21]);
            if(i<9)footprint[i]=p;
            dot(p,0x081019ed,.010f);
            auto kind=i<groundProbe.count?groundProbe.samples[i].kind:surface::Unknown;
            auto color=hit?0xff544aff:kind==surface::Natural?0xffa132ff:
                kind==surface::Walk?0xc697ffff:i<9&&ready?0x54f9a6ff:0xb7c2ceff;
            dot(p,color,.0065f);
        }
        for(int i:{0,2,6,8})dot(footprint[i],0xffffffff,.0028f);
        drawRect(.704f,.417f,.292f,.078f,0x101924ef);
        drawText(woods?"WOODLAND  /  estimated":s.paint.closest>=0?(paintBays[s.paint.closest].parallel?"PAINT  /  parallel":"PAINT  /  angled"):"ROW  /  estimated dividers",.716f,.420f,.014f,0x35e3ffff,0);
        if(woods)drawText(woodland::contains(s.x,s.y,s.z)?"Inside":"Outside",.89f,.420f,.014f,0x35e3ffff,0);
        else if(s.paint.closest>=0)drawText("Matched",.89f,.420f,.014f,0x54f9a6ff,0);
        else drawText("End zone",.89f,.420f,.014f,0xffb342ff,0);
        drawText("Parked",.716f,.444f,.014f,0x54f9a6ff,0);
        drawText("Road",.764f,.444f,.014f,0xff544aff,0);
        drawText("Grass / dirt",.805f,.444f,.014f,0xffa132ff,0);
        drawText("Walk / curb",.87f,.444f,.014f,0xc697ffff,0);
        drawText("Other",.946f,.444f,.014f,0xb7c2ceff,0);
        char msg[64];
        if(woods)strcpy_s(msg,"Turnout");
        else if(s.paint.closest>=0)sprintf_s(msg,"Bay %d   %.1fm",s.paint.closest+1,s.paint.distance);
        else if(s.parking.row>=0&&s.parking.distance<=10.f)sprintf_s(msg,"Row %d   +%.2f m",s.parking.row,s.parking.distance);
        else strcpy_s(msg,"No nearby row");
        drawText(msg,.716f,.468f,.014f,0xffffffff,0);
    }
};
inline ParkingGuide guide;
