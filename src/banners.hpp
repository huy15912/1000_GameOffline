#pragma once
#include "native.hpp"
#include <wincodec.h>

namespace deck {
enum class Theme { Custom, Neon, Rush, Vale, Bubble, Sky };

inline Theme themeFor(const wstring& name) {
    if (name==L"Neon Breaker") return Theme::Neon;
    if (name==L"Puck Rush") return Theme::Rush;
    if (name==L"Gemvale") return Theme::Vale;
    if (name==L"Neon Bubble Pop") return Theme::Bubble;
    if (name==L"Skybound") return Theme::Sky;
    return Theme::Custom;
}

struct Info {
    const wchar_t* genre;
    const wchar_t* players=L"1 người chơi";
    Color accent=0xcbbaff;
};
inline Info details(Theme theme) {
    switch (theme) {
    case Theme::Rush: return {L"Air hockey",L"Đấu máy / LAN",0x69f6ff};
    case Theme::Vale: return {L"Ghép 3",L"1 người chơi",0x68ffdd};
    case Theme::Bubble: return {L"Bắn bóng",L"1 người chơi",0xffb8ed};
    case Theme::Sky: return {L"Bay vô tận",L"1 người chơi",0xffe3a5};
    case Theme::Neon: return {L"Arcade"};
    default: return {L"Game Windows",nullptr};
    }
}

class BannerCanvas : public Window {
    using Matrix=D2D1::Matrix3x2F;
    struct Sheet {
        bool tried=false;
        ComPtr<ID2D1Bitmap> bitmap;
    };
    Sheet sheets[2];
    ComPtr<ID2D1LinearGradientBrush> shade[2];
    struct Word {
        ComPtr<ID2D1PathGeometry> outline;
        Rect bounds{};
        ComPtr<ID2D1LinearGradientBrush> color;
    };
    std::map<wstring,Word> words;

