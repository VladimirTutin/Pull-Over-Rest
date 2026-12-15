#include "../version.h"
#pragma once
// One asynchronous camera ray at a time, only for on-foot diagnostics.
struct SurfaceInspector {
    int pending=0,side=0,same=0,known=0;
    Vector3 center{},compared{};
    bool discard=false;
    uint64_t centerModel=0;
    bool haveHit=false,ground=false;
    char comparison[96]="";
    void reset(){
        side=same=known=0;centerModel=0;haveHit=ground=false;
        point[0]=comparison[0]=0;
    }
    void compare(Entity me){
        Vector3 a=center;
        if(side<=2)a.x+=side==1?.35f:-.35f;
        else a.y+=side==3?.35f:-.35f;
        Vector3 b=a;a.z+=.3f;b.z-=.3f;
        pending=SHAPETEST::START_SHAPE_TEST_LOS_PROBE(a,b,-1,me,7);
        if(!pending){side=0;strcpy_s(comparison,"Nearby query unavailable");}
    }
    ULONGLONG next=0,started=0;
    char label[96]="Scanning",point[96]="";
    void tick(ULONGLONG now,bool enabled){
        if(!enabled){
            discard=pending!=0;reset();next=0;strcpy_s(label,"Scanning");
            if(!pending)return;
        }
        if(pending){
            alignas(16) uint64_t hit[2]{};
            alignas(16) Vector3 pos{},normal{};
            alignas(16) Entity target{};
            auto status=SHAPETEST::GET_SHAPE_TEST_RESULT(pending,Any(hit),Any(&pos),Any(&normal),Any(&target),FALSE);
            if(status==1&&now-started<500)return;
            pending=0;
            if(discard){discard=false;return;}
            if(side>0&&side<=4){
                if(status==2&&(hit[0]&255)&&std::fabs(pos.z-center.z)<=.15f&&
                   target.valid()&&ENTITY::DOES_ENTITY_EXIST(target)){
                    auto model=vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,target);
                    if(model){++known;if(model==centerModel)++same;}
                }
                if(side==4)sprintf_s(comparison,"35 cm   %d same   %d differ   %d unknown",same,known-same,4-known);
                ++side;
                if(side<=4&&status==2){
                    Entity me=PLAYER::PLAYER_PED_ID();
                    if(me.valid()){started=now;compare(me);return;}
                }
                side=0;
            }else{
                point[0]=0;
                if(!enabled||status!=2||!(hit[0]&255)||!std::isfinite(pos.x+pos.y+pos.z)){
                    reset();strcpy_s(label,"No surface hit");
                }else{
                    float dx=pos.x-center.x,dy=pos.y-center.y,dz=pos.z-center.z;
                    bool stable=haveHit&&dx*dx+dy*dy+dz*dz<.0004f;
                    center=pos;haveHit=true;ground=normal.z>.8f;
                    sprintf_s(point,"XYZ   %.2f   %.2f   %.2f",pos.x,pos.y,pos.z);
                    if(target.valid()&&ENTITY::DOES_ENTITY_EXIST(target)){
                        auto model=vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,target);
                        float x=pos.x-compared.x,y=pos.y-compared.y,z=pos.z-compared.z;
                        if(!ground||!stable||model!=centerModel||x*x+y*y+z*z>.0004f)comparison[0]=0;
                        centerModel=model;
                        sprintf_s(label,"Model   %016llX",model);
                        if(model&&ground&&stable&&!comparison[0]){
                            Entity me=PLAYER::PLAYER_PED_ID();
                            if(me.valid()){
                                compared=center;side=1;same=known=0;started=now;next=now+125;
                                compare(me);return;
                            }
                        }
                    }else{
                        centerModel=0;comparison[0]=0;
                        strcpy_s(label,"World surface   /   No object ID");
                    }
                }
            }
        }
        if(!enabled||now<next)return;
        next=now+125;
        for(auto id:{0x13D4BE90ACAD1FDAull,0x7A22D9359FD97A42ull,0xC22B06F181160A27ull,
                     0xAEF704E212175383ull,0x3374F13934AF2850ull,0xD1F0E9882BD42914ull,0x6DEF2C9A2589560Cull}){
            if(!nativeExists(id)){strcpy_s(label,"Surface query unavailable");reset();next=now+2000;return;}
        }
        Entity me=PLAYER::PLAYER_PED_ID();
        Vector3 from=CAM::GET_FINAL_RENDERED_CAM_COORD(),rot=CAM::GET_FINAL_RENDERED_CAM_ROT(2);
        if(!me.valid()||!std::isfinite(from.x+from.y+from.z+rot.x+rot.z)){
            strcpy_s(label,"Camera unavailable");reset();return;
        }
        constexpr float radians=.01745329252f;
        float yaw=rot.z*radians,pitch=rot.x*radians,flat=50.f*std::cos(pitch);
        Vector3 to{from.x-flat*std::sin(yaw),from.y+flat*std::cos(yaw),from.z+50.f*std::sin(pitch)};
        pending=SHAPETEST::START_SHAPE_TEST_LOS_PROBE(from,to,-1,me,7);
        started=now;
        if(!pending){strcpy_s(label,"Surface query unavailable");reset();}
    }
    void draw()const{
        drawRect(.499f,.498f,.002f,.004f,0x35e3ffff);
        if(haveHit){
            auto p=ParkingGuide::project(center);
            if(p.visible){
                for(float sign:{-1.f,1.f}){
                    drawRect(p.x+sign*.0035f-.00045f,p.y-.003f,.0009f,.006f,0xffbd42ff);
                    drawRect(p.x-.0015f,p.y+sign*.007f-.0008f,.003f,.0016f,0xffbd42ff);
                }
            }
        }
        drawRect(.704f,.145f,.292f,.136f,0x101924ef);
        drawText("PULL OVER & REST " POR_VERSION "   /   Surface",.716f,.152f,.015f,0x35e3ffff,0);
        drawText(label,.716f,.178f,.015f,0xe0eaf4ff,0);
        if(point[0])drawText(point,.716f,.204f,.014f,0xe0eaf4ff,0);
        drawText("Cyan center    /    Gold collision hit",.716f,.230f,.014f,0xffbd42ff,0);
        if(comparison[0])drawText(comparison,.716f,.256f,.014f,0xe0eaf4ff,0);
    }
};
inline SurfaceInspector inspector;
