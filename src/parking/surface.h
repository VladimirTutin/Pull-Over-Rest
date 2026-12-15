#pragma once
#include <cstdint>
#include <cmath>
#include <initializer_list>
namespace surface {
enum Kind { Unknown, Hard, Natural, Walk };
constexpr uint32_t hash(const char* text){
    uint32_t h=0;
    for(;*text;++text){h+=unsigned(*text);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;return h+(h<<15);
}
inline Kind classify(uint32_t id){
    switch(id){
    // Observed at five grass samples along a raised roadside verge.
    // The material name is unresolved. Keep the curb-edge ID separate.
    case 0x1dea481bu:
    case hash("grass"):case hash("grass_long"):case hash("grass_short"):
    case hash("grass_green"):case hash("grass_green_med"):case hash("grass_dry_med"):
    case hash("grass_dry_weeds"):case hash("grass_dry"):case hash("grass_lush"):
    case hash("grass_green_short"):case hash("grass_green_long"):case hash("grass_short_dry"):
    case hash("dirt"):case hash("dirt_default"):case hash("dirt_light_brown"):
    case hash("dirt_med_brown"):case hash("dirt_dark_brown"):case hash("dirt_track"):
    case hash("soil"):case hash("mud"):case hash("mud_soft"):case hash("mud_hard"):
        return Natural;
    case hash("sidewalk"):case hash("concrete_sidewalk"):case hash("pavement"):
    case hash("paving_slab"):case hash("kerb"):case hash("curb"):return Walk;
    case hash("road_tarmac_new"):
    case hash("asphalt"):case hash("concrete"):case hash("concrete_dusty"):
    case hash("tarmac"):case hash("tarmac_painted"):case hash("tarmac_pothole"):
    case hash("concrete_painted"):case hash("cobblestone"):return Hard;
    default:return Unknown;
    }
}
struct Point { uint32_t id=0; float z=0; Kind kind=Unknown; bool valid=false; };
// A raised strip beside the car is often the sidewalk. Compare ground at
// the same longitudinal position so the slope along the street cancels out.
inline bool raised(const Point& high,const Point& low){
    return high.valid&&low.valid&&high.z-low.z>=.09f&&high.z-low.z<=.32f;
}
inline Kind blocked(const Point* p,bool adjacentRoad,bool woodland){
    int grass=0,walk=0;
    for(int i:{0,2,4,6,8}){
        grass+=p[i].kind==Natural;
        walk+=p[i].kind==Walk;
    }
    if(walk>=3||p[4].kind==Walk)return Walk;
    if(adjacentRoad&&!woodland&&(grass>=3||p[4].kind==Natural))return Natural;
    return Unknown;
}
}
