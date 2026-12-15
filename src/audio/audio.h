#include "stereo.h"
namespace restAudio {
using Ptr=unsigned char*;
template<class T> T load(Ptr p,size_t offset){T t;memcpy(&t,p+offset,sizeof t);return t;}
inline Stereo stereo(bool submit){
    Ptr image=reinterpret_cast<Ptr>(GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll"));
    if(!image||getGameVersion()!=0x6af783d4||!nativeExists(0x0045375EEF69681Dull))return Stereo::Unavailable;
    if(!AUDIO::DOES_PLAYER_VEH_HAVE_RADIO())return Stereo::Off;
    __try {
        if(memcmp(image+0x4fd45c0,"\x48\x83\xec\x28\x48\x85\xc9\x74\x3e\x8b\x89\x9c",12)||
           memcmp(image+0x14e4890,"\xc5\xf8\x28\x0d\x98\x73\xc7\x04\xc5\xf8\x57\xc0",12)||
           memcmp(image+0x14e4fc0,"\x41\x57\x41\x56\x41\x55\x41\x54\x56\x57\x55\x53",12)||
           memcmp(image+0x36a796a,"\x48\xb8\x02\x00\x00\x00\x02\x00\x00\x00",10))return Stereo::Unavailable;
        auto m=load<Ptr>(image,0xab5cdf8);
        if(!m)return Stereo::Unavailable;
        auto vehicle=load<Ptr>(m,0xf90);
        if(!vehicle||vehicle!=load<Ptr>(image,0xab760c8))return Stereo::Unavailable;
        if(!(m[0xfff]&1))return Stereo::Off;
        auto radio=reinterpret_cast<Ptr(*)(Ptr)>(image+0x4fd45c0)(vehicle);
        if(!radio||load<Ptr>(radio,0)!=image+0x61d94a0)return Stereo::Unavailable;
        auto action=decide(radio[0x3d7],submit);
        if(action!=Stereo::Requested)return action;
        RadioRequest cmd{};
        reinterpret_cast<RadioRequest*(*)(RadioRequest*)>(image+0x14e4890)(&cmd);
        cmd.off();
        reinterpret_cast<void(*)(Ptr,RadioRequest*)>(image+0x14e4fc0)(radio,&cmd);
        return Stereo::Requested;
    }__except(EXCEPTION_EXECUTE_HANDLER){return Stereo::Unavailable;}
}
// Bed script 0x81ef0b..0x81ef76 and its matching cleanup at 0x85a8f3.
struct Cue {
    int handle=-1;
    int phrase=-1;
    // Use only the retained phrase at 08d17348:73974b. Skip the Enter one-shot.
    // The runtime adapters copy fields from +8. The play vector at +0x20
    // must be 16-byte aligned. Both parameter blocks are consumed synchronously.
    struct alignas(16) Params {
        unsigned char pad[16]{};
        unsigned char fields[80]{};
        Any ref() const {return reinterpret_cast<Any>(fields)-8;}
    };
    static int playPhrase(unsigned set,unsigned key){
        int group=AUDIO::_0x75974C32670BA685(int(set),FALSE);
        if(group<0||group>=40)return -1;
        Params acquire{},playback{};
        acquire.fields[0x10]=0;
        acquire.fields[0x14]=1;
        playback.fields[0x3c]=2;
        int sound=AUDIO::_0xEA8BDD2E7DA931BA(group,int(key),acquire.ref());
        if(sound<0||sound>=100)return -1;
        AUDIO::_0x8EC3AB43B3C128B2(sound,playback.ref());
        return sound;
    }
    void bedSounds(){
        for(auto id:{0x75974C32670BA685ull,0xEA8BDD2E7DA931BAull,0x8EC3AB43B3C128B2ull,0x39C7B1995522E6E6ull})
            if(!nativeExists(id)){logLine("Pull Over & Rest soundset native unavailable");return;}
        if(getGameVersion()!=0x6af783d4){logLine("Pull Over & Rest unknown audio layout");return;}

        phrase=playPhrase(0x460e049d,0x0900866e);
        char msg[96];sprintf_s(msg,"Pull Over & Rest bed phrase requested handle=%d",phrase);logLine(msg);
    }
    unsigned nextSample=0;
    // Read only the game's 16 audio slots. Never log addresses or modify a bed session.
    void observe(bool car){
        static unsigned previous[16]{};
        static int last=-1;
        static auto image=reinterpret_cast<Ptr>(GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll"));
        if(!image||getGameVersion()!=0x6af783d4)return;
        unsigned char slots[16][128]{};
        SIZE_T got=0;
        if(!ReadProcessMemory(GetCurrentProcess(),image+0xaa52808,slots,sizeof slots,&got)||got!=sizeof slots)return;
        for(int i=0;i<16;i++){
            auto slot=slots[i];
            auto id=load<unsigned>(slot,0x10);
            if(!load<Ptr>(slot,0x18))id=0;
            bool bound=load<Ptr>(slot,0x28)!=nullptr;
            unsigned state=id?(id^(bound?0x80000000u:0u)):0;
            if(previous[i]==state)continue;
            previous[i]=state;
            char msg[128];sprintf_s(msg,"Pull Over & Rest %s cue slot=%d id=%08x sound=%d",car?"car":"on foot",i,id,int(bound));logLine(msg);
        }
        static unsigned bedMask=0;
        unsigned char sounds[100][160]{};
        if(ReadProcessMemory(GetCurrentProcess(),image+0xaa4e820,sounds,sizeof sounds,&got)&&got==sizeof sounds){
            unsigned mask=0;
            for(auto &row:sounds){
                unsigned key=load<unsigned>(row,16);
                if(key==0xb18082d7)mask|=1;
                if(key==0x0900866e)mask|=2;
            }
            if(mask!=bedMask){
                char msg[100];sprintf_s(msg,"Pull Over & Rest %s bed sound slots intro=%d phrase=%d",car?"car":"on foot",int(mask&1),int(mask>>1));
                logLine(msg);bedMask=mask;
            }
        }
        if(nativeExists(0xB01105C17BA003C5ull)){
            int current=AUDIO::AUDIO_IS_MUSIC_PLAYING()!=0;
            if(current!=last){last=current;sample(car?"car":"on foot");}
        }
    }
    void sample(const char* phase){
        if(!nativeExists(0xB01105C17BA003C5ull))return;
        int playing=AUDIO::AUDIO_IS_MUSIC_PLAYING()!=0;
        int playtime=nativeExists(0x3BEBAF84185F2DC2ull)?AUDIO::GET_MUSIC_PLAYTIME():-1;
        char msg[100];sprintf_s(msg,"Pull Over & Rest music %s playing=%d playtime=%d",phase,playing,playtime);
        logLine(msg);
    }
    void poll(unsigned age){
        if(age>=nextSample){sample("during");nextSample=age+2000;}
    }
    void start(){
        sample("before");nextSample=1000;
        bedSounds();
        for(auto id:{0x4B41572D497CC750ull,0x89D2DB8B713E6164ull,0x313C58355FADCAEAull,0x536AF9217F976D97ull})
            if(!nativeExists(id)){logLine("Pull Over & Rest sleep cue unavailable");return;}
        int group=AUDIO::_0x4B41572D497CC750(0x1141a368);
        if(group<0||group>=4){logLine("Pull Over & Rest sleep cue group unavailable");return;}
        int clip=AUDIO::_0x89D2DB8B713E6164(group,0x7d62031e);
        if(clip<0||clip>=16){logLine("Pull Over & Rest sleep cue unavailable");return;}
        handle=clip;
        AUDIO::_0x313C58355FADCAEA(handle);
        logLine("Pull Over & Rest timelapse_sleep requested");
    }
    void stop(){
        if(phrase>=0){
            AUDIO::_0x39C7B1995522E6E6(phrase,0);phrase=-1;
            logLine("Pull Over & Rest bed sound released");
        }
        if(handle<0)return;
        AUDIO::_0x536AF9217F976D97(handle);handle=-1;
        logLine("Pull Over & Rest timelapse_sleep stopped");
    }
};
}
