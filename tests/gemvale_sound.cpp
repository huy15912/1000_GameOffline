#include "../src/native.hpp"
#include "../src/gemvale/sounds.hpp"
#include <iostream>
#include <cassert>

int main(){
    using namespace bubble;
    Mixer m;
    m.volume=100;
    int peak=0;
    for(float pan:{33.f,264.f,495.f}){
        auto listen=[&](int ms){
            int frames=ms*Mixer::hz/1000;
            vector<short> pcm(2*frames);
            m.mix(pcm.data(),frames);
            for(auto x:pcm)peak=std::max(peak,std::abs(int(x)));
        };
        m.trigger(Advance,264,.74f);listen(90);
        m.trigger(Stick,264,.5f);listen(40);
        m.trigger(Slide,264,.45f);listen(80);
        // Giả lập chuỗi phá đặc biệt liên tục ở tốc độ giảm chuyển động.
        for(int i=1;i<=12;++i){
            gem::chime([&](int k,float x,float gain,int delay){m.trigger(k,x,gain,delay);},pan,i,true,true);
            listen(250);
        }
        m.trigger(Mixer::Win,264,.77f);listen(1100);
        assert(!m.active());
    }
    std::cout<<"PCM stereo peak: "<<peak<<"/32767 at 100% volume\n";
    assert(peak>0 && peak<32767);
}
