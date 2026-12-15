#pragma once
#include <cstring>
namespace hours {
struct Text { char value[15]; unsigned char tag; };
static_assert(sizeof(Text)==16);
inline constexpr const char* names[]={"1 hour","4 hours","6 hours"};
inline bool expand(Text& text,int index){
    if(index<0||index>=3||text.tag!=0x81||text.value[1]!=0||text.value[0]!=names[index][0])return false;
    const auto n=std::strlen(names[index]);
    Text next{};
    std::memcpy(next.value,names[index],n);
    next.tag=static_cast<unsigned char>(0x80u|n);
    text=next;
    return true;
}
}
