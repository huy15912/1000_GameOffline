#pragma once
#include "../native.hpp"
#include "art.hpp"
#include <wincodec.h>

namespace valeart {
// Giải mã các ảnh nhúng, không phụ thuộc vào đường dẫn tới gói tài nguyên.
inline Canvas sprite(IWICImagingFactory* factory,int index){
    Canvas image(32,32);
    auto resource=FindResourceW(nullptr,MAKEINTRESOURCEW(100+index),RT_RCDATA);
    BYTE* bytes=static_cast<BYTE*>(LockResource(LoadResource(nullptr,resource)));
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> convert;
    if(!bytes || FAILED(factory->CreateStream(&stream)) ||
       FAILED(stream->InitializeFromMemory(bytes,SizeofResource(nullptr,resource))) ||
       FAILED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder)) ||
       FAILED(decoder->GetFrame(0,&frame)) || FAILED(factory->CreateFormatConverter(&convert)) ||
       FAILED(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)) ||
       FAILED(convert->CopyPixels(nullptr,128,4096,reinterpret_cast<BYTE*>(image.data.data()))))
        return {0,0};
    return image;
}
}
