#include "../src/audio/restLines.h"
#include "../src/audio/stereo.h"
#include "../src/parking/parking.h"
#include "../src/rest/options.h"
#include "../src/rest/hours.h"
#include <cassert>
#include <cstdio>
#define NOMINMAX
#include <windows.h>
#define HUD_TEST
#include "../src/parking/turnouts.h"
#include "../src/ui/flightHud.h"
#include "../src/rest/cleanup.h"
#include "../src/ui/itemMenu.h"
void testItems(){
    using A=uintptr_t;
    static A mgr[32]{},owner[240]{},prompt[420]{},other[420]{};
    A base=0x140000000;
    mgr[0xb0/8]=A(owner);mgr[0xa8/8]=1ull<<32;
    owner[0]=base+0x64b1d60;owner[0x20/8]=0x0735956dull<<32;
    owner[0x2e8/8]=0x201dd;owner[0x1f0/8]=A(prompt);
    prompt[6]=0x201dd;prompt[8]=1;prompt[0xc10/8]=A(prompt)+0x30;
    char& vis=((char*)prompt)[0x124];vis=0x51;
    assert(itemMenu.apply(base,A(mgr),false)==1&&vis==0x52);
    vis=0x10;itemMenu.apply(base,A(mgr),true);assert(vis==0x13);
    ItemMenu fresh{};vis=0x50;
    fresh.apply(base,A(mgr),false);fresh.apply(base,A(mgr),true);assert(vis==0x50);
    vis=0x51;fresh.apply(base,A(mgr),false);
    other[6]=0x201dd;other[8]=1;other[0xc10/8]=A(other)+0x30;
    owner[0x1f0/8]=A(other);fresh.apply(base,A(mgr),true);
    assert(((char*)other)[0x124]==0);
    owner[0x20/8]=0;owner[0x1f0/8]=A(prompt);vis=0x51;
    assert(!fresh.apply(base,A(mgr),false)&&vis==0x51);
    puts("PASS: held item hide, restore, replacement and unrelated prompt");
}
void testHud(){
    using namespace cleanup;
    static Address entries[1850][4]{},objData[420]{},modeData[16]{};
    static unsigned flags[1850]{};
    Pool p{};p.stride=32;p.mask=0xffffff;p.count=1850;p.flags=Address(flags);p.rows=Address(entries);
    assert(p.valid());
    Address base=0x140000000,found=0;
    unsigned i=426;flags[i]=0xbcffffff;entries[i][3]=Address(objData);
    objData[0]=base+0x619fa10;objData[0xb60/8]=0x36118290;objData[0x30/8]=0x2006d;objData[0x40/8]=1;
    objData[0xc40/8]=Address(modeData);modeData[0]=base+0x61a5200;modeData[7]=800;
    Mark m{};unsigned id=handle(i,flags[i]);
    assert(id==0x1aa3c&&inspect(base,p,id,found,m)&&found==Address(objData)&&m.rest());
    assert(!inspect(base,p,id+1,found,m)&&!inspect(base,p,0xffffff,found,m));
    modeData[7]=900;assert(inspect(base,p,id,found,m)&&!m.rest());
    modeData[7]=800;objData[0xb60/8]++;assert(inspect(base,p,id,found,m)&&!m.rest());
    objData[0xb60/8]--;objData[0x30/8]++;assert(inspect(base,p,id,found,m)&&!m.rest());
    flags[i]=0;assert(!inspect(base,p,id,found,m));
    puts("PASS: HUD ownership, reused, unrelated and expired handles");
}
void testParkedLine(){
    Reading s{};
    s.seated=s.driver=s.stopped=s.wheels=true;
    s.nearMask=s.farMask=0;
    assert(lineCandidate(s));
    s.farMask=4;assert(!lineCandidate(s));
    s.farMask=0;s.mask=1;assert(!lineCandidate(s));
    s.mask=0;s.parking.distance=3;assert(!lineCandidate(s));
    s.parking.distance=100;s.light=true;assert(!lineCandidate(s));
    s.light=false;
    LineEvidence line;
    line.add(-6,.2f,0,5,0,1,0);
    line.add(-6,.2f,0,5,0,1,0);
    line.add(-12,1.3f,0,5,0,1,0);
    line.add(-12,0,0,5,0,0,1);
    line.add(-12,0,3,5,0,1,0);
    assert(!line.pair&&line.count==2);
    line.add(-12,.1f,.3f,5,0,-1,0);
    assert(line.pair);
    LineEvidence single;
    single.add(6,.2f,0,5,0,1,0,5);
    single.add(6,.9f,0,5,0,1,0,6);
    single.add(6,.2f,.7f,5,0,1,0,6);
    single.add(6,0,0,5,0,.96f,.25f,6);
    assert(!single.closeParked&&!single.pair);
    LineEvidence isolated;
    isolated.add(-11,0,0,5,0,1,0,6);
    assert(!isolated.closeParked);
    LineEvidence reverse;
    reverse.add(-7,.4f,.1f,5,0,-1,0,6);
    assert(reverse.closeParked&&!reverse.pair);
    LineEvidence distant;
    distant.add(0,12,0,0,1,0,1);
    distant.add(0,18,0,0,1,0,1);
    assert(!distant.pair);
    distant.add(0,-6,0,0,1,0,1);
    assert(distant.pair);
    Detector detector;
    s.parking.area=InferredLine;
    assert(detector.update(s)==Waiting);
    s.time=500;assert(detector.update(s)==Waiting);
    s.time=1000;assert(detector.update(s)==ParkedLine);
    s.parking.area=Unmapped;assert(detector.update(s)==NoBay);
    puts("PASS: parked line geometry and eligibility");
}
void testPaint(){
    int unlisted=0;
    for(int i=0;i<int(sizeof(paintBays)/sizeof(PaintedBay));++i){
        auto l=paintBays[i].left,r=paintBays[i].right;
        Reading s{};
        s.seated=s.driver=s.stopped=s.wheels=true;
        s.x=(l.x+r.x)*.5f;s.y=(l.y+r.y)*.5f;s.z=(l.z+r.z)*.5f+.65f;
        s.parking=locate(s.x,s.y,s.z);
        Area original=s.parking.area;
        float fx=paintBays[i].parallel?r.x-l.x:l.dx;
        float fy=paintBays[i].parallel?r.y-l.y:l.dy;
        matchPaint(s,fx,fy);
        assert(s.paint.matched==i);
        if(original==Unmapped){++unlisted;assert(s.parking.area==Painted);}
        else assert(s.parking.area==original);
        assert(findPaint(s.x,s.y,s.z,-fx,-fy).matched==i);
        assert(findPaint(s.x,s.y,s.z+3,fx,fy).matched!=i);
        assert(findPaint(l.x,l.y,s.z,fx,fy).matched!=i);
        assert(findPaint(s.x+l.dx,s.y+l.dy,s.z,fx,fy).matched!=i);
        Detector d;
        assert(d.update(s)==Waiting);
        s.time=500;assert(d.update(s)==Waiting);
        s.time=1000;assert(d.update(s)==PaintReady);
        s.mask=1;assert(d.update(s)==Road);
        s.mask=0;s.wanted=1;assert(d.update(s)==Wanted);
        s.wanted=0;s.excludedRide=true;assert(d.update(s)==UnsupportedRide);
        s.excludedRide=false;matchPaint(s,-fy,fx);
        assert(d.update(s)==(original==Confirmed?Waiting:PaintOutside));
    }
    auto live=findPaint(1939.531f,1318.567f,3.396f,1,0);
    assert(live.closest>=0&&paintBays[live.closest].parallel&&live.matched<0);
    assert(findPaint(1939.531f,1316.39f,3.396f,1,0).matched==live.closest);
    assert(findPaint(1934.085f,1335.275f,3.492f,-1,0).matched>=0);
    assert(findPaint(1940.522f,1316.701f,3.508f,1,0).matched>=0);
    assert(findPaint(1948.f,1316.40f,3.5f,1,0).matched<0);
    // Short curb bars span two terrain tiles. Include the recorded stop and
    // every neighboring bay, with the travel lane and sidewalk excluded.
    auto shortCurb=findPaint(1652.943f,1383.672f,2.561f,.994f,.11f);
    assert(shortCurb.matched>=117&&paintBays[shortCurb.matched].parallel);
    for(int j=0;j<10;++j){
        float x=1647.16f+j*6.22f,y=1383.05f+j*.69f;
        auto hit=findPaint(x,y,2.6f,-.994f,-.11f);
        assert(hit.matched>=117&&paintBays[hit.matched].parallel);
        assert(findPaint(x,y+2.5f,2.6f,1,0).matched<0);
        assert(findPaint(x,y-2.5f,2.6f,1,0).matched<0);
    }
    puts("PASS: 10 short curb bays, recorded stop, adjacent lane and sidewalk");
    auto garage=findPaint(1802.576f,708.780f,8.673f,.9964f,-.0848f);
    assert(garage.matched>=84);
    auto upper=findPaint(1802.576f,708.780f,12.673f,.9964f,-.0848f);
    assert(upper.matched>=117&&upper.matched!=garage.matched);
    assert(findPaint(1802.576f,708.780f,10.5f,.9964f,-.0848f).matched<0);
    assert(findPaint(1810.f,708.780f,8.673f,.9964f,-.0848f).matched<0);
    assert(unlisted>0);
    for(float y:{1449.f,1517.f})for(float x=1897;x<1979;x+=.25f){
        Reading s{};s.x=x;s.y=y;s.z=4;
        s.seated=s.driver=s.stopped=s.wheels=true;
        s.parking=locate(x,y,4);s.nearMask=s.farMask=0;
        matchPaint(s,1,1);
        assert(s.paint.matched<0);
        assert(Detector{}.update(s)==NoBay);
    }
    printf("PASS: %zu painted bays, %d outside mapped rows, both directions, aisle rejection\n",sizeof(paintBays)/sizeof(PaintedBay),unlisted);
}
int main(){
    {
        static_assert(surface::hash("grass_green_med")==0x0dc49318);
        assert(surface::classify(0x5801750c)==surface::Hard);
        assert(surface::classify(0x1dea481b)==surface::Natural);
        assert(surface::classify(0x9afc2efd)!=surface::Natural);
        surface::Point p[21]{};
        p[9].kind=p[10].kind=p[11].kind=surface::Natural;
        assert(surface::blocked(p,true,false)==surface::Unknown);
        p[4].kind=surface::classify(surface::hash("grass_green_med"));
        assert(surface::blocked(p,true,false)==surface::Natural);
        assert(surface::blocked(p,false,false)==surface::Unknown);
        assert(surface::blocked(p,true,true)==surface::Unknown);
        p[4].kind=surface::Walk;
        assert(surface::blocked(p,true,false)==surface::Walk);
        assert(surface::raised({0,.15f,surface::Hard,true},{0,0,surface::Hard,true}));
        assert(!surface::raised({0,.03f,surface::Hard,true},{0,0,surface::Hard,true}));
        puts("PASS: roadside grass, clear verge, sidewalk, woodland and curb height");
    }
    testPaint();
    testParkedLine();
    testItems();
    FlightHud::Node root{1,1,1,0},radar{4,4,4,34};
    FlightHud::Tree tree{},*ptr=&tree;
    tree.slots[0]=&root;tree.slots[34]=&radar;
    assert(flightHud.take(&ptr)&&root.pending==8&&root.fallback==8);
    assert(!flightHud.take(&ptr)&&radar.pending==4);
    flightHud.restore();flightHud.restore();
    assert(root.pending==1&&root.fallback==1);
    assert(flightHud.take(&ptr));root.pending=2;
    flightHud.restore();assert(root.pending==2&&root.fallback==1);
    assert(!flightHud.take(&ptr));
    puts("PASS: HUD restore and pre-existing hidden state");
    testHud();
    const char* labels[]={"1 hour","4 hours","6 hours"};
    for(int i=0;i<3;i++){
        hours::Text text{};text.value[0]=labels[i][0];text.tag=0x81;
        assert(!hours::expand(text,(i+1)%3));
        assert(hours::expand(text,i));
        assert(!strcmp(text.value,labels[i])&&text.tag==128+strlen(labels[i]));
        assert(!hours::expand(text,i));
    }
    hours::Text external{};external.value[0]='1';
    assert(!hours::expand(external,0)&&!hours::expand(external,3));
    puts("PASS: exact native hour strings, unrelated and external strings untouched");
    for(int t=0;t<86400;t++){
        for(int i=0;i<5;i++){
            int d=nap::seconds(i,t);
            assert(d>0&&d<=86400);
            if(i>=3)assert((d+t)%86400==(i==3?7:21)*3600);
            else assert(d==(i==0?1:i==1?4:6)*3600);
        }
    }
    using namespace restAudio;
    assert(decide(0,true)==Stereo::Off&&decide(0,false)==Stereo::Off);
    assert(decide(1,true)==Stereo::Requested&&decide(1,false)==Stereo::On);
    RadioRequest cmd{};cmd.flags=0x19;cmd.off();
    assert(cmd.power==2&&cmd.station==2&&cmd.priority==4&&cmd.flags==0x59);
    puts("PASS: stereo off command, idle stereo unchanged, verification does not toggle");
    {
        Detector woods;
        Reading w{};
        w.x=-5820.467f;w.y=3587.232f;w.z=85.898f;
        w.driver=w.stopped=w.seated=w.wheels=true;
        w.grade=.044f;w.nearMask=w.farMask=0;
        w.parking=locate(w.x,w.y,w.z);
        assert(w.parking.area==Confirmed);
        for(unsigned i=0;i<=20;++i){
            w.time=i*250;
            assert(woods.update(w)==(i>=4?LocalBay:Waiting));
        }
        w.mask=1;assert(woods.update(w)==Road);w.mask=0;
        w.grade=.09f;assert(woods.update(w)==Steep);w.grade=.044f;
        assert(locate(w.x+2.9f,w.y,w.z+.2f).area==Confirmed);
        assert(locate(w.x,w.y,w.z+1.f).area==Unmapped);
        w.parking=locate(w.x,w.y+3.1f,w.z);
        assert(woods.update(w)==NoBay);
        w.parking=locate(-5821.226f,3582.400f,86.067f);
        assert(w.parking.area==Confirmed);
        assert(locate(-5821.059f,3581.632f,86.095f).area==Confirmed);
        assert(locate(-5820.8f,3584.8f,86.f).area==Confirmed);
        assert(locate(-5816.5f,3584.8f,86.f).area==Unmapped);
        w.x=-5820.978f;w.y=3578.059f;w.z=86.048f;w.grade=.0728f;
        w.parking=locate(w.x,w.y,w.z);
        assert(w.parking.area==Confirmed);
        for(unsigned i=0;i<=4;i++){w.time+=250;assert(woods.update(w)==(i>=4?LocalBay:Waiting));}
        for(float y=3571;y<=3587;y+=.5f)assert(locate(-5821,y,86.f).area==Confirmed);
        assert(locate(-5821,3570,86.f).area==Unmapped);
        assert(locate(-5825,3578,86.f).area==Unmapped);
        assert(locate(-5821,3578,87.2f).area==Unmapped);
        w.grade=.044f;
        Turnouts zones;
        wchar_t tmp[MAX_PATH]{};
        assert(GetTempFileNameW(L".",L"CRT",0,tmp));
        assert(zones.load(tmp));
        w.parking={};w.x=150;w.y=70;w.z=10;
        zones.toggle(w,Road);assert(!zones.spots.size());
        zones.toggle(w,NoBay);assert(zones.spots.size()==1);
        Turnouts saved;assert(saved.load(tmp)&&saved.spots.size()==1);
        w.x+=5.8f;w.nearMask=1;saved.apply(w);assert(w.parking.area==Unmapped);
        w.nearMask=0;w.z+=4;saved.apply(w);assert(w.parking.area==Unmapped);
        w.z-=4;w.x+=1;saved.apply(w);assert(w.parking.area==Unmapped);
        w.x-=1;saved.apply(w);assert(w.parking.area==Confirmed);
        for(int i=0;i<=20;i++){w.time+=250;assert(woods.update(w)==(i>=4?LocalBay:Waiting));}
        saved.toggle(w,LocalBay);assert(zones.load(tmp)&&!zones.spots.size());
        w.parking={};
        for(int i=0;i<128;++i)zones.spots.push_back({float(i*10),70,10});
        assert(zones.save());
        w.x=1280;zones.toggle(w,NoBay);
        assert(saved.load(tmp)&&saved.spots.size()==129);
        saved.apply(w);assert(w.parking.area==Confirmed);
        w.x=640;saved.toggle(w,LocalBay);
        assert(zones.load(tmp)&&zones.spots.size()==128);
        assert(zones.find(w)==zones.spots.size());
        w.x=1280;assert(zones.find(w)<zones.spots.size());
        puts("PASS: save and reload 129 personal spots, remove a middle spot and retain the last");
        assert(DeleteFileW(tmp));
        puts("PASS: saved turnouts, reload, removal, adjacent road, height and radius");
        puts("PASS: woodland strip, live stop, one second wait, road, slope, height and perimeter");
    }
    RestLines lines{};
    for(int who=0;who<2;who++)for(int phase=0;phase<2;phase++){
        const wchar_t* prev=nullptr;
        for(unsigned i=0;i<100;i++){
            auto line=lines.pick(who!=0,phase!=0,false,8,i*5);
            assert(!wcsstr(line,L"Pair")&&(!prev||wcscmp(line,prev)));
            prev=line;
        }
    }
    assert(wcsstr(lines.pick(false,true,true,7,0),L"Morning"));
    assert(!wcsstr(lines.pick(true,true,true,21,0),L"Morning"));
    for(unsigned who=0;who<2;who++){
        RestLines paired{};
        bool tired=false,sleep=false,ready=false;
        const wchar_t* previous=nullptr;
        for(unsigned i=0;i<40;++i){
            auto line=paired.pick(who!=0,false,true,22,i);
            tired|=!!wcsstr(line,L"PairNapTired");
            sleep|=!!wcsstr(line,L"PairNapSleep");
            if(previous)assert(wcscmp(previous,line));
            previous=line;
            auto wake=paired.pick(who!=0,true,true,14,i);
            ready|=!!wcsstr(wake,L"PairWakeReady");
            assert(!wcsstr(wake,L"Morning"));
        }
        assert(tired&&sleep&&ready);
    }
    puts("PASS: voice rotation, solo and morning restrictions");
    Detector d; Reading s;
    assert(d.update(s)==Foot);
    s.seated=true; s.a=1;
    assert(d.update(s)==Passenger);
    s.driver=true; assert(d.update(s)==Moving);
    s.stopped=true; assert(d.update(s)==Unstable);
    s.wheels=true;s.water=true;assert(d.update(s)==Unstable);
    s.water=false;s.wanted=1;assert(d.update(s)==Wanted);
    s.wanted=0;s.light=true;assert(d.update(s)==Light);
    s.light=false;
    for(int i=1;i<=511;i++){s.mask=i;assert(d.update(s)==Road);}
    s.mask=-1; assert(d.update(s)==InvalidReading);
    s.mask=0;s.speed=NAN;assert(d.update(s)==InvalidReading);
    s.speed=0;
    assert(d.update(s)==NoBay);
    {
        Reading end{};
        end.x=1906.181f;end.y=1454.924f;end.z=3.913f;
        end.parking=locate(end.x,end.y,end.z);
        assert(end.parking.area==Unmapped&&end.parking.row==7088);
        auto& r=rows[end.parking.row];
        assert(endSpace(r,end.x,end.y,end.z,0,4));
        assert(endSpace(r,end.x,end.y,end.z,0,-4));
        assert(!endSpace(r,end.x,end.y,end.z,4,0));
        assert(!endSpace(r,end.x,end.y,end.z+3,0,4));
        assert(!endSpace(r,1901.390f,1450.957f,3.895f,0,4));
        assert(!endSpace(r,1969.994f,1451.519f,3.562f,0,4));
        assert(!endSpace(r,1905.f,end.y,end.z,0,4));
        assert(endCount(r)==2&&endCount(rows[7014])==1);
        assert(endSpace(r,end.x,end.y,end.z,3,3));
        assert(endSpace(rows[7087],1908.613f,1442.844f,3.652f,-3,3));
        assert(endSpace(r,1902.85f,end.y,end.z,3,3));
        assert(endSpace(r,1902.85f,end.y,end.z,-3,-3));
        assert(endSpace(r,2*r.x-1902.85f,2*r.y-end.y,end.z,3,3));
        assert(!endSpace(r,1901.8f,end.y,end.z,3,3));
        assert(!endSpace(r,1902.85f,end.y,end.z,4,0));
        assert(!endSpace(r,1902.85f,1451.5f,end.z,3,3));
        assert(!endSpace(r,1973.484f,1451.562f,3.546f,-3,3));
        assert(!endSpace(r,1901.390f,1450.957f,3.895f,3,3));
        puts("PASS: two angled bays, both ends, reversed, third bay and aisle rejected");
        assert(endSpace(r,2*r.x-end.x,2*r.y-end.y,end.z,0,4));
        assert(!endLength(rows[7089]));
        Detector timer;
        end.driver=end.seated=end.stopped=end.wheels=true;
        end.parking.area=InferredEnd;
        for(int i=0;i<=4;++i){end.time=i*250;assert(timer.update(end)==(i==4?EndBay:Waiting));}
        end.mask=1;assert(timer.update(end)==Road);
        puts("PASS: marked end bay with aligned heading, mirrored end, aisle and road veto");
    }
    assert(locate(1900.716f,1539.743f,4.574f).area==Confirmed);
    assert(locate(1907.007f,1536.532f,4.606f).area==Unmapped);
    assert(locate(1913.318f,1252.784f,2.814f).area==Unmapped);
    assert(locate(1954.384f,1251.795f,4.212f).area==Unmapped);
    assert(locate(1963.717f,1538.958f,4.138f).area==Confirmed);
    assert(locate(1177.531f,1915.382f,4.868f).area==Mapped);
    assert(locate(1171.129f,1914.604f,4.869f).area==Mapped);
    assert(besideLane(3,7)&&besideLane(48,56));
    assert(besideLane(4,7)&&besideLane(8,56)&&!besideLane(0,7)&&!besideLane(1,3));
    assert(continuousGrade(.04f)&&!continuousGrade(.12f)&&!continuousGrade(-1));
    assert(!besideLane(7,63)&&!besideLane(-1,-1));
    {
        Reading street=s;street.nearMask=4;street.farMask=7;
        Detector lane;
        for(int i=0;i<=20;i++){street.time=i*250;assert(lane.update(street)==(i>=4?Parallel:Waiting));}
        street.nearMask=street.farMask=0;
        assert(lane.update(street)==NoBay);
        street.wideStreet=true;
        assert(lane.update(street)==NoBay);
        street.farMask=4;assert(lane.update(street)==NoBay);
        street.farMask=7;
        assert(lane.update(street)==Waiting);
        street.mask=1;assert(lane.update(street)==Road);
        puts("PASS: street marker 4/7, clear ground alone rejected, extended lane and road veto");
    }
    s.nearMask=7;s.farMask=7;
    for(int i=0;i<=20;++i){s.time=i*250;assert(d.update(s)==(i>=4?Parallel:Waiting));}
    s.mask=1;assert(d.update(s)==Road);s.mask=0;
    s.parking.distance=3;assert(d.update(s)==NoBay);
    s.nearMask=s.farMask=-1;
    puts("PASS: wider garage bounds, parallel lane both sides, conflicting signals and road veto");
    s.parking=locate(1912.789f,1246.579f,2.814f);
    assert(s.parking.area==Mapped);
    assert(locate(1912.789f,1246.579f,5.814f).area==Unmapped);
    s.grade=.12f;assert(d.update(s)==Steep);s.grade=0;
    puts("PASS: garage bay, aisle, ramp, sidewalk, confirmed curb, height and slope");
    s.time=0xffffff00;
    auto settle=[&](){
        for(int i=0;i<4;i++){assert(d.update(s)==Waiting);s.time+=250;}
        --s.time;assert(d.update(s)==Waiting);++s.time;
        assert(d.update(s)==Candidate);
    };
    settle();
    s.b++;settle();
    s.x+=.31f;settle();
    s.time+=1000;settle();
    s.speed=.16f;assert(d.update(s)==Moving);
    s.speed=0;settle();
    s.mask=4;assert(d.update(s)==Road);
    s.mask=0;settle();
    puts("PASS: 511 road patterns, exclusions, timer wrap, 999/1000 ms threshold and resets");
}

