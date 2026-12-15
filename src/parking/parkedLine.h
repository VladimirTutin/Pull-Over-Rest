#pragma once
struct LineScan {
    Reading last{};
    int matches=-1,nearby=-1;
    LineEvidence line{};
    static bool sameSpot(const Reading& s,const Reading& previous){
        float x=s.x-previous.x,y=s.y-previous.y,z=s.z-previous.z;
        return s.a==previous.a&&s.b==previous.b&&x*x+y*y+z*z<.0225f;
    }
    void apply(Sample& s,const Sequence& seq){
        if(!s.valid||!lineCandidate(s)){matches=-1;return;}
        // The refresh can remove the evidence during the camera move.
        if(seq.active&&seq.anchor.parking.area==InferredLine&&sameSpot(s,seq.anchor)){
            s.parking.area=InferredLine;
            s.parkedMatches=seq.anchor.parkedMatches;
            s.nearby=seq.anchor.nearby;
            s.lineDistance=seq.anchor.lineDistance;s.lineOffset=seq.anchor.lineOffset;s.lineType=seq.anchor.lineType;
            matches=-1;
            return;
        }
        if(matches<0||s.time-last.time>=1500||!sameSpot(s,last)){
            last=s;matches=0;nearby=-1;line={};
            for(auto id:{0x05DEF27D30079634ull,0xD1F0E9882BD42914ull,0xA03313B33C26950Bull,
                         0x40A63F48119529C5ull,0xB24B442EEC7E6F09ull,0x8832864DA60C0E9Aull})
                if(!nativeExists(id))return;
            Refresh::List cars;
            cars.capture(false,PLAYER::PLAYER_PED_ID(),Entity{s.a,s.b});
            nearby=cars.count;
            const bool hasType=nativeExists(0x492847A4521D779Dull);
            for(int i=0;i<nearby&&!line.pair;i++){
                Entity e=cars.refs[i];
                if(!ENTITY::DOES_ENTITY_EXIST(e)||!ENTITY::IS_ENTITY_A_VEHICLE(e)||
                   !VEHICLE::IS_VEHICLE_STOPPED(e)||!(ENTITY::GET_ENTITY_SPEED(e)<=.15f))continue;
                auto p=ENTITY::GET_ENTITY_COORDS(e,FALSE);
                float x=p.x-s.x,y=p.y-s.y,z=p.z-s.z;
                if(x*x+y*y>500||std::fabs(z)>1||ENTITY::IS_ENTITY_ATTACHED(e)||
                   ENTITY::IS_ENTITY_A_MISSION_ENTITY(e)||VEHICLE::GET_PED_IN_VEHICLE_SEAT(e,-1).valid()||
                   VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(e)!=0)continue;
                auto q=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e,{0,1,0});
                line.add(x,y,z,s.fx,s.fy,q.x-p.x,q.y-p.y,hasType?int(ENTITY::GET_ENTITY_POPULATION_TYPE(e)):-1);
            }
            matches=line.pair?2:line.count?1:0;
        }
        s.parkedMatches=matches;s.nearby=nearby;
        s.lineDistance=line.count?line.nearest:-1;
        s.lineOffset=line.offset;s.lineType=line.kind;
        if(line.pair||line.closeParked)s.parking.area=InferredLine;
    }
};
