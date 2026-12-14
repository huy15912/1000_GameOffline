#include "../src/gemvale/sprites.hpp"
using namespace valeart;
bool savePng(Canvas& img,const wchar_t* path){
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
        SUCCEEDED(frame->WritePixels(img.h,img.w*4,img.w*img.h*4,reinterpret_cast<BYTE*>(img.data.data()))) &&
        SUCCEEDED(frame->Commit()) && SUCCEEDED(writer->Commit());
}

void place(Canvas& dst,const Canvas& src,int x,int y,int scale){
    for(int v=0;v<src.h;++v)for(int u=0;u<src.w;++u){
        unsigned color=src.data[v*src.w+u];
        if(color>>24)dst.rect(x+u*scale,y+v*scale,scale,scale,color);
    }
}
bool make(){
    ComPtr<IWICImagingFactory> factory;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return false;
    Canvas cover(1440,810);
    place(cover,valley(0),0,0,3);
    // PixelDeck phủ tên và nút chơi trên 51% bên trái của ảnh.
    // Giữ cụm ngọc trong vùng giữa theo chiều dọc để tránh bị cắt ở banner rộng.
    for(int i:{0,2,4}){
        auto tile=sprite(factory.Get(),i);
        if(!tile.w)return false;
        switch(i){
        case 0:place(cover,tile,882,183,11);break;
        case 2:place(cover,tile,1161,300,7);break;
        case 4:place(cover,tile,738,300,6);break;
        }
    }
    auto shine=[&](int x,int y,int r){
        cover.rect(x-r,y-3,2*r,6,0xffe098);
        cover.rect(x-3,y-r,6,2*r,0xfff1c1);
        cover.rect(x-6,y-6,12,12,0xfffee2);
    };
    shine(876,270,18);shine(1224,258,15);
    shine(939,471,12);shine(1188,462,18);
    return savePng(cover,L"build/gemvale-cover.png");
}
int main(){
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    bool ok=make();CoUninitialize();return ok?0:1;
}
