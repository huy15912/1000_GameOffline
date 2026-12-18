#pragma once
#include "../native.hpp"
#include "engine.hpp"
namespace rush {
constexpr Color white=0xf6f9ff,cyan=0x54e8ff,hot=0xff6846,lime=0xd4ff43,base=0x090e1a,gray=0xa3b5cc;
constexpr Color hue[]={0x31ddfc,0xff5b41,0xc89bff,0xeaff43,0x34f4a5,0xff66b1,0x87a2ff,0xffc457,0x70ffa8,0xff9473,0xecefff,0xcca963};
constexpr Color accent[]={0x41cfff,0xed6bff,0x95edff,0x9365ff,0x39ffbf,0xffb949,0x96a0ff,0xff6534,0x50e2dd,0xc3fc43};
constexpr const wchar_t* looks[]={L"Ion",L"Blaze",L"Nova",L"Volt",L"Mint",L"Bloom",L"Indigo",L"Gold",L"Jade",L"Peach",L"Pearl",L"Bronze"};
constexpr const wchar_t* trails[]={L"Tia sáng",L"Sao băng",L"Song song",L"Hạt bụi",L"Làn sóng",L"Quang phổ"};
constexpr const wchar_t* blasts[]={L"Pháo hoa",L"Nhật thực",L"Kim cương",L"Sóng âm",L"Lốc xoáy",L"Mưa sao"};
inline Color tone(Color a,Color b,float k){
    auto ch=[&](int i){return unsigned(((a>>i)&255)*(1-k)+((b>>i)&255)*k+.5f)<<i;};
    return ch(0)|ch(8)|ch(16);
}
// Giữ nguyên tọa độ mạng. Phép đối xứng này dùng được theo cả hai chiều.
struct CourtView{
    bool mirrored=false;
    int side(int i)const{return mirrored?1-i:i;}
    float x(float value)const{return mirrored?W-value:value;}
    V direction(V v)const{return {mirrored?-v.x:v.x,v.y};}
};
struct Art{
    using Mat=D2D1::Matrix3x2F;
    ID2D1RenderTarget* rt=nullptr;
    ComPtr<ID2D1SolidColorBrush> b;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1Bitmap> rink;
    int savedMap=-1,savedEvent=-2;
    CourtView view;
    bool savedMirror=false;
    float savedScale=0,savedMargin=-1,extraWidth=0;
    float cx=672,cy=399,zoom=1.1f,pers=.00023f,tilt=.93f,yaw=0;
    void set(ID2D1RenderTarget* t){
        if(t==rt)return;
        rt=t;rt->GetFactory(&factory);
        rt->CreateSolidColorBrush(D2D1::ColorF(0u),&b);
    }
    void camera(float x,float y,float z,float pitch,float rot,float depth,CourtView court={}){
        view=court;
        cx=x;cy=y;zoom=z;tilt=pitch;yaw=rot;pers=depth;
    }
    float depth(float y)const{return zoom/(1-(y-M)*pers);}
    Point proj(V v,float z=0)const{
        float x=view.x(v.x)-500,y=v.y-M,k=std::cos(yaw),l=std::sin(yaw);
        float dy=y*k+x*l,d=depth(dy+M);
        return {cx+(x*k-y*l)*d,cy+(dy*tilt-z*std::sqrt(1-tilt*tilt))*d};
    }
    V unproj(Point p)const{
        float y=(p.y-cy)/(zoom*tilt+pers*(p.y-cy));
        float x=(p.x-cx)/depth(y+M),k=std::cos(yaw),l=std::sin(yaw);
        return {view.x(500+x*k+y*l),M+y*k-x*l};
    }
    ID2D1Brush* pen(Color c,float a=1){
        b->SetColor(D2D1::ColorF(c,clamp(a,0.f,1.f)));return b.Get();
    }
    void dot(Point p,float r,Color c,float a=1,float ratio=1){
        rt->FillEllipse(D2D1::Ellipse(p,r,r*ratio),pen(c,a));
    }
    void ring(Point p,float r,Color c,float w=1,float a=1,float ratio=1){
        rt->DrawEllipse(D2D1::Ellipse(p,r,r*ratio),pen(c,a),w);
    }
    void stroke(Point p,Point q,Color c,float w=1,float a=1){
        rt->DrawLine(p,q,pen(c,a),w);
    }
    void path(const Point* pts,int n,Color c,float a=1){
        ComPtr<ID2D1PathGeometry> g;ComPtr<ID2D1GeometrySink> sink;
        if(FAILED(factory->CreatePathGeometry(&g)) || FAILED(g->Open(&sink)))return;
        sink->BeginFigure(*pts,D2D1_FIGURE_BEGIN_FILLED);sink->AddLines(pts+1,n-1);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);sink->Close();rt->FillGeometry(g.Get(),pen(c,a));
    }
    void shape(std::initializer_list<Point> v,Color c,float a=1){path(v.begin(),int(v.size()),c,a);}
    void glow(Point p,float r,Color c,float a,float ratio=1){
        for(int j=1;j<=7;++j)dot(p,r*j/7,c,a*(8-j)/29.f,ratio);
    }
    void bar(V v,V q,Color c,float w=1,float a=1,float z=0){stroke(proj(v,z),proj(q,z),c,w*zoom,a);}
    void disc(V v,float r,Color c,float a=1,float h=0){dot(proj(v,h),depth(v.y)*r,c,a,tilt);}
    void loop(V v,float r,Color c,float w,float a=1,float h=0){ring(proj(v,h),depth(v.y)*r,c,w*zoom,a,tilt);}
    void slab(float margin,float z,Color c,float a=1){
        float l=-margin-extraWidth,t=-margin,r=W+extraWidth+margin,d=H+margin,h=22+margin*.26f;
        shape({proj({l+h,t},z),proj({r-h,t},z),proj({r,t+h},z),proj({r,d-h},z),
            proj({r-h,d},z),proj({l+h,d},z),proj({l,d-h},z),proj({l,t+h},z)},c,a);
    }
    void striker(V v,Color c,int skin,float charge,float height=0,float scale=1){
        auto dk=tone(c,base,.74f);
        disc(v,44*scale,0x03060c,.7f,-11);
        glow(proj(v),77,c,.34f,tilt);
        for(int z=0;z<14;z+=3)disc(v,37*scale,dk,1,z+height);
        loop(v,36*scale,c,3,1,5+height);
        disc(v,36*scale,c,1,14+height);disc(v,31*scale,dk,1,15+height);
        loop(v,33*scale,white,1.4f,.8f,15+height);
        for(int z=16;z<39;z+=3)disc(v,20,tone(dk,c,(z-16)/31.f),1,z+height);
        disc(v,20,c,1,39+height);loop(v,19,white,1.6f,.85f,39+height);
        disc(v,14,tone(c,base,.44f),1,40+height);
        for(int i=0;i<skin%3+1;++i){
            float x=v.x+6*(i-(skin%3)*.5f);
            bar({x+2,v.y-6},{x-2,v.y+6},white,2.5f,.94f,41+height);
        }
        for(int k=0;k<10;++k){
            float t=k*.24f+3.63f;
            disc(v+V{std::cos(t),std::sin(t)}*27,1.8f,charge>k*10?white:c,.95f,17+height);
        }
    }
    void puck(V v,float r,Color c,float a=1){
        glow(proj(v),r*2.6f,c,.33f*a,tilt);
        disc(v,r+3,0x02050e,a,-4);
        disc(v,r,c,a,3);disc(v,r,0x0b1226,a,9);
        loop(v,r-1,white,2,a,10);
        disc(v,r*.68f,c,a,11);disc(v,r*.34f,white,a,11);
    }
    // Phần kính và khung bàn được dựng một lần ở độ phân giải cửa sổ.
    void board(int map,const Frame& f,float t,float cacheScale=0){
        if(cacheScale>0 && f.event!=6){
            if(!rink || savedMargin!=f.margin() || savedMap!=map || savedEvent!=f.event || cacheScale!=savedScale || savedMirror!=view.mirrored){
                rink.Reset();
                ComPtr<ID2D1BitmapRenderTarget> layer;
                auto dim=D2D1::SizeF(1360,800);
                auto pixels=D2D1::SizeU(UINT32(1360*cacheScale+.5f),UINT32(800*cacheScale+.5f));
                if(SUCCEEDED(rt->CreateCompatibleRenderTarget(dim,pixels,&layer))){
                    Art still;still.set(layer.Get());still.camera(680,cy,zoom,tilt,yaw,pers,view);
                    layer->BeginDraw();layer->Clear(D2D1::ColorF(0u,0.f));
                    still.glass(map,f,0);
                    if(SUCCEEDED(layer->EndDraw()))layer->GetBitmap(&rink);
                    savedMargin=f.margin();savedMap=map;savedScale=cacheScale;savedEvent=f.event;savedMirror=view.mirrored;
                }
            }
            if(rink)rt->DrawBitmap(rink.Get(),box(cx-680,0,1360,800));
            else glass(map,f,t);
        }else glass(map,f,t);
        moving(map,f,t);
    }
    void glass(int map,const Frame& f,float t){
        extraWidth=f.margin();
        Color color=accent[map],marks=tone(color,0x89a9db,.5f);
        float goal=f.gate(),gap=f.gap();
        bool blackout=f.event==3;
        slab(43,-96,0x03060f,.66f);
        for(int i=-57;i<=0;i+=9)slab(32,float(i),i==-30?color:i==-12?0x4c5974:0x151e34);
        slab(32,0,0x354560);slab(29,1,0x172137);slab(16,1,0x080e20);
        slab(3,0,color);slab(0,0,blackout?0x030513:tone(0x081126,color,.075f));
        float alpha=blackout?.085f:1.f;
        glow(proj({500,M}),235,color,.085f*alpha,tilt);
        for(int i:{0,1}){
            float x=i?f.rightX():f.leftX(),s=i?-1.f:1.f;Color c=i?hot:cyan;
            glow(proj({x+s*120,M}),181,c,.16f*alpha,tilt);
            if(gap<=0)continue;
            bar({x+s*156,0},{x+s*156,H},c,2,.4f*alpha);
            for(int j=0;j<40;++j){
                float k=pi*j/40-pi/2,h=k+pi/40;
                bar({x+s*std::cos(k)*129,goal+std::sin(k)*129},{x+s*std::cos(h)*129,goal+std::sin(h)*129},c,3,.66f*alpha);
            }
            bar({x,goal-gap},{x,goal+gap},0x070e19,29);
            bar({x-s*10,goal-gap},{x-s*10,goal+gap},c,6);
            for(int j:{-1,1}){
                float y=goal+j*gap;disc({x,y},9,c);disc({x,y},4,white);
            }
        }
        for(int i=0;i<int(f.width()/35);++i)for(int j=0;j<14;++j)disc({f.leftX()+27.f+i*35,27.f+j*35},1.13f,marks,.24f*alpha);
        for(int j=0;j<24;++j)bar({500.f,5+j*21.f},{500.f,17+j*21.f},marks,2,.6f*alpha);
        loop({500,M},centerRadius,marks,2.5f,.55f*alpha);loop({500,M},80,marks,1,.3f*alpha);
        loop({500,M},24,marks,2,.45f*alpha);
        // Mép nhôm, dải đèn và phản xạ mặt kính.
        for(int i:{0,1}){
            float y=i?H:0,s=i?1.f:-1.f;
            for(int k=0;k<26;++k){
                float x=f.leftX()+34+k*(f.width()-100)/25;
                Color c=k<13?cyan:hot;
                bar({x,y+s*20},{x+28,y+s*20},c,5,.57f+.34f*std::sin(k*.7f+t*4));
                bar({x,y+s*20},{x+28,y+s*20},white,1,.7f);
                bar({x,y},{x,y-s*31},c,22,.035f*alpha);
            }
            if(map==1 || f.event==4)bar({237,y},{763,y},lime,10,.9f);
        }
        for(float x:{225.f,672.f}){
            shape({proj({x,0}),proj({x+76,0}),proj({x-100,H}),proj({x-178,H})},white,.028f*alpha);
            bar({x+88,0},{x-88,H},white,7,.035f*alpha);
        }
    }
    void moving(int map,const Frame& f,float t){
        Color color=accent[map];float goal=f.gate(),gap=f.gap();
        for(int i:{0,1}){
            float x=i?f.rightX():f.leftX(),y=i?H:0,s=i?-1.f:1.f;
            if(f.side[i].fx[1]>0){
                bar({x+s*12,goal-gap},{x+s*12,goal+gap},lime,22,.38f);
                bar({x+s*12,goal-gap},{x+s*12,goal+gap},lime,6);
            }
            if(map==9){
                float d=f.edge(map);
                for(int j=0;j<10;++j)bar({f.leftX()+10,y+s*d*j/10},{f.rightX()-10,y+s*d*j/10},color,d*.1f,.22f);
                bar({f.leftX()+10,y+s*d},{f.rightX()-10,y+s*d},color,5);
            }
            float u=f.leftX()+std::fmod(t*285+i*f.width()/2,f.width());
            if(u>f.leftX()+39 && u<f.rightX()-39)glow(proj({u,y-s*20}),31,u<500?cyan:hot,.45f,tilt);
        }
        if(map==3 || map==4)for(int i=0;i<(map==3?1:2);++i){
            V v=map==3?V{500,M}:f.point(map,i);
            glow(proj(v),84,color,.64f,tilt);disc(v,40,0x05081b);
            for(int j=0;j<6;++j){
                float a=t*(i?-2:2)+j*1.047f;
                loop(v,40+j*3,color,1.8f,1-j*.14f);
                disc(v+V{std::cos(a),std::sin(a)}*(43+j*2),3,white);
            }
        }
        if(map==5 || map==8 || map==7)for(int i=0;i<(map==5?4:2);++i){
            V v=f.point(map,i);
            if(map==7){
                float u=std::fmod(f.time,4.f);
                glow(proj(v),72,color,u<1?.25f:.85f,tilt);loop(v,72,color,2);
                loop(v,12+std::fmod(t*45,60.f),0xffc040,3,.85f);
            }else{
                puck(v,27,color);loop(v,18,base,4,1,13);
            }
        }
        if(map==2 || map==6)for(int i=0;i<38;++i){
            V a{37+float((i*149)%925),48+float((i*311)%410)};
            if(map==6){
                V w=f.wind()*.081f;
                bar(a,a+w,white,2,.4f);disc(a+w,3,white,.6f);
            }else disc(a,2+std::sin(t*2+i),white,.7f);
        }
    }
};
}
