#define NOMINMAX
#include <windows.h>
#include "verifyProcess.h"
#include <cstdio>
#include <cstdint>
#include <vector>
#include <map>
#include <cmath>
#include <cwchar>
#define CARREST_READONLY
#include "../../src/rest/rest.h"
HANDLE rest::readOnlyGame;
int main(int argc,char**argv){
 if(argc!=2)return 1;
 HANDLE h=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,atoi(argv[1]));
 if(!verifyProcess(h))return 2;
 rest::readOnlyGame=h;

 static unsigned buf[16384];
 int hits=0,blocks=0;
 for(auto base=rest::first;base<rest::limit;base+=sizeof(buf)){
    SIZE_T n=0;if(!ReadProcessMemory(h,(void*)base,buf,sizeof(buf),&n)||n!=sizeof(buf))continue;
    ++blocks;
    for(unsigned i=1;i<16384;i+=2){
        auto id=buf[i];
        if(id!=rest::Jason&&id!=rest::Lucia)continue;
        auto obj=base+(i-1)*4;
        unsigned tag=0;int tick=0,sleep=0,meal=0;
        ++hits;if(!ReadProcessMemory(h,(void*)(obj+12),&tag,4,&n)||tag!=(id==rest::Jason?0x25350e5cu:0xb3634b85u))continue;
        ReadProcessMemory(h,(void*)(obj+0x58),&tick,4,&n);ReadProcessMemory(h,(void*)(obj+0x70),&sleep,4,&n);ReadProcessMemory(h,(void*)(obj+0x74),&meal,4,&n);
        auto x=rest::find(id,tick);
        printf("%x %llx valid=%d tick=%d sleep=%d meal=%d slot=%llx\n",id,obj,x.valid,tick,sleep,meal,x.slot);
    }
 }
 printf("blocks=%d hits=%d\n",blocks,hits);CloseHandle(h);
 return 0;
}
