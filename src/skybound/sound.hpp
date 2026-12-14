#pragma once
#include <mmreg.h>
#include <xaudio2.h>
#include <random>

namespace sky {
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
    enum {Breeze=0,Click=1,Rush=2,Hit=3,Finish=4,Splash=5,Note=6,Count=Note+10};
    std::array<vector<float>,Count> clips;
    bool muted=false,music=true;
    int volume=60;
    Sound()=default;
    Sound(const Sound&)=delete;
    ~Sound(){close();}
    void compose(){
        if(!clips[0].empty())return;
        constexpr float steps[]={261.63f,293.66f,329.63f,392,440,523.25f,587.33f,659.26f,784,880};
        std::mt19937 rand(5123);
        for(int k=0;k<Count;++k){
            bool bg=k==Breeze;
            int frames=bg?24*hz:k==Finish?2*hz:k==Click?hz/7:hz;
            auto& pcm=clips[k];pcm.resize(2*frames);
            float air=0;
            for(int j=0;j<frames;++j){
                float t=float(j)/hz;
                float env=std::min({1.f,t*(bg?1.f:130.f),(frames-1-j)/float(bg?hz:2400)});
                env*=env*(3-2*env);
                float a=0,pan=0;
                auto bell=[&](float f,float u){
                    if(u<0)return 0.f;
                    float phase=tau*f*u;
                    return (std::sin(phase)+.17f*std::sin(phase*2.001f)+.04f*std::sin(phase*3.98f))*
                        std::exp(-5*u)*std::min(1.f,u*75);
                };
                air+=.085f*((int(rand()%2001)-1000)*.001f-air);
                if(bg){
                    constexpr int progression[][3]={{0,2,3},{1,3,4},{0,2,4},{1,3,5}};
                    constexpr int pattern[]={5,3,2,3,6,3,4,3,4,2,0,2,3,1,0,1};
                    int chord=j/(hz*6);
                    float u=t-6*chord;
                    for(int n:progression[chord]){
                        float f=steps[n]*.5f;
                        a+=.017f*std::sin(tau*f*t+.17f*std::sin(1.5f*t))*std::sin(pi*u/6);
                    }
                    int beat=int(t/.75f);
                    float local=t-beat*.75f;
                    a+=.055f*bell(steps[pattern[beat%16]],local)*std::min(1.f,(.75f-local)/.055f);
                    a+=.037f*air*(1+.28f*std::sin(1.12f*t));pan=.19f*std::sin(.94f*t);
                }else if(k==Rush){
                    a=.27f*air*std::sin(pi*t)*std::exp(-1.25f*t)+.067f*bell(392,t)+.07f*bell(784,t-.13f);
                    pan=.44f*(t*2-1);
                }else if(k==Splash){
                    a=.54f*air*std::exp(-5*t);
                    for(int i=0;i<5;++i){
                        float u=t-i*.055f;
                        if(u>0)a+=.065f*std::sin(tau*u*(243+102*i+580*u))*std::exp(-25*u);
                    }
                }else if(k==Hit)a=(.19f*std::sin(tau*(161*t-65*t*t))+.17f*air)*std::exp(-9*t);
                else if(k==Click)a=.11f*bell(495,t);
                else if(k==Finish){
                    for(int n=0;n<5;++n)a+=.12f*bell(steps[2*n],t-.14f*n);
                }else{
                    float f=steps[k-Note];
                    a=.18f*bell(f,t)+.066f*bell(2*f,t-.045f);
                }
                pcm[2*j]=env*a*(1-pan);
                pcm[2*j+1]=env*a*(1+pan);
            }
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
        if(!started)started=send(voices[0],Breeze,true);
    }
    void play(int id){
        if(!ready() || muted || id<=0 || id>=Count)return;
        for(size_t i=1;i<voices.size();++i){
            XAUDIO2_VOICE_STATE state{};
            voices[i]->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(!state.BuffersQueued){send(voices[i],id,false);break;}
        }
    }
};
}
