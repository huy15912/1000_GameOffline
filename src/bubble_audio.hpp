#pragma once
#include "bubble_game.hpp"
#include <vector>
#include <mmreg.h>
#include <xaudio2.h>

namespace bubble {
// XAudio2 và bản nghe thử dùng chung mẫu sóng, mức âm và vị trí stereo.
struct Mixer {
    static constexpr int hz=48000;
    // Khoảng lặng đầu mẫu cho các nốt trễ, không cần hẹn giờ trên luồng game.
    static constexpr int lead=48*hz/1000;
    enum Cue { Lose=10, Click, Win, Plum, Count=Plum+12 };
    struct Voice { int tone=0,at=0; float l=0,r=0; };
    array<Voice,48> voices{};
    array<std::vector<float>,Count> sounds;
    int volume=80;
    Mixer(){
        constexpr float tau=6.2831853f;
        constexpr int length[]={170,132,110,94,200,740,335,525,408,340,620,75,880};
        constexpr float scale[]={261.63f,293.66f,329.63f,392,440,523.25f,587.33f,659.26f,784,880,1046.5f,1174.66f};
        for(int k=0;k<Count;++k){
            auto& wave=sounds[k];
            int n=(k<Plum?length[k]:295)*hz/1000;
            wave.resize(lead+n);
            for(int i=0;i<n;++i){
                float t=float(i)/hz;
                auto bend=[&](float start,float end,float rate,float decay){
                    return std::sin(tau*(end*t+(start-end)*(1-std::exp(-rate*t))/rate))*std::exp(-decay*t);
                };
                auto bell=[&](float f,float dt){
                    if(dt<=0) return 0.f;
                    float p=tau*f*dt;
                    return (std::sin(p)+.18f*std::sin(2.003f*p)+.04f*std::sin(3.96f*p))*
                           std::exp(-12*dt)*std::min(1.f,dt*220);
                };
                float v=0;
                if(k>=Plum || k==Pop) {
                    // Cú bật ngắn, thân âm tròn, bọt khí rồi một đuôi ngân nhỏ.
                    float f=scale[k>=Plum?k-Plum:0];
                    v=.39f*bend(f*.58f+62,f*1.45f,38,30)
                      +.26f*bend(387,126+f*.08f,120,46)
                      +.085f*bell(f*1.5f,t-.012f)+.032f*bell(f*2,t-.042f);
                } else if(k==Blast) {
                    v=.48f*bend(195,63,28,7)+.23f*bend(340,118,32,12)
                      +.12f*bell(294,t-.048f)+.068f*bell(588,t-.091f);
                } else if(k==Launch) v=.26f*bend(172,570,19,23)+.064f*bend(330,845,12,27);
                else if(k==Switch) v=.13f*bell(523,t)+.14f*bell(784,t-.044f);
                else if(k==Bounce) v=.19f*bend(480,820,60,29)+.045f*bell(1175,t);
                else if(k==Stick) v=.26f*bend(448,154,79,48);
                else if(k==Slide) v=.3f*bend(163,72,10,12)+.1f*bend(250,132,13,18);
                else if(k==Click) v=.12f*bend(620,382,83,54);
                else if(k==Fall) v=.18f*bend(841,178,7,9)+.17f*bell(880,t-.047f)+.12f*bell(659,t-.095f);
                else {
                    constexpr int melody[]={0,2,3,5,7,8,10};
                    int count=k==Win?7:k==Lose?4:k==Power?3:4;
                    for(int j=0;j<count;++j){
                        int note=melody[k==Lose?count-1-j:j];
                        float dt=t-j*(k==Lose?.094f:k==Win?.074f:.055f);
                        v+=.22f*bell(scale[note]*(k==Power?2:1),dt)+.06f*bell(scale[note]*2,dt-.049f);
                    }
                }
                // Bo đầu và đuôi mẫu để chuyển tiếp qua mức 0 mà không tạo tiếng tách.
                float a=std::min({1.f,i/145.f,(n-1-i)/960.f});
                wave[lead+i]=v*a*a*(3-2*a);
            }
        }
    }
    Voice clip(int tone,float x,float gain,int delay)const{
        float pan=std::clamp((x-264)/345,-.8f,.8f);
        float level=gain*(volume*.0058f);
        int start=lead-std::clamp(delay,0,48)*hz/1000;
        return {tone,start,level*std::sqrt(1-pan),level*std::sqrt(1+pan)};
    }
    void trigger(int tone,float x=264,float gain=1,int delay=0) {
        for(auto& v:voices) if(!v.l && !v.r){v=clip(tone,x,gain,delay);return;}
    }
    bool active()const{
        for(auto& v:voices) if(v.l || v.r) return true;
        return false;
    }
    void mix(short* out,int frames){
        for(int i=0;i<frames;++i){
            float l=0,r=0;
            for(auto& v:voices) if(v.l || v.r){
                float s=sounds[v.tone][v.at];
                l+=v.l*s;r+=v.r*s;
                if(++v.at>=int(sounds[v.tone].size())) v={};
            }
            auto pcm=[](float a){return short(32767*std::clamp(a,-1.f,1.f));};
            out[2*i]=pcm(l);out[2*i+1]=pcm(r);
        }
    }
};

// Mỗi hiệu ứng được gửi trọn vẹn một lần. Dữ liệu nằm trong ngân hàng
// cho đến khi mọi giọng đã dừng, không phải nạp lại sau mỗi 6 ms.
class Audio {
    Mixer mixer;
    IXAudio2* engine=nullptr;
    IXAudio2MasteringVoice* master=nullptr;
    array<IXAudio2SourceVoice*,48> sources{};
    size_t cursor=0;
    void close(){
        if(!engine) return;
        for(auto& v:sources) if(v){v->DestroyVoice();v=nullptr;}
        if(master){master->DestroyVoice();master=nullptr;}
        engine->Release();
        engine=nullptr;
    }
public:
    bool muted=false;
    bool available()const{return master!=nullptr;}
    Audio()=default;
    Audio(const Audio&)=delete;
    Audio& operator=(const Audio&)=delete;
    ~Audio(){close();}
    void init(){
        if(available()) return;
        if(FAILED(XAudio2Create(&engine,0,XAUDIO2_DEFAULT_PROCESSOR))) return;
        if(FAILED(engine->CreateMasteringVoice(&master,2,Mixer::hz))){close();return;}
        WAVEFORMATEX fmt{WAVE_FORMAT_IEEE_FLOAT,1,Mixer::hz,Mixer::hz*4,4,32,0};
        for(auto& v:sources){
            if(FAILED(engine->CreateSourceVoice(&v,&fmt,XAUDIO2_VOICE_NOPITCH)) ||
               FAILED(v->Start())){close();return;}
        }
    }
    void setVolume(int v){mixer.volume=std::clamp(v,0,100);}
    bool play(int tone,float x=264,float gain=1,int delay=0){
        if(muted || !master || mixer.volume==0) return false;
        for(size_t i=0;i<sources.size();++i){
            auto* v=sources[cursor];
            cursor=(cursor+1)%sources.size();
            XAUDIO2_VOICE_STATE state{};
            v->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(state.BuffersQueued) continue;
            auto clip=mixer.clip(tone,x,gain,delay);
            const float pan[]={clip.l,clip.r};
            if(FAILED(v->SetOutputMatrix(master,1,2,pan))) return false;
            const auto& wave=mixer.sounds[tone];
            XAUDIO2_BUFFER buffer{};
            buffer.Flags=XAUDIO2_END_OF_STREAM;
            buffer.pAudioData=reinterpret_cast<const BYTE*>(wave.data()+clip.at);
            buffer.AudioBytes=UINT32((wave.size()-clip.at)*sizeof(float));
            return SUCCEEDED(v->SubmitSourceBuffer(&buffer));
        }
        // Không cắt ngang một tiếng đang phát nếu tất cả các giọng đều bận.
        return false;
    }
    void stop(){
        if(!master) return;
        for(auto* v:sources){
            v->Stop();
            v->FlushSourceBuffers();
            v->Start();
        }
    }
};
}
