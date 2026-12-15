#pragma once
struct Refresh {
    // Compare opaque references only. The engine's nearby lists are short samples.
    struct List {
        Entity refs[64]{};
        int count=-1;
        void capture(bool people, Entity player, Entity car){
            alignas(16) uint64_t out[8]{};
            if(people) PED::GET_PED_NEARBY_PEDS(player,Any(out),-1);
            else PED::GET_PED_NEARBY_VEHICLES(player,Any(out));
            auto ptr=out[0];
            uint64_t size=0;
            if(ptr<65536||ptr>0x7fffffff0000ull||
                !ReadProcessMemory(GetCurrentProcess(),(void*)(ptr+16),&size,8,nullptr)||size>512)return;
            Entity raw[32]{};
            size=std::min<uint64_t>(size,32);
            if(size&&!ReadProcessMemory(GetCurrentProcess(),(void*)(ptr+40),raw,size*16,nullptr))return;
            count=0;
            for(unsigned i=0;i<size;i++){
                Entity e=raw[i];
                if(e.valid()&&e!=player&&e!=car&&std::find(refs,refs+count,e)==refs+count)refs[count++]=e;
            }
        }
        int overlap(const List& earlier)const{
            if(count<0||earlier.count<0)return -1;
            int same=0;
            for(int i=0;i<count;++i)
                if(std::find(earlier.refs,earlier.refs+earlier.count,refs[i])!=earlier.refs+earlier.count)++same;
            return same;
        }
    } oldPeople,oldCars,remembered,parkedCars;
    int streamedOut=0;
    // The player list can fill up with vehicles on the floor below.
    // Probe straight down across the row to avoid pillars between bays.
    static void bays(List& cars,Entity mine,const Sample& s,const char* phase){
        if((s.parking.area!=Mapped&&s.paint.matched<0)||!nativeExists(0x5CE1AA79C886F927ull)||
           !nativeExists(0xAEF704E212175383ull)||!nativeExists(0x4F1ED7B7E7660CD7ull))return;
        for(int side:{-1,1})for(int i=1;i<=6;++i){
            Vector3 from=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(mine,{side*i*3.05f,0,1.85f});
            Vector3 to=from;to.z-=2.f;
            int h=SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(from,to,-1,mine,7);
            alignas(16) uint64_t hit[2]{},end[2]{},normal[2]{};
            alignas(16) Entity car{};
            if(!h||SHAPETEST::GET_SHAPE_TEST_RESULT(h,Any(hit),Any(end),Any(normal),Any(&car),FALSE)!=2||
               !(hit[0]&255)||!car.valid()||car==mine||!ENTITY::DOES_ENTITY_EXIST(car)||!ENTITY::IS_ENTITY_A_VEHICLE(car))continue;
            if(cars.count<0)cars.count=0;
            bool listed=std::find(cars.refs,cars.refs+cars.count,car)!=cars.refs+cars.count;
            if(!listed&&cars.count<32)cars.refs[cars.count++]=car;
            if(!menu.diagnostics)continue;
            char msg[150];
            sprintf_s(msg,"Pull Over & Rest bay %s side=%d slot=%d car=%llx:%llx listed=%d",phase,side,i,car.a,car.b,int(listed));
            logLine(msg);
        }
    }
    void sample(const Sample& s,const char* phase,bool first=false){
        if(!nativeExists(0x8173B594DC070A03ull)||!nativeExists(0x05DEF27D30079634ull))return;
        Entity player=PLAYER::PLAYER_PED_ID(),car{s.a,s.b};
        if(!player.valid())return;
        List people,cars;
        people.capture(true,player,car);cars.capture(false,player,car);
        if(first||menu.diagnostics)bays(cars,car,s,phase);
        if(first){oldPeople=people;oldCars=cars;}
        char msg[160];
        sprintf_s(msg,"Pull Over & Rest nearby %s peds=%d retained=%d cars=%d retained=%d",phase,
            people.count,people.overlap(oldPeople),cars.count,cars.overlap(oldCars));
        logLine(msg);
    }
    struct Attempts {
        Entity ids[64]{};
        int count=0,immediate=0;
        void remove(Entity e,bool ped){
            if(count>=64||!ENTITY::DOES_ENTITY_EXIST(e))return;
            // Claim only unowned ambient entities. Never take control from another script.
            if(ENTITY::IS_ENTITY_A_MISSION_ENTITY(e)||ENTITY::DOES_ENTITY_BELONG_TO_THIS_SCRIPT(e))return;
            ids[count++]=e;
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(e,TRUE,FALSE);
            bool owned=ENTITY::DOES_ENTITY_BELONG_TO_THIS_SCRIPT(e)!=0;
            alignas(16) Entity copy=e;
            if(ped)PED::DELETE_PED(Any(&copy));
            else VEHICLE::DELETE_VEHICLE(Any(&copy));
            // DELETE may zero its argument even if the original remains.
            bool retry=owned&&ENTITY::DOES_ENTITY_EXIST(e)&&ENTITY::DOES_ENTITY_BELONG_TO_THIS_SCRIPT(e);
            if(retry){
                copy=e;
                ENTITY::DELETE_ENTITY(Any(&copy));
            }
            bool gone=!ENTITY::DOES_ENTITY_EXIST(e);
            if(gone)++immediate;
            else if(ENTITY::DOES_ENTITY_BELONG_TO_THIS_SCRIPT(e)){
                copy=e;
                ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(Any(&copy));
            }
            if(!menu.diagnostics)return;
            char msg[180];
            sprintf_s(msg,"Pull Over & Rest removal %s %llx:%llx owned=%d retry=%d gone=%d",
                ped?"ped":"car",e.a,e.b,int(owned),int(retry),int(gone));
            logLine(msg);
        }
        int gone()const{
            int n=0;
            for(int i=0;i<count;++i)if(!ENTITY::DOES_ENTITY_EXIST(ids[i]))++n;
            return n;
        }
    } pedestrians,vehicles;
    struct Check {
        float distance=-1, dz=0;
        unsigned type=~0u;
        int visible=-1,seats=-1,row=-1,mission=-1,paint=-1;
        const char* reason="unknown";
        void report(Entity e,bool ped,bool dry)const{
            if(!menu.diagnostics)return;
            char msg[216];
            sprintf_s(msg,"Pull Over & Rest scan %s %s %llx:%llx distance=%.1f dz=%.1f type=%d visible=%d seats=%d row=%d paint=%d mission=%d result=%s",
                dry?"parked":"skyline",ped?"ped":"car",e.a,e.b,distance,dz,int(type),visible,seats,row,paint,mission,reason);
            logLine(msg);
        }
        bool reject(const char* why){reason=why;return false;}
        static bool fixedScenario(Entity e){
            for(auto id:{0x75A99B7EA928EC77ull,0x5C8A0210F5D85AB9ull,0x5F09479E79B97520ull,0x7F07AEBCA854B5CFull})
                if(!nativeExists(id))return false;
            if(!PED::IS_PED_USING_ANY_SCENARIO(e,FALSE))return false;
            Entity prop=ENTITY::GET_ENTITY_ATTACHED_TO(e);
            return prop.valid()&&ENTITY::DOES_ENTITY_EXIST(prop)&&ENTITY::IS_ENTITY_AN_OBJECT(prop)&&
                ENTITY::IS_ENTITY_STATIC(prop)&&!ENTITY::IS_ENTITY_ATTACHED(prop)&&
                !ENTITY::IS_ENTITY_A_MISSION_ENTITY(prop)&&!ENTITY::DOES_ENTITY_BELONG_TO_THIS_SCRIPT(prop);
        }
        bool local(Entity e,const Sample& s,bool ped,bool dry){
            if(!e.valid()||!ENTITY::DOES_ENTITY_EXIST(e))return reject("missing");
            if(!(ped?ENTITY::IS_ENTITY_A_PED(e):ENTITY::IS_ENTITY_A_VEHICLE(e)))return reject("wrong-kind");
            auto q=ENTITY::GET_ENTITY_COORDS(e,FALSE);
            float x=q.x-s.x,y=q.y-s.y;
            dz=q.z-s.z;distance=std::sqrt(x*x+y*y+dz*dz);
            if(!(std::abs(dz)<=3.f))return reject("floor");
            if(!(distance<=35.f))return reject("range");
            mission=ENTITY::IS_ENTITY_A_MISSION_ENTITY(e)!=0;
            if(!ped){
                auto bay=locate(q.x,q.y,q.z);
                if(bay.area==Mapped)row=bay.row;

            }
            type=ENTITY::GET_ENTITY_POPULATION_TYPE(e);
            visible=ENTITY::IS_ENTITY_ON_SCREEN(e)!=0;
            if(mission||ENTITY::DOES_ENTITY_BELONG_TO_THIS_SCRIPT(e))return reject("script-owned");
            if(ENTITY::IS_ENTITY_ATTACHED(e)&&(!ped||!fixedScenario(e)))return reject("attached");
            if(!dry&&visible){
                // A cached on-screen flag can survive the pan. Only a parked
                // car may pass, and both current camera tests must agree.
                if(ped||type!=6||!nativeExists(0x3374F13934AF2850ull)||
                   CAM::IS_SPHERE_VISIBLE(q,6.f))return reject("visible");
                alignas(16) float sx[4]{},sy[4]{};
                if(GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(q,Any(sx),Any(sy)))return reject("visible");
            }
            return true;
        }
        bool pedestrian(Entity e,Entity me,const Sample& s,bool dry){
            if(e==me)return reject("player");
            if(!local(e,s,true,dry))return false;
            if(PED::IS_PED_A_PLAYER(e))return reject("player");
            if(!PED::IS_PED_HUMAN(e))return reject("nonhuman");
            if(PED::IS_PED_IN_GROUP(e,FALSE))return reject("group");
            if(type!=4&&type!=5)return reject("population");
            return true;
        }
        bool car(Entity v,Entity me,Entity mine,Entity last,const Sample& s,bool dry,Entity& driver){
            if(v==mine)return reject("current");
            if(!local(v,s,false,dry))return false;
            if(v==last)return reject("last");
            // Unknown type 6 may include scripted cars. Require positive bay,
            // empty, stationary and explicitly non-mission for this exception.
            if(type==6){
                if(s.parking.area!=Mapped&&s.paint.matched<0)return reject("outside-bay");
                if(row<0&&nativeExists(0x4F1ED7B7E7660CD7ull)){
                    auto q=ENTITY::GET_ENTITY_COORDS(v,FALSE);
                    auto nose=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,{0,1,0});
                    paint=findPaint(q.x,q.y,q.z,nose.x-q.x,nose.y-q.y).matched;
                }
                if(row<0&&paint<0)return reject("outside-bay");
                if(!VEHICLE::IS_VEHICLE_STOPPED(v))return reject("moving");
            }else if(type!=2&&type!=5)return reject("population");
            seats=VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(v);
            if(seats<1||seats>7)return reject("seat-count");
            if(!emptySeats(v,seats))return reject("passenger");
            driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,-1);
            if(driver.valid()){
                if(type==6)return reject("occupied");
                Check d{};
                if(!d.pedestrian(driver,me,s,dry)||PED::GET_VEHICLE_PED_IS_USING(driver,FALSE)!=v)
                    return reject("protected-driver");
            }
            return true;
        }
    };
    static bool emptySeats(Entity v,int seats){
        if(VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(v)!=0)return false;
        for(int j=0;j<seats;++j)if(VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,j).valid())return false;
        return true;
    }
    // The nearby list can shrink when the camera leaves the player.
    // Save eligible pedestrians and empty parked cars. No ownership changes during capture.
    void remember(const Sample& s){
        if(!supported()||!s.seated||!s.driver||s.wanted)return;
        Entity me=PLAYER::PLAYER_PED_ID(),mine{s.a,s.b};
        if(!me.valid()||!mine.valid())return;
        List people,cars;
        cars.capture(false,me,mine);
        bays(cars,mine,s,"pre-pan");
        parkedCars.count=0;
        Entity last=PLAYER::GET_PLAYERS_LAST_VEHICLE();
        for(int i=0;i<cars.count;++i){
            Check c{};Entity driver{},v=cars.refs[i];
            if(c.car(v,me,mine,last,s,true,driver)&&c.type==6&&!driver.valid())
                parkedCars.refs[parkedCars.count++]=v;
        }
        people.capture(true,me,mine);
        remembered.count=0;
        for(int i=0;i<people.count;++i){
            Entity e=people.refs[i];
            Check c{};
            if(c.pedestrian(e,me,s,true)&&!PED::IS_PED_IN_ANY_VEHICLE(e,TRUE,FALSE,FALSE))
                remembered.refs[remembered.count++]=e;
        }
    }
    void unload(const Sample& s,Entity me,Entity mine,bool dry=false){
        Entity last=PLAYER::GET_PLAYERS_LAST_VEHICLE();
        auto consider=[&](Entity e){
            Check c{};
            if(c.pedestrian(e,me,s,dry)){
                if(PED::IS_PED_IN_ANY_VEHICLE(e,TRUE,FALSE,FALSE))c.reject("riding");
                else {c.reason="eligible";if(!dry)pedestrians.remove(e,true);}
            }
            c.report(e,true,dry);
        };
        int omitted=0;
        for(int i=0;i<remembered.count;++i){
            Entity e=remembered.refs[i];
            if(!ENTITY::DOES_ENTITY_EXIST(e)){++streamedOut;continue;}
            if(oldPeople.count>0&&std::find(oldPeople.refs,oldPeople.refs+oldPeople.count,e)!=oldPeople.refs+oldPeople.count)continue;
            ++omitted;
            consider(e);
        }
        for(int i=0;i<oldPeople.count;++i)consider(oldPeople.refs[i]);
        if(!dry&&menu.diagnostics){
            char msg[144];
            sprintf_s(msg,"Pull Over & Rest pre-pan eligible=%d already gone=%d rechecked outside list=%d",remembered.count,streamedOut,omitted);
            logLine(msg);
        }
        int recovered=0,vanished=0,visibleCars=0,offFloor=0,outside=0;
        for(int i=0;i<parkedCars.count;++i){
            Entity v=parkedCars.refs[i];
            if(!ENTITY::DOES_ENTITY_EXIST(v)){++vanished;continue;}
            if(oldCars.count<0)oldCars.count=0;
            if(std::find(oldCars.refs,oldCars.refs+oldCars.count,v)!=oldCars.refs+oldCars.count)continue;
            if(oldCars.count<64){oldCars.refs[oldCars.count++]=v;++recovered;}
        }
        for(int i=0;i<oldCars.count;++i){
            Entity v=oldCars.refs[i],driver{};
            Check c{};
            bool ok=c.car(v,me,mine,last,s,dry,driver);
            if(ok)c.reason="eligible";
            c.report(v,false,dry);
            if(!ok){
                visibleCars+=strcmp(c.reason,"visible")==0;
                offFloor+=strcmp(c.reason,"floor")==0;
                outside+=strcmp(c.reason,"outside-bay")==0;
                continue;
            }
            if(dry)continue;
            int seats=c.seats;
            if(driver.valid()){
                pedestrians.remove(driver,true);
                if(ENTITY::DOES_ENTITY_EXIST(driver)||!ENTITY::DOES_ENTITY_EXIST(v)||
                   VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,-1).valid()||!emptySeats(v,seats))continue;
            }
            vehicles.remove(v,false);
        }
        if(dry)return;
        char msg[160];
        sprintf_s(msg,"Pull Over & Rest parked pre-pan=%d recovered=%d vanished=%d visible=%d other-floor=%d outside=%d",
            parkedCars.count,recovered,vanished,visibleCars,offFloor,outside);
        logLine(msg);
        if(vanished)carsStreamed=true;
        sprintf_s(msg,"Pull Over & Rest unload immediate peds gone=%d/%d cars gone=%d/%d",
            pedestrians.immediate,pedestrians.count,vehicles.immediate,vehicles.count);
        logLine(msg);
    }
    enum Stage {Idle,Cleared,Filling,Done} stage=Idle;
    unsigned since=0;
    bool peopleReady=false,carsReady=false,carsStreamed=false;
    static bool supported(){
        if(getGameVersion()!=0x6af783d4)return false;
        for(auto id:{0xF7D1A79123E63D77ull,0x341ECCCD9DD4E67Full,0x42E65B68B32C7387ull,
            0xE9D4698BB68E2D07ull,0xB24B442EEC7E6F09ull,0x8CECADBE873CCEE5ull,0x05D67639D16BE4A0ull,0x8173B594DC070A03ull,0x05DEF27D30079634ull,
            0xD1F0E9882BD42914ull,0x40A63F48119529C5ull,0x272487E09EC3EA2Aull,0x6C660BB25792A0F9ull,
            0xD225B15A307E896Eull,0x73934974EDACB3CBull,0x566D8862467FF9E2ull,0x2B53008BA76E353Aull,
            0x492847A4521D779Dull,0x8832864DA60C0E9Aull,0x8F49AC9944BF22DDull,0xF4F4E615D069188Dull,
            0xE2DA35F466854298ull,0xA03313B33C26950Bull,0xEA19D1F9563AA0E3ull,0xE5D157829F6B52FEull,
            0x066C9A3A33F10EBFull,0x73B58F071DF56F62ull,0xF06B837EB8A6338Cull,
            0xCFD94ED0E00FF24Bull,0x01333AB0F11C0F28ull,0xA1E703CED8FE2FE2ull})
            if(!nativeExists(id))return false;
        return true;
    }
    static void parked(const Sample& s){
        if(!supported()||!s.driver||!s.seated||s.wanted)return;
        Refresh scan{};
        Entity me=PLAYER::PLAYER_PED_ID(),mine{s.a,s.b};
        if(!me.valid()||!mine.valid())return;
        scan.sample(s,"parked",true);
        scan.unload(s,me,mine,true);
    }
    bool wait(const Sample& s,unsigned time){
        if(stage==Done)return false;
        Vector3 center{s.x,s.y,s.z};
        if(stage==Idle){
            if(!s.seated||!s.driver||s.wanted||!supported()||CAM::IS_SPHERE_VISIBLE(center,40.f)){
                logLine("Pull Over & Rest refresh skipped / visible or unavailable");stage=Done;return false;
            }
            Entity me=PLAYER::PLAYER_PED_ID(),mine{s.a,s.b};
            if(!me.valid()||!mine.valid()||PED::GET_VEHICLE_PED_IS_USING(me,FALSE)!=mine||
               VEHICLE::GET_PED_IN_VEHICLE_SEAT(mine,-1)!=me){
                stage=Done;logLine("Pull Over & Rest refresh skipped / driver changed");return false;
            }
            sample(s,"before",true);
            unload(s,me,mine);
            stage=Cleared;since=time;return true;
        }
        if(stage==Cleared){
            if(time-since<300)return true;
            if(CAM::IS_SPHERE_VISIBLE(center,40.f)){
                logLine("Pull Over & Rest area visible / leaving refill to game");stage=Done;return false;
            }
            int p=pedestrians.gone(),v=vehicles.gone();
            bool complete=p==pedestrians.count&&v==vehicles.count;
            if(!complete&&time-since<1000)return true;
            char msg[160];
            sprintf_s(msg,"Pull Over & Rest unload verified peds gone=%d/%d cars gone=%d/%d",
                p,pedestrians.count,v,vehicles.count);
            logLine(msg);
            if(menu.diagnostics)sample(s,"after-clear");
            if(!complete||(!(p+v+streamedOut)&&!carsStreamed)){
                logLine("Pull Over & Rest manual refill skipped / incomplete or no eligible targets");
                stage=Done;return false;
            }
            PED::INSTANTLY_FILL_PED_POPULATION();
            if(p+v||carsStreamed)VEHICLE::INSTANTLY_FILL_VEHICLE_POPULATION();
            else carsReady=true; // Only pedestrians disappeared during streaming.
            stage=Filling;since=time;logLine("Pull Over & Rest refill requested");return true;
        }
        peopleReady=peopleReady||PED::IS_INSTANTLY_FILL_PED_POPULATION_FINISHED();
        carsReady=carsReady||VEHICLE::HAS_INSTANT_FILL_VEHICLE_POPULATION_FINISHED();
        if(time-since<3500&&(!peopleReady||!carsReady||time-since<750))return true;
        logLine(peopleReady&&carsReady?"Pull Over & Rest requested refills finished":"Pull Over & Rest refill timeout / resuming");
        if(menu.diagnostics)sample(s,"before-return");
        stage=Done;return false;
    }
};
