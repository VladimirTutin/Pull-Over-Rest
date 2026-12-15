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
 int tick=0;
 if(!rest::fetch(0x284408e58ull+0x58,tick))return 3;
 auto x=rest::find(rest::Jason,tick);
 printf("validated %d time %d slept %d ate %d tired %d hungry %d\n",x.valid,x.clock,x.slept,x.ate,x.tired,x.hungry);
 CloseHandle(h);
 return x.valid?0:4;
}
