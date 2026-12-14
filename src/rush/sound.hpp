#pragma once
#include <mmreg.h>
#include <xaudio2.h>
#include <random>

namespace rush {
// Tạo sẵn âm thanh nổi. XAudio2 đọc nguyên mẫu, không phụ thuộc nhịp vẽ.
class Sound {
    static constexpr int hz=32000;
    IXAudio2* engine=nullptr;
    IXAudio2MasteringVoice* master=nullptr;
    std::array<IXAudio2SourceVoice*,16> voices{};
    static constexpr float tau=6.2831853f;
    bool started=false;
    void close(){
        for(auto& v:voices)if(v){v->DestroyVoice();v=nullptr;}
        if(master){master->DestroyVoice();master=nullptr;}
        if(engine){engine->Release();engine=nullptr;}
        started=false;
    }
    bool send(IXAudio2SourceVoice* v,int id,bool repeat){
        auto& pcm=clips[id];
        XAUDIO2_BUFFER b{};
        b.AudioBytes=UINT32(pcm.size()*sizeof(float));
        b.pAudioData=reinterpret_cast<const BYTE*>(pcm.data());
        b.LoopCount=repeat?XAUDIO2_LOOP_INFINITE:0;
        b.Flags=repeat?0:XAUDIO2_END_OF_STREAM;
        return SUCCEEDED(v->SubmitSourceBuffer(&b));
    }
public:
    enum {Wall=1,Hit=2,Skill=3,Goal=4,Click=5,Track=6,Count=16};
    int track=0;
    std::array<vector<float>,Count> clips;
    bool muted=false,music=true;
    int volume=60;
    Sound()=default;
    Sound(const Sound&)=delete;
    ~Sound(){close();}
    void compose(){
        if(!clips[1].empty())return;
        std::mt19937 rng(902);
        for(int k=1;k<Count;++k){
            int map=k-Track;
            bool song=map>=0;
            int beat=hz/4+(map%4)*490;
            int frames=song?beat*32:k==Goal?hz:k==Skill?hz/2:hz/5;
            auto& pcm=clips[k];pcm.resize(frames*2);
            float bass=82.4f*std::pow(2.f,float(map%7)/12);
            float noise=0;
            for(int i=0;i<frames;++i){
                float t=i/float(hz),v=0;
                auto wave=[&](float f,float age,float speed){
                    return age<0?0.f:std::sin(tau*f*age)*std::exp(-speed*age);
                };
                noise=.38f*noise+.62f*(int(rng()%2001)-1000)*.001f;
                if(song){
                    constexpr float notes[]={1,1.5f,2,2.5f,1.5f,1.25f,1,3};
                    int n=i/beat;
                    float u=(i%beat)/float(hz),root=bass*notes[(n/8+map)%8];
                    float gate=std::min({1.f,u*170,(beat-i%beat)/680.f});
                    v=.045f*wave(root,u,9)+.031f*wave(root*notes[(n*3+map)%8]*2,u,17);
                    if(n%2==0)v+=.054f*wave(92-130*u,u,28);
                    if(n%4==3)v+=.025f*noise*std::exp(-54*u);
                    v*=gate;
                }else if(k==Goal){
                    for(int j=0;j<4;++j)v+=.12f*wave(330+j*110,t-j*.095f,7)*std::min(1.f,std::max(0.f,t-j*.095f)*150);
                }else if(k==Skill)v=.12f*wave(280+t*980,t,7)+.08f*noise*std::exp(-12*t);
                else if(k==Click)v=.08f*wave(700,t,43);
                else v=.16f*wave(k==Wall?484:192,t,37)+.12f*wave(k==Wall?992:1150,t,64)+.2f*noise*std::exp(-98*t);
                float fade=std::min({1.f,i/48.f,(frames-1-i)/320.f});
                pcm[2*i]=pcm[2*i+1]=v*fade;
            }
        }
    }
    void change(int map){
        if(track==map)return;
        track=map;
        if(ready() && started){
            voices[0]->Stop();voices[0]->FlushSourceBuffers();voices[0]->Start();
            started=send(voices[0],Track+track,true);
        }
    }
    bool ready()const{return master!=nullptr;}
    void update(){
        if(!ready() && !muted){
            compose();
            if(FAILED(XAudio2Create(&engine,0,XAUDIO2_DEFAULT_PROCESSOR)))return;
            if(FAILED(engine->CreateMasteringVoice(&master,2,hz))){close();return;}
            WAVEFORMATEX fmt{WAVE_FORMAT_IEEE_FLOAT,2,hz,8*hz,8,32,0};
            for(auto& v:voices)if(FAILED(engine->CreateSourceVoice(&v,&fmt,XAUDIO2_VOICE_NOPITCH)) ||
                FAILED(v->Start())){close();return;}
        }
        if(!ready())return;
        master->SetVolume(muted?0.f:volume*.007f);
        voices[0]->SetVolume(music?1.f:0.f);
        if(!started)started=send(voices[0],Track+track,true);
    }
    void play(int id,float gain=1){
        if(!ready() || muted || id<=0 || id>=Count)return;
        for(size_t i=1;i<voices.size();++i){
            XAUDIO2_VOICE_STATE state{};
            voices[i]->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(!state.BuffersQueued){voices[i]->SetVolume(std::clamp(gain,.1f,1.f));send(voices[i],id,false);break;}
        }
    }
};
}
