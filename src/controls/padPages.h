#pragma once
namespace padPages {
// Full layout first. Keep A and B fixed if the HUD hides any choice.
inline constexpr int pages[][6]={
    {0,1,2,3,4,5},
    {0,1,6,5},
    {2,-1,6,5},
    {3,4,6,5}
};
inline constexpr unsigned keys[]={0x84543902u,0xf19be385u,0x5181713du,
    0xe3bf959bu,0xd51b784fu,0x3b24c470u}; // Down, Left, A, X, Y, B
inline constexpr unsigned openingHold=1u<<2;
inline constexpr unsigned binding(int page,int i){return keys[page&&i==3?5:i];}
inline constexpr int next(int page){return page==3?1:page+1;}
struct Visibility {
    unsigned missing=0;
    bool fallback(unsigned visible){
        missing=visible==63?0:missing+1;
        return missing>=8;
    }
};
}
