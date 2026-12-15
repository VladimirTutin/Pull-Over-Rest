#pragma once
namespace padPages {
// Full layout first. Keep A and B fixed if the HUD hides any choice.
inline constexpr int pages[][6]={
    {0,1,2,3,4,5},
    {0,1,6,5},
    {2,-1,6,5},
    {3,4,6,5}
};
inline constexpr unsigned keys[]={0x84543902u,0xf19be385u,0xd51b784fu,
    0xe3bf959bu,0x5181713du,0x3b24c470u}; // HUD order: Down, Left, Y, X, A, B
inline constexpr unsigned fallbackKeys[]={keys[0],keys[1],keys[4],keys[5]};
inline constexpr unsigned binding(int page,int i){return page?fallbackKeys[i]:keys[i];}
inline constexpr unsigned openingHold(int page){
    // A opens Rest and becomes Night on the full menu or Next on a page.
    for(int i=0;i<(page?4:6);++i)
        if(binding(page,i)==0x5181713du)return 1u<<i;
    return 0;
}
inline constexpr int next(int page){return page==3?1:page+1;}
struct Visibility {
    unsigned missing=0;
    bool fallback(unsigned visible){
        missing=visible==63?0:missing+1;
        return missing>=8;
    }
};
}
