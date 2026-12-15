#include <initializer_list>
// Local test double. Build only in release/simulation, never deploy this DLL.
#define VICEHOOK_BUILDING
#include "main.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include "../../src/rest/rest.h"
#include "../../src/rest/options.h"
#include "../../src/controls/restControls.h"
#include "../../src/parking/bikeModels.h"
static unsigned blocks;static bool locked,unlockFrame;
static int startClock=7200;static int menuTest=0,goal=3600;static bool shown;
static KeyboardHandler handler;
static void (*entry)();
static uint64_t id, result[16],args[16];
static int projected,guideDots;
static int n,step,point,writes,ageWrites;
static bool ageTest,verified,camera,preview,failCamera;
static int frames,opened,closed,seconds,blends,clockCalls;
static bool lapse;
static int mainReset,rowReset;static unsigned resetMask;static bool returnFail;
static int hud,added,removed,completed;static bool partialHud;

static bool bike,unsupported;
static bool skyline,parkedScan,quiet,normalRest;static unsigned pollCalls;
static bool removedIds[256],ownedIds[256];static int claims,retries,releases;
static int clears,peopleFill,carFill,fillFrame,samples;
static bool scenario(const char* name){return GetEnvironmentVariableA(name,nullptr,0)>0;}
static Vector3 eye{},look{};
static int itemBlocks;
static int rows,freed,enabledCount,priorities;
static int cues,stops,musicSamples;

