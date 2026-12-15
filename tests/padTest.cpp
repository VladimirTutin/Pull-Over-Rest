#include "../src/controls/padPages.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace padPages;
    Visibility hud;
    for(int i=0;i<7;++i)assert(!hud.fallback(46));
    assert(!hud.fallback(63));
    for(int i=0;i<7;++i)assert(!hud.fallback(31));
    assert(hud.fallback(31));
    unsigned fallback=0;
    for(int p=0;p<4;++p){
        unsigned seen=0;
        for(int i=0;i<(p?4:6);++i){
            int action=pages[p][i];
            if(action<0)continue;
            assert(action<=6&&!(seen&(1u<<action)));
            seen|=1u<<action;
            if(action==5)assert(binding(p,i)==0x3b24c470u);
            if(action==6)assert(binding(p,i)==0x5181713du);
            for(int j=0;j<i;++j)assert(binding(p,i)!=binding(p,j));
        }
        assert(seen&(1u<<5));
        if(p){assert(seen&(1u<<6));fallback|=seen;}
        else assert(seen==63);
    }
    assert(fallback==127&&next(next(next(1)))==1);
    puts("PASS: six native actions and B cancel on every fallback page");
}
