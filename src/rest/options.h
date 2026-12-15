#pragma once
namespace nap {
constexpr int seconds(int choice,int now){
    if(choice<3)return choice==0?3600:choice==1?14400:21600;
    int target=(choice==3?7:21)*3600;
    return target>now?target-now:86400+target-now;
}
constexpr unsigned arc(int duration,int hour){
    unsigned extra=duration<=3600?0u:duration>=36000?9000u:unsigned(duration-3600)*1000/3600;
    return 11000u+extra+(((hour>=5&&hour<8)||(hour>=16&&hour<20))?2000u:0u);
}
}
