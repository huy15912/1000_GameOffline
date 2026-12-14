#include "../src/native.hpp"
#include "../src/bubble_audio.hpp"
#include <fstream>
#include <iostream>
#include <cassert>
using namespace bubble;
int main(){
    Mixer mixer;
    vector<short> pcm;
    auto wait=[&](int ms){
        size_t old=pcm.size();
        int n=ms*Mixer::hz/1000;
        pcm.resize(old+2*n);
        mixer.mix(pcm.data()+old,n);
    };
    auto cluster=[&](int groups,int x){
        mixer.trigger(Launch);wait(230);
        mixer.trigger(Stick,float(x));wait(52);
        for(int i=0;i<groups;++i){
            mixer.trigger(Mixer::Plum+i,float(x),.9f);
            if(i>1) mixer.trigger(Mixer::Plum+i+2,float(x+48),.48f,13);
            wait(51);
        }
    };
    cluster(3,120);wait(410);
    cluster(7,345);
    mixer.trigger(Fall);wait(510);
    mixer.trigger(Launch);wait(210);
    mixer.trigger(Blast);
    wait(53);
    for(int i=0;i<16;++i) mixer.trigger(Mixer::Plum+i%8,i*31.f,.36f,i*12);
    wait(366);
    mixer.trigger(Mixer::Win);
    wait(1050);
    assert(!mixer.active());
    int peak=0;
    double energy=0;
    for(int v:pcm){peak=std::max(peak,std::abs(v));energy+=double(v)*v;}
    std::cout<<"peak="<<peak<<" rms="<<std::sqrt(energy/pcm.size())<<std::endl;
    // Kiểm tra cả âm lượng tối đa, chừa khoảng dự phòng cho đỉnh ngắn.
    assert(peak>6000 && peak<26000);
    assert(energy/pcm.size()>500*500);
    for(auto& wave:mixer.sounds){
        assert(wave[Mixer::lead]==0 && wave.back()==0);
        for(float value:wave) assert(std::isfinite(value));
    }
    std::ofstream f("build/bubble-sound.wav",std::ios::binary);
    unsigned len=unsigned(pcm.size()*2);
    unsigned header[]={0x46464952,len+36,0x45564157,0x20746d66,16,0x20001,Mixer::hz,Mixer::hz*4,0x100004,0x61746164,len};
    f.write(reinterpret_cast<char*>(header),sizeof(header));
    f.write(reinterpret_cast<char*>(pcm.data()),len);
    assert(f.good());
    // Cụm dày sát mép bàn, xen kẽ Nova và thưởng, ở âm lượng 100%.
    mixer.volume=100;
    size_t last=pcm.size();
    for(int i=0;i<36;++i){
        if(i%9==0) mixer.trigger(Blast,24);
        if(i%9==3) mixer.trigger(Power);
        if(i%9==7) mixer.trigger(Fall);
        for(int j=0;j<3;++j) mixer.trigger(Mixer::Plum+(i+j)%12,24,.92f/std::sqrt(3.f),j*15);
        wait(50);
    }
    wait(1000);
    int maxBurst=0;
    for(size_t i=last;i<pcm.size();++i) maxBurst=std::max(maxBurst,std::abs(int(pcm[i])));
    std::cout<<"dense peak at 100%="<<maxBurst<<std::endl;
    assert(maxBurst<32000);
}
