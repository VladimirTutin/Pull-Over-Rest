#pragma once
#include <windows.h>
#include <cstdint>
#include <ctime>
#include <cstdlib>
#include <cstring>
namespace rest {
using Addr=uintptr_t;
constexpr unsigned Jason=0x072B3FF4u,Lucia=0xD058819Fu;
constexpr Addr first=0x283000000ull,limit=0x285000000ull;
struct Snapshot{
    Addr owner=0,slot=0;
    unsigned character=0;
    int clock=0,slept=0,ate=0;
    unsigned char tired=0,hungry=0;
    bool valid=false;
};
inline int epoch(int year,int month,int day,int hour,int minute,int second){
    if(year<2018||year>2036||month<0||month>11||day<1||day>31||
       hour<0||hour>23||minute<0||minute>59||second<0||second>59)return 0;
    tm d{};d.tm_year=year-1900;d.tm_mon=month;d.tm_mday=day;
    d.tm_hour=hour;d.tm_min=minute;d.tm_sec=second;
    return int(_mkgmtime64(&d));
}
// Only inspect the local story VM arena observed on this build. No global fallback.
inline bool range(Addr a,size_t n){return a>=first&&a<=limit-n&&!(a&7);}
#ifdef CARREST_READONLY
extern HANDLE readOnlyGame;
#else
inline HANDLE readOnlyGame=GetCurrentProcess();
#endif
template<class T> bool fetch(Addr a,T& v){
    SIZE_T got=0;
    return a>=first&&a<=limit-sizeof(T)&&ReadProcessMemory(readOnlyGame,(void*)a,&v,sizeof(T),&got)&&got==sizeof(T);
}
struct Item{int value;unsigned key;};
inline Snapshot inspect(Addr obj,unsigned id,int now){
    Snapshot out{};
    if(!range(obj,0x80)||!now||(id!=Jason&&id!=Lucia))return {};
    unsigned stored=0,tag=0,player=0,count=0,capacity=0,stride=0;
    Addr data=0,list=0,array=0;
    int tick=0;
    if(!fetch(obj+4,stored)||stored!=id||!fetch(obj+12,tag)||tag!=(id==Jason?0x25350e5cu:0xb3634b85u)||
       !fetch(obj+0x58,tick)||std::abs((long long)tick-now)>120||
       !fetch(obj+0x48,data)||!range(data,0x78)||!fetch(data+8,player)||player!=id||
       !fetch(data+0x70,list)||!range(list,0x18)||!fetch(list+8,array)||!range(array,0x28)||
       !fetch(list+16,count)||!fetch(array+8,capacity)||!fetch(array+16,stride)||
       stride!=8||count<2||count>capacity||capacity>64||!range(array,0x28+capacity*8))return {};
    if(!fetch(obj+0x70,out.slept)||!fetch(obj+0x74,out.ate)||!fetch(obj+0x78,out.tired)||
       !fetch(obj+0x79,out.hungry)||out.tired>1||out.hungry>1||
       out.slept<1400000000||out.ate<1400000000||out.slept>now+120||out.ate>now+120)return {};
    bool food=false;
    for(unsigned i=0;i<count;i++){
        Item e{};Addr slot=array+0x28+i*8;
        if(!fetch(slot,e))return {};
        if(e.key==8){if(out.slot||e.value!=out.slept)return {};out.slot=slot;}
        if(e.key==9){if(food||e.value!=out.ate)return {};food=true;}
    }
    if(!food||!out.slot)return {};
    out.owner=obj;out.character=id;out.clock=now;out.valid=true;
    return out;
}
inline Snapshot find(unsigned id,int now){
    static Addr owners[2]{};
    static ULONGLONG retries[2]{};
    auto& cached=owners[id==Lucia];
    auto& retry=retries[id==Lucia];
    if(!now||(id!=Jason&&id!=Lucia))return {};
    auto live=inspect(cached,id,now);
    if(live.valid)return live;
    auto t=GetTickCount64();
    if(t<retry)return {};
    retry=t+2500;
    static unsigned block[16384];
    Snapshot unique{};
    for(Addr a=first;a<limit;a+=sizeof(block)){
        if(!fetch(a,block))continue;
        for(unsigned i=1;i<16384;i+=2){
            if(block[i]!=id)continue;
            auto row=inspect(a+(i-1)*4,id,now);
            if(!row.valid)continue;
            if(unique.valid)return {};
            unique=row;
        }
    }
    cached=unique.owner;
    return unique;
}
// The game reads item 8 to refresh its cached status. Leave the food item and both flags alone.
#ifndef CARREST_READONLY
inline bool update(const Snapshot& s,bool allowRested=false){
    if(!s.valid)return false;
    auto x=inspect(s.owner,s.character,s.clock);
    if(!x.valid||x.slot!=s.slot||x.slept!=s.slept||x.ate!=s.ate||(!allowRested&&!x.tired)||x.tired!=s.tired||
       bool(x.tired)!=(x.clock-x.slept>=172800)||bool(x.hungry)!=(x.clock-x.ate>=100800))return false;
    MEMORY_BASIC_INFORMATION info{};
    if(!VirtualQuery((void*)x.slot,&info,sizeof(info))||info.State!=MEM_COMMIT||info.Protect!=PAGE_READWRITE)return false;
    // Replace only an unchanged time/key pair while on the game script fiber.
    const LONG64 old=(LONG64(8)<<32)|unsigned(x.slept),next=(LONG64(8)<<32)|unsigned(x.clock);
    return InterlockedCompareExchange64((volatile LONG64*)x.slot,next,old)==old;
}
#endif
}

