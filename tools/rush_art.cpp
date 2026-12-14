#include "../src/rush/art.hpp"
#include <wincodec.h>
#include <fstream>

bool save(IWICImagingFactory* wic,ID2D1Factory* factory,bool icon){
    ComPtr<IWICBitmap> bitmap;
    ComPtr<ID2D1RenderTarget> surface;
    auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
    unsigned w=icon?256:1600,h=icon?256:900;
    if(FAILED(wic->CreateBitmap(w,h,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,&bitmap)) ||
       FAILED(factory->CreateWicBitmapRenderTarget(bitmap.Get(),props,&surface)))return false;
    rush::Art art;art.set(surface.Get());
    surface->BeginDraw();surface->Clear(D2D1::ColorF(0x080d1bu));
    if(icon){
        art.camera(128,143,2.75f,.89f,0,0);
        art.striker({500,255},rush::cyan,1,100);
    }else{
        art.camera(800,451,1.36f,.76f,-.27f,.00029f);
        art.board(0,{},1);
        art.striker({225,230},rush::cyan,1,100);
        art.striker({800,263},rush::hot,2,100);
        for(int i=0;i<28;++i)art.disc({462+i*6.f,292-i*2.4f},i*.8f,rush::lime,.12f);
        art.puck({634,223},24,rush::lime);
    }
    if(FAILED(surface->EndDraw()))return false;
    art={};surface.Reset();
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IWICStream> stream;
    auto fmt=GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(wic->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(icon?L"build/rush-icon.png":L"build/rush-cover.png",GENERIC_WRITE)) &&
        SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)) &&
        SUCCEEDED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame,nullptr)) &&
        SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(w,h)) &&
        SUCCEEDED(frame->SetPixelFormat(&fmt)) && SUCCEEDED(frame->WriteSource(bitmap.Get(),nullptr)) &&
        SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
int main(){
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    bool ok=false;
    {
        ComPtr<IWICImagingFactory> wic;
        ComPtr<ID2D1Factory> factory;
        ok=SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic))) &&
           SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())) &&
           save(wic.Get(),factory.Get(),false) && save(wic.Get(),factory.Get(),true);
    }
    CoUninitialize();
    if(!ok)return 2;
    std::ifstream in("build/rush-icon.png",std::ios::binary|std::ios::ate);
    unsigned n=unsigned(in.tellg());
    in.seekg(0);
    std::ofstream out("build/rush.ico",std::ios::binary);
    const uint16_t header[]={0,1,1,0,0,1,32,uint16_t(n),uint16_t(n>>16),22,0};
    out.write(reinterpret_cast<const char*>(header),sizeof(header));
    out<<in.rdbuf();
    return out?0:3;
}
