#pragma once
// Keep an independent shuffle bag for each role and phase.
struct VoiceBag {
    unsigned remaining=0,last=~0u;
    unsigned pick(unsigned count,unsigned seed){
        if(!remaining)remaining=(1u<<count)-1;
        unsigned start=seed%count;
        for(unsigned i=0;i<count;i++){
            unsigned n=(start+i)%count;
            if(n!=last&&(remaining&(1u<<n))){
                remaining&=~(1u<<n);last=n;return n;
            }
        }
        return 0;
    }
};
struct RestLines {
    VoiceBag solo[2][2]{};
    unsigned sharedStarts=0,sharedWakes=0;
    bool sharedMorning=false;
    const wchar_t* pick(bool lucia,bool wake,bool together,int hour,unsigned seed){
        if(together){
            if(!wake){
                unsigned turn=sharedStarts++%4;
                if(turn==0&&solo[0][0].last!=2){
                    // This exchange includes Jason's short solo response.
                    solo[0][0].last=2;
                    solo[0][0].remaining&=~(1u<<2);
                    return L"PairNapTired";
                }
                if(turn==2)return L"PairNapSleep";
            }else{
                bool morning=hour>=5&&hour<11;
                if(morning&&!sharedMorning){sharedMorning=true;return L"PairWakeMorning";}
                sharedMorning=false;
                if((sharedWakes++%2)==0)return L"PairWakeReady";
            }
        }
        static constexpr const wchar_t* nap[2][3]={
            {L"JasonNap",L"JasonNapSleep",L"JasonNapTired"},
            {L"LuciaNap",L"LuciaNapBreak",L"LuciaNapTired"}};
        static constexpr const wchar_t* up[2][3]={
            {L"JasonWake",L"JasonShort",L"JasonWakeGo"},
            {L"LuciaWake",L"LuciaShort",L"LuciaWakeTime"}};
        auto i=solo[lucia][wake].pick(3,seed);
        return wake?up[lucia][i]:nap[lucia][i];
    }
};
