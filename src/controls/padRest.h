#include "padHold.h"
struct PadRest {
    using Read=BOOL(*)(VhPad*);
    using Block=void(*)(uint32_t);
    Read read=nullptr;
    Block block=nullptr;
    PadHold hold;
    bool active=false,connected=false;
    std::atomic_bool keyboard{false};
    void init(){
        auto dll=GetModuleHandleW(L"ViceHook.dll");
        read=reinterpret_cast<Read>(GetProcAddress(dll,"getPadState"));
        block=reinterpret_cast<Block>(GetProcAddress(dll,"blockGameInput"));
    }
    void switchTo(bool pad){
        if(pad==active)return;
        active=pad;hold.reset();
        if(pad){restPrompt.clear();durations.clear();menu.holding=0;}
        logLine(pad?"Pull Over & Rest controller HUD active / hold B":"Pull Over & Rest keyboard HUD active");
    }
    void tick(){
        if(!read||!block)return;
        VhPad state{};
        bool was=connected;
        connected=read(&state)!=FALSE;
        bool keyDown=keyboard.exchange(false);
        if(!connected){
            if(active){menu.close();switchTo(false);}
            return;
        }
        if(keyDown)switchTo(false);
        else if(!was||state.buttons||state.leftTrigger>32||state.rightTrigger>32||
                abs(int(state.thumbLX))>10000||abs(int(state.thumbLY))>10000||
                abs(int(state.thumbRX))>10000||abs(int(state.thumbRY))>10000)switchTo(true);
        if(!active)return;
        if(!menu.ready||inputLocked.load()){hold.reset(state.buttons&0x300f);return;}
        // Capture B before the game can start its door action. A short release
        // requests the driver door once. A completed hold only opens Rest.
        if(menu.open||(state.buttons&0x2000)){
            block(VH_BLOCK_PAD_NAV);
            if(state.buttons&0x2000)blockDoor();
        }
        int action=hold.tick(state.buttons,menu.open,MISC::GET_GAME_TIMER());
        if(action==7)tapDoor();
        else if(action==6){menu.open=true;logLine("Pull Over & Rest controller Rest opened");}
        else if(action==5)menu.close();
        else if(action>=0){menu.choice=action;menu.confirm=true;}
    }
    void draw(){
        if(!active||!menu.ready)return;
        static constexpr const char* labels[]={"1 HOUR","4 HOURS","6 HOURS","MORNING","NIGHT","CANCEL","REST"};
        static constexpr const char* buttons[]={"UP","DOWN","LEFT","A","RIGHT","B","B"};
        for(int i=menu.open?0:6;i<(menu.open?6:7);++i){
            float y=.864f-(menu.open?5-i:0)*.046f;
            drawRect(.804f,y,.159f,.041f,0x0b111be0);
            drawText(labels[i],.816f,y+.010f,.019f,0xffffffff,0);
            drawText(buttons[i],.953f,y+.010f,.018f,0x9eefffff,2);
            if(hold.button==PadHold::keys[i==6?5:i])
                drawRect(.804f,y+.038f,.159f*hold.progress,.003f,0x81f7c8ff);
        }
        drawText(menu.open?"HOLD TO SELECT":"HOLD B   /   TAP FOR DOOR",.963f,.914f,.013f,0xffffffff,2);
    }
} padRest;
