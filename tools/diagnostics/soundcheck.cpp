#include <windows.h>
#include "verifyProcess.h"
#include <tlhelp32.h>
#include <cstdio>
#include <cstdint>
using A=uintptr_t;
HANDLE proc;
template<class T> T rd(A p){
 T x{};SIZE_T n=0;
 if(!ReadProcessMemory(proc,(void*)p,&x,sizeof x,&n)||n!=sizeof x)return {};
 return x;
}
int main(int argc,char**argv){
 if(argc!=2)return 1;
 auto pid=atoi(argv[1]);
 proc=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid);
 if(!verifyProcess(proc))return 2;
 auto h=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,pid);
 MODULEENTRY32W e{sizeof e};A image=0;
 for(bool ok=Module32FirstW(h,&e);ok;ok=Module32NextW(h,&e))if(!_wcsicmp(e.szModule,L"larp-image-b99f876b74d4a77f.dll"))image=A(e.modBaseAddr);
 CloseHandle(h);if(!image)return 3;
 auto mgr=rd<A>(image+0x764e3d0);
 auto base=rd<A>(mgr+0x58);
 auto count=rd<unsigned short>(mgr+0x60);
 printf("sound banks %u\n",count);
 for(int i=0;i<16;i++){
  auto slot=image+0xaa52808+i*128;
  auto group=rd<A>(slot+0x18);
  if(!group)continue;
  auto set=rd<A>(group+0x28);
  auto n=rd<unsigned>(set+13);
  printf("cue=%08x group=%08x entries=%u active=%d\n",rd<unsigned>(slot+16),rd<unsigned>(group+16),n,!!rd<A>(slot+40));
  for(unsigned j=0;j<n&&j<8;j++){
   auto id=rd<unsigned>(set+17+j*8),val=rd<unsigned>(set+21+j*8);
   auto bank=val>>24,off=val&0xffffff;
   if(bank>=count)continue;
   auto row=base+bank*0xf8, data=rd<A>(row+16);
   printf("%08x bank=%u size=%u offset=%u class=%u header=%08x\n",id,bank,rd<unsigned>(row+24),off,rd<unsigned char>(data+off),rd<unsigned>(data));
  }
 }
 CloseHandle(proc);
}
