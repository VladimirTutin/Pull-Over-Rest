#pragma once
// Local diagnostic only. Keep recent state changes in memory until speech changes.
struct SpeechTrace {
    struct Change { ULONGLONG at; unsigned flags; };
    Change history[12]{};
    unsigned index=0,count=0,flags=0,last=0;
    ULONGLONG next=0,start=0,previous=0;
    Ped actor{};
    bool enabled=false,hasId=false;
    SpeechTrace(){
        wchar_t path[MAX_PATH]{};
        if(!GetModuleFileNameW(self,path,MAX_PATH)||wcslen(path)>=MAX_PATH-1)return;
        auto file=wcsrchr(path,L'\\');
        if(!file||MAX_PATH-(file+1-path)<26||wcscpy_s(file+1,MAX_PATH-(file+1-path),L"PullOverRest.speech.trace"))return;
        if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return;
        hasId=nativeExists(0x897996699400483Dull);
        enabled=nativeExists(0xA05C61368D6F8DCAull)&&nativeExists(0x66F840526F8D374Bull)
            &&nativeExists(0x338F7B0B33655E72ull)&&nativeExists(0xEE263907AB4E780Eull)
            &&nativeExists(0x95D3C0006CD3D2F6ull)&&nativeExists(0x6A8DA5B50C5DE432ull);
        if(!enabled){logLine("Pull Over & Rest speech trace unavailable");return;}
        logLine(hasId?"Pull Over & Rest speech trace on":"Pull Over & Rest speech trace on without last ID");
        logLine("Pull Over & Rest speech bits hex 1 any 2 ambient 4 scripted 8 conversation 10 ambientDisabled 20 prompt 40 pressed 80 holding 100 menu 200 sequence 400 locked 800 quiet");
    }
    void tick(ULONGLONG now,const Sample& s,State state,const Sequence& seq){
        if(now<next)return;
        next=now+25;
        Ped p=PLAYER::PLAYER_PED_ID();
        if(!p.valid()){
            if(actor.valid()&&(flags&7))logLine("Pull Over & Rest speech observation ended (player unavailable)");
            actor={};return;
        }
        const unsigned id=hasId?AUDIO::_GET_LAST_PLAYED_SPEECH_FOR_PED(p):0;
        unsigned f=(AUDIO::IS_ANY_SPEECH_PLAYING(p)?1u:0u)
            |(AUDIO::IS_AMBIENT_SPEECH_PLAYING(p)?2u:0u)
            |(AUDIO::IS_SCRIPTED_SPEECH_PLAYING(p)?4u:0u)
            |(AUDIO::_IS_PED_IN_ANY_CONVERSATION(p,TRUE)?8u:0u)
            |(AUDIO::IS_AMBIENT_SPEECH_DISABLED(p)?16u:0u)
            |(restPrompt.enabled?32u:0u)|(PAD::IS_CONTROL_PRESSED(0,restPrompt.control)?64u:0u)
            |(menu.holding?128u:0u)|(menu.open?256u:0u)|(seq.active?512u:0u)
            |(inputLocked.load()?1024u:0u)|(seq.quiet.driver.valid()?2048u:0u);
        const bool fresh=!(actor==p);
        if(fresh){actor=p;count=index=0;flags=0;last=id;previous=now;}
        const bool was=(flags&7)!=0,playing=(f&7)!=0;
        if(!was&&playing)start=now;
        if(fresh||flags!=f){
            history[index]={now,f};
            index=(index+1)%12;
            if(count<12)++count;
        }
        if(fresh||id!=last||((f^flags)&31)){
            const char* event=fresh?"baseline":was&&!playing?"end":!was&&playing?"start":id!=last?"id":"state";
            char msg[512];
            const char* context=!s.valid?"unknown":!s.seated?"foot":!s.driver?"passenger":s.stopped?"stopped":"driving";
            int n=sprintf_s(msg,"Pull Over & Rest speech %s last=%08X->%08X observedMs=%llu gapMs=%llu context=%s parking=%d flags=%03X history(msAgo:hex)",
                event,last,id,(was||playing)?now-start:0ull,now-previous,context,int(state),f);
            for(unsigned i=0;i<count;++i){
                auto h=history[(index+11-i)%12];
                if(now-h.at>5000)break;
                n+=sprintf_s(msg+n,sizeof(msg)-n," %llu:%03X",now-h.at,h.flags);
            }
            logLine(msg);
        }
        previous=now;flags=f;last=id;
    }
};
