#include "../src/skybound/art.hpp"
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
    sky::Illustration art;
    if(!art.init(surface.Get(),0))return false;
    surface->BeginDraw();
    surface->Clear(D2D1::ColorF(0u,0.f));
    if(icon){
        art.oval(128,128,124,124,0x116882);
        art.oval(128,128,115,115,0x84d6d3);
        art.plane(124,125,223,-11);
    }else{
        surface->SetTransform(D2D1::Matrix3x2F::Scale(1.25f,1.25f));
        art.world(box(0,0,1280,720),0,0);
        art.postcard(0);art.texture(box(0,0,1280,720));
    }
    if(FAILED(surface->EndDraw()))return false;
    art.reset();surface.Reset();
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IWICStream> stream;
    auto fmt=GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(wic->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(icon?L"build/skybound-icon.png":L"build/skybound-cover.png",GENERIC_WRITE)) &&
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
    std::ifstream in("build/skybound-icon.png",std::ios::binary|std::ios::ate);
    unsigned n=unsigned(in.tellg());
    in.seekg(0);
    std::ofstream out("build/skybound.ico",std::ios::binary);
    const uint16_t header[]={0,1,1,0,0,1,32,uint16_t(n),uint16_t(n>>16),22,0};
    out.write(reinterpret_cast<const char*>(header),sizeof(header));
    out<<in.rdbuf();
    return out?0:3;
}
