#pragma once
#include "../native.hpp"
#include "flight.hpp"
#include <random>
#include <initializer_list>

namespace sky {
inline float sat(float x){return clamp(x,0.f,1.f);}
inline Color mix(Color a,Color b,float k){
    k=sat(k);
    auto ch=[=](int i){return Color(((a>>i)&255)*(1-k)+((b>>i)&255)*k+.5f)<<i;};
    return ch(0)|ch(8)|ch(16);
}
inline float wrap(float x,float l){return x-std::floor(x/l)*l;}
using Matrix=D2D1::Matrix3x2F;
using Bitmap=ComPtr<ID2D1Bitmap>;
struct Palette {
    Color top,sky,horizon,sun,water,ripple,cloud,shade,distantPeak,peak,face,hill,slope,nearby,tree,grass;
};
constexpr Palette themes[]={
    {0x58b7ce,0xc2e9e1,0xffe8bd,0xfff8d4,0x88c7bd,0xffffcd,0xfffcde,0xe8c9a7,
     0xa2bec2,0x6995a9,0x96c5c4,0x43778a,0x255b72,0x16384f,0x0a2b40,0x72ad90},
    {0x726aa7,0xf5a28e,0xffdd99,0xfff4c0,0xe88b77,0xffdd97,0xffe7b3,0xe88775,
     0xd69290,0xaa647b,0xe18377,0x884e70,0x643966,0x402950,0x291d41,0xe39966},
    {0x101434,0x384d93,0xdb92ab,0xfff4ce,0x444586,0xd9b9ef,0xb7bce7,0x5f6eaf,
     0x877bad,0x514d88,0x8477a7,0x3a4278,0x253463,0x151f49,0x0d1231,0x537c99}
};
// Các lớp giấy đủ rộng để cuộn ngang liền mạch. Chỉ sinh lại khi đổi cảnh hoặc thiết bị.
class Illustration {
    static constexpr float span=1760;
    ID2D1RenderTarget* rt=nullptr;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1SolidColorBrush> brush;
    ComPtr<ID2D1BitmapBrush> grain;
    std::array<Bitmap,4> layers;
    std::array<Bitmap,3> clouds;
    Bitmap balloonArt,islandArt,planeArt,moonArt;
    int biome=-1;
    Palette p=themes[0];
    void bind(ID2D1RenderTarget* t){
        rt=t;brush.Reset();
        rt->CreateSolidColorBrush(D2D1::ColorF(0u),&brush);
    }
    ID2D1Brush* ink(Color col,float a=1){
        brush->SetColor(D2D1::ColorF(col,sat(a)));return brush.Get();
    }
    ComPtr<ID2D1PathGeometry> path(const Point* v,int n,bool closed=true){
        ComPtr<ID2D1PathGeometry> geo;
        ComPtr<ID2D1GeometrySink> sink;
        factory->CreatePathGeometry(&geo);
        geo->Open(&sink);
        sink->BeginFigure(*v,closed?D2D1_FIGURE_BEGIN_FILLED:D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddLines(v+1,n-1);
        sink->EndFigure(closed?D2D1_FIGURE_END_CLOSED:D2D1_FIGURE_END_OPEN);
        sink->Close();return geo;
    }
    void poly(std::initializer_list<Point> v,Color c,float a=1){
        auto g=path(v.begin(),int(v.size()));rt->FillGeometry(g.Get(),ink(c,a));
    }
    template<class F>void bake(Bitmap& dest,float w,float h,float density,F painter){
        ComPtr<ID2D1BitmapRenderTarget> tmp;
        auto parent=rt;
        auto sz=D2D1::SizeF(w,h);
        auto pixels=D2D1::SizeU(UINT32(w*density),UINT32(h*density));
        if(FAILED(rt->CreateCompatibleRenderTarget(sz,pixels,&tmp)))return;
        bind(tmp.Get());rt->BeginDraw();rt->Clear(D2D1::ColorF(0u,0.f));
        painter();
        if(SUCCEEDED(rt->EndDraw()))tmp->GetBitmap(&dest);
        bind(parent);
    }
    void paper(){
        std::mt19937 r(971);
        vector<unsigned> dots(256*256);
        for(auto& value:dots){
            int a=r()%32;
            value=(a<<24)|((r()&1)?0x010101*a:0);
        }
        auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        Bitmap texture;
        if(FAILED(rt->CreateBitmap(D2D1::SizeU(256,256),dots.data(),256*4,props,&texture)))return;
        auto bp=D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_WRAP,D2D1_EXTEND_MODE_WRAP,D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        rt->CreateBitmapBrush(texture.Get(),bp,&grain);
    }
    void conifer(float x,float y,float height,Color dark,Color light){
        float s=height/100;
        rect(box(x-s*1.4f,y-height,2.8f*s,height),dark);
        for(int i=0;i<4;++i){
            float w=(10+i*3.8f)*s,h=(30+i*5)*s,a=y+(i*15.f-103)*s;
            poly({{x,a},{x+w*.54f,a+h*.65f},{x+w,a+h},{x,a+h*.89f},{x-w,a+h},{x-w*.55f,a+h*.66f}},dark);
            poly({{x,a},{x,a+h*.88f},{x-w,a+h},{x-w*.55f,a+h*.66f}},light);
        }
    }
    void mountain(float x,float y,float w,float h,bool distant,int seed){
        Color dark=distant?p.distantPeak:p.peak,light=distant?mix(p.distantPeak,p.horizon,.38f):p.face;
        Color snow=mix(p.cloud,light,distant?.55f:.13f);
        float l=x-w,r=x+w,b=y+h;
        poly({{l,b},{x-w*.56f,y+h*.53f},{x-w*.38f,y+h*.46f},{x-w*.13f,y+h*.13f},
              {x,y},{x+w*.32f,y+h*.35f},{x+w*.52f,y+h*.46f},{r,b}},dark);
        poly({{l,b},{x-w*.56f,y+h*.53f},{x-w*.38f,y+h*.46f},{x-w*.13f,y+h*.13f},
              {x,y},{x-w*.05f,y+h*.31f},{x+w*.06f,y+h*.46f},{x-w*.16f,b}},light);
        poly({{x-w*.38f,y+h*.46f},{x-w*.1f,y+h*.23f},{x-w*.31f,b},{l,b}},dark,.23f);
        poly({{x,y},{x+w*.32f,y+h*.35f},{x+w*.12f,y+h*.23f},{x+w*.35f,y+h*.75f}},light,.44f);
        if(biome!=1){
            float z=biome==2 && seed%2==0?.5f:1;
            poly({{x,y},{x-w*.13f*z,y+h*.13f*z},{x-w*.32f*z,y+h*.38f*z},
                  {x-w*.17f*z,y+h*.28f*z},{x-w*.13f*z,y+h*.31f*z},{x-w*.04f*z,y+h*.19f*z},
                  {x+w*.04f*z,y+h*.26f*z},{x+w*.07f*z,y+h*.2f*z},{x+w*.23f*z,y+h*.26f*z}},snow);
            poly({{x,y},{x-w*.04f*z,y+h*.19f*z},{x+w*.04f*z,y+h*.26f*z},
                  {x+w*.07f*z,y+h*.2f*z},{x+w*.23f*z,y+h*.26f*z}},dark,.34f);
        }
        if(!distant)for(int j=0;j<5;++j){
            float u=.38f+.045f*j;
            line({x+w*(u-.05f),y+h*u},{x+w*(u+.11f),y+h*(u+.26f)},light,1.2f,.34f);
        }
    }
    void lighthouse(float x,float y,float s){
        Color wall=0xffedca,red=0xe15c42;
        poly({{x-10*s,y},{x-6*s,y-54*s},{x+6*s,y-54*s},{x+10*s,y}},wall);
        for(int i=0;i<2;++i){
            float a=y-(16+25*i)*s,k=(9-2*i)*s;
            poly({{x-k,a},{x-k+s,a-10*s},{x+k-s,a-10*s},{x+k,a}},red);
        }
        poly({{x,y},{x,y-54*s},{x+6*s,y-54*s},{x+10*s,y}},p.nearby,.36f);
        rect(box(x-10*s,y-57*s,20*s,4*s),p.nearby);
        rect(box(x-6*s,y-68*s,12*s,11*s),p.tree);
        rect(box(x-4*s,y-66*s,8*s,8*s),0xffeb8c);
        poly({{x-9*s,y-68*s},{x,y-77*s},{x+9*s,y-68*s}},red);
        line({x,y-76*s},{x,y-82*s},p.tree,s);
        for(int j=0;j<3;++j)rect(box(x-2*s,y-(10+16*j)*s,3*s,5*s),p.tree);
        for(int i=1;i<=4;++i)oval(x,y-62*s,9*i*s,9*i*s,0xffce73,.075f);
    }
    void hills(int layer){
        std::mt19937 rng(8159+biome*73+layer);
        auto r=[&](int n){return int(rng()%n);};
        // Nối đồi và tán thông tại mép hai lớp liên tiếp.
        if(layer<2){
            int n=layer?9:14;
            for(int i=0;i<n;++i){
                float x=i*span/n+r(70),h=layer?105+r(158):212+r(106);
                if(layer && i==5)h=270;
                float w=h*(.74f+r(62)*.01f);
                if(biome==1){h*=.63f;w*=1.18f;}
                if(biome==2){h*=i%3==0?1.06f:.74f;w*=.92f;}
                for(float px:{x-span,x,x+span})if(px+w>=0 && px-w<=span)
                    mountain(px,340-h,w,h,layer==0,i);
            }
            return;
        }
        auto curve=[&](float x){
            float u=x*2*pi/span;
            return layer==2?132+53*std::cos(2*u+1.4f)+18*std::sin(5*u)+5*std::sin(u*15):
                             135-78*std::cos(1*u+.85f)-32*std::cos(u*3+.5f)+9*std::sin(u*7);
        };
        Color dark=layer==2?p.hill:p.nearby;
        Color lit=mix(dark,p.grass,layer==2?.12f:.17f);
        if(layer==2)lighthouse(1060,curve(1060)+4,1.1f);
        for(int i=0;i<(layer==2?210:125);++i){
            float x=r(int(span)),y=curve(x);
            float h=layer==2?9+r(28):14+r(62);
            if(layer==2 && std::abs(x-1060)<32)continue;
            for(float px:{x-span,x,x+span})if(px+26>=0 && px-26<=span)
                conifer(px,y+7,h,dark,lit);
        }
        vector<Point> edge;
        for(int i=0;i<=int(span);i+=4)edge.push_back({float(i),curve(float(i))});
        edge.push_back({span,370});edge.push_back({0,370});
        auto g=path(edge.data(),int(edge.size()));
        rt->FillGeometry(g.Get(),ink(dark));
        if(layer==3){
            for(int i=0;i<=int(span);i+=4)edge[i/4].y+=53+14*std::sin(i*6*pi/span);
            auto front=path(edge.data(),int(edge.size()));
            rt->FillGeometry(front.Get(),ink(p.tree));
        }
    }
    void cloud(int index){
        // Vẽ mép giấy sáng, thân mây và phần bóng đổ thành ba lớp.
        std::mt19937 r(93+index*7);
        struct Puff {float x,y,r;};
        vector<Puff> parts;
        for(int i=0;i<15;++i){
            float v=std::sin(pi*i/14);
            float radius=(10+(r()%35)*v)*(index==2?.62f:1);
            parts.push_back({23+20.f*i,114-radius,radius});
        }
        for(int k=0;k<3;++k){
            Color c=k==0?p.shade:k==1?p.cloud:mix(p.cloud,p.shade,.18f);
            float dy=k==0?7:k==1?0:5;
            for(auto f:parts)oval(f.x,f.y+dy+f.r*.33f,f.r*1.19f,f.r,c);
            oval(172,114+dy,154,12,c);
        }
        oval(150,126,121,6,p.shade,.28f);
        oval(221,142,75,2,p.cloud,.86f);
    }
    void balloon(){
        // Các múi giấy dọc co dần về giỏ mây.
        poly({{57,131},{103,131},{90,171},{70,171}},0xa54134);
        for(float x:{67,93})line({x,150},{80+(x-80)*.65f,191},0x562f3a,1.6f);
        for(int k=0;k<5;++k){
            Color c=k%2?0xffefc9:0xe6583d;
            float w=69-k*14;
            vector<Point> shell;
            for(int side:{1,-1})for(int j=0;j<=38;++j){
                float a=side==1?j/38.f:1-j/38.f;
                float radius=std::pow(std::max(0.f,std::sin(pi*a)),.54f)*(1.22f-.55f*a)+a*.14f;
                shell.push_back({80+side*w*radius,10+151*a});
            }
            auto g=path(shell.data(),int(shell.size()));
            rt->FillGeometry(g.Get(),ink(c));
        }
        oval(61,54,25,28,0xfff3bf,.14f);
        rect(box(68,171,24,4),0x643840);
        rect(box(70,186,20,15),0x874434);
        rect(box(68,185,24,5),0xeb994a);
    }
    void island(){
        poly({{8,111},{26,148},{64,155},{85,187},{110,183},{132,202},{179,162},{207,158},{236,111}},p.slope);
        poly({{8,111},{26,148},{64,155},{85,187},{90,131}},p.hill);
        poly({{80,124},{132,202},{179,162},{167,127}},p.nearby);
        poly({{110,129},{132,202},{145,135}},p.tree);
        poly({{167,127},{179,162},{207,158},{236,111}},p.hill);
        for(int i=0;i<8;++i){
            float x=42+i*21;
            conifer(x,116,32+float(i*47%57),p.nearby,p.hill);
        }
        oval(122,112,114,23,p.slope);
        oval(122,108,114,20,p.grass);
        oval(121,103,95,14,mix(p.grass,p.sun,.28f));
        for(int i=0;i<8;++i)oval(35+float(i*31%170),103+float(i%3)*4,5+i%4,2,p.cloud,.75f);
        for(int i=0;i<4;++i)conifer(34+i*19,106,31+float(i*41%62),p.tree,p.hill);
        poly({{134,102},{140,76},{173,76},{180,102}},0xffeac4);
        poly({{127,79},{148,57},{164,58},{186,79}},0xca4937);
        rect(box(147,87,9,15),p.slope);rect(box(163,85,8,9),0xfbb654);
    }
    void origami(){
        // Các nếp gấp dùng chung đỉnh ở mũi máy bay.
        Point tip{420,30},back{16,43},fold{127,117},base{151,209},wing{187,223};
        poly({{16,50},{420,37},{187,230},{164,199},{151,216},{127,124}},0x432340,.16f);
        poly({back,tip,fold},0xff6d49);
        poly({back,{15,42},{418,28},tip,{25,49}},0xfff7dd);
        poly({{42,43},{59,42},{155,109},{142,114}},0xffede1);
        poly({fold,base,tip},0x902644);
        poly({{135,124},base,tip},0xc1333e);
        poly({base,{169,169},tip},0x6d2344);
        poly({{128,117},tip,wing},0xfffcdf);
        poly({{145,123},tip,wing},0xe34b35);
        poly({{145,123},tip,{193,203}},0xf85839);
        poly({{145,123},{162,117},{210,204},wing},0xffedd4);
        poly({{167,114},{173,112},{218,197},{213,201}},0xffc196);
        poly({{128,117},tip,{145,123}},0xffcead);
        line({128,117},tip,0xfffff2,2);
        line(wing,tip,0xb63b31,1);
        // Dấu hình sao trên cánh.
        poly({{222,121},{230,133},{246,130},{234,141},{236,156},{227,145},{212,149},{223,137}},0xffefd6);
    }
    void tile(int layer,float start,float top,float L,float R){
        float first=L-wrap(L+start,span);
        for(float x=first;x<R;x+=span)
            image(layers[layer],box(x,top,span,370));
        if(top+370<950)rect(box(L,top+369.5f,R-L,650),layer==2?p.hill:p.tree);
    }
    void grad(Rect r,Color a,Color b){
        ComPtr<ID2D1GradientStopCollection> stops;
        D2D1_GRADIENT_STOP points[]={{0,D2D1::ColorF(a)},{1,D2D1::ColorF(b)}};
        ComPtr<ID2D1LinearGradientBrush> g;
        if(SUCCEEDED(rt->CreateGradientStopCollection(points,2,&stops)) &&
           SUCCEEDED(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0,r.top},{0,r.bottom}),stops.Get(),&g)))
            rt->FillRectangle(r,g.Get());
    }
    void image(const Bitmap& b,Rect r,float alpha=1){
        if(b)rt->DrawBitmap(b.Get(),r,alpha);
    }
