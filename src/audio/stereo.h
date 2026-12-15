#pragma once
#include <cstddef>
namespace restAudio {
enum class Stereo {Unavailable,Off,On,Requested};
// The game's carousel creates its normal request, then uses power and station
// actions 2/2 for OFF. Never use the toggle, which could switch an idle radio on.
struct alignas(16) RadioRequest {
    unsigned char payload[32]{};
    unsigned power{},station{},priority{};
    unsigned char extra[12]{};
    unsigned char flags{},padding[7]{};
    void off(){power=station=2;priority=4;flags|=0x40;}
};
static_assert(sizeof(RadioRequest)==64&&offsetof(RadioRequest,flags)==0x38);
inline Stereo decide(unsigned power,bool submit){
    return power!=1?Stereo::Off:submit?Stereo::Requested:Stereo::On;
}
}