static int bedPlays,bedStops;
uint32_t getGameVersion(){return 0x6af783d4;}
static bool candidate,blocked,foot,parallel;
static constexpr uintptr_t obj=rest::first+0x1000,data=obj+0x1000,list=data+0x1000,array=list+0x1000;
template<typename T> T& field(uintptr_t a){return *reinterpret_cast<T*>(a);}
static bool evening,drop,fast;
static int lead;
static int initial=rest::epoch(2019,9,20,2,0,0);
static int meal=initial-300000;
static constexpr uintptr_t other=0x5000;
static bool muted[9],chatSeen;
static bool together,reversePair,leftSeat,stale,unrelated,partnerWrite,missingPartner;
static unsigned driverId(){return reversePair?rest::Lucia:rest::Jason;}
static unsigned passengerId(){return reversePair?rest::Jason:rest::Lucia;}
static bool aboardNow(){return together&&!(leftSeat&&clockCalls>3&&clockCalls<14);}
static void fixture(){
    assert(VirtualAlloc((void*)rest::first,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    field<unsigned>(obj+4)=field<unsigned>(data+8)=rest::Jason;
    field<unsigned>(obj+12)=0x25350e5c;
    field<uintptr_t>(obj+0x48)=data;
    field<uintptr_t>(data+0x70)=list;
    field<uintptr_t>(list+8)=array;
    field<unsigned>(list+16)=2;
    field<unsigned>(array+8)=11;
    field<unsigned>(array+16)=8;
    field<int>(obj+0x58)=initial;
    field<int>(obj+0x70)=initial-180000;
    field<int>(obj+0x74)=meal;
    field<unsigned>(obj+0x78)=257;
    field<rest::Item>(array+0x28)={meal,9};
    field<rest::Item>(array+0x30)={initial-180000,8};
    auto x=rest::inspect(obj,rest::Jason,initial);
    assert(x.valid&&!rest::inspect(obj,rest::Lucia,initial).valid);
    field<unsigned>(array+0x34)=9;
    assert(!rest::update(x));
    field<unsigned>(array+0x34)=8;
    field<int>(obj+0x74)++;
    assert(!rest::update(x));
    field<int>(obj+0x74)--;
    reversePair=scenario("CR_REVERSE");
    leftSeat=scenario("CR_LEFT");
    stale=scenario("CR_CHANGED");
    unrelated=scenario("CR_STRANGER");
    missingPartner=scenario("CR_MISSING");
    together=scenario("CR_CHAT")||missingPartner||reversePair||leftSeat||stale||unrelated||scenario("CR_PAIR");
    if(together){
        memcpy((void*)(obj+other),(void*)obj,0x4000);
        field<unsigned>(obj+4)=field<unsigned>(data+8)=driverId();
        field<unsigned>(obj+12)=reversePair?0xb3634b85:0x25350e5c;
        field<unsigned>(obj+other+4)=field<unsigned>(data+other+8)=passengerId();
        field<unsigned>(obj+other+12)=missingPartner?0:reversePair?0x25350e5c:0xb3634b85;
        field<uintptr_t>(obj+other+0x48)=data+other;
        field<uintptr_t>(data+other+0x70)=list+other;
        field<uintptr_t>(list+other+8)=array+other;
        field<int>(obj+other+0x74)=field<int>(array+other+0x28)=meal-300;
        field<int>(obj+other+0x70)=field<int>(array+other+0x30)=initial-190000;
    }
}
void scriptRegister(HMODULE,void(*fn)()){entry=fn;}
void scriptUnregister(HMODULE){}
void keyboardHandlerRegister(KeyboardHandler h){handler=h;}
void keyboardHandlerUnregister(KeyboardHandler){}
BOOL nativeExists(uint64_t h){return !(h==0xCFD94ED0E00FF24Bull&&scenario("CR_UNAVAILABLE"))&&!(partialHud&&h==0xA29B3EAACAEDDFDAull);}
void nativeInit(uint64_t h){id=h;n=0;}
void nativePush64(uint64_t v){assert(n<16);args[n++]=v;}
uint64_t* nativeCall(){
    if(quiet&&step>=2&&step<=4)++pollCalls;
    memset(result,0,sizeof(result));
    if(id==0xD81D48E75A8E2B98ull){result[0]=!scenario("CR_NATIVE_A");return result;}
    if(id==0x3374F13934AF2850ull){
        if(camera){
            assert(skyline&&(scenario("CR_LOST")||scenario("CR_PROJECT")));
            result[0]=scenario("CR_PROJECT");return result;
        }
        assert(n==4&&!camera&&!normalRest&&!quiet);
        ++projected;
        *(float*)args[2]=.45f;*(float*)args[3]=.65f;result[0]=1;return result;
    }
    if(id==0x1CEEAF1D4D21C514ull){
        assert(together&&!unrelated&&n==3&&(args[0]==1||args[0]==8));
        assert(muted[args[0]]!=bool(args[2]));
        if(args[2])assert(!opened);
        muted[args[0]]=bool(args[2]);return result;
    }
    if(id==0xEE263907AB4E780Eull&&scenario("CR_CHAT")&&args[0]==8&&clockCalls==5){
        assert(muted[1]&&muted[8]);chatSeen=true;result[0]=1;return result;
    }
    bool pad=scenario("CR_NATIVE_A");
    if(id==0xA5AE6BE6FB06821Bull&&completed&&rows<6){
        assert(!hud&&!camera&&step==23&&!frames);
        result[0]=101+rows++;return result;
    }
    assert(id!=0x045C4FA1175DA798ull); // no synthetic light input
    if(id==0xF863094301664992ull){
        assert(n==3&&!args[0]&&args[2]);
        if(pad&&!locked&&shown&&freed==0&&(args[1]==0xfefab9b4||args[1]==0xf1301666||args[1]==0xde54e22b||args[1]==0xe3b41dae))return result;
        if(args[1]!=0xa9f2f468u&&args[1]!=0xb3faec5au){
            assert(locked&&blocks<_countof(restControls::actions));
            assert(args[1]==restControls::actions[blocks]);++blocks;return result;
        }
        assert(args[1]==(itemBlocks%2?0xa9f2f468u:0xb3faec5au));
        ++itemBlocks;return result;
    }
    if(id==0xA29B3EAACAEDDFDAull){
        assert(!partialHud&&!freed&&!camera&&args[0]==0&&args[2]);++enabledCount;return result;
    }
    if(id==0x62C7BE19AF06BFDAull){
        if(pad){result[0]=(!completed&&step==22)||(completed&&!freed&&frames==1&&args[1]==(menuTest==1?0xf19be385u:0x84543902u));return result;}
        result[0]=(!completed&&step==22)||(completed&&!freed&&frames==1&&args[1]==(menuTest==1?0xf19be385u:0x760a9c6fu));
        return result;
    }
    if(id==0x6A8DA5B50C5DE432ull){
        if(scenario("CR_NATIVE_A")&&args[1]==0x5181713d){
            result[0]=step==23&&!frames&&!shown;return result;
        }
        result[0]=args[1]==0xb73bca77u&&menuTest!=5;return result;
    }
    if(n&&args[0]>=101&&args[0]<=106&&rows&&freed<rows){
        int ix=int(args[0])-101;
        unsigned expected[]={0x760a9c6f,0x84543902,0xf19be385,0x5181713d,0xb73bca77,0x3b24c470};
        if(pad){
            if(id==0x2F2E9D7635DB0AD7ull){assert(args[1]==3);++priorities;return result;}
            const unsigned keys[]={0x84543902,0xf19be385,0xd51b784f,0xe3bf959b,0x5181713d,0x3b24c470};
            if(id==0x6B5F7DA74ACAD48Bull){assert(args[1]==keys[ix]);return result;}
            if(id==0xBF10F9E81F09A0F9ull){assert(frames||ix!=4);result[0]=frames&&ix+1==menuTest;return result;}
        }
        const unsigned labels[]={0xb193d583,0xe640a70c,0x49ecee63,0xb0a67b9f,0x22b4cdf1,0x34b5c157};
        switch(id){
            case 0x6B5F7DA74ACAD48Bull:
                assert(args[1]==expected[ix]);
                if(ix<3){
                    const int hours[]={1,4,6};
                    assert(nap::seconds(ix,startClock)==hours[ix]*3600);
                }
                break;
            case 0x62CFE87AB90C8339ull:assert(unsigned(args[1])==labels[ix]);break;
            case 0x8790E747CED66069ull:assert(args[1]==400);if(shown){++rowReset;resetMask|=1u<<ix;}break;
            case 0x66888BE43399A986ull:assert(args[1]==0);break;
            case 0x5DD527460855D969ull:case 0xC59CF2DE75F04B2Full:case 0x021F8A118EDEA533ull:break;
            case 0x22EA7656CB8B9604ull:result[0]=1;break;
            case 0x4A7480D7F2FF1220ull:result[0]=!(partialHud&&ix==2);break;
            // Only keyboard Context stays pressed. The controller A release is simulated above.
            case 0xFF799680DE19F1DCull:result[0]=!pad&&ix==4&&menuTest!=5;break;
            case 0xBF10F9E81F09A0F9ull:assert(frames==1);result[0]=ix+1==menuTest||ix==4;break;
            case 0xB2EC30A6FF121772ull:assert(ix==freed);++freed;break;
            default:assert(false);
        }
        return result;
    }
    switch(id){
        case 0xA5AE6BE6FB06821Bull:assert(!hud&&!camera&&step>=6&&step!=24);if(!added)assert(step==6);hud=1;++added;result[0]=73;break;
        case 0x6B5F7DA74ACAD48Bull:assert(hud==1&&args[0]==73&&args[1]==(scenario("CR_NATIVE_A")?0x5181713du:0xb73bca77u));hud=2;break;
        case 0x62CFE87AB90C8339ull:assert(hud==2&&args[0]==73&&args[1]==0x36118290);hud=3;break;
        case 0xFF799680DE19F1DCull:result[0]=0;break;
        case 0x66888BE43399A986ull:assert(hud==5&&args[0]==73&&!args[1]);break;
        case 0x8790E747CED66069ull:assert((hud==3||hud==5)&&args[0]==73&&args[1]==800);if(hud==5)++mainReset;else hud=4;break;
        case 0x5DD527460855D969ull:assert(hud==4&&args[0]==73);hud=5;break;
        case 0x22EA7656CB8B9604ull:assert(args[0]==73);result[0]=hud==5;break;
        case 0xC59CF2DE75F04B2Full:case 0x021F8A118EDEA533ull:assert(hud==5&&args[0]==73);break;
        case 0x4A7480D7F2FF1220ull:assert(hud==5);result[0]=1;break;
        case 0xBF10F9E81F09A0F9ull:assert(hud==5);if(menuTest&&step==23&&!frames){result[0]=1;++completed;}break;
        case 0xB2EC30A6FF121772ull:assert(hud==5&&args[0]==73);hud=0;++removed;break;
        case 0x75974C32670BA685ull:
            assert(n==2&&args[1]==0&&unsigned(args[0])==0x460e049du);
            result[0]=drop?0xffffffff:4+bedPlays;
            if(drop)++bedPlays;
            break;
        case 0xEA8BDD2E7DA931BAull:{
            assert(n==3&&args[0]==4+bedPlays&&unsigned(args[1])==0x0900866eu);
            auto a=reinterpret_cast<unsigned char*>(args[2]+8);
            assert(a[16]==0&&a[20]==1);
            result[0]=10+bedPlays;break;
        }
        case 0x8EC3AB43B3C128B2ull:{
            assert(n==2&&args[0]==10+bedPlays&&(args[1]+8)%16==0);
            auto a=reinterpret_cast<unsigned char*>(args[1]+8);
            assert(a[0]==0&&a[60]==2);++bedPlays;break;
        }
        case 0x39C7B1995522E6E6ull:assert(n==2&&args[0]==10&&!args[1]);++bedStops;break;
        case 0x4B2BD70BFA29E6A0ull:case 0x0B980F3A6C922340ull:assert(false);break;
        case 0xB01105C17BA003C5ull:++musicSamples;break;
        case 0x4B41572D497CC750ull:assert(n==1&&args[0]==0x1141a368);result[0]=2;break;
        case 0x89D2DB8B713E6164ull:assert(n==2&&args[0]==2&&args[1]==0x7d62031e);result[0]=7;break;
        case 0x313C58355FADCAEAull:assert(!camera&&n==1&&args[0]==7);++cues;break;
        case 0x536AF9217F976D97ull:assert(camera&&n==1&&args[0]==7);++stops;break;
        case 0x611B6219061182BEull:memcpy(&eye,args+1,16);break;
        case 0xE3C5BF3D6B74C6CBull:memcpy(&look,args+1,16);break;
        case 0x05D67639D16BE4A0ull:
            assert(camera&&skyline&&!preview&&look.y>eye.y+100&&n==3);
            result[0]=scenario("CR_VISIBLE");break;
        case 0x15882A4EC477D569ull:assert(false);break;
        case 0x8173B594DC070A03ull: case 0x05DEF27D30079634ull:{
            if(camera)assert(skyline&&!preview&&look.y>eye.y+100);
            static uint64_t list[40]={};
            bool ped=id==0x8173B594DC070A03ull;
            list[2]=(!camera||samples<2)?10:carFill?1:0;
            for(int i=0;i<10;i++)list[5+i*2]=(ped?100:200)+i;
            list[5]=ped?1:2;
            if(camera&&samples<2){
                if(ped&&scenario("CR_THIN"))list[7]=103; // 101 still exists but is absent
                if(scenario("CR_STREAM")){
                    list[2]=0;
                    if(ped)removedIds[101]=true;
                }
            }
            if(peopleFill){list[5]=321;list[2]=1;}
            *(uint64_t*)args[2]=uint64_t(list);if(camera)++samples;break;
        }
        case 0x004F7197441A49C1ull:{
            assert(n==7&&args[2]==1&&args[3]==0);
            Vector3 q{};memcpy(&q,args,16);
            *(float*)args[4]=q.z-.77f;
            *(unsigned*)args[5]=0x0dd8089a; // tarmac
            *(unsigned*)args[6]=0;
            result[0]=1;break;
        }
        case 0x5CE1AA79C886F927ull:{
            assert(n==8&&args[5]==2);Vector3 v{};memcpy(&v,args,16);
            if(scenario("CR_BAYS"))result[0]=v.x>1913?210:211;
            if(!camera&&(scenario("CR_LOST")||scenario("CR_OWNED")||scenario("CR_PROJECT")))result[0]=210;
            break;
        }
        case 0x13D4BE90ACAD1FDAull:{Vector3 from{1,2,3};memcpy(result,&from,16);break;}
        case 0x7A22D9359FD97A42ull:{Vector3 rot{-30,0,0};memcpy(result,&rot,16);break;}
        case 0xC22B06F181160A27ull:{
            Vector3 to{};memcpy(&to,args+2,16);
            if(scenario("CR_SURFACE")&&to.z>-.4f){
                static int probe=0;
                assert(std::abs(std::abs(to.x-1)+std::abs(to.y-5)-.35f)<.001f);
                result[0]=560+probe++;break;
            }
            assert(!camera&&args[5]==1&&to.x==1&&to.y>45&&to.y<46&&to.z<-21&&to.z>-23);
            result[0]=555;break;
        }
        case 0xAEF704E212175383ull:
            if(args[0]>=560&&args[0]<=563){
                *(uint64_t*)args[1]=args[0]!=563;
                *(Entity*)args[4]=Entity{args[0]==562?202ull:219ull,0};
                result[0]=2;break;
            }
            if(args[0]==555){
                ((Vector3*)args[3])->z=1;
                Vector3 at{1,5,0};
                memcpy((void*)args[2],&at,16);
                *(uint64_t*)args[1]=1;
                *(Entity*)args[4]=Entity{219,0};
                result[0]=2;break;
            }
            assert(n==6);result[0]=2;*(uint64_t*)args[1]=1;*(uint64_t*)args[4]=args[0];break;
        case 0xF7D1A79123E63D77ull:
            assert(camera&&skyline&&!preview&&n==4&&args[2]==1&&args[3]==0);
            assert(args[0]<211&&!ownedIds[args[0]]&&!removedIds[args[0]]);
            ++claims;ownedIds[args[0]]=!scenario("CR_NOCLAIM");break;
        case 0x341ECCCD9DD4E67Full:assert(args[0]<256);result[0]=ownedIds[args[0]];break;
        case 0x42E65B68B32C7387ull:case 0xE9D4698BB68E2D07ull:{
            auto copy=(Entity*)args[0];auto e=copy->a;
            assert(e<256&&ownedIds[e]&&!removedIds[e]);*copy={};
            if(id==0x42E65B68B32C7387ull){
                ++retries;if(!scenario("CR_REFUSE"))removedIds[e]=true;
            }else{++releases;ownedIds[e]=false;}
            break;
        }
        case 0xB24B442EEC7E6F09ull:result[0]=args[0]==211||(camera&&args[0]==210&&scenario("CR_OWNED"));break;
        case 0xF4F4E615D069188Dull:result[0]=202;break;
        case 0xD1F0E9882BD42914ull:assert(args[0]<256);result[0]=!removedIds[args[0]];break;
        case 0x7F07AEBCA854B5CFull:result[0]=args[0]==103;break;
        case 0x75A99B7EA928EC77ull:result[0]=scenario("CR_BENCH")?220:201;break;
        case 0x5C8A0210F5D85AB9ull:case 0x5F09479E79B97520ull:result[0]=args[0]==220;break;
        case 0x40A63F48119529C5ull:result[0]=args[0]%100==3;break;
        case 0x272487E09EC3EA2Aull:result[0]=args[0]%100==4||(args[0]==210&&(scenario("CR_LOST")||scenario("CR_PROJECT")));break;
        case 0xD225B15A307E896Eull:result[0]=args[0]<200;break;
        case 0xA03313B33C26950Bull:result[0]=args[0]>=200;break;
        case 0x73934974EDACB3CBull:result[0]=args[0]==102;break;
        case 0x566D8862467FF9E2ull:result[0]=1;break;
        case 0x2B53008BA76E353Aull:result[0]=args[0]==108;break;
        case 0x492847A4521D779Dull:result[0]=args[0]>=210?6:scenario("CR_NONE")?7:args[0]%100==5?7:args[0]==201?2:5;break;
        case 0x8832864DA60C0E9Aull:result[0]=args[0]==208;break;
        case 0xEA19D1F9563AA0E3ull:result[0]=3;break;
        case 0x8F49AC9944BF22DDull:
            if(args[0]==2)result[0]=int(args[2])==-1?1:(int(args[2])==1&&aboardNow()?8:0);
            if(args[0]==209&&int(args[2])==-1&&!removedIds[109])result[0]=109;
            break;
        case 0x066C9A3A33F10EBFull: case 0x73B58F071DF56F62ull:{
            assert(camera&&skyline&&samples==2&&!preview&&look.y>eye.y+100);
            Entity* copy=(Entity*)args[0];auto e=copy->a;
            assert((id==0x066C9A3A33F10EBFull?(e==101||e==109||(scenario("CR_BENCH")&&e==103)):(e==201||e==209||e==210))&&!removedIds[e]);
            *copy={};++clears;
            assert(ownedIds[e]||scenario("CR_NOCLAIM"));
            if(!((scenario("CR_REFUSE")||scenario("CR_RETRY")||scenario("CR_NOCLAIM"))&&e==201))removedIds[e]=true;
            break;
        }
        case 0xF06B837EB8A6338Cull:assert((clears||scenario("CR_STREAM"))&&!peopleFill&&samples==(normalRest?2:4));++peopleFill;fillFrame=frames;break;
        case 0xCFD94ED0E00FF24Bull:assert(peopleFill&&!carFill);++carFill;fillFrame=frames;break;
        case 0x01333AB0F11C0F28ull: case 0xA1E703CED8FE2FE2ull:
            assert((carFill||scenario("CR_STREAM"))&&camera&&look.y>eye.y+100);
            result[0]=id==0x01333AB0F11C0F28ull||(!scenario("CR_TIMEOUT")&&frames-fillFrame>=4);break;
        case 0x58807E9B3CC54789ull: case 0xC9BAE7E4AD0BA2FCull:
            assert(false && "Unexpected population or nearby entity query");break;
        case 0xB7CB1BED799F158Eull:result[0]=!camera&&!(returnFail&&blends==2);break;
        case 0x15B993B9A8320786ull:assert(!hud);assert(frames==((preview||reversePair)?20:13)+(menuTest?1:0));assert(!camera&&args[0]==0x019286A9);++opened;result[0]=12;break;
        case 0x1B6BD1B0CCD7EE98ull:if(args[1]){assert(args[2]==3500&&cues==1);++blends;}
            if(!args[0]&&args[1])assert(look.y>eye.y+70&&look.x<eye.x-30&&look.z<eye.z-70);
            camera=args[0]!=0;break;
        case 0x3AC92C60BBEA0759ull:result[0]=camera&&!failCamera;break;
        case 0x2802AEBAB1981F49ull:assert(args[0]==12);++closed;camera=false;break;
        case 0xC2AFEF69CD5E1C47ull:result[0]=args[0];break;
        case 0xE14D40F7F7B2B95Dull:result[0]=args[0]==8?(unrelated?77:passengerId()):preview?rest::Lucia:driverId();break;
        case 0x73B5B7451EC9235Dull:result[0]=2019;break;
        case 0x86154E53D2BB1703ull:result[0]=9;break;
        case 0x6471F11FF69D8A77ull:result[0]=1;break;
        case 0x3ABB7F5A20D02869ull:result[0]=20+ageWrites*2+(startClock+seconds)/86400;break;
        case 0x88FE2CC95483DAE3ull:{
            assert(n==3);
            if(args[0]==48){assert(step==5&&args[1]==0&&args[2]==0);ageWrites++;break;}
            assert(camera&&step==23&&args[0]==0&&args[2]<60);
            int delta=int(args[1]*60+args[2]);
            assert(delta>0&&delta<1600);
            assert(field<int>(array+0x30)==field<int>(obj+0x70));
            if(together&&!unrelated&&!leftSeat)assert(muted[1]&&muted[8]);
            ++clockCalls;
            if(drop&&clockCalls%5==0)break;
            seconds+=delta;
            if(!drop)assert(seconds==clockCalls*goal/int(nap::arc(goal,evening?16:startClock/3600)/250));
            field<int>(obj+0x58)=initial+lead+seconds;
            if(together){
                field<int>(obj+other+0x58)=initial+lead+seconds;
                if(stale)field<int>(obj+other+0x74)=field<int>(array+other+0x28)=meal-200;
            }
            break;
        }
        case 0x9AFE13AD1B3472EDull:result[0]=fast?1000:3500;break;
        case 0x9D4A0F7F49EFE541ull:result[0]=(lead+seconds+(evening?30:0))%60;break;
        case 0x8CECADBE873CCEE5ull:if(quiet&&step==3)break;[[fallthrough]];case 0xD69AB11FF2A2EE6Aull: result[0]=1;break;
        case 0x3D4E6E6637D30DF7ull:result[0]=step>=26?10:((evening?16*3600+19*60+30:startClock)+lead+seconds)/3600%24;break;
        case 0x47DC2440B1E9DDCEull:result[0]=(lead+seconds+(evening?19*60+30:startClock))/60%60;break;
        case 0x158C3F087DC97878ull:result[0]=115;break;
        case 0x04D21127C5AD3A60ull:assert(n==4&&step==23&&args[0]==3&&args[1]==0&&args[2]==0&&args[3]==0);writes++;break;
        case 0x6DEF2C9A2589560Cull:
            if(args[0]==202){result[0]=123;break;}
            result[0]=scenario("CR_SCOOTER")?bikeModels::key("mobilityscooter"):
                scenario("CR_BMX")?bikeModels::key("bmx"):0x460AE9E4BC7992D1ull;break;
        case 0x94C74948338D2A83ull:result[0]=scenario("CR_BIKE");break;
        case 0xE2DA35F466854298ull:if(quiet&&step==2)break;result[0]=args[0]==109||(args[0]==1&&(step<25||step>=27));break;
        case 0xE5D157829F6B52FEull:result[0]=args[0]==109?209:2;break;
        case 0x582C0998B0981713ull:result[0]=(step+frames)*250;break;
        case 0x6C660BB25792A0F9ull:
        case 0x4F1ED7B7E7660CD7ull:{
            Vector3 q{1912.789f,1246.579f,2.814f};
            // Exercise the lane fallback beyond the newly recovered curb stripes.
            if(step>=27)q={1996.f,1539.f,4.1f};
            if(id==0x6C660BB25792A0F9ull&&args[0]>=100){if(args[0]%100==6)q.x+=36;if(args[0]%100==7)q.z+=4;}
            if(n==4){Vector3 d;memcpy(&d,args+2,16);q.x+=d.x;q.y+=d.y;q.z+=d.z;}
            memcpy(result,&q,16);break;
        }
        case 0x03AC94F6EDA40B54ull:assert(n==4&&args[2]==2);result[0]=(step==24&&point==8)||(step>=27&&point>=9&&(point-9)%6<3);point++;break;
    }
    return result;
}
static int voices;
void logLine(const char* msg){
    if(strstr(msg,"developer shortcuts ")){
        assert(strstr(msg,scenario("CR_PUBLIC")?"shortcuts disabled":"shortcuts enabled"));
        puts(scenario("CR_PUBLIC")?"PASS: public shortcuts disabled":"PASS: local shortcuts enabled");
    }
    if(scenario("CR_PUBLIC"))assert(!strstr(msg,"F9")&&!strstr(msg,"fatigue test key"));
    if(normalRest)assert(!strstr(msg,"Pull Over & Rest scan ")&&!strstr(msg,"Pull Over & Rest bay ")&&!strstr(msg,"Pull Over & Rest removal "));
    if(strstr(msg,"gameplay input locked")){assert(!locked&&!camera&&!blocks);locked=true;}
    if(strstr(msg,"gameplay input restored")){assert(locked&&!camera);locked=false;unlockFrame=true;}
    if(locked)assert(!strstr(msg,"F9 received")&&!strstr(msg,"fatigue test key"));
    if(strstr(msg,"Pull Over & Rest nearby before-return")){
        assert(strstr(msg,scenario("CR_BAYS")?"peds=1 retained=0 cars=2 retained=1":"peds=1 retained=0 cars=1 retained=0"));
        assert(frames-fillFrame>=(scenario("CR_TIMEOUT")?14:scenario("CR_STREAM")?3:4));
    }
    if(strstr(msg,"Pull Over & Rest scan parked car ")){assert(!camera);parkedScan=true;}
    if(strstr(msg,"Pull Over & Rest skyline reached")){
        assert(camera&&!skyline&&look.y>eye.y+100&&look.z<eye.z);
        skyline=true;
    }
    if(strstr(msg,"Pull Over & Rest HUD six simultaneous")){assert(rows==6&&!freed);shown=true;}
    if(strstr(msg,"Pull Over & Rest passenger sleep timestamp written")){
        assert(!camera&&together&&!leftSeat&&!stale&&!unrelated&&!partnerWrite);
        assert(field<int>(array+other+0x30)==initial+lead+seconds);
        field<int>(obj+other+0x70)=initial+lead+seconds;
        field<unsigned>(obj+other+0x78)=256;
        partnerWrite=true;
    }
    if(strstr(msg,"Pull Over & Rest sleep applied after camera return")){
        assert(!camera&&blends==2&&!preview&&seconds==goal);
        assert(field<int>(array+0x30)==initial+lead+seconds);
        field<int>(obj+0x70)=initial+lead+seconds;
        field<unsigned>(obj+0x78)=256;
        ++writes;
    }
    if(strstr(msg,"Sleep marker saved"))foot=true;
    if(strstr(msg,"Time lapse verified")||strstr(msg,"Clock +48h verified"))verified=true;
    if(strstr(msg,"Pull Over & Rest voice ")){
        if(together)assert(bool(strstr(msg,"Pair"))==(!unrelated&&(!leftSeat||!voices)));
        assert(strstr(msg,(preview||reversePair)?"Lucia":"Jason")||strstr(msg,"Pair"));
        assert(voices?(strstr(msg,"Wake")||strstr(msg,"Short")):strstr(msg,"Nap"));++voices;
    }
    puts(msg);
}
void drawRect(float,float,float,float,uint32_t color){if(color==0x54f9a6ff||color==0x35e3ffff)++guideDots;}
void drawText(const char* msg,float,float,float,uint32_t,int){
    if(scenario("CR_PUBLIC"))assert(!strstr(msg,"F9"));
    assert(!strstr(msg,"Hold to rest")&&!strstr(msg,"Sleep marker saved"));
    if(strstr(msg,"Time lapse verified")||strstr(msg,"Clock +48h verified"))verified=true;
    assert(!strstr(msg,"Until morning")&&!strstr(msg,"1, 4 or 6 hours")&&!strstr(msg,"DURATION"));
    if(scenario("CR_SURFACE")&&strstr(msg,"35 cm")){
        assert(strstr(msg,"2 same   1 differ   1 unknown"));
        puts("PASS: surface comparison");ExitProcess(0);
    }
    if(strstr(msg,"Model   460AE9E4BC7992D1"))puts("PASS: surface model ID");
    if(strstr(msg,"Unsupported vehicle"))unsupported=true;
    // The garage is mapped even without supplemental dividers.
    if(strstr(msg,scenario("CR_ENHANCED")?"Painted bay":"Mapped parking row"))candidate=true;
    if(strstr(msg,"Possible parallel bay"))parallel=true;
    if(strstr(msg,"Road overlap"))blocked=true;
    if(strstr(msg,"Sleep marker saved"))foot=true;
}
void scriptWait(DWORD){
    // Every menu and sequence frame, including the handoff and the
    // entire return blend, must block both controls. None after closing.
    bool suppress=(shown&&rows>freed)||(voices==1&&!closed);
    assert(itemBlocks==(suppress?2:0));
    itemBlocks=0;
    assert(blocks==((locked||unlockFrame)?_countof(restControls::actions):0));
    if(voices==1&&!closed)assert(locked);
    if(unlockFrame)assert(closed);
    blocks=0;unlockFrame=false;
    if(scenario("CR_SURFACE")&&step==26){
        static int extra=0;
        assert(++extra<30);Sleep(30);return;
    }
    if(scenario("CR_PUBLIC")&&step==2){
        assert(!foot&&!camera&&!writes&&!ageWrites&&!voices&&guideDots>0);
        puts("PASS: F9 combinations ignored with diagnostics on");
        ExitProcess(0);
    }
    if(quiet&&step>=2&&step<=4){
        if(step==4){
            assert(point==9&&!parkedScan&&pollCalls>6);
            char name[64];sprintf_s(name,"Local\\CarRestLive_%lu",GetCurrentProcessId());
            HANDLE map=OpenFileMappingA(FILE_MAP_READ,FALSE,name);assert(map);
            auto view=(const char*)MapViewOfFile(map,FILE_MAP_READ,0,0,4096);assert(view);
            assert(*(const LONG*)view>0&&!(*(const LONG*)view&1));
            assert(strstr(view+16,"overlay=0")&&strstr(view+16,"wide=")&&strstr(view+16,"sleep="));
            UnmapViewOfFile(view);CloseHandle(map);
            puts("PASS: live parking snapshot with overlay off");
            puts("PASS: parking checks resume on stop");
            ExitProcess(0);
        }
        assert(!point&&!parkedScan&&pollCalls==(step==2?2u:6u));
        printf("PASS: quiet poll %d calls=%u no road probes or scans\n",step,pollCalls);
        pollCalls=0;

    }
    if(bike){
        assert(!point&&!opened&&!rows&&!added&&!writes&&!ageWrites&&!clockCalls&&!voices&&!parkedScan);
        if(step==23&&frames==2){
            assert(unsupported&&!candidate&&!locked);
            puts("PASS: excluded ride, no prompt, shortcut, clock or sleep");
            ExitProcess(0);
        }
    }else if(step==23&&scenario("CR_NATIVE_A")&&rows==6&&!freed&&!frames){
        // Releasing A alone does not force another scan.
        assert(point==0||point==9);
    }else if(!quiet&&step>=2&&step<=24)assert(point==9);
    if(step>=27)assert(point==21);
    point=0;
    if(step==0){
        partialHud=GetEnvironmentVariableA("CARREST_PARTIAL_HUD",nullptr,0)>0;
        fast=GetEnvironmentVariableA("CARREST_FAST",nullptr,0)>0;
        drop=GetEnvironmentVariableA("CARREST_DROP",nullptr,0)>0;
        evening=GetEnvironmentVariableA("CARREST_EVENING",nullptr,0)>0;
        if(evening){initial=rest::epoch(2019,9,20,16,19,30);meal=initial-300000;}
        if(GetEnvironmentVariableA("CARREST_MIDNIGHT",nullptr,0)){
            startClock=7*3600;initial=rest::epoch(2019,9,20,7,0,0);meal=initial-300000;
        }
        if(GetEnvironmentVariableA("CARREST_OVERNIGHT",nullptr,0)){
            startClock=21*3600+51*60;initial=rest::epoch(2019,9,20,21,51,0);meal=initial-300000;
        }
        fixture();
        bike=scenario("CR_BIKE")||scenario("CR_BMX")||scenario("CR_SCOOTER");
        quiet=scenario("CR_QUIET");
        if(quiet){++step;return;}
        normalRest=scenario("CR_NORMAL");
        if(!normalRest)handler(VK_CONTROL,1,0,0,0,0,0);if(!normalRest)handler('K',1,0,0,0,0,0);handler(VK_CONTROL,1,0,0,0,0,1);
        char m[10]{};
        if(GetEnvironmentVariableA("CARREST_MENU",m,10)){
            menuTest=atoi(m);goal=nap::seconds(menuTest-1,startClock);
            if(menuTest==2){
                field<int>(obj+0x70)=field<int>(array+0x30)=initial-7200;
                field<unsigned>(obj+0x78)=256;
            }
        }
    }
    // Ordinary world time advances between updates in this late-afternoon run.
    if(evening&&camera&&clockCalls>0&&clockCalls<52)seconds+=4;
    if(step==0)ageTest=GetEnvironmentVariableA("CARREST_SIM_AGE",nullptr,0)>0;
    if(!step){returnFail=GetEnvironmentVariableA("CARREST_RETURN_FAIL",nullptr,0)>0;lapse=GetEnvironmentVariableA("CARREST_LAPSE",nullptr,0)>0;preview=GetEnvironmentVariableA("CARREST_PREVIEW",nullptr,0)>0;failCamera=GetEnvironmentVariableA("CARREST_FAIL",nullptr,0)>0;}
    if(step==23&&scenario("CR_NATIVE_A")&&rows==6&&!freed&&!frames){
        static bool guarded=false;
        if(!guarded){guarded=true;return;}
    }
    if(step==23&&!ageTest&&frames<180)++frames;
    else ++step;
    if(fast&&step==23&&frames<=27){
        lead=frames*15;
        field<int>(obj+0x58)=initial+lead;
    }
    if(step==49){
        if(menuTest&&!scenario("CR_UNAVAILABLE"))assert(parkedScan!=normalRest);
        if(!normalRest){assert(projected>0&&guideDots>0);puts("PASS: diagnostic parking guide");}
        assert(!muted[1]&&!muted[8]);
        assert(chatSeen==scenario("CR_CHAT"));
        if(together){
            assert(partnerWrite==(!leftSeat&&!stale&&!unrelated&&!returnFail&&!missingPartner));
            if(!partnerWrite)assert(field<int>(array+other+0x30)==initial-190000);
            assert(field<int>(array+other+0x28)==meal-(stale?200:300));
            puts("PASS: passenger identity, continuity and independent sleep and food records");
        }
        assert(!locked);puts("PASS: frame input lock and restoration");
        assert(skyline==bool(opened&&!failCamera));
        int expected=skyline&&!preview&&!scenario("CR_VISIBLE")&&!scenario("CR_UNAVAILABLE");
        assert(claims==clears);
        assert(retries==int(scenario("CR_REFUSE")||scenario("CR_RETRY")));
        assert(releases==int(scenario("CR_REFUSE")));
        int refill=expected&&!scenario("CR_NOCLAIM")&&!scenario("CR_REFUSE")&&!scenario("CR_NONE");
        assert(clears==((scenario("CR_BAYS")||scenario("CR_BENCH")||scenario("CR_LOST"))?5:4)*expected*!scenario("CR_NONE")*!scenario("CR_STREAM")&&peopleFill==refill&&carFill==refill*!scenario("CR_STREAM")&&samples==(normalRest?expected*2:expected*4+refill*2));
        if(scenario("CR_LOST")){assert(removedIds[210]);puts("PASS: parked car missing from skyline list recovered");}
        if(scenario("CR_OWNED")||scenario("CR_PROJECT")){assert(!removedIds[210]);puts("PASS: parked car rechecked and protected");}
        puts("PASS: skyline and guarded refresh");
        puts("PASS: frame-by-frame held-item suppression and release");
        if(fast){assert(lead==405&&writes==1);puts("PASS: 405 in-game seconds before overhead at 60x, full rest");}
        if(menuTest){
            assert(rows==6&&freed==rows&&enabledCount==0);
            if(scenario("CR_NATIVE_A")){
                assert(priorities==6);
                puts("PASS: native A, no light requests, six simultaneous controller choices");
            }
            assert(shown&&completed==1);assert(mainReset);
            if(scenario("CR_NATIVE_A")){
                // Release the opening A hold, then abort one separate choice.
                assert(rowReset==2&&resetMask==(16u|(menuTest==1?2u:1u)));
            }else assert(rowReset==1);
            assert(added&&removed&&added==removed+(hud!=0));
            puts("PASS: HUD registration, native choices, cleanup");
        }
        if(menuTest==6){assert(!opened&&!seconds&&!writes&&!voices);puts("PASS: cancelled rest menu");ExitProcess(0);}
        if(lapse)assert(verified);
        assert(seconds==((lapse||!preview)&&!ageTest&&!failCamera?goal:0)&&blends==(ageTest?0:failCamera?1:2));
        assert(voices==(ageTest?0:failCamera||returnFail||chatSeen?1:2));

        if(!drop&&opened)assert(musicSamples>0);
        assert(bedPlays==opened&&bedStops==(drop?0:opened));
        assert(cues==opened&&stops==cues);
        assert(!camera&&opened==closed&&opened==(ageTest?0:1));
        assert((normalRest||(candidate&&blocked&&foot&&parallel))&&(ageTest?(verified&&ageWrites==1&&writes==0):(writes==(preview||failCamera||returnFail?0:1)&&ageWrites==0)));
        assert(field<int>(array+0x28)==meal&&field<int>(obj+0x74)==meal);
        if(ageTest||preview||failCamera||returnFail)assert(field<int>(array+0x30)==initial-180000);
        if(clockCalls)printf("PASS: %d paced updates, %d seconds, rest writes %d\n",clockCalls,seconds,writes);
        puts("PASS: release ASI, rest and fatigue controls, mismatched timers rejected, hunger untouched");
        ExitProcess(0);
    }
    if(quiet){Sleep(270);return;}
    if(scenario("CR_PUBLIC")&&step==2){
        for(int mods=0;mods<4;++mods){
            handler(VK_SHIFT,1,0,0,0,0,!(mods&1));
            handler(VK_CONTROL,1,0,0,0,0,!(mods&2));
            handler(VK_F9,1,0,0,0,0,0);
            handler(VK_F9,1,0,0,0,1,1);
        }
        Sleep(270);
        return;
    }
    if(step>=2){
        if(menuTest&&step==23&&frames<=1){
            if(!frames){
                handler(VK_SHIFT,1,0,0,0,0,1);
                handler('E',1,0,0,0,0,0);Sleep(850);
            }else{
                assert(shown);handler('E',1,0,0,0,1,1);
                if(menuTest==6){Sleep(300);handler(VK_F9,1,0,0,0,0,0);handler(VK_F9,1,0,0,0,1,1);}
            }
            return;
        }
        if(preview&&step==23&&frames<=1){
            handler(VK_SHIFT,1,0,0,0,0,!lapse);
            handler(VK_LCONTROL,1,0,0,0,0,1);
            handler(VK_F9,1,0,0,0,0,0);
            if(!frames)Sleep(lapse?1550:850);
            handler(VK_F9,1,0,0,0,1,0);
            handler(VK_F9,1,0,0,0,1,1);
            return;
        }
        bool age=ageTest&&(step==4||step==5||step==7||step==8);
        bool test=age||step==2||(step==23&&frames<=1)||step==24||step==48;
        handler(VK_SHIFT,1,0,0,0,0,!age&&(test||step>=24));
        handler(VK_LCONTROL,1,0,0,0,0,!test);
        handler(VK_F9,1,0,0,0,0,0);
        handler(VK_F9,1,0,0,0,1,0);
        handler(VK_F9,1,0,0,0,1,1);
        handler(VK_LCONTROL,1,0,0,0,1,1);
    }
}
extern "C" __declspec(dllexport) void simulate(){_set_error_mode(_OUT_TO_STDERR);assert(entry&&handler);entry();}









