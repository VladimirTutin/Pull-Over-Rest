// Based on the story prompt constructor (48391b87, function 127e4).
// Only use script-fiber calls. The HUD owns positioning, key glyph and hold ring.
#include "../controls/holdReset.h"
struct RestAction {
    static constexpr unsigned keyboard=0xb73bca77u,controller=0x5181713du;
    unsigned control=keyboard;
    bool pad()const{return control==controller;}
    static unsigned device(){
        return nativeExists(0xD81D48E75A8E2B98ull)&&!PAD::IS_USING_KEYBOARD_AND_MOUSE(0)?controller:keyboard;
    }
    HoldReset ring;
    int id=0;
    bool attempted=false,enabled=false;
    static bool supported(){
        if(getGameVersion()!=0x6af783d4)return false;
        for(auto h:{0xA5AE6BE6FB06821Bull,0x5DD527460855D969ull,0x6B5F7DA74ACAD48Bull,
            0x62CFE87AB90C8339ull,0x8790E747CED66069ull,0x22EA7656CB8B9604ull,
            0xB2EC30A6FF121772ull,0xC59CF2DE75F04B2Full,0x021F8A118EDEA533ull,
            0x4A7480D7F2FF1220ull,0xBF10F9E81F09A0F9ull})
            if(!nativeExists(h))return false;
        return true;
    }
    void clear(){
        if(id&&HUD::_UI_PROMPT_IS_VALID(id)){
            HUD::_UI_PROMPT_SET_VISIBLE(id,FALSE);
            HUD::_UI_PROMPT_SET_ENABLED(id,FALSE);
            HUD::_UI_PROMPT_DELETE(id);
            logLine("Pull Over & Rest HUD prompt removed");
        }
        if(id)cleanup::remember(0,0);
        id=0;ring={};attempted=enabled=false;
    }
    bool tick(bool show){
        if(!show){clear();return false;}
        unsigned action=device();
        if(action!=control){clear();control=action;}
        if(!attempted){
            attempted=true;
            if(!supported()){logLine("Pull Over & Rest HUD unavailable / keyboard only");return false;}
            int handle=HUD::_UI_PROMPT_REGISTER_BEGIN();
            if(!handle||handle==-1){logLine("Pull Over & Rest HUD registration failed");return false;}
            int slot=HUD::_UI_PROMPT_SET_CONTROL_ACTION(handle,control);
            vh::invoke<void>(0x62CFE87AB90C8339ull,handle,0x36118290); // Rest
            vh::invoke<void>(0x8790E747CED66069ull,handle,800); // timed hold
            HUD::_UI_PROMPT_REGISTER_END(handle);
            if(!HUD::_UI_PROMPT_IS_VALID(handle)){logLine("Pull Over & Rest HUD invalid after registration");return false;}
            id=handle;
            if(slot<0||slot>=4){
                clear();attempted=true;logLine("Pull Over & Rest HUD control unavailable");return false;
            }
            HUD::_UI_PROMPT_SET_ENABLED(id,TRUE);
            HUD::_UI_PROMPT_SET_VISIBLE(id,TRUE);
            cleanup::remember(0,id);
            logLine(pad()?"Pull Over & Rest HUD Rest registered / native A / 800 ms":"Pull Over & Rest HUD Rest registered / context / 800 ms");
        }
        if(!id)return false;
        if(!HUD::_UI_PROMPT_IS_VALID(id)){
            id=0;enabled=false;logLine("Pull Over & Rest HUD prompt expired");return false;
        }
        bool on=HUD::_UI_PROMPT_IS_ENABLED(id)!=0;
        if(enabled!=on){enabled=on;logLine(on?"Pull Over & Rest HUD enabled":"Pull Over & Rest HUD disabled");}
        if(ring.update(id,control,800))return false;
        if(!enabled||!HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(id))return false;
        logLine("Pull Over & Rest HUD hold complete");clear();return true;
    }
} restPrompt;
