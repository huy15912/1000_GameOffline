#include "../src/native.hpp"
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <fstream>
#include <iostream>
#include "../src/bubble_audio.hpp"

// Chỉ thu đầu ra của chính tiến trình thử, không mở mic hay thu ứng dụng khác.
// Tham số theo audioclientactivationparams.h của Windows SDK (MinGW chưa có).
struct Handler final: IActivateAudioInterfaceCompletionHandler, IAgileObject {
    LONG count=1;
    HANDLE ready=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    HRESULT activation=E_FAIL;
    ComPtr<IAudioClient> client;
    ~Handler(){CloseHandle(ready);}
    ULONG STDMETHODCALLTYPE AddRef() override {return InterlockedIncrement(&count);}
    ULONG STDMETHODCALLTYPE Release() override {auto n=InterlockedDecrement(&count);if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{
        if(id==__uuidof(IUnknown) || id==__uuidof(IActivateAudioInterfaceCompletionHandler))
            *out=static_cast<IActivateAudioInterfaceCompletionHandler*>(this);
        else if(id==__uuidof(IAgileObject)) *out=static_cast<IAgileObject*>(this);
        else {*out=nullptr;return E_NOINTERFACE;}
        AddRef();return S_OK;
    }
    HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation* op)override{
        ComPtr<IUnknown> obj;
        HRESULT hr=op->GetActivateResult(&activation,&obj);
        if(FAILED(hr)) activation=hr;
        else if(SUCCEEDED(activation)) activation=obj.As(&client);
        SetEvent(ready);
        return S_OK;
    }
};
void check(HRESULT hr){
    if(FAILED(hr)){std::cerr<<"error 0x"<<std::hex<<hr<<std::endl;std::exit(2);}
}
int main(){
    using namespace bubble;
    check(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
    struct { DWORD kind=1,pid=GetCurrentProcessId(),mode=0; } params;
    PROPVARIANT param{};
    param.vt=VT_BLOB;
    param.blob={sizeof(params),reinterpret_cast<BYTE*>(&params)};
    ComPtr<Handler> done;
    done.Attach(new Handler);
    ComPtr<IActivateAudioInterfaceAsyncOperation> op;
    check(ActivateAudioInterfaceAsync(L"VAD\\Process_Loopback",__uuidof(IAudioClient),&param,done.Get(),&op));
    if(WaitForSingleObject(done->ready,5000)!=WAIT_OBJECT_0) return 3;
    check(done->activation);
    auto client=done->client;
    WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
    check(client->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_LOOPBACK|AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM,2000000,0,&fmt,nullptr));
    ComPtr<IAudioCaptureClient> capture;
    check(client->GetService(IID_PPV_ARGS(&capture)));
    Audio audio;
    audio.init();
    if(!audio.available()) return 4;
    audio.setVolume(6);
    vector<short> out;
    out.reserve(48000*12);
    check(client->Start());
    auto begin=Clock::now();
    int index=0,gaps=0;
    constexpr int at[]={300,750,1010,1060,1110,1160,1210,1260,1750,2200,2580,2630,2680,2730,2780,2830,2880,3450};
    for(;;){
        int ms=int(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-begin).count());
        if(ms>4900)break;
        while(index<int(std::size(at)) && ms>=at[index]){
            if(index==0 || index==9) audio.play(Launch);
            else if(index==1)audio.play(Stick);
            else if(index==8)audio.play(Blast);
            else if(index==17)audio.play(Mixer::Win);
            else for(int j=0;j<4;++j)audio.play(Mixer::Plum+(index+j)%10,float(90+j*100),.5f,j*12);
            index++;
        }
        UINT32 n=0;
        check(capture->GetNextPacketSize(&n));
        while(n){
            BYTE* bits=nullptr;
            DWORD flags=0;
            check(capture->GetBuffer(&bits,&n,&flags,nullptr,nullptr));
            if((flags&AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY) && !out.empty()) ++gaps;
            auto pos=out.size();
            out.resize(pos+2*n);
            if(!(flags&AUDCLNT_BUFFERFLAGS_SILENT)) memcpy(out.data()+pos,bits,4*n);
            check(capture->ReleaseBuffer(n));
            check(capture->GetNextPacketSize(&n));
        }
        Sleep(2);
    }
    check(client->Stop());
    int peak=0,delta=0;
    for(size_t i=2;i<out.size();++i){
        peak=std::max(peak,std::abs(int(out[i])));
        delta=std::max(delta,std::abs(out[i]-out[i-2]));
    }
    std::cout<<"samples "<<out.size()/2<<" peak "<<peak<<" max step "<<delta<<" discontinuities "<<gaps<<std::endl;
    // Đếm khoảng mất âm dài ít nhất 3 ms ngay trong các đoạn có tín hiệu.
    // Không tính đuôi âm nhỏ dần hay khoảng nghỉ giữa các lần bắn.
    size_t start=0;
    while(start<out.size() && std::abs(int(out[start]))<10) ++start;
    start/=2;
    int cuts=0;
    for(auto [a,b]:{std::pair{4,132},{750,1050},{1490,1790},{2340,2600},{3220,3630}}){
        int run=0;
        if(start+b*48>=out.size()/2) return 6;
        for(size_t i=start+a*48;i<start+b*48;++i){
            run=(std::abs(int(out[2*i]))<2 && std::abs(int(out[2*i+1]))<2)?run+1:0;
            if(run==144) ++cuts;
        }
    }
    std::cout<<"dropouts (>=3ms) "<<cuts<<std::endl;
    std::ofstream f("build/output-fixed.pcm",std::ios::binary);
    f.write((const char*)out.data(),out.size()*2);
    return peak>20 && gaps==0 && cuts==0 ? 0:5;
}