public:
    void rect(Rect r,Color c,float a=1){rt->FillRectangle(r,ink(c,a));}
    void line(Point a,Point b,Color c,float weight=1,float alpha=1){
        rt->DrawLine(a,b,ink(c,alpha),weight);
    }
    void oval(float x,float y,float w,float h,Color c,float a=1){
        rt->FillEllipse(D2D1::Ellipse({x,y},w,h),ink(c,a));
    }
    void ring(float x,float y,float w,float h,Color c,float stroke,float alpha=1){
        rt->DrawEllipse(D2D1::Ellipse({x,y},w,h),ink(c,alpha),stroke);
    }
    void sparkle(float x,float y,float s,Color col,float alpha=1){
        line({x-s,y},{x+s,y},col,1.6f,alpha);
        line({x,y-s*1.36f},{x,y+s*1.36f},col,1.6f,alpha);
        oval(x,y,.23f*s,.32f*s,col,alpha);
    }
    void reset(){*this=Illustration{};}
    bool init(ID2D1RenderTarget* t,int id){
        if(rt==t && biome==id)return true;
        reset();bind(t);rt->GetFactory(&factory);biome=id;p=themes[id];paper();
        for(int i=0;i<4;++i)bake(layers[i],span,370,1.25f,[&]{hills(i);});
        for(int i=0;i<3;++i)bake(clouds[i],350,152,1.5f,[&]{cloud(i);});
        bake(balloonArt,160,210,2,[&]{balloon();});
        bake(islandArt,244,210,2,[&]{island();});
        bake(planeArt,440,250,2,[&]{origami();});
        // Hai cung tròn gặp nhau tại hai đầu trăng, chừa phần trời trong suốt.
        if(id==2)bake(moonArt,128,128,2,[&]{
            Point v[130];
            float tilt=std::atan2(-18.f,24.f),half=std::acos(15.f/61);
            for(int i=0;i<=64;++i){
                float t=i/64.f,a=tilt+half+2*(pi-half)*t,b=tilt+pi+half*(1-2*t);
                v[i]={64+61*std::cos(a),64+61*std::sin(a)};
                v[i+65]={88+61*std::cos(b),46+61*std::sin(b)};
            }
            rt->FillGeometry(path(v,130).Get(),ink(p.sun));
        });
        return layers[3] && planeArt && balloonArt && islandArt && clouds[2];
    }
    void texture(Rect view,float a=.265f){
        if(grain){grain->SetOpacity(a);rt->FillRectangle(view,grain.Get());}
    }
    void plane(float x,float y,float w,float pitch,float alpha=1){
        D2D1_MATRIX_3X2_F base;
        rt->GetTransform(&base);
        float k=w/440;
        rt->SetTransform(Matrix::Rotation(pitch,{x,y})*base);
        image(planeArt,box(x-210*k,y-112*k,w,250*k),alpha);
        rt->SetTransform(base);
    }
    void seagull(float x,float y,float t,float a){
        float wing=std::sin(t*9)*20;
        Color edge=0x182a43;
        oval(x,y+1,23,10,edge,a);
        poly({{x-30,y+2},{x-15,y-8},{x+7,y-5},{x+31,y-12},{x+23,y+3},{x+4,y+9},{x-13,y+9}},edge,a);
        poly({{x-24,y},{x-17,y-6},{x+12,y+2},{x+21,y},{x+4,y+7},{x-14,y+6}},0xfff4da,a);
        poly({{x-9,y},{x+6,y-12-wing},{x+32,y-16-wing},{x+15,y-4-wing*.45f},{x+8,y+3}},edge,a);
        line({x+7,y-13-wing},{x+32,y-17-wing},0xfff7dc,2,a);
        poly({{x-35,y+3},{x-21,y-2},{x-22,y+5}},0xff9828,a);
        oval(x-15,y-4,2,2,0xffffff,a);
    }
    void water(Rect view,float distance,float t,bool danger){
        float L=view.left-4,R=view.right+4;
        float level=ground+13;
        rect(box(L,level,R-L,view.bottom-level+5),mix(p.slope,p.tree,.38f));
        for(int i=0;i<2;++i){
            float w=i?56:36;
            float start=L-wrap(L+distance*(i?.82f:.56f)-t*23,w);
            for(float x=start;x<R+w;x+=w)
                oval(x,level+5+i*9,w*.69f,12,i?mix(p.water,p.slope,.45f):danger?0xff8354:p.ripple,.96f);
        }
        for(int i=0;i<52;++i){
            float x=wrap(i*439.f-distance*.93f,1850)-254;
            rect(box(x,676+i*31%68,7+i*11%47,2),p.ripple,.55f+.28f*std::sin(t*3+i));
        }
    }
    void launcher(float x,float angle,float time){
        constexpr Color wood=0x91422d,shade=0x4b2c34,gold=0xffbe58;
        float y=launchY;
        for(int s:{-1,1}){
            float b=x+55*s;
            Point joint{x+34*std::sin(angle*pi/180),y+34*std::cos(angle*pi/180)};
            line({b,675},joint,shade,19);
            line({b,675},joint,wood,11);
            line({b,675},{x+83*s,675},shade,16);
        }
        rect(box(x-87,623,174,20),shade);
        rect(box(x-87,619,174,10),gold);
        for(int i=-2;i<=2;++i)oval(x+i*32,632,3,3,0xc57741);
        line({x-137,662},{x-137,421},shade,6);
        oval(x-137,420,6,6,gold);
        for(int i=0;i<6;++i){
            float a=x-137-13*i,b=a-13;
            float h=429+std::sin(time*3+i*.6f)*3+i*2;
            float z=431+std::sin(time*3+(i+1)*.6f)*3+i*2;
            poly({{a,h},{b,z},{b,z+20-2*i},{a,h+22-2*i}},i%2?0xfff0d2:0xe35031);
        }
        D2D1_MATRIX_3X2_F before;
        rt->GetTransform(&before);
        rt->SetTransform(Matrix::Rotation(-angle,{x,y})*before);
        rect(box(x-113,y+25,212,22),shade);
        rect(box(x-113,y+21,212,9),gold);
        rect(box(x-110,y+31,205,10),wood);
        rect(box(x-100,y-11,12,36),shade);
        rect(box(x-100,y-11,12,8),gold);
        for(int i=0;i<3;++i){
            float a=x+35+i*21;
            poly({{a,y+31},{a+9,y+36},{a,y+41},{a+8,y+41},{a+17,y+36},{a+8,y+31}},gold);
        }
        oval(x,y+34,22,22,shade);
        oval(x,y+34,15,15,gold);
        oval(x,y+34,8,8,wood);
        rt->SetTransform(before);
    }
    void obstacle(Kind kind,float x,float y,float alpha=1){
        if(kind==Island)image(islandArt,box(x-122,y-114,244,210),alpha);
        else image(balloonArt,box(x-66,y-86,132,173),alpha);
    }
    void gem(float x,float y,float s,float life){
        Color shade=0xb65a24;
        oval(x,y,s*1.82f,s*1.82f,0xffde77,.18f+.05f*life);
        oval(x,y,s*1.4f,s*1.4f,0xfffdab,.31f);
        poly({{x,y-1.24f*s},{x+.82f*s,y},{x,y+1.26f*s},{x-.82f*s,y}},shade);
        poly({{x,y-s},{x+.67f*s,y},{x,y+s},{x-.67f*s,y}},0xff9816);
        poly({{x,y-s},{x+.67f*s,y},{x-.67f*s,y}},0xffdd48);
        poly({{x,y-s},{x-.67f*s,y},{x,y+.16f*s}},0xffffed);
        poly({{x,y+s},{x-.67f*s,y},{x,y+.16f*s}},0xffc424);
        if(life>.1f)sparkle(x+.27f*s,y-.65f*s,s*.42f,0xffffff,life);
    }
    void world(Rect view,float t,float distance,bool reduced=false){
        float L=view.left-4,R=view.right+4;
        float drift=reduced?0:distance;
        float wind=reduced?0:t;
        float sunX=biome==2?908:994,sunY=biome==2?108:258;
        rect(inset(view,-4),p.top);
        grad(box(L,-70,R-L,383),p.top,p.sky);
        grad(box(L,312,R-L,224),p.sky,p.horizon);
        for(int i=28;i>=1;--i){
            float r=88+i*10;
            oval(sunX,sunY,r,r,p.sun,biome==2?.014f:.029f);
        }
        if(biome==2){
            std::mt19937 random(768);
            for(int i=0;i<146;++i){
                float x=random()%1800-230.f,y=random()%344;
                float a=.58f+.36f*std::sin(i+wind*(1.15f+(i%8)*.16f));
                if(i%15==0)sparkle(x,y,4,p.sun,a);
                else oval(x,y,1.3f,1.3f,p.sun,a);
            }
        }
        float rad=biome==2?61:99;
        if(moonArt)image(moonArt,box(sunX-64,sunY-64,128,128));
        else oval(sunX,sunY,rad,rad,p.sun);
        ring(sunX,sunY,rad+12,rad+12,p.sun,1.4f,.55f);
        ring(sunX,sunY,rad+28,rad+28,p.sun,1,.35f);
        for(int i=0;i<14;++i){
            float x=wrap(i*473.f-wind*(3+i%4)-drift*.047f+301,2010)-380;
            float y=25+float((i*157+15)%375);
            float w=147+float((i*71)%265);
            image(clouds[i%3],box(x,y,w,w*.435f),biome==2?.36f:i%3==0?.6f:.86f);
        }
        for(int i=0;i<9;++i){
            float x=wrap(815-i*39-wind*19-drift*.15f,1720)-133;
            float y=73+25*std::sin(i*.52f)+6*std::sin(i+wind*.91f);
            float flap=5*std::sin(4*wind+i*1.8f);
            line({x-7,y-flap},{x,y+2},p.nearby,1.9f,.62f);
            line({x,y+2},{x+7,y-1-flap},p.nearby,1.9f,.62f);
        }
        tile(0,drift*.065f,193,L,R);
        tile(1,drift*.145f,193,L,R);
        grad(box(L,531,R-L,284),p.water,p.slope);
        for(int j=0;j<100;++j){
            float x=wrap(j*397.f-drift*.177f+4*std::sin(wind*.78f+j),1740)-182;
            float y=536+j*41%143;
            rect(box(x,y,6+j*23%50,1+j%2),p.ripple,.23f+.14f*std::sin(wind*1.86f+j));
        }
        for(int j=0;j<32;++j){
            float x=sunX-70+float(j*19%94)+std::sin(wind*1.7f+j)*10;
            rect(box(x,533+j*3.3f,12+float(j*23%51),2),p.ripple,.64f);
        }
        tile(2,drift*.28f,499,L,R);
        tile(3,drift*.46f,602,L,R);
        for(int i=0;i<6;++i){
            float x=wrap(i*377.f-wind*11-drift*.53f,2050)-389;
            image(clouds[i%3],box(x,527+(i*71)%127,455,183),.27f);
        }
    }
    void postcard(float t){
        // Vệt gió uốn vòng, nối vào nếp sau cánh.
        float y=289+11*std::sin(t*1.31f),x=906+8*std::sin(t*.79f);
        auto arc=[&](Point a,Point b,Point c,Point d){
            Point prev=a;
            for(int i=1;i<=126;++i){
                float u=i/126.f,v=1-u;
                Point m{v*v*v*a.x+3*v*v*u*b.x+3*v*u*u*c.x+u*u*u*d.x,
                        v*v*v*a.y+3*v*v*u*b.y+3*v*u*u*c.y+u*u*u*d.y};
                if((i+int(t*6))%7<4)line(prev,m,0xfff8df,3,.94f);
                prev=m;
            }
        };
        arc({446,482},{628,583},{776,379},{636,374});
        arc({636,374},{519,370},{596,568},{x-74,y+12});
        plane(x,y,427,-7+2.8f*std::sin(t*.98f));
        image(balloonArt,box(1170,339+10*std::sin(t*.86f),53,69),.9f);
    }
};
}
