// Read-only comparison of nearby entities, not a census or a schedule test.
// Probe around the parked car rather than around the moving aerial camera.
struct WorldProbe {
    struct Group {
        Entity ids[8]{};
        int size=0;
        void add(Entity e,Entity exclude){
            if(!e.valid()||e==exclude||size>=8)return;
            for(int i=0;i<size;i++)if(ids[i]==e)return;
            ids[size++]=e;
        }
        int overlap(const Group& now)const{
            int count=0;
            for(int i=0;i<size;i++)for(int j=0;j<now.size;j++)
                if(ids[i]==now.ids[j])++count;
            return count;
        }
    } people,cars;
    unsigned steps=0,large=0,peak=0;
    bool enabled=false;
    void clockStep(unsigned seconds){
        ++steps;if(seconds>=300)++large;
        if(seconds>peak)peak=seconds;
    }
    void sample(const Sample& s,const char* phase){
        if(!enabled)return;
        Entity player=PLAYER::PLAYER_PED_ID(),car{s.a,s.b};
        if(!player.valid()||!s.seated)return;
        Group p{},v{};
        static constexpr float offsets[]={-16,0,16};
        for(float dx:offsets)for(float dy:offsets){
            if(!dx&&!dy)continue;
            Vector3 loc{s.x+dx,s.y+dy,s.z};
            alignas(16) Ped ped{};
            if(PED::GET_CLOSEST_PED(loc,15.f,TRUE,TRUE,Any(&ped),FALSE,FALSE,FALSE,FALSE))p.add(ped,player);
            v.add(VEHICLE::GET_CLOSEST_VEHICLE(loc,15.f,0,70),car);
        }
        if(!strcmp(phase,"before")){people=p;cars=v;}
        char line[240];
        sprintf_s(line,"Pull Over & Rest world %s day=%d %02d:%02d sampledPeds=%d samePeds=%d sampledCars=%d sameCars=%d clockRequests=%u ge300s=%u maxSec=%u",
            phase,s.day,s.hour,s.minute,p.size,people.overlap(p),v.size,cars.overlap(v),steps,large,peak);
        logLine(line);
    }
    void start(const Sample& s){
        *this={};
        enabled=getGameVersion()==0x6af783d4&&nativeExists(0x58807E9B3CC54789ull)&&nativeExists(0xC9BAE7E4AD0BA2FCull);
        if(enabled)sample(s,"before");
        else logLine("Pull Over & Rest world queries unavailable");
    }
};