    // Mỗi ảnh nhúng có hai cảnh. Giải mã một lần cho cả banner và thẻ thư viện.
    ID2D1Bitmap* sheet(int index) {
        auto& entry=sheets[index];
        if (entry.tried || !images) return entry.bitmap.Get();
        entry.tried=true;
        auto file=FindResourceW(nullptr,MAKEINTRESOURCEW(101+index),RT_RCDATA);
        if (!file) return nullptr;
        auto data=static_cast<BYTE*>(LockResource(LoadResource(nullptr,file)));
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> pixels;
        if (data && SUCCEEDED(images->CreateStream(&stream)) &&
            SUCCEEDED(stream->InitializeFromMemory(data,SizeofResource(nullptr,file))) &&
            SUCCEEDED(images->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder)) &&
            SUCCEEDED(decoder->GetFrame(0,&frame)) && SUCCEEDED(images->CreateFormatConverter(&pixels)) &&
            SUCCEEDED(pixels->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,
                                        nullptr,0,WICBitmapPaletteTypeCustom)))
            target->CreateBitmapFromWicBitmap(pixels.Get(),nullptr,&entry.bitmap);
        return entry.bitmap.Get();
    }
    void makeGradient(ComPtr<ID2D1LinearGradientBrush>& out,std::initializer_list<D2D1_GRADIENT_STOP> stops) {
        ComPtr<ID2D1GradientStopCollection> colors;
        if (SUCCEEDED(target->CreateGradientStopCollection(stops.begin(),UINT32(stops.size()),&colors)))
            target->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0,0},{0,1}),colors.Get(),&out);
    }
    // Lấy đường viền chữ để tô màu, viền và bóng theo hệ tọa độ của logo.
    bool outline(Word& word,const wstring& label,DWRITE_FONT_WEIGHT weight,float tracking) {
        ComPtr<IDWriteFontCollection> fonts;
        ComPtr<IDWriteFontFamily> family;
        ComPtr<IDWriteFont> font;
        ComPtr<IDWriteFontFace> face;
        UINT32 index=0;
        BOOL found=FALSE;
        if (FAILED(typeFactory()->GetSystemFontCollection(&fonts)) ||
            FAILED(fonts->FindFamilyName(L"Segoe UI",&index,&found)) || !found ||
            FAILED(fonts->GetFontFamily(index,&family)) ||
            FAILED(family->GetFirstMatchingFont(weight,DWRITE_FONT_STRETCH_NORMAL,DWRITE_FONT_STYLE_NORMAL,&font)) ||
            FAILED(font->CreateFontFace(&face))) return false;
        const UINT32 n=UINT32(label.size());
        vector<UINT32> code(label.begin(),label.end());
        vector<UINT16> glyphs(n);
        vector<DWRITE_GLYPH_METRICS> metrics(n);
        vector<float> advances(n);
        DWRITE_FONT_METRICS units{};
        face->GetMetrics(&units);
        if (FAILED(face->GetGlyphIndices(code.data(),n,glyphs.data())) ||
            FAILED(face->GetDesignGlyphMetrics(glyphs.data(),n,metrics.data()))) return false;
        for (UINT32 i=0;i<n;++i) advances[i]=metrics[i].advanceWidth*100.f/units.designUnitsPerEm+tracking;
        ComPtr<ID2D1Factory> d2d;
        target->GetFactory(&d2d);
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(d2d->CreatePathGeometry(&path)) || FAILED(path->Open(&sink)) ||
            FAILED(face->GetGlyphRunOutline(100,glyphs.data(),advances.data(),nullptr,n,FALSE,FALSE,sink.Get())) ||
            FAILED(sink->Close()) || FAILED(path->GetBounds(nullptr,&word.bounds))) return false;
        word.outline=path;
        return true;
    }
    void logoWord(const wstring& label,Rect r,Color top,Color bottom,Color edge,Color shadow,
                  float stroke,float lean=0,float tracking=0,DWRITE_FONT_WEIGHT weight=DWRITE_FONT_WEIGHT_BLACK) {
        auto& word=words[label];
        if (!word.outline && !outline(word,label,weight,tracking)) {
            text(r,label,36,top,900);
            return;
        }
        auto b=word.bounds;
        if (!word.color) {
            makeGradient(word.color,{{0,D2D1::ColorF(top)},{.37f,D2D1::ColorF(top)},{1,D2D1::ColorF(bottom)}});
            if (word.color) {
                word.color->SetStartPoint({0,b.top});
                word.color->SetEndPoint({0,b.bottom});
            }
        }
        Matrix saved;
        target->GetTransform(&saved);
        auto base=Matrix::Translation(-b.left,-b.bottom)*
            Matrix::Scale((r.right-r.left)/(b.right-b.left),(r.bottom-r.top)/(b.bottom-b.top))*
            Matrix::Skew(-lean,0);
        auto path=word.outline.Get();
        target->SetTransform(base*Matrix::Translation(r.left,r.bottom+4)*saved);
        target->DrawGeometry(path,ink(shadow),stroke+2);
        target->FillGeometry(path,ink(shadow));
        target->SetTransform(base*Matrix::Translation(r.left,r.bottom)*saved);
        if (stroke>0) target->DrawGeometry(path,ink(edge),stroke);
        if (word.color) target->FillGeometry(path,word.color.Get());
        else target->FillGeometry(path,ink(top));
        target->SetTransform(saved);
    }
    void sparkle(Point p,float size,Color color,float alpha) {
        circle(p,size*.5f,color,.16f*alpha);
        for (int i=0;i<3;i++) {
            float r=size*(1-i*.33f),w=size*(.08f+.12f*i);
            line({p.x-r*.79f,p.y},{p.x+r*.79f,p.y},color,w,alpha);
            line({p.x,p.y-r},{p.x,p.y+r},color,w,alpha);
        }
    }
    void gemLogo() {
        // Chữ khối bảy hàng với mặt ngọc và gờ sáng trên mỗi nét ngang.
        constexpr int letters[][7]={
            {15,24,24,23,19,27,14},{31,24,24,30,24,24,31},{17,27,31,31,27,27,27},
            {27,27,27,27,27,14,4},{14,27,27,31,27,27,27},{24,24,24,24,24,24,31},{31,24,24,30,24,24,31}};
        constexpr Color rows[]={0xffffe8,0xc6fff2,0x85ffed,0x5bfbe7,0x36e5d4,0x29cbc8,0x26b5c5};
        auto mode=target->GetAntialiasMode();
        target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        for (int layer=2;layer>=0;--layer)
            for (int n=0;n<7;++n) for (int j=0;j<7;++j) for (int i=0;i<5;++i) {
                int bit=16>>i;
                if (!(letters[n][j]&bit)) continue;
                float x=(n*6+i)*10.f,y=43+j*11.f;
                if (layer==2) fill(box(x-2,y-2,14,24),0x091632);
                else if (layer==1) fill(box(x,y+7,10,11),0x126489);
                else {
                    fill(box(x,y,10,11),rows[j]);
                    if (!j || !(letters[n][j-1]&bit)) fill(box(x,y,10,3),0xffffff);
                }
            }
        target->SetAntialiasMode(mode);
        for (int s:{-1,1}) {
            line({205+s*24.f,17},{205+s*109.f,17},0xffdc8f,2);
            for (int i=0;i<3;++i) fill(box(205+s*(117.f+9*i)-2,15,4,4),0xffdf9d);
        }
        for (int i=-4;i<=4;++i) {
            float w=(5-std::abs(i))*3.f;
            fill(box(205-w,15+i*3.f,2*w,3),i<0?0xfff7cf:0xffb44b);
        }
        sparkle({205,16},9,0xffffff,1);
        sparkle({4,46},13,0xfff6be,1);
        sparkle({401,115},12,0xc2fffc,1);
    }
