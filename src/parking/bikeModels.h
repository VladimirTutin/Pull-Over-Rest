#pragma once
#include <cstdint>
#include <cstddef>
namespace bikeModels {
// Low half of MurmurHash3 x64 128 for fixed lowercase model keys under 16 bytes.
constexpr uint64_t mix(uint64_t x){
    x=(x^(x>>33))*0xff51afd7ed558ccdull;
    x=(x^(x>>33))*0xc4ceb9fe1a85ec53ull;
    return x^(x>>33);
}
template<size_t N> constexpr uint64_t key(const char (&idName)[N]){
    static_assert(N<=16);
    constexpr uint64_t c=0x87c37b91114253d5ull,d=0x4cf5ad432745937full;
    uint64_t a=0,b=0;
    for(size_t i=0;i<N-1;i++)(i<8?a:b)|=uint64_t(idName[i])<<(8*(i%8));
    a*=c;b*=d;
    a=(((a<<31)|(a>>33))*d)^(N-1);
    b=(((b<<33)|(b>>31))*c)^(N-1);
    return mix(a+b)+mix(a+b+b);
}
static_assert(key("foo")==0xe271865701f54561ull);
// Local 1.0.2.1 Motorcycles & Bicycles archive, including electric and mobility scooters.
inline constexpr uint64_t excluded[]={
    key("alvinov1"),
    key("aphid"),
    key("avarus"),
    key("bmx"),
    key("carbonrs"),
    key("cliffhanger"),
    key("cruiser"),
    key("crusher"),
    key("double"),
    key("eboost"),
    key("enduro"),
    key("erode"),
    key("esskey"),
    key("fcr"),
    key("lectro"),
    key("lombike"),
    key("manchez"),
    key("mobilityscooter"),
    key("nightblade2"),
    key("nimbe"),
    key("pulsebike"),
    key("ragno"),
    key("sanchez"),
    key("scorcher"),
    key("sfb1000"),
    key("sovereign107"),
    key("tribike"),
    key("wheelchair"),
    key("zombieb"),
};
constexpr bool blocked(uint64_t model){
    for(auto item:excluded)if(model==item)return true;
    return false;
}
}
