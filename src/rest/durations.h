#include "../controls/padPages.h"
struct DurationActions {
    static constexpr unsigned controls[]={0x760a9c6fu,0x84543902u,0xf19be385u,0x5181713du,0xb73bca77u,0x3b24c470u};
    bool pad=false;
    int page=0;
    padPages::Visibility visibility;
    int count()const{return page?4:6;}
    int choice(int i)const{
        return pad?padPages::pages[page][i]:i;
    }
    unsigned binding(int i)const{
        return pad?padPages::binding(page,i):controls[i];
    }
    static constexpr int labels[]={int(0xb193d583u),int(0xe640a70cu),0x49ecee63,int(0xb0a67b9fu),0x22b4cdf1,0x34b5c157};
    static constexpr int legacyNext=0x5b6ff2a2;
    static bool known(unsigned label){
        for(int v:labels)if(unsigned(v)==label)return true;
        return label==legacyNext;
    }
    int ids[6]{};
    HoldReset rings[6]{};
    bool active=false,failed=false;
    unsigned last=~0u,held=0;
    static_assert([]{
        for(int i=0;i<6;i++)for(int j=0;j<i;j++)
            if(controls[i]==controls[j]||labels[i]==labels[j])return false;
        return true;
    }());
    void release(){
        for(int i=0;i<count();i++){
            int h=ids[i];if(!h)continue;
            if(HUD::_UI_PROMPT_IS_VALID(h)){
                HUD::_UI_PROMPT_SET_VISIBLE(h,FALSE);
                HUD::_UI_PROMPT_SET_ENABLED(h,FALSE);
                HUD::_UI_PROMPT_DELETE(h);
            }
            cleanup::remember(i+1,0);ids[i]=0;rings[i]={};
        }
        active=false;held=0;last=~0u;
    }
    void clear(){release();failed=false;page=0;visibility={};}
    void fail(){
        release();failed=true;
        logLine("Pull Over & Rest choices unavailable / closed without rest");
    }
    void start(){
        if(active||failed)return;
        if(!RestAction::supported()||!nativeExists(0x6A8DA5B50C5DE432ull))return fail();
        pad=restPrompt.pad();
        if(pad)held|=padPages::openingHold(page);
        else logLine("Pull Over & Rest six / keyboard");
        bool priority=pad&&!page&&nativeExists(0x2F2E9D7635DB0AD7ull);
        if(pad&&!page){
            logLine("Pull Over & Rest six / Down Left Y X A B");
            logLine(priority?"Pull Over & Rest native prompt priority 3":"Pull Over & Rest native priority unavailable");
        }
        unsigned expanded=0;
        for(int i=0;i<count();i++){
            int action=choice(i);
            if(action<0)continue;
            int h=HUD::_UI_PROMPT_REGISTER_BEGIN();
            if(!h||h==-1)return fail();
            int slot=HUD::_UI_PROMPT_SET_CONTROL_ACTION(h,binding(i));
            if(priority)HUD::_UI_PROMPT_SET_PRIORITY(h,3);
            int label=action==6?legacyNext:labels[action];
            vh::invoke<void>(0x62CFE87AB90C8339ull,h,label);
            vh::invoke<void>(0x8790E747CED66069ull,h,400);
            if(action<3&&slot>=0&&slot<4)cleanup::hourText(h,action,true);
            HUD::_UI_PROMPT_REGISTER_END(h);
            ids[i]=h;
            if(slot<0||slot>=4||!HUD::_UI_PROMPT_IS_VALID(h)){
                if(pad&&!page){
                    release();page=1;return start();
                }
                return fail();
            }
            HUD::_UI_PROMPT_SET_ENABLED(h,TRUE);
            HUD::_UI_PROMPT_SET_VISIBLE(h,TRUE);
            if(action<3&&cleanup::hourText(h,action,false))++expanded;
            cleanup::remember(i+1,h);
            rings[i].down=PAD::IS_CONTROL_PRESSED(0,binding(i))!=0;
            if(rings[i].down)held|=1u<<i;
        }
        if(!page){char result[80];sprintf_s(result,"Pull Over & Rest native hour labels verified after registration %u/3",expanded);logLine(result);}
        active=true;
        if(!page)logLine("Pull Over & Rest HUD six simultaneous context actions");
        else logLine(page==1?"Pull Over & Rest HUD fallback / 1h 4h Next Cancel":
            page==2?"Pull Over & Rest HUD fallback / 6h Next Cancel":"Pull Over & Rest HUD fallback / Morning Night Next Cancel");
    }
    int poll(){
        if(!active)return -1;
        if(pad&&!page){
            // Only suppress competing vehicle actions while their menu bindings are active.
            for(unsigned key:{0xfefab9b4u,0xf1301666u,0xde54e22bu,0xe3b41daeu})
                PAD::DISABLE_CONTROL_ACTION(0,key,TRUE);
        }
        unsigned mask=0;
        int selected=-1;
        for(int i=0;i<count();i++){
            if(choice(i)<0)continue;
            int h=ids[i];
            if(!HUD::_UI_PROMPT_IS_VALID(h)){fail();return -1;}
            bool up=rings[i].update(h,binding(i),400);
            if(up)held&=~(1u<<i);
            int flags=cleanup::state(h);
            // Enabled alone was true even for suppressed script actions.
            if(!HUD::_UI_PROMPT_IS_ENABLED(h)||(flags>=0&&!(flags&0x40)))continue;
            mask|=1u<<choice(i);
            if(up)continue;
            if(held&(1u<<i)){
                if(!rings[i].down)held&=~(1u<<i);
                continue;
            }
            if(HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(h))selected=selected<0?choice(i):5;
        }
        if(mask!=last||selected>=0){
            char msg[144];sprintf_s(msg,"Pull Over & Rest HUD active 1h=%u 4h=%u 6h=%u morning=%u night=%u cancel=%u next=%u hold=%d",
                mask&1u,(mask>>1)&1u,(mask>>2)&1u,(mask>>3)&1u,(mask>>4)&1u,(mask>>5)&1u,(mask>>6)&1u,selected);
            logLine(msg);last=mask;
        }
        if(selected==6||(pad&&!page&&selected<0&&visibility.fallback(mask))){
            release();
            visibility={};
            page=padPages::next(page);
            start();
            return -1;
        }
        return selected;
    }
} durations;
