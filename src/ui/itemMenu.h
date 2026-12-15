// Player actions have their own prompt pointers (36d4d20), separate from
// script handles. Never pass a player pointer to a script-handle native.
struct ItemMenu {
    using A=uintptr_t;
    struct Target {unsigned action,control;};
    static constexpr Target targets[]={
        {0x0735956d,0x201dd},{0x25d7ad80,0x201dd},{0x40586182,0x2023d}
    };
    struct Saved {A owner,prompt;unsigned label;};
    Saved saved[3]{};
    unsigned previous=~0u;
    // UI_PROMPT_SET_VISIBLE (5088f0 -> 42de50) changes only visible
    // and dirty. Preserve all other flags, including changes by the game.
    static bool visibility(volatile char* p,bool show){
        char old=*p;
        if(bool(old&1)==show)return false;
        char next=char((old&~3)|2|int(show));
        return _InterlockedCompareExchange8(p,next,old)==old;
    }
    unsigned apply(A base,A mgr,bool show){
        unsigned count=*(unsigned*)(mgr+0xac);
        if(count>512)return 0;
        unsigned found=0;
        for(unsigned i=0;i<count;i++){
            A owner=*(A*)(mgr+0xb0+8*i);
            if(!owner||*(A*)owner!=base+0x64b1d60)continue;
            for(int j=0;j<3;j++){
                auto t=targets[j];
                if(*(unsigned*)(owner+0x24)!=t.action||*(unsigned*)(owner+0x2e8)!=t.control)continue;
                A prompt=*(A*)(owner+0x1f0);
                if(!prompt||*(unsigned*)(prompt+0x30)!=t.control||*(unsigned*)(prompt+0x40)!=1)continue;
                A mode=*(A*)(prompt+0xc40);
                if(!mode)mode=prompt+0xc08;
                if(*(A*)(mode+8)!=prompt+0x30||*(A*)(owner+0x1f0)!=prompt)continue;
                auto& old=saved[j];
                unsigned label=*(unsigned*)(prompt+0xb60);
                if(show&&(old.owner!=owner||old.prompt!=prompt||old.label!=label))continue;
                if(visibility((volatile char*)(prompt+0x124),show)&&!show)old={owner,prompt,label};
                if(old.prompt==prompt&&old.owner==owner)found|=1u<<j;
            }
        }
        return found;
    }
    unsigned update(A base,bool show){
        if(!base)return 0;
        __try{
            A mgr=*(A*)(base+0xa9b3e18);
            if(mgr)return apply(base,mgr,show);
        }__except(EXCEPTION_EXECUTE_HANDLER){}
        return 0;
    }
    void restore(A base){
        if(previous==~0u)return;
        update(base,true);
        for(auto& s:saved)s={};
        previous=~0u;
    }
#ifndef HUD_TEST
    void tick(){
        // These are the two actions in the held-item group, not raw Q/R.
        // Game control disables expire automatically on the next frame.
        if(nativeExists(0xF863094301664992ull)){
            PAD::DISABLE_CONTROL_ACTION(0,0xb3faec5au,TRUE);
            PAD::DISABLE_CONTROL_ACTION(0,0xa9f2f468u,TRUE);
        }
        unsigned mask=update(cleanup::image,false);
        if(previous!=mask){
            char msg[96];sprintf_s(msg,"Pull Over & Rest held-item visibility mask %x",mask);
            logLine(msg);previous=mask;
        }
    }
#endif
} itemMenu;
