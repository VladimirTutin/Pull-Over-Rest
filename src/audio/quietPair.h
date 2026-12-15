#pragma once
// Real shared rests only. Keep the original entity handles even if a seat changes.
struct QuietPair {
    Entity driver{},passenger{};
    unsigned sampled=0;
    bool conversation=false;
    static bool supported(){
        return nativeExists(0x1CEEAF1D4D21C514ull)&&nativeExists(0xEE263907AB4E780Eull)&&
               nativeExists(0xA05C61368D6F8DCAull)&&nativeExists(0xD1F0E9882BD42914ull);
    }
    static bool speaking(Entity actor){
        return AUDIO::_IS_PED_IN_ANY_CONVERSATION(actor,TRUE)||AUDIO::IS_ANY_SPEECH_PLAYING(actor);
    }
    static void key(char (&name)[64]){
        sprintf_s(name,"CarRestSpeech_%lu",GetCurrentProcessId());
    }
    void release(){
        if(!driver.valid())return;
        for(Entity actor:{driver,passenger})
            if(ENTITY::DOES_ENTITY_EXIST(actor))AUDIO::SET_IS_SCRIPTED_SPEECH_DISABLED(actor,FALSE);
        char name[64];key(name);SetEnvironmentVariableA(name,nullptr);
        driver=passenger={};
        logLine("Pull Over & Rest paired speech released");
    }
    static void recover(){
        char name[64],data[100]{};key(name);
        DWORD size=GetEnvironmentVariableA(name,data,sizeof(data));
        if(!size||size>=sizeof(data)||!supported())return;
        QuietPair q;
        if(sscanf_s(data,"%llx %llx %llx %llx",&q.driver.a,&q.driver.b,&q.passenger.a,&q.passenger.b)==4&&
            q.driver.valid()&&q.passenger.valid())q.release();
    }
    bool begin(const SharedRest& pair,unsigned now){
        *this={};
        if(!pair.present)return true;
        if(!supported()){logLine("Pull Over & Rest paired speech control unavailable");return false;}
        Entity player=PLAYER::PLAYER_PED_ID();
        if(!player.valid()||speaking(player)||speaking(pair.partner)){
            logLine("Pull Over & Rest shared rest blocked / dialogue already active");return false;
        }
        // ViceHook cannot call natives inside DLL detach. Restore at next script start on Insert.
        char name[64],data[100];key(name);
        sprintf_s(data,"%llx %llx %llx %llx",player.a,player.b,pair.partner.a,pair.partner.b);
        if(!SetEnvironmentVariableA(name,data))return false;
        driver=player;passenger=pair.partner;sampled=now;
        AUDIO::SET_IS_SCRIPTED_SPEECH_DISABLED(driver,TRUE);
        AUDIO::SET_IS_SCRIPTED_SPEECH_DISABLED(passenger,TRUE);
        logLine("Pull Over & Rest paired scripted speech disabled requested");
        return true;
    }
    void observe(unsigned now,bool force=false){
        if(!driver.valid()||conversation||(!force&&now-sampled<200))return;
        sampled=now;
        for(Entity actor:{driver,passenger}){
            if(ENTITY::DOES_ENTITY_EXIST(actor)&&speaking(actor)){
                conversation=true;logLine("Pull Over & Rest native dialogue detected during shared rest");break;
            }
        }
    }
};
