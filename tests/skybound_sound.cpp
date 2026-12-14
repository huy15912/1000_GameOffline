#include "../src/native.hpp"
#include "../src/skybound/flight.hpp"
#include "../src/skybound/sound.hpp"
#include <cassert>
#include <cstdio>

int main(){
    using sky::Sound;
    Sound sound;
    sound.compose();
    for(const auto& clip:sound.clips){
        assert(!clip.empty() && !(clip.size()%2));
        for(float v:clip)assert(std::isfinite(v));
        for(auto i:{size_t(0),size_t(1),clip.size()-2,clip.size()-1})assert(clip[i]==0);
    }
    // Ghép hai vòng nhạc ở mức âm lượng cao nhất, dồn cả tiếng lướt và nốt thưởng.
    constexpr int hz=32000;
    vector<float> mix(2*hz*48);
    auto put=[&](int id,int frame){
        const auto& data=sound.clips[id];
        for(size_t j=0;j<data.size() && frame*2+j<mix.size();++j)
            mix[frame*2+j]+=.7f*data[j];
    };
    put(Sound::Breeze,0);
    put(Sound::Breeze,hz*24);
    for(int i=0;i<175;++i){
        int frame=i*hz/4;
        put(Sound::Note+i%10,frame);
        if(i%12==0)put(Sound::Rush,frame);
        if(i%17==0)put(Sound::Hit,frame);
        if(i%9==0)put(Sound::Click,frame);
    }
    put(Sound::Splash,43*hz);
    put(Sound::Finish,43*hz);
    float peak=0;
    for(float v:mix)peak=std::max(peak,std::abs(v));
    std::printf("PCM stress (48s, stereo, 100%%), peak = %.4f / 1.0\n",peak);
    assert(peak>0 && peak<1);
}