protected:
    ComPtr<IWICImagingFactory> images;
    void discardImages() override {
        for (auto& s:sheets) s={};
        for (auto& s:shade) s.Reset();
        for (auto& [name,word]:words) word.color.Reset();
    }
    void scrim(Rect r,Theme theme) {
        using D2D1::ColorF;
        bool sky=theme==Theme::Sky;
        auto& fade=shade[sky];
        Color c=sky?0x073459:0x080923;
        if (!fade) makeGradient(fade,{{0,ColorF(c,.85f)},{.52f,ColorF(c,.65f)},
                                      {.84f,ColorF(c,.15f)},{1,ColorF(c,0)}});
        if (!fade) return;
        r.right=r.left+std::max(500.f,(r.right-r.left)*.59f);
        fade->SetStartPoint({r.left,0});
        fade->SetEndPoint({r.right,0});
        fade->SetOpacity(theme==Theme::Neon?.22f:theme==Theme::Vale?.72f:1.f);
        target->FillRectangle(r,fade.Get());
    }
    void logo(Theme theme,float x,float y,float w,float h) {
        Matrix saved;
        target->GetTransform(&saved);
        float s=std::min(w/1140.f,h/385.f);
        target->SetTransform(Matrix::Scale(s,s)*Matrix::Translation(x,y+h*.305f-69*s)*saved);
        switch (theme) {
        case Theme::Rush:
            logoWord(L"PUCK",box(59,-2,228,63),0xffffff,0xbddaff,0x08193e,0x1265ad,4,14);
            logoWord(L"RUSH",box(2,67,265,71),0x83ffff,0x00b6fe,0x071535,0x1242a2,4,14);
            for (int i=0;i<3;++i) {
                float u=302.f+19*i;
                line({u,69},{u-17,137},i==0?0xffefd6:i==1?0xff9342:0xff4526,12);
                line({12.f+10*i,54.f-13*i},{48.f+3*i,54.f-13*i},0x84ecff,5);
            }
            break;
        case Theme::Vale: gemLogo(); break;
        case Theme::Bubble:
            logoWord(L"NEON",box(117,0,174,38),0xfffcff,0xff99df,0x7e296e,0x45155f,5,0,14);
            for (int side:{-1,1}) {
                sparkle({204+side*113.f,19},12,0xffb6f5,1);
                circle({204+side*133.f,19},3,0xffc1ec);
            }
            logoWord(L"Bubble",box(0,53,246,69),0xffffff,0x77eaff,0x2456ae,0x292267,6);
            logoWord(L"Pop",box(261,56,149,85),0xfff9ff,0xff89ce,0x963682,0x3d1b62,6);
            break;
        case Theme::Sky:
            logoWord(L"SKYBOUND",box(0,53,427,62),0xfffff4,0xffeac4,0x11547a,0x0f4b6b,1,7,4,DWRITE_FONT_WEIGHT_BOLD);
            for (int side:{-1,1}) for (int i=0;i<3;++i) {
                line({216+side*24.f,13+i*7.f},{216+side*(79.f-i*15),13+i*7.f},0xffe4a1,3);
            }
            sparkle({216,19},17,0xffe4a1,1);
            break;
        default: break;
        }
        target->SetTransform(saved);
    }
    // Các hiệu ứng bám vào tọa độ của tranh, kể cả khi đổi kích thước cửa sổ.
    void ambient(Theme theme,float t) {
        if (theme==Theme::Rush) {
            for (int i=0;i<5;++i) {
                float f=std::fmod(t*1.35f+i*.23f,1.f);
                Point p{925-236*f,375+i*14.f+106*f};
                line(p,{p.x-77,p.y+35},0xd5ffff,2.5f,.9f*std::sin(f*3.14159f));
            }
            for (int i=0;i<23;++i) {
                float f=std::fmod(t*(.78f+i%5*.1f)+i*.413f,1.f);
                float angle=-2.9f+i*.118f,dist=45+f*(125+i%6*25);
                float dx=std::cos(angle),dy=std::sin(angle);
                Point p{1174+dx*dist,292+dy*dist};
                line(p,{p.x+dx*(7+i%4*5),p.y+dy*(7+i%4*5)},i%3?0xffb146:0xfff5ca,
                     1.2f+i%3,std::sin(f*3.14159f)*.92f);
            }
        } else if (theme==Theme::Sky) {
            for (int i=0;i<9;++i) {
                float f=std::fmod(t*(.19f+.027f*(i%3))+i*.37f,1.f);
                float x=1520-f*980, y=55+i*47.f+f*52.f;
                line({x,y},{x+40+i%3*33,y-3-i%3*2},0xfffbed,1.6f,std::sin(f*3.14159f)*.58f);
            }
        } else if (theme==Theme::Bubble) {
            for (int i=0;i<9;++i) {
                float f=std::fmod(.094f*t+i*.274f,1.f),r=5+i%4*3.f;
                Point p{753+i*92.f+std::sin(t*.86f+i)*18,465-f*455};
                float a=std::sin(3.14159f*f);
                target->DrawEllipse(D2D1::Ellipse(p,r,r),ink(0xffe8ff,a*.68f),1.6f);
                circle({p.x-r*.36f,p.y-r*.48f},r*.2f,0xffffff,a);
            }
            for (int i=0;i<3;++i) {
                float f=std::fmod(.46f*t+i/3.f,1.f);
                target->DrawEllipse(D2D1::Ellipse({1122,421},66+f*144,4+f*14),
                    ink(0xfffaff,std::sin(3.14159f*f)*.78f),2);
            }
        } else if (theme==Theme::Vale) {
            constexpr Point stars[]={{1194,104},{986,158},{1059,58},{1278,181},{1136,261},
                                     {1055,123},{1034,283},{860,32},{1228,277},{1376,192}};
            int i=0;
            for (auto p:stars) {
                float a=.5f+.5f*std::sin(t*2.5f+i++*2.3f);
                sparkle(p,6+19*a*a,0xffffcf,a);
            }
            for (int j=0;j<10;++j) {
                float f=std::fmod(t*.8f+j*.31f,1.f);
                fill(box(722+j*4.f,245+56*f,3,8),0xb7edff,0,.7f*std::sin(f*3.14159f));
            }
        }
    }
    // Chỉ kéo giãn phông bên trái. Vẽ chồng hai pixel ở mép để tránh khe đen khi đổi DPI.
    float wideBackdrop(ID2D1Bitmap* bitmap,Rect rect,Rect source,float leftWidth) {
        float split=rect.right-(source.right-source.left-leftWidth)*(rect.bottom-rect.top)/(source.bottom-source.top);
        source.right=source.left+leftWidth*(1+2/(split-rect.left));
        target->DrawBitmap(bitmap,{rect.left,rect.top,split+2,rect.bottom},1,
                           D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,source);
        return split;
    }
    bool scene(Theme theme,Rect rect,bool tile,float time) {
        if (theme==Theme::Custom || theme==Theme::Neon) return false;
        auto bitmap=sheet(theme==Theme::Sky || theme==Theme::Bubble);
        if (!bitmap) return false;
        float w=rect.right-rect.left,h=rect.bottom-rect.top;
        float base=(theme==Theme::Vale || theme==Theme::Sky)?512.f:0.f;
        // Cắt sát biên mỗi nửa để nội suy màu không lẫn tranh bên cạnh.
        float zoom=std::max(w/1536.f,h/508.f);
        float focus=tile?.91f:.60f;
        float bias=theme==Theme::Rush?.70f:theme==Theme::Bubble?0.f:.30f;
        float sw=w/zoom,sh=h/zoom;
        float sx=(1536-sw)*focus,sy=2+(508-sh)*bias;
        // Cửa sổ siêu rộng: nới riêng phần phông bên trái để giữ nguyên chủ thể.
        if (!tile && sh<438) {
            sh=438;
            sy=2+(508-sh)*bias;
            zoom=h/sh;
            rect.left=wideBackdrop(bitmap,rect,box(0,base+sy,1536,sh),696);
            sx=696;
            sw=840;
        }
        target->DrawBitmap(bitmap,rect,1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,box(sx,base+sy,sw,sh));
        if (!tile && time>=0) {
            Matrix saved;
            target->GetTransform(&saved);
            target->SetTransform(Matrix::Translation(-sx,-sy)*Matrix::Scale(zoom,zoom)*
                Matrix::Translation(rect.left,rect.top)*saved);
            ambient(theme,time);
            target->SetTransform(saved);
        }
        return true;
    }
};
} // namespace deck
