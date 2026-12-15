#include "version.h"
#define NOMINMAX
#include "natives.h"
#include <mmsystem.h>
#include "parking/parking.h"
#include "parking/turnouts.h"
#include "parking/bikeModels.h"
#include "rest/options.h"
#include "rest/rest.h"
#include <cstdio>
#include <cwchar>
#include <algorithm>
#include <atomic>
#include "audio/localVoice.h"
#include "parking/parkingData.h"

namespace {
HMODULE self;
Turnouts turnouts;
bool turnoutReady=false,toggleTurnout=false;
int mark=0;
bool ageRequest=false,previewRequest=false;
bool plainF9=false,shiftF9=false,lapseRequest=false;
ULONGLONG pressedAt=0;
bool shiftDown=false,ctrlDown=false,request=false;
#include "rest/hours.h"
namespace cleanup {inline bool hourText(int id,int index,bool install);inline int state(int id);inline void remember(int slot,int id);}
#include "ui/prompt.h"
#include "rest/durations.h"
#include "rest/cleanup.h"
#include "ui/menu.h"
#include "ui/itemMenu.h"
#include "controls/restControls.h"
static std::atomic_bool inputLocked{false},developerShortcuts{false};
void key(DWORD vk,WORD,BYTE,BOOL,BOOL,BOOL held,BOOL up){
    if(vk==VK_SHIFT||vk==VK_LSHIFT||vk==VK_RSHIFT){shiftDown=!up;return;}
    if(vk==VK_CONTROL||vk==VK_LCONTROL||vk==VK_RCONTROL){ctrlDown=!up;return;}
    if(inputLocked.load())return;
    if(vk=='K'&&ctrlDown&&shiftDown){
        if(!up&&!held&&!menu.open)toggleTurnout=true;
        return;
    }
    if(menu.input(vk,held!=0,up!=0))return;
    if(vk!=VK_F9||!developerShortcuts.load())return;
    if(up){
        if(shiftF9){
            shiftF9=false;
            if(GetTickCount64()-pressedAt>=1500){lapseRequest=true;logLine("Pull Over & Rest +1h time lapse requested");}
            else {mark=1;logLine("Pull Over & Rest Shift+F9 received");}
        }else if(plainF9){
            plainF9=false;
            if(GetTickCount64()-pressedAt>=800){previewRequest=true;logLine("Pull Over & Rest F9 preview");}
            else {mark=2;logLine("Pull Over & Rest F9 received");}
        }
        return;
    }
    if(held)return;
    plainF9=shiftF9=false;
    if(ctrlDown&&shiftDown){ageRequest=true;logLine("Pull Over & Rest fatigue test key");}
    else if(ctrlDown){request=true;logLine("Pull Over & Rest Ctrl+F9 received");}
    else if(shiftDown){pressedAt=GetTickCount64();shiftF9=true;}
    else {pressedAt=GetTickCount64();plainF9=true;}
}
#include "parking/groundProbe.h"
#include "diagnostics/parkingGuide.h"
#include "parking/wideStreet.h"
struct Sample:Reading {
    float fx=0,fy=0;
    int parkedMatches=-1,nearby=-1,lineType=-1;
    float lineDistance=-1,lineOffset=-1;
    float angleDeg=-1;
    int inner=-1,outer=-1;float curb=-1;
    rest::Snapshot status{}; unsigned character=0; int epoch=0;
    int year=0,month=0,day=0,hour=0,minute=0,hp=0,maxHp=0; bool valid=false;
    uint64_t model=0;
    bool measured=false;
    float stamina=NAN,capacity=NAN,focus=NAN,recharge=NAN,drain=NAN;
};
Sample readSample(bool full){
    Sample s;
    guide.count=guide.wideCount=0;
    Ped p=PLAYER::PLAYER_PED_ID();
    if(!p.valid())return s;
    Vehicle v{};
    if(PED::IS_PED_IN_ANY_VEHICLE(p,FALSE,FALSE,FALSE))v=PED::GET_VEHICLE_PED_IS_USING(p,FALSE);
    if(v.valid()){
        s.seated=true;s.a=v.a;s.b=v.b;
        s.driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,-1)==p;
        s.speed=ENTITY::GET_ENTITY_SPEED(v);
        s.stopped=VEHICLE::IS_VEHICLE_STOPPED(v)!=0;
    }
    // Minimal polling while travelling. Manual markers, rest and diagnostics always get full samples.
    if(!full&&(!s.seated||!s.driver||!s.stopped||s.speed>.15f)){
        s.valid=true;return s;
    }
    if(nativeExists(0x92E8F3C3EA28A89Full))s.maxHp=ENTITY::GET_ENTITY_MAX_HEALTH(p,FALSE);
    s.valid=true; s.hp=ENTITY::GET_ENTITY_HEALTH(p); s.time=MISC::GET_GAME_TIMER();
    if(nativeExists(0x76C5574A88A5E358ull))s.stamina=PED::_GET_PED_STAMINA(p);
    if(nativeExists(0x49EC11AA34BD501Dull))s.capacity=PED::_GET_PED_MAX_STAMINA(p);
    if(nativeExists(0x09CB540F1897814Dull))s.recharge=PED::_GET_STAMINA_RECHARGE_MULTIPLIER(p);
    if(nativeExists(0xA65F76A47DA0922Aull))s.drain=PED::_GET_STAMINA_DEPLETION_MULTIPLIER(p);
    if(nativeExists(0xCB46515410D66217ull)&&nativeExists(0xA062B76B21937A68ull)&&PLAYER::IS_SPECIAL_ABILITY_ENABLED(p,0))
        s.focus=PLAYER::VI_GET_PLAYER_SPECIAL_ABILITY_AMOUNT(p,0);
    s.year=CLOCK::GET_CLOCK_YEAR();s.month=CLOCK::GET_CLOCK_MONTH();
    s.day=CLOCK::GET_CLOCK_DAY_OF_MONTH();
    s.hour=CLOCK::GET_CLOCK_HOURS();
    s.minute=CLOCK::GET_CLOCK_MINUTES();
    if(nativeExists(0xC2AFEF69CD5E1C47ull)&&nativeExists(0xE14D40F7F7B2B95Dull)&&nativeExists(0x9D4A0F7F49EFE541ull)){
        auto pc=PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX(p);
        if(pc.valid())s.character=unsigned(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(pc));
        if(!s.character&&nativeExists(0xCFF4391AEED220A9ull)&&nativeExists(0x9351E011CE38F58Eull)){
            for(unsigned id:{rest::Jason,rest::Lucia}){
                auto story=PERSCHAR::VI_GET_PERSISTENT_CHARACTER(id);
                if(story.valid()&&PERSCHAR::_GET_PERSCHAR_PED_INDEX(story)==p)s.character=id;
            }
        }
        s.epoch=rest::epoch(s.year,s.month,s.day,s.hour,s.minute,CLOCK::GET_CLOCK_SECONDS());
        s.status=rest::find(s.character,s.epoch);
    }
    Vector3 pos=ENTITY::GET_ENTITY_COORDS(v.valid()?v:p,FALSE);
    s.x=pos.x;s.y=pos.y;s.z=pos.z;
    if(!v.valid()){
        if(menu.diagnostics)s.paint=findPaint(s.x,s.y,s.z,0,0);
        return s;
    }
    s.wheels=VEHICLE::IS_VEHICLE_ON_ALL_WHEELS(v)!=0;
    s.water=ENTITY::IS_ENTITY_IN_WATER(v)!=0;
    s.light=VEHICLE::IS_VEHICLE_STOPPED_AT_TRAFFIC_LIGHTS(v)!=0;
    s.wanted=PLAYER::GET_PLAYER_WANTED_LEVEL(p);
    s.model=vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,v);
    s.excludedRide=bikeModels::blocked(s.model)||
        (nativeExists(0x94C74948338D2A83ull)&&PED::IS_PED_ON_ANY_BIKE(p));
    if(s.excludedRide)return s;
    static uint64_t cached=0;
    static Vector3 lo,hi;
    static bool measured=false;
    if(s.model!=cached||!cached){
        cached=s.model;
        alignas(16) float mn[8]{},mx[8]{};
        if(cached && nativeExists(0x2FAB58182347222Aull))
            vh::invoke<void>(0x2FAB58182347222Aull,cached,(Any)mn,(Any)mx);
        measured=mn[0]<0&&mn[0]>-4&&mx[0]>0&&mx[0]<4&&mx[0]-mn[0]>.5f&&
            mn[1]<0&&mn[1]>-12&&mx[1]>0&&mx[1]<12&&mx[1]-mn[1]>1&&mn[2]<0&&mn[2]>-4;
        lo=measured?Vector3{mn[0],mn[1],mn[2]}:Vector3{-1,-2.3f,-.7f};
        hi=measured?Vector3{mx[0],mx[1],mx[2]}:Vector3{1,2.3f,1};
    }
    s.measured=measured;
    s.parking=locate(s.x,s.y,s.z);
    float front=0;Vector3 nose{},tail{};
    for(int i=0;i<9;i++){
        float x=lo.x+(hi.x-lo.x)*(i%3)*.5f;
        float y=hi.y-(hi.y-lo.y)*(i/3)*.5f;
        auto q=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,{x,y,lo.z+.12f});
        float dx=q.x-pos.x,dy=q.y-pos.y,dz=q.z-pos.z;
        if(!std::isfinite(dx+dy+dz)||dx*dx+dy*dy+dz*dz>225){s.mask=-1;break;}
        guide.probes[guide.count++]=q;
        if(i==1){front=q.z;nose=q;}
        if(i==7)tail=q;
        if(i==7)s.grade=std::fabs(front-q.z)/(hi.y-lo.y);
        if(PATHFIND::IS_POINT_ON_ROAD(q,v))s.mask|=1<<i;
    }
    if(s.stopped&&s.driver&&s.mask==0&&s.parking.area!=Mapped){
        s.nearMask=s.farMask=0;
        for(int j=0;j<12;j++){
            float gap=j<6?.85f:1.85f;
            float x=j%6<3?lo.x-gap:hi.x+gap;
            float y=hi.y-(hi.y-lo.y)*(.15f+.35f*(j%3));
            auto q=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,{x,y,lo.z+.12f});
            if(!std::isfinite(q.x+q.y+q.z)||std::hypot(q.x-pos.x,q.y-pos.y)>15.f){
                s.nearMask=s.farMask=-1;break;
            }
            guide.probes[guide.count++]=q;
            if(PATHFIND::IS_POINT_ON_ROAD(q,v))(j<6?s.nearMask:s.farMask)|=1<<(j%6);
        }
    }
    s.fx=nose.x-tail.x;s.fy=nose.y-tail.y;
    if(s.mask>=0&&s.speed<=3.f)matchPaint(s,s.fx,s.fy);
    if(s.parking.row>=0&&s.mask==0){
        float a=parkingAngle(rows[s.parking.row],nose.x-tail.x,nose.y-tail.y);
        if(a>=0)s.angleDeg=a*57.29578f;
    }
    if(s.parking.area==Unmapped&&s.parking.row>=0&&s.mask==0&&s.nearMask==0&&s.farMask==0&&
       endSpace(rows[s.parking.row],s.x,s.y,s.z,nose.x-tail.x,nose.y-tail.y))
        s.parking.area=InferredEnd;
    if(s.parking.area==Unmapped&&s.parking.distance>=5.f&&needsStreetCheck(s.nearMask,s.farMask)&&
       !s.wanted&&!s.light&&s.wheels&&!s.water&&s.grade<=.085f&&s.speed<=.15f){
        static WideStreet wider;
        s.wideStreet=wider.test(s,v,pos,lo,hi);
        if(menu.diagnostics){
            guide.wideCount=wider.pointCount;guide.wideHits=wider.hits;
            std::copy_n(wider.points,wider.pointCount,guide.wide);
        }
        s.inner=wider.inner;s.outer=wider.outer;s.curb=wider.step;
    }
    groundProbe.update(s,guide.probes,guide.count,guide.wide,guide.wideCount,menu.diagnostics);
    return s;
}
bool record(const Sample& s,State state,unsigned elapsed,const char* label){
    wchar_t path[MAX_PATH]{};
    if(GetModuleFileNameW(self,path,MAX_PATH)>=MAX_PATH)return false;
    if(wcslen(path)>MAX_PATH-19)return false;
    auto part=wcsrchr(path,L'\\');
    if(!part||wcscpy_s(part+1,MAX_PATH-(part+1-path),L"PullOverRest.csv"))return false;
    FILE* f=nullptr;
    if(_wfopen_s(&f,path,L"ab"))return false;
    fseek(f,0,SEEK_END);
    if(ftell(f)==0)fprintf(f,"local_time,label,result,game_ms,day,hour,minute,x,y,z,model,measured,speed,driver,stopped,wheels,water,wanted,light,road_mask,clear_ms,health,area,row,edge_m,slope,max_health,near_mask,far_mask,side_lane,stamina,max_stamina,focus,recharge,drain,rest_level,year,month,nutrition,character,epoch,last_sleep,last_meal\n");
    SYSTEMTIME t;GetLocalTime(&t);
    int n=fprintf(f,"%04d-%02d-%02d %02d:%02d:%02d,%s,%s,%u,%d,%d,%d,%.3f,%.3f,%.3f,%016llX,%d,%.3f,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%.3f,%.4f,%d,%d,%d,%d,%.5g,%.5g,%.5g,%.5g,%.5g,%s,%d,%d,%s,%08X,%d,%d,%d\n",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,label,names[state],s.time,s.day,s.hour,s.minute,
        s.x,s.y,s.z,s.model,s.measured,s.speed,s.driver,s.stopped,s.wheels,s.water,s.wanted,s.light,s.mask,elapsed,s.hp,int(s.parking.area),s.parking.row,s.parking.distance,s.grade,s.maxHp,s.nearMask,s.farMask,int(s.wideStreet||besideLane(s.nearMask,s.farMask)),s.stamina,s.capacity,s.focus,s.recharge,s.drain,
        !s.status.valid?"unknown":s.status.tired?"tired":"rested",s.year,s.month,
        !s.status.valid?"unknown":s.status.hungry?"hungry":"fed",s.character,s.epoch,s.status.slept,s.status.ate);
    return fclose(f)==0&&n>0;
}
bool eligible(State state,const Sample& s){
    return !s.excludedRide&&(state==Candidate||state==PaintReady||state==ParkedLine||state==EndBay||state==LocalBay||state==Parallel)&&s.hp>0&&s.valid&&s.day>0&&
           s.hour>=0&&s.hour<24&&s.minute>=0&&s.minute<60;
}
#include "diagnostics/surfaceInspector.h"
#include "diagnostics/liveParking.h"
#include "rest/sequence.h"
#include "audio/speechTrace.h"
#include "parking/parkedLine.h"
void panel(const Sample& s,State state,unsigned elapsed){
    const float x=.704f,y=.145f;
    auto line=[&](int i,const char* text,unsigned color=0xe0eaf4ff){
        drawText(text,x+.012f,y+.009f+.025f*i,.015f,color,0);
    };
    drawRect(x,y,.292f,.243f,0x101924ef);
    char b[160];
    sprintf_s(b,POR_VERSION "  %s  /  %s",parkingData::mode(),names[state]);
    line(0,b,(state==Candidate||state==PaintReady||state==ParkedLine||state==EndBay||state==LocalBay)?0x6de5beff:0xffce83ff);
    sprintf_s(b,"%.2f m/s    Stop %d    Wheels %d    Light %d",s.speed,s.stopped,s.wheels,s.light);
    line(1,b);
    char m[10]=".........";
    for(int i=0;i<9;i++)if(s.mask&(1<<i))m[i]='X';
    sprintf_s(b,"Road   %.3s / %.3s / %.3s    %s",m,m+3,m+6,s.measured?"model":"estimate");
    line(2,b);
    sprintf_s(b,"Clear %.1f / %.1fs    Wanted %d    Water %d",std::min(elapsed,Detector::settleMs)/1000.,Detector::settleMs/1000.,s.wanted,s.water);
    line(3,b);
    if(s.paint.closest>=0&&paintBays[s.paint.closest].parallel){
        const auto& bay=paintBays[s.paint.closest];
        float dx=(bay.left.x+bay.right.x)*.5f-s.x,dy=(bay.left.y+bay.right.y)*.5f-s.y;
        float lateral=(dx*s.fy-dy*s.fx)/std::fmax(.1f,std::hypot(s.fx,s.fy));
        if(s.paint.matched>=0)sprintf_s(b,"Parallel bay %d    Aligned",s.paint.matched+1);
        else sprintf_s(b,"Parallel bay %d    Center %.1fm %s",s.paint.closest+1,std::fabs(lateral),lateral<0?"left":"right");
    }
    else if(s.parkedMatches==1)sprintf_s(b,"1 aligned   %.1fm   Offset %.2fm   Type %d",s.lineDistance,s.lineOffset,s.lineType);
    else if(s.parkedMatches>=0)sprintf_s(b,"Aligned parked cars %d    Nearby %d",s.parkedMatches,s.nearby);
    else if(s.inner>=0)sprintf_s(b,"Wide lane %d / %d    Step %.2fm",s.inner,s.outer,s.curb);
    else if(s.nearMask>=0)sprintf_s(b,"Lane beside car %s    Slope %.1f%%",besideLane(s.nearMask,s.farMask)?"yes":"no",s.grade*100);
    else if(s.parking.row<0)sprintf_s(b,"No nearby row    Slope %.1f%%",s.grade*100);
    else sprintf_s(b,"Row edge %.1fm    Slope %.1f%%",s.parking.distance,s.grade*100);
    line(4,b);
    sprintf_s(b,"%02d:%02d   HP %d/%d   Focus %.1f",s.hour,s.minute,s.hp,s.maxHp,s.focus);
    line(5,b);
    sprintf_s(b,"Stamina %.1f / %.1f    Regen %.2f",s.stamina,s.capacity,s.recharge);
    line(6,b);
    sprintf_s(b,"%s    %s",!s.status.valid?"Sleep unknown":s.status.tired?"Tired":"Well rested",
        !s.status.valid?"Nutrition unknown":s.status.hungry?"Hungry":"Fed");
    line(7,b);
    if(developerShortcuts.load())line(8,s.excludedRide?"Rest unavailable":eligible(state,s)&&s.status.valid&&s.status.tired?"Ctrl+F9    Rest for 1 hour":"Hold F9 1s   Preview",0x91caffff);
}
void run(){
    LineScan parked;
    WAIT(0);
    const uint64_t ids[]={0x86154E53D2BB1703ull,0x73B5B7451EC9235Dull,
        0x158C3F087DC97878ull,0x6471F11FF69D8A77ull,0x582C0998B0981713ull,0x3ABB7F5A20D02869ull,0x3D4E6E6637D30DF7ull,
        0x47DC2440B1E9DDCEull,0xE2DA35F466854298ull,0xE5D157829F6B52FEull,0x6C660BB25792A0F9ull,
        0x8F49AC9944BF22DDull,0x5ACC207E04945AEFull,0x8CECADBE873CCEE5ull,0xD69AB11FF2A2EE6Aull,
        0x53BB98DC221A3EDAull,0xA6F8F9EADD35F464ull,0xF6740262543ACD06ull,0x6DEF2C9A2589560Cull,
        0x4F1ED7B7E7660CD7ull,0x03AC94F6EDA40B54ull};
    for(auto id:ids)while(!nativeExists(id)){
        char msg[96];sprintf_s(msg,"Pull Over & Rest waiting for native %016llX",id);
        logLine(msg);
        WAIT(1000);
    }
    localVoice::start();
    auto mode=parkingData::start(self);
    char parkingReport[120];
    sprintf_s(parkingReport,"Pull Over & Rest parking %s | %zu rows | %zu supplemental bays",mode,rows.size(),paintBays.size());
    logLine(parkingReport);
    liveParking.open();
    QuietPair::recover();
    cleanup::recover();
    wchar_t zonePath[MAX_PATH]{};
    if(GetModuleFileNameW(self,zonePath,MAX_PATH)<MAX_PATH){
        auto slash=wcsrchr(zonePath,L'\\');
        if(slash&&slash-zonePath<MAX_PATH-32){
            wcscpy_s(slash+1,MAX_PATH-(slash+1-zonePath),L"PullOverRest.dev");
            const DWORD attrs=GetFileAttributesW(zonePath);
            developerShortcuts.store(attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY));
            wcscpy_s(slash+1,MAX_PATH-(slash+1-zonePath),L"PullOverRestTurnouts.txt");
            turnoutReady=turnouts.load(zonePath);
        }
    }
    if(!turnoutReady)logLine("Pull Over & Rest turnout file unavailable");
    logLine("Pull Over & Rest " POR_VERSION " loaded. Hold A, E or K for Rest. Ctrl+K diagnostics.");
    if(developerShortcuts.load())logLine("Pull Over & Rest developer shortcuts enabled. Hold Shift+F9 2s for +1h timelapse. Hold F9 for 1 second and release to preview aerial and voices. Ctrl+Shift+F9 twice for +48h fatigue test. Ctrl+F9 for one-hour rest when tired. Shift+F9 good, F9 bad. F9 on foot saves a sleep marker.");
    else logLine("Pull Over & Rest developer shortcuts disabled.");
    Sample s; Detector d; State state=Foot;
    ULONGLONG next=0,autoAt=0;
    const char* notice=nullptr;
    ULONGLONG cooldown=0,followup=0;
    Sample before;int expected=0,wokeAt=0;bool menuRest=false;
    bool pending=false,agePending=false;
    ULONGLONG ageArm=0,ageFollow=0,ageLock=0;
    Sample ageBefore;Sequence seq;bool scanned=false;
    bool reportedAudio=false;
    SpeechTrace speech;
    for(;;){
        WAIT(0);
        if(!reportedAudio && localVoice::status!=-1){
            int ready=localVoice::status.load();
            char report[96];
            if(ready<0)logLine("Pull Over & Rest dialogue archive unavailable");
            else {sprintf_s(report,"Pull Over & Rest dialogue from story000.rpf %d/16 ready",ready);logLine(report);}
            reportedAudio=true;
        }

        auto now=GetTickCount64();
        if(speech.enabled)speech.tick(now,s,state,seq);
        int choice=0;
        if(menu.holding&&now-menu.since>=800){menu.open=true;menu.holding=0;}
        if(menu.open&&durations.active){
            int pressed=durations.poll();
            if(pressed==5)menu.close();
            else if(pressed>=0){menu.choice=pressed;menu.confirm=true;}
        }
        if(!menu.open||menu.confirm)durations.clear();
        bool chosen=menu.open&&menu.confirm;
        const int displayed=chosen&&menu.choice>=3?s.epoch+nap::seconds(menu.choice,s.epoch%86400):0;
        if(chosen){choice=menu.choice;request=true;menu.close();}
        if(seq.active){request=ageRequest=previewRequest=lapseRequest=false;}
        bool sampled=false;
        unsigned frame=seq.active?MISC::GET_GAME_TIMER():0;
        if((seq.active&&seq.descending&&frame-seq.returnAt>=Sequence::blend)||now>=next||(seq.active&&frame-s.time>=250)||toggleTurnout||mark||request||ageRequest||previewRequest||lapseRequest||
           (seq.active&&seq.cam>=0&&!seq.preview&&!seq.advanced&&frame-seq.cut>=Sequence::blend)){
            sampled=true;next=now+250;
            Sample prev=s;
            const bool verbose=menu.diagnostics;
            const bool full=verbose||seq.active||menu.open||mark||toggleTurnout||request||ageRequest||
                previewRequest||lapseRequest||pending||followup||agePending||ageFollow;
            s=readSample(full);
            if(verbose&&(seq.active||(s.valid&&!s.seated)))seq.cue.observe(seq.active);
            // Observe clock changes only. A jump can also be a load or a manual clock edit.
            if(verbose && prev.epoch && prev.valid && s.valid && !prev.seated && !s.seated){
                int delta=(s.hour-prev.hour)*60+s.minute-prev.minute;
                if(s.day!=prev.day)delta+=1440;
                if(delta>=15||delta<0){
                    record(prev,Foot,0,"clock-before");
                    record(s,Foot,0,"clock-after");
                }
            }
            if(verbose&&s.valid&&(!prev.valid||s.status.valid!=prev.status.valid||s.character!=prev.character||
                s.status.tired!=prev.status.tired||s.status.hungry!=prev.status.hungry))record(s,Foot,0,"status");
            State old=state;
            Match original=s.parking;
            turnouts.apply(s);parked.apply(s,seq);
            state=d.update(s);
            if(toggleTurnout){
                toggleTurnout=false;
                if(turnoutReady&&!seq.active&&!menu.open&&!request&&!previewRequest&&!lapseRequest&&s.valid&&s.hp>0){
                    logLine(turnouts.toggle(s,state));
                    s.parking=original;turnouts.apply(s);parked.apply(s,seq);state=d.update(s);
                }
            }
            if(mark|| (verbose&&s.seated && (state!=old||now>=autoAt))){
                const char* label=!mark?"auto":!s.seated?"sleep-marker":mark==1?"good":"bad";
                if(mark&&s.inner>=0){
                    char msg[110];sprintf_s(msg,"Pull Over & Rest wide lane inner=%d outer=%d step=%.3f accepted=%d",s.inner,s.outer,s.curb,s.wideStreet);logLine(msg);
                }
                bool ok=s.valid&&record(s,state,d.elapsed,label);
                if(mark||!ok){
                    notice=!ok?"Sample unavailable / log failed":!s.seated?("Sleep marker saved"):mark==1?"Marked good":"Marked bad";
                    logLine(notice);
                }
                autoAt=now+3000;mark=0;
            }
            if(pending&&s.valid&&s.status.valid){
                pending=false;
                record(s,state,d.elapsed,"rest-after");
            }
            if(followup&&now>=followup){
                followup=0;pending=false;
                seq.shared.verify(s.epoch,wokeAt);
                bool same=s.status.valid&&s.character==before.character&&s.seated&&s.a==before.a&&s.b==before.b;
                bool ok=same&&!s.status.tired&&s.status.slept==wokeAt&&s.status.ate==before.status.ate&&
                        wokeAt-before.epoch>=expected-10&&wokeAt-before.epoch<expected+900;
                notice=ok?"Rest verified / meal timer unchanged":"Rest unverified - see log";
                logLine(notice);
                record(s,state,d.elapsed,"rest-followup");
            }
            if(ageFollow&&now>=ageFollow&&s.valid){
                record(s,state,d.elapsed,"fatigue-followup");ageFollow=0;
            }
            if(agePending&&s.valid){
                agePending=false;
                int delta=(s.hour-ageBefore.hour)*60+s.minute-ageBefore.minute;
                bool verified=s.year==ageBefore.year&&s.month==ageBefore.month&&
                    s.day==ageBefore.day+2&&delta>=-1&&delta<=1;
                record(s,state,d.elapsed,"fatigue-after");
                notice=verified?"Clock +48h verified / check status":"Check date: +48h unverified";
                logLine(notice);
            }
            if(ageRequest){
                ageRequest=false;request=false;
                if(!s.valid||s.hp<=0||s.day<1||s.day>31||s.wanted|| (s.seated&&(s.excludedRide||!s.driver||!s.stopped||s.speed>.15f))){
                    ageArm=0;notice="Stop safely or stand on foot";
                }else if(now<ageLock||now<cooldown)notice="Clock test on cooldown";
                else if(!nativeExists(0x88FE2CC95483DAE3ull))notice="Clock advance unavailable";
                else if(!ageArm||now>=ageArm){
                    ageArm=now+5000;notice="Repeat Ctrl+Shift+F9 for +48h";
                }else{
                    ageArm=0;
                    if(!record(s,state,d.elapsed,"fatigue-before"))notice="Log failed / clock unchanged";
                    else{
                        ageBefore=s;agePending=true;ageLock=now+60000;cooldown=now+15000;ageFollow=now+5000;
                        CLOCK::ADD_TO_CLOCK_TIME(48,0,0);
                        notice="Checking date...";
                    }
                }
                logLine(notice);
            }
            if(request||previewRequest||lapseRequest){
                bool lapse=lapseRequest;
                bool preview=previewRequest||lapse;previewRequest=lapseRequest=false;
                ageArm=0;
                request=false;
                
                if(s.excludedRide)notice="Unsupported vehicle";
                else if(!eligible(state,s))notice="Park and wait 1 second";
                else if(displayed&&displayed-s.epoch<60)notice="Wake time too close / choose again";
                else if(now<cooldown||followup)notice="Wait before another test";
                else if(s.character!=rest::Jason&&s.character!=rest::Lucia)notice="Character unavailable";
                else if(!preview&&!s.status.valid)notice="Timers unavailable / no change";
                else if(!preview&&!chosen&&!s.status.tired)notice="Already well rested";
                else if((!preview||lapse)&&(!nativeExists(0x88FE2CC95483DAE3ull)||!nativeExists(0x9D4A0F7F49EFE541ull)))notice="Clock unavailable";
                else if(!nativeExists(0xF863094301664992ull))notice="Input lock unavailable";
                else if(!Sequence::available())notice="Gameplay camera unavailable";
                else {
                    menuRest=chosen&&!preview;durations.clear();restPrompt.clear();menu.close();menu.ready=false;
                    inputLocked.store(true);
                    plainF9=shiftF9=false;mark=0;
                    logLine("Pull Over & Rest gameplay input locked");
                    if(seq.begin(s,preview,lapse,now,menuRest?choice:0)){
                        frame=s.time;
                        notice=lapse?"Time lapse +1 hour":preview?"Preview / no time change":"Rest starting";
                    }else{
                        inputLocked.store(false);
                        notice="Shared rest unavailable / no change";
                    }
                }
                logLine(notice);
                if(!seq.active&&s.valid)record(s,state,d.elapsed,"rest-blocked");
            }
        }
        if(seq.active){
            // Per-frame disables expire even if the script is unloaded.
            for(unsigned action:restControls::actions)PAD::DISABLE_CONTROL_ACTION(0,action,TRUE);
            auto event=seq.tick(s,state,frame,now);
            if(event==Sequence::Commit){
                if(!record(s,state,d.elapsed,"rest-before"))event=Sequence::Cancel;
                else {
                    seq.advanced=true;before=s;expected=seq.duration;cooldown=now+15000;
                    logLine("Pull Over & Rest aerial clock started / sleep deferred");
                }
            }
            if(event==Sequence::Cancel||event==Sequence::Finish){
                bool done=event==Sequence::Finish;
                if(done&&seq.advanced){
                    const auto& old=before.status;
                    const auto& live=s.status;
                    bool same=live.valid&&live.owner==old.owner&&live.slot==old.slot&&
                        live.slept==old.slept&&live.ate==old.ate&&s.character==before.character;
                    int passed=s.epoch-before.epoch;
                    done=same&&passed>=expected-10&&passed<expected+900&&
                         record(s,state,d.elapsed,"rest-wake")&&rest::update(live,menuRest);
                    if(done){
                        seq.shared.recover(s);
                        wokeAt=s.epoch;pending=true;followup=now+5000;
                        logLine("Pull Over & Rest sleep applied after camera return");
                    }else logLine("Pull Over & Rest wake validation failed / sleep unchanged");
                }
                seq.end(done);
                inputLocked.store(false);
                logLine("Pull Over & Rest gameplay input restored");
                if(seq.lapse){
                    if(s.valid)record(s,state,d.elapsed,"lapse-after");
                    int delta=(1440+s.hour*60+s.minute-seq.initialMinute)%1440;
                    bool verified=s.valid&&delta>=59&&delta<=66;
                    notice=done?(verified?"Time lapse verified / +1 hour":"Time lapse unverified / see log"):
                        seq.applied?"Stopped / check clock":"Cancelled / no change";
                }else notice=done?(seq.preview?"Preview complete":"Checking timers..."):
                    seq.advanced?"Rest interrupted / check clock":"Cancelled / no change";
                logLine(notice);
                if(done||seq.advanced)cooldown=now+5500;
            }else{
                // Carry suppression across the menu-to-flight handoff. The
                // game recreates held-item prompts and expires input blocks.
                if(sampled)liveParking.publish(s,state,d.elapsed,menu.diagnostics,false,true,false);
                itemMenu.tick();
                continue;
            }
        }
        menu.ready=eligible(state,s)&&s.status.valid&&now>=cooldown&&!followup&&Sequence::available();
        if(!s.seated||!s.stopped)scanned=false;
        if(menu.diagnostics&&menu.ready&&!scanned){scanned=true;Refresh::parked(s);}
        if(!menu.ready)menu.close();
        if(restPrompt.tick(menu.ready&&!menu.open)){menu.open=true;menu.holding=0;}
        if(menu.open)durations.start();else durations.clear();
        if(durations.failed){menu.close();durations.clear();}
        if(menu.open&&durations.active)itemMenu.tick();else itemMenu.restore(cleanup::image);
        bool inspecting=menu.diagnostics&&s.valid&&!s.seated&&!menu.open;
        inspector.tick(now,inspecting);
        if(inspecting){
            if(s.paint.closest>=0&&nativeExists(0x3374F13934AF2850ull))guide.painted(s);
            inspector.draw();
        }
        if(sampled)liveParking.publish(s,state,d.elapsed,menu.diagnostics,menu.ready,false,menu.open);
        if(menu.diagnostics&&s.seated&&!menu.open){guide.draw(s,eligible(state,s));panel(s,state,d.elapsed);}

    }
}
}
BOOL APIENTRY DllMain(HMODULE module,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){
        self=module;scriptRegister(module,run);keyboardHandlerRegister(key);
    }else if(reason==DLL_PROCESS_DETACH){
        itemMenu.restore(cleanup::image);
        flightHud.restore();
        liveParking.close();
        keyboardHandlerUnregister(key);scriptUnregister(module);
    }
    return TRUE;
}





