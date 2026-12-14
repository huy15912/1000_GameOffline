#pragma once
#include "../bubble_audio.hpp"

namespace gem {
// Dùng cùng cách phối nốt cho XAudio2 và bản kiểm tra PCM ngoại tuyến.
template<class Emit>
void chime(Emit emit,float pan,int chain,bool boost,bool extra){
    int note=std::clamp(chain-1,0,9);
    emit(bubble::Mixer::Plum+note,pan,.86f,0);
    if(boost)emit(bubble::Blast,pan,.52f,0);
    if(extra)emit(bubble::Mixer::Plum+note+2,pan,.48f,43);
}
}
