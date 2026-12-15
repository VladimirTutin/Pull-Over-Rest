#include <cassert>
#include <cstdio>
#include <initializer_list>
#define TRUE 1
#define FALSE 0
unsigned keys[256]{},pressed=0;
int allocated=0,deleted=0;
bool nativeExists(unsigned long long){return true;}
struct RestAction{static bool supported(){return true;}bool pad(){return true;}} restPrompt;
int resets=0,timed=0;bool promptDown=false,edge=false;
void logLine(const char* msg){puts(msg);}
bool allowFaces=false;
int priorityCount=0;
namespace HUD{
bool _UI_PROMPT_IS_PRESSED(int){return promptDown;}
void _UI_PROMPT_SET_STANDARD_MODE(int,int){++resets;}
void _UI_PROMPT_SET_PRIORITY(int,int level){assert(level==3);++priorityCount;}
int _UI_PROMPT_REGISTER_BEGIN(){return ++allocated;}
int _UI_PROMPT_SET_CONTROL_ACTION(int h,unsigned k){keys[h]=k;return 0;}
void _UI_PROMPT_REGISTER_END(int){}
bool _UI_PROMPT_IS_VALID(int h){return keys[h]!=0;}
void _UI_PROMPT_SET_VISIBLE(int,int){}
void _UI_PROMPT_SET_ENABLED(int,int){}
void _UI_PROMPT_DELETE(int h){keys[h]=0;++deleted;}
bool _UI_PROMPT_IS_ENABLED(int){return true;}
bool _UI_PROMPT_HAS_HOLD_MODE_COMPLETED(int h){return keys[h]==pressed;}
}
namespace vh{template<class T> void invoke(unsigned long long id,int,int ms){if(id==0x8790E747CED66069ull)timed=ms;}}
namespace PAD{bool IS_CONTROL_JUST_RELEASED(int,unsigned){return edge;}bool IS_CONTROL_PRESSED(int,unsigned key){return key==pressed;}void DISABLE_CONTROL_ACTION(int,unsigned,int){}}
namespace cleanup{
void remember(int,int){}
bool hourText(int,int,bool){return true;}
int state(int h){
    if(h<=6&&!allowFaces)return keys[h]==0xe3bf959bu||keys[h]==0xd51b784fu?0:64;
    return 64;
}
}
#include "../src/controls/holdReset.h"
#include "../src/rest/durations.h"
int main(){
 for(int ms:{400,800}){
  HoldReset ring,other;
  for(int frames:{1,2,6,12,1}){
   int before=resets;
   pressed=1;
   for(int i=0;i<frames;i++)assert(!ring.update(1,1,ms));
   pressed=0;
   assert(ring.update(1,1,ms)&&timed==ms);
   assert(!ring.update(1,1,ms)&&!other.update(2,2,ms)&&resets==before+1);
   promptDown=true;assert(!ring.update(1,1,ms));
   promptDown=false;assert(ring.update(1,1,ms));
   edge=true;assert(ring.update(1,1,ms));edge=false;
  }
 }
 puts("PASS: repeated early releases, missing edges, prompt-only presses, independent 400/800ms rings");
 for(int p=1;p<=3;p++){
  allocated=deleted=0;pressed=0;durations.start();
  for(int i=0;i<8;i++)assert(durations.poll()==-1);
  assert(priorityCount==6);
  assert(durations.page==1);
  priorityCount=0;
  for(int n=1;n<p;n++){
   pressed=0;assert(durations.poll()==-1);
   pressed=0x5181713d;assert(durations.poll()==-1);
   assert(durations.poll()==-1&&durations.page==n+1);
  }
  pressed=0x3b24c470;assert(durations.poll()==5);
  durations.clear();assert(allocated==deleted);
 }
 allowFaces=true;
 for(int choice:{0,1,2,3,4,5}){
  allocated=deleted=0;pressed=0;durations.start();
  for(int i=0;i<20;i++)assert(durations.poll()==-1);
  assert(!durations.page&&allocated==6&&!deleted);
  constexpr unsigned hudOrder[]={0x84543902u,0xf19be385u,0xd51b784fu,0xe3bf959bu,0x5181713du,0x3b24c470u};
  for(int i=0;i<6;i++)assert(keys[i+1]==hudOrder[i]);
  pressed=hudOrder[choice];assert(durations.poll()==choice);
  durations.clear();assert(allocated==deleted);
 }
 puts("PASS: priority, six face layout, persistent suppression, fallback pages, A guard, B cancel");
}
