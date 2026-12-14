#include "../src/native.hpp"
#include "../src/bubble_art.hpp"
#include <wincodec.h>
#include <fstream>

using namespace art;
void place(Image& canvas,const Image& img,int x,int y,int width){
    for(int j=0;j<width*img.h/img.w;++j) for(int i=0;i<width;++i){
        int u=x+i,v=y+j;
        if(u<0 || v<0 || u>=canvas.w || v>=canvas.h) continue;
        auto c=img.pixels[(j*img.w/width)*img.w+i*img.w/width];
        auto& bg=canvas.at(u,v);
        bg=(Rgb(c)+Rgb(bg)*(1-(c>>24)/255.f)).pack();
    }
}
bool savePng(Image& img,const wchar_t* path){
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICBitmapEncoder> writer;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IWICStream> stream;
    auto fmt=GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic))) &&
        SUCCEEDED(wic->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(path,GENERIC_WRITE)) &&
        SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&writer)) &&
        SUCCEEDED(writer->Initialize(stream.Get(),WICBitmapEncoderNoCache)) &&
        SUCCEEDED(writer->CreateNewFrame(&frame,nullptr)) &&
        SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(img.w,img.h)) &&
        SUCCEEDED(frame->SetPixelFormat(&fmt)) && fmt==GUID_WICPixelFormat32bppBGRA &&
        SUCCEEDED(frame->WritePixels(img.h,img.w*4,img.w*img.h*4,reinterpret_cast<BYTE*>(img.pixels.data()))) &&
        SUCCEEDED(frame->Commit()) && SUCCEEDED(writer->Commit());
}
int main(){
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    auto cover=sky();
    struct Bubble {int x,y,r,k;};
    constexpr Bubble orbs[]={{1260,476,165,0},{965,308,114,1},{1440,236,76,3},
        {985,625,94,4},{1450,594,83,2},{761,434,54,6},{1142,206,38,2},{855,553,24,3},
        {491,579,42,0},{286,178,37,4},{123,480,58,1},{511,277,20,2},{667,207,39,0}};
    for(auto [x,y,r,k]:orbs) place(cover,orb(k),x-r*4/3,y-r*4/3,r*8/3);
    bool ok=savePng(cover,L"build/bubble-cover.png");
    auto icon=orb(6);
    for(auto& p:icon.pixels) {
        int a=p>>24;
        if(a) p=((Rgb(p)*(255.f/a)).pack()&0xffffff)|(a<<24);
    }
    ok=ok && savePng(icon,L"build/bubble-icon.png");
    if(ok){
        std::ifstream png("build/bubble-icon.png",std::ios::binary|std::ios::ate);
        int size=int(png.tellg());
        png.seekg(0);
        std::ofstream out("src/bubble.ico",std::ios::binary);
        const uint16_t header[]={0,1,1,0,0,1,32,uint16_t(size),uint16_t(size>>16),22,0};
        out.write(reinterpret_cast<const char*>(header),sizeof(header));
        out<<png.rdbuf();
        ok=bool(out);
    }
    CoUninitialize();
    return ok?0:1;
}
