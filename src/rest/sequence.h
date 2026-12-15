#include "../audio/audio.h"
#include "refresh.h"
#include "sharedRest.h"
#include "../audio/quietPair.h"
#include "../audio/restLines.h"
#include "../ui/flightHud.h"
#pragma comment(lib,"winmm.lib")
struct Sequence {
    Refresh refresh{};
    SharedRest shared{};
    QuietPair quiet{};
    restAudio::Cue cue;
    restAudio::Stereo radio{};
    Sample anchor{};
    bool active=false,preview=false,advanced=false,verified=false;
    static constexpr unsigned blend=3500;
    int duration=3600,wakeEpoch=0;
    unsigned orbit=0,progress=0,previous=0,checkpoint=0,lastWrite=0;
    int origin=0,applied=0;
    static int clockSeconds(){
        int h=CLOCK::GET_CLOCK_HOURS(),m=CLOCK::GET_CLOCK_MINUTES(),sec=CLOCK::GET_CLOCK_SECONDS();
        return h>=0&&h<24&&m>=0&&m<60&&sec>=0&&sec<60?(h*60+m)*60+sec:-1;
    }
    unsigned checkedAt=0,minuteMs=1000;
    int checkedEpoch=0;
    int initialMinute=0;
    unsigned start=0,cut=0,returnAt=0;
    bool turning=false;
    unsigned turnStart=0,sweep=0;
    bool descending=false,lapse=false;
    int cam=-1;
    Vector3 pos{};
    RestLines lines{};
    unsigned voiceLead=0;
    ULONGLONG deadline=0;
    static bool available(){
        for(auto id:{0x15B993B9A8320786ull,0x2802AEBAB1981F49ull,0x3AC92C60BBEA0759ull,
            0xB7CB1BED799F158Eull,0xE3C5BF3D6B74C6CBull,0x1B6BD1B0CCD7EE98ull,
            0x9EC7FF3778D6A435ull,0x611B6219061182BEull,0x77262BD6D89991A6ull,
            0x13D4BE90ACAD1FDAull})if(!nativeExists(id))return false;
        return CAM::IS_GAMEPLAY_CAM_RENDERING()!=0;
    }
    void say(bool wake){
        const int who=anchor.character==rest::Lucia;
        const wchar_t* file=lines.pick(who!=0,wake,shared.present,wake?CLOCK::GET_CLOCK_HOURS():anchor.hour,
                                      unsigned(GetTickCount64())^unsigned(anchor.epoch));
        if(!wake)voiceLead=who||!wcscmp(file,L"PairNapSleep")?5000u:3200u;
        bool ok=localVoice::play(file);
        char msg[96];sprintf_s(msg,"Pull Over & Rest voice %ls %s",file,ok?"queued":"unavailable");logLine(msg);
    }
    bool begin(const Sample& s,bool test,bool clockTest,ULONGLONG now,int choice=0){
        shared={};
        if(!test)shared.start(s);
        if(!quiet.begin(shared,s.time))return false;
        checkedAt=s.time;checkedEpoch=s.epoch;
        int speed=nativeExists(0x9AFE13AD1B3472EDull)?CLOCK::GET_MILLISECONDS_PER_GAME_MINUTE():0;
        minuteMs=speed>0?unsigned(std::clamp(speed,100,1000)):1000u;
        anchor=s;preview=test;active=true;advanced=verified=false;
        lapse=clockTest;descending=false;progress=checkpoint=0;applied=0;
        // Linger during the typical dawn and dusk windows. Never change the global tick rate.
        duration=nap::seconds(choice,s.epoch%86400);
        wakeEpoch=choice>=3?s.epoch+duration:0;
        orbit=nap::arc(duration,s.hour);
        char plan[120];sprintf_s(plan,"Pull Over & Rest choice=%d planned=%ds overhead=%ums",choice,duration,orbit);logLine(plan);
        turning=false;sweep=0;refresh={};
        deadline=now+orbit+27000;start=s.time;
        radio=restAudio::stereo(true);
        logLine(radio==restAudio::Stereo::Requested?"Pull Over & Rest stereo off requested":
                radio==restAudio::Stereo::Off?"Pull Over & Rest stereo already off":"Pull Over & Rest stereo unavailable");
        say(false);
        return true;
    }
    static float ease(float t){return t*t*(3.f-2.f*t);}
    // Move past the parking spot while lifting the view to the skyline.
    // Interpolate the angle rather than a distant target to avoid a snap.
    void pose(float t,float back=0.f){
        float u=ease(t),v=ease(back);
        float x=-48.f+72.f*u+24.f*v;
        float y=-76.f+94.f*(u-v);
        pos={anchor.x+x,anchor.y+y,anchor.z+100.f+10.f*u-10.f*v};
        float pitch=.68f-.42f*(u-v);
        float yaw=.43f-.43f*u-.43f*v;
        float reach=120.f*std::cos(pitch);
        CAM::SET_CAM_COORD(cam,pos,FALSE);
        CAM::POINT_CAM_AT_COORD(cam,Vector3{pos.x+reach*std::sin(yaw),
            pos.y+reach*std::cos(yaw),pos.z-120.f*std::sin(pitch)});
    }
    bool turnBack(unsigned time){
        unsigned dt=std::min(time-previous,250u);
        previous=time;
        if(time-turnStart<250)return false;
        sweep=std::min(3750u,sweep+dt);
        pose(1.f,sweep/3750.f);
        return sweep==3750;
    }
    bool owns(){
        if(CAM::IS_CAM_RENDERING(cam))return true;
        auto p=CAM::GET_FINAL_RENDERED_CAM_COORD();
        float x=p.x-pos.x,y=p.y-pos.y,z=p.z-pos.z;
        return x*x+y*y+z*z<16.f;
    }
    void end(bool wake){
        cue.stop();
        if(cam>=0){
            bool ours=!descending&&owns();
            if(ours)CAM::RENDER_SCRIPT_CAMS(FALSE,FALSE,0,TRUE,FALSE,0);
            CAM::SET_CAM_ACTIVE(cam,FALSE);CAM::DESTROY_CAM(cam,FALSE);cam=-1;
        }
        flightHud.finish();
        active=false;
        quiet.observe(0,true);
        quiet.release();
        if(wake){cue.sample("after");if(!quiet.conversation)say(true);}
    }
    enum Event {Playing,Commit,Cancel,Finish};
    Event tick(const Sample& s,State state,unsigned time,ULONGLONG now){
        if(now>deadline){logLine("Pull Over & Rest sequence timed out");return Cancel;}
        if(!eligible(state,s)||s.a!=anchor.a||s.b!=anchor.b||s.character!=anchor.character){
            logLine("Pull Over & Rest parking, vehicle or character changed");return Cancel;
        }
        shared.track(time);
        quiet.observe(time);
        if(!shared.present)quiet.release();
        if(!preview&&!advanced){
            if(!s.status.valid||s.status.tired!=anchor.status.tired||s.status.owner!=anchor.status.owner||
               s.status.slept!=anchor.status.slept||s.status.ate!=anchor.status.ate){
                logLine("Pull Over & Rest sleep or meal record changed");return Cancel;
            }
            // Check discontinuities between observations, independent of the voice and climb length.
            const int64_t delta=int64_t(s.epoch)-checkedEpoch;
            const int64_t allowance=15+int64_t(s.time-checkedAt)*60/minuteMs;
            if(delta<0||delta>allowance){
                logLine("Pull Over & Rest unexpected clock jump before rest");return Cancel;
            }
            checkedAt=s.time;checkedEpoch=s.epoch;
        }
        if(cam<0){
            if(!CAM::IS_GAMEPLAY_CAM_RENDERING())return Cancel;
            if(time-start<voiceLead)return Playing;
            auto power=restAudio::stereo(false);
            if(power==restAudio::Stereo::On||(radio==restAudio::Stereo::Requested&&power!=restAudio::Stereo::Off)){
                logLine("Pull Over & Rest stereo off unconfirmed / cancelled");return Cancel;
            }
            if(power==restAudio::Stereo::Off)logLine("Pull Over & Rest stereo off confirmed");
            if(!preview)refresh.remember(s);
            cam=CAM::CREATE_CAMERA(0x019286A9,FALSE);
            if(cam<0)return Cancel;
            cut=time;pose(0);CAM::SET_CAM_FOV(cam,52.f);
            CAM::SET_CAM_ACTIVE(cam,TRUE);
            flightHud.start();
            cue.start();
            CAM::RENDER_SCRIPT_CAMS(TRUE,TRUE,blend,TRUE,FALSE,0);
            logLine("Pull Over & Rest aerial started");return Playing;
        }
        // Keep the scripted camera alive until gameplay has finished blending back.
        if(descending){
            if(time-returnAt<blend+150)return Playing;
            if(!CAM::IS_GAMEPLAY_CAM_RENDERING()||(!preview&&!s.status.valid))
                return time-returnAt<blend+2500?Playing:Cancel;
            return Finish;
        }
        unsigned elapsed=time-cut;
        cue.poll(elapsed);
        if(elapsed<blend)return Playing;
        elapsed-=blend;
        if(!owns()){
            if(verified||elapsed>750){logLine("Pull Over & Rest lost aerial camera");return Cancel;}
            return Playing;
        }
        if(turning){
            if(!preview&&advanced&&time-turnStart>=250&&refresh.wait(s,time)){previous=time;return Playing;}
            if(!turnBack(time))return Playing;
            cue.stop();
            CAM::RENDER_SCRIPT_CAMS(FALSE,TRUE,blend,TRUE,FALSE,0);
            descending=true;returnAt=time;
            logLine("Pull Over & Rest returning to gameplay");return Playing;
        }
        if(!verified){
            previous=time;
            if(lapse||!preview){
                origin=clockSeconds();
                if(origin<0)return Cancel;
                if(wakeEpoch){
                    duration=wakeEpoch-s.epoch;
                    if(duration<60||duration>86400){logLine("Pull Over & Rest wake time too close");return Cancel;}
                }
                initialMinute=origin/60;lastWrite=time;
                if(lapse&&!record(s,state,0,"lapse-before"))return Cancel;
            }
            verified=true;
            if(!preview)return Commit;
        }
        // Cap a stalled frame so a hitch cannot spend the entire hour in one update.
        progress=std::min(orbit,progress+std::min(time-previous,250u));
        previous=time;
        pose(progress/float(orbit));
        if(lapse||advanced){
            int current=clockSeconds();
            if(current<0)return Cancel;
            int observed=(86400+current-origin)%86400;
            if(duration>=82800){
                int stamp=rest::epoch(CLOCK::GET_CLOCK_YEAR(),CLOCK::GET_CLOCK_MONTH(),CLOCK::GET_CLOCK_DAY_OF_MONTH(),current/3600,current/60%60,current%60);
                observed=stamp-(wakeEpoch-duration);
            }
            if(observed<0||observed>duration+120)return Cancel;
            if(observed*4>=int(checkpoint+1)*duration&&checkpoint<3){
                ++checkpoint;
                record(s,state,0,lapse?"lapse-progress":"rest-progress");
            }
            // The engine can drop clock changes during slow frames. Pace toward
            // measured time rather than counting requests as successful.
            int target=int(uint64_t(progress)*duration/orbit);
            int delta=std::min(std::max(120,int(350LL*duration/orbit)),target-observed);
            if(delta>0&&time-lastWrite>=50){
                CLOCK::ADD_TO_CLOCK_TIME(delta/3600,delta/60%60,delta%60);
                applied=target;lastWrite=time;
            }
            if(wakeEpoch&&observed>=duration-2)progress=orbit;
            if(progress>=orbit&&observed<duration-2){
                if(elapsed>orbit+3500)return Cancel;
                return Playing;
            }
        }
        if(progress>=orbit){
            pose(1.f);
            turning=true;turnStart=previous=time;
            logLine("Pull Over & Rest skyline reached");
        }
        return Playing;
    }
};

