#pragma once
// ViceHook exposes a unified XInput / SDL pad, independent of TrueKeys.
struct PadHold {
    static constexpr unsigned keys[]={1,2,4,0x1000,8,0x2000};
    unsigned button=0;
    bool waitRelease=false;
    unsigned since=0;
    float progress=0;
    void reset(bool wait=false){button=0;since=0;progress=0;waitRelease=wait;}
    int tick(unsigned mask,bool open,unsigned now){
        mask&=0x300f;
        if(!mask){
            bool tap=!open&&!waitRelease&&button==0x2000;
            unsigned elapsed=now-since;
            reset();
            return tap?(elapsed<800?7:6):-1;
        }
        if(waitRelease)return -1;
        if((mask&(mask-1))||(!open&&mask!=0x2000)||(button&&mask!=button)){reset(true);return -1;}
        if(button!=mask){button=mask;since=now;}
        unsigned duration=open?400:800;
        progress=float(now-since)/duration;
        if(progress<1)return -1;
        reset(true);
        if(!open)return 6;
        for(int i=0;i<6;++i)if(mask==keys[i])return i;
        return -1;
    }
};
