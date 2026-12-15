// This image evaluates the root fallback at 4dda0f0, then propagates
// HIDE (2) or ANIMATED_HIDE (8) to descendants at 4f4e2c0.
// Leave current state and all child rules to the game.
struct FlightHud {
    struct Node {volatile LONG current,pending,fallback;int index;};
    struct Tree {char pad[32];Node* slots[125];unsigned generation;};
    static_assert(offsetof(Tree,generation)==0x408);
    Tree** source=nullptr;
    Tree* tree=nullptr;
    Node* root=nullptr;
    bool take(Tree** ptr){
        if(root||!ptr||!*ptr)return false;
        Tree* t=*ptr;
        Node* r=t->slots[0];
        if(!r||r->index||!t->slots[34]||t->slots[34]->index!=34||
           r->current!=1||r->pending!=1||r->fallback!=1)return false;
        if(InterlockedCompareExchange(&r->fallback,8,1)!=1)return false;
        source=ptr;tree=t;root=r;
        InterlockedCompareExchange(&r->pending,8,1);
        return true;
    }
    bool same()const{return root&&*source==tree&&tree->slots[0]==root&&!root->index;}
    void restore(){
        __try{
            if(same()&&InterlockedCompareExchange(&root->fallback,1,8)==8)
                InterlockedCompareExchange(&root->pending,1,8);
        }__except(EXCEPTION_EXECUTE_HANDLER){}
        root=nullptr;source=nullptr;tree=nullptr;
    }
#ifndef HUD_TEST
    void start(){
        uintptr_t base=uintptr_t(GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll"));
        bool applied=false;
        __try{
            if(base&&getGameVersion()==0x6af783d4)
                applied=take(reinterpret_cast<Tree**>(base+0x78aeed0));
        }__except(EXCEPTION_EXECUTE_HANDLER){restore();}
        logLine(applied?"Pull Over & Rest HUD fade requested":"Pull Over & Rest HUD override skipped");
    }
    void finish(){
        __try{
            if(same())logLine(root->current==8?"Pull Over & Rest HUD hidden at return":"Pull Over & Rest HUD hide unconfirmed");
        }__except(EXCEPTION_EXECUTE_HANDLER){}
        restore();
    }
#endif
} flightHud;
