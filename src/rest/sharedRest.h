#pragma once
// Track only the other protagonist, and only in the original passenger seat.
struct SharedRest {
    Entity partner{},car{};
    unsigned id=0,lastCheck=0;
    int seat=-1;
    rest::Snapshot original{};
    bool present=false,written=false;
    bool aboard()const{
        return present&&ENTITY::DOES_ENTITY_EXIST(partner)&&!ENTITY::IS_ENTITY_DEAD(partner)&&
            VEHICLE::GET_PED_IN_VEHICLE_SEAT(car,seat)==partner&&
            PED::GET_VEHICLE_PED_IS_USING(partner,FALSE)==car;
    }
    void start(const Sample& s){
        *this={};
        if(!s.driver||!s.status.valid)return;
        for(auto n:{0xC2AFEF69CD5E1C47ull,0xE14D40F7F7B2B95Dull,0xEA19D1F9563AA0E3ull,
            0xD1F0E9882BD42914ull,0x18AFB44582A4E077ull})if(!nativeExists(n))return;
        id=s.character==rest::Jason?rest::Lucia:rest::Jason;
        car={s.a,s.b};
        int seats=VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car);
        if(seats<1||seats>16)return;
        for(int i=0;i<seats;++i){
            Entity p=VEHICLE::GET_PED_IN_VEHICLE_SEAT(car,i);
            if(!p.valid()||p==PLAYER::PLAYER_PED_ID()||!ENTITY::DOES_ENTITY_EXIST(p))continue;
            auto pc=PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX(p);
            if(!pc.valid()||unsigned(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(pc))!=id)continue;
            seat=i;partner=p;present=true;lastCheck=s.time;
            if(!aboard()){present=false;return;}
            original=rest::find(id,s.epoch);
            if(original.owner==s.status.owner||original.slot==s.status.slot)original={};
            logLine(original.valid?"Pull Over & Rest partner seated / sleep record verified":
                                   "Pull Over & Rest partner seated / sleep record unavailable");
            return;
        }
    }
    void track(unsigned time){
        if(!present||time-lastCheck<200)return;
        lastCheck=time;
        if(!aboard()){present=false;logLine("Pull Over & Rest partner left seat / solo recovery");}
    }
    void recover(const Sample& s){
        if(!present)return;
        if(!aboard()){present=false;return;}
        auto pc=PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX(partner);
        if(!pc.valid()||unsigned(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(pc))!=id){
            present=false;logLine("Pull Over & Rest partner changed / solo recovery");return;
        }
        if(!original.valid)return;
        auto live=rest::inspect(original.owner,id,s.epoch);
        if(live.valid&&live.slot==original.slot&&live.slot!=s.status.slot&&live.owner!=s.status.owner&&
           live.slept==original.slept&&live.ate==original.ate)written=rest::update(live,true);
        logLine(written?"Pull Over & Rest passenger sleep timestamp written":"Pull Over & Rest passenger update skipped / record changed or stale");
    }
    void verify(int now,int wake)const{
        if(!written)return;
        auto live=rest::inspect(original.owner,id,now);
        logLine(live.valid&&live.slot==original.slot&&live.slept==wake&&!live.tired&&live.ate==original.ate?
            "Pull Over & Rest passenger rest verified / meal unchanged":"Pull Over & Rest passenger rest unverified");
    }
};
