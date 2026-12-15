#include "../version.h"
#pragma once
// A single page shared only in this Windows session. No history, no game pointers.
struct LiveParking {
    HANDLE mapping{};
    char* view{};
    void open(){
        char name[64];sprintf_s(name,"Local\\CarRestLive_%lu",GetCurrentProcessId());
        mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,4096,name);
        if(mapping)view=(char*)MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,4096);
        if(!view)logLine("Pull Over & Rest live snapshot unavailable");
    }
    void close(){
        if(view)UnmapViewOfFile(view);
        if(mapping)CloseHandle(mapping);
        view=nullptr;mapping=nullptr;
    }
    void publish(const Sample& s,State state,unsigned elapsed,bool diagnostics,bool ready,bool active,bool openMenu){
        if(!view)return;
        char buf[1024];
        int n=sprintf_s(buf,"Pull Over & Rest " POR_VERSION " | %s | %s | input=%s | overlay=%d | speed=%.2f m/s",
            !s.valid?"Unavailable":names[state],active?"sequence":openMenu?"menu":ready?"ready":"unavailable",restPrompt.pad()?"native-X":"keys",diagnostics,s.speed);
        if(diagnostics&&s.valid&&!s.seated&&!active&&!openMenu)
            sprintf_s(buf+n,sizeof(buf)-n," | player=%.2f,%.2f,%.2f closest=%d | %s | %s | %s",s.x,s.y,s.z,s.paint.closest+1,inspector.label,inspector.point,inspector.comparison);
        if(s.valid&&s.seated&&s.driver&&s.stopped&&s.speed<=.15f){
            sprintf_s(buf+n,sizeof(buf)-n,
                " | xyz=%.3f,%.3f,%.3f | stopped=%ums | wheels=%d water=%d light=%d wanted=%d | road=%d side=%d/%d wide=%d/%d step=%.3f widePass=%d aligned=%d nearby=%d along=%.2f offset=%.2f type=%d | paint=%d closest=%d inside=%d grade=%.4f row=%d edge=%.2f angle=%.1f | %02d:%02d hp=%d sleep=%s nutrition=%s",
                s.x,s.y,s.z,elapsed,s.wheels,s.water,s.light,s.wanted,s.mask,s.nearMask,s.farMask,s.inner,s.outer,s.curb,s.wideStreet,s.parkedMatches,s.nearby,s.lineDistance,s.lineOffset,s.lineType,
                s.paint.matched+1,s.paint.closest+1,s.paint.inside,s.grade,s.parking.row,s.parking.distance,s.angleDeg,s.hour,s.minute,s.hp,
                !s.status.valid?"unknown":s.status.tired?"tired":"rested",
                !s.status.valid?"unknown":s.status.hungry?"hungry":"fed");
        }
        if(diagnostics&&s.seated&&s.stopped&&groundProbe.count){
            size_t used=strlen(buf);
            for(int i=0;i<groundProbe.count&&used+24<sizeof(buf);++i){
                const auto& g=groundProbe.samples[i];
                used+=sprintf_s(buf+used,sizeof(buf)-used,"%s%08X/%.2f",i?",":" ground=",g.id,g.z);
            }
        }
        auto version=reinterpret_cast<volatile LONG*>(view);
        InterlockedIncrement(version);
        auto stamp=GetTickCount64();
        memcpy(view+8,&stamp,sizeof stamp);
        memcpy(view+16,buf,strlen(buf)+1);
        InterlockedIncrement(version);
    }
};
inline LiveParking liveParking;
