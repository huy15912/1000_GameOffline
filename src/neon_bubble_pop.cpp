#include "native.hpp"
#include "bubble_game.hpp"
#include "bubble_art.hpp"
#include "bubble_audio.hpp"
#include <numeric>

namespace {
using namespace bubble;
using art::palette;
constexpr Color white=0xfffaff,muted=0xcecae7,cyan=0x82e4fc,pink=0xff8eae,gold=0xffda81;
constexpr Color night=0x16152f,buttonFill=0x34305b,lilac=0xc4afff;
constexpr int rates[]={60,90,120,144,165,240,0};
constexpr float boardX=276;
wstring number(int n){
    wstring s=to_wstring(n);
    for(int i=int(s.size())-3;i>0;i-=3) s.insert(i,1,L'.');
    return s;
}
enum Screen { Home, Map, Match, Pause, Options, End, Guide };
enum Action { None, ClassicBtn, JourneyBtn, RushBtn, Back, Quit, Settings, Mute, Full, Pausing,
              Swap, Retry, Resume, Continue, Rate, Sync, Effects, Counter, Help, Volume, Symbols, LevelBtn=50 };
struct Particle {
    Vec p,v;
    float life,total,size;
    int color;
    enum Type {Drop, Ring, Dropped, Ray, Star} type;
};
struct Popup { Vec p; wstring msg; float life; Color color; };
struct ArtSet {
    art::Image sky=art::sky(),title=art::logo();
    vector<art::Image> sprites,halos;
    ArtSet(){
        for(int i=0;i<8;++i){
            sprites.push_back(art::orb(i));
            halos.push_back(art::halo(palette[i]));
        }
    }
};
class BubbleWindow:public Window {
    Game g;
    Audio audio;
    Preferences prefs{L"NeonBubblePop"};
    ArtSet artSet;
    ComPtr<ID2D1Bitmap> backdrop,logo;
    ComPtr<ID2D1BitmapRenderTarget> cached;
    ComPtr<ID2D1Bitmap> layer;
    array<int,11> lastStats{};
    array<ComPtr<ID2D1Bitmap>,8> sprites,halos;
    Screen screen=Home,previous=Home;
    array<int,countLevels> stars{};
    array<int,3> best{};
    int rate=2,measured=0,chosen=0,turnPoints=0;
    bool fx=true,fps=true,sessionMute=false,resetClock=true,drag=false,keyL=false,keyR=false;
    float recoil=0,swapping=0,pulse=0;
    Vec impact{};
    float clockSec=0,age=0,displayScore=0,displayCharge=0,scorePulse=0,finishTime=0;
    int wave=0,volume=80;
    bool symbols=true;
    Action focus=None,pressed=None;
    array<float,80> heat{};
    void setSymbols(bool enabled){
        symbols=enabled;
        for(int i=0;i<6;++i){sprites[i].Reset();artSet.sprites[i]=art::orb(i,symbols);}
    }
    vector<Particle> particles;
    vector<Popup> labels;
    vector<std::pair<Action,Rect>> buttons;
    std::mt19937 random{924};
    Path guide;
    float lastAim=50;
    float rnd(){return float(random()%10000)/10000;}
    float ox() const{return (width-1080)*.5f;}
    float oy() const{return (height-800)*.5f;}
    Point mouse() const {return {pointer.x-ox(),pointer.y-oy()};}
    float logicalScale(float w,float h)const override{return std::min(w/1080,h/800);}
    void resized() override {layer.Reset();cached.Reset();}
    void discardImages() override {
        resized();
        backdrop.Reset();logo.Reset();
        for(auto& image:sprites) image.Reset();
        for(auto& image:halos) image.Reset();
    }
    void upload(const art::Image& img,ComPtr<ID2D1Bitmap>& dest) {
        if(dest) return;
        auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        target->CreateBitmap(D2D1::SizeU(img.w,img.h),img.pixels.data(),img.w*4,props,&dest);
    }
    void orb(float x,float y,float r,int type,float alpha=1,float squish=0) {
        float w=r*4/3;
        if(sprites[type]) target->DrawBitmap(sprites[type].Get(),box(x-w*(1+squish),y-w*(1-squish),w*2*(1+squish),w*2*(1-squish)),alpha);
        else circle({x,y},r,palette[type],alpha);
    }
    void glow(Point p,float r,int color,float alpha){
        if(halos[color]) target->DrawBitmap(halos[color].Get(),box(p.x-r,p.y-r,2*r,2*r),alpha);
    }
    void ring(Point p,float r,Color c,float size=1,float a=1){
        target->DrawEllipse(D2D1::Ellipse(p,r,r),ink(c,a),size);
    }
    void sparkle(float x,float y,float r,Color c) {
        for(int k=1;k<=4;++k) {
            float d=r/k;
            line({x-d,y},{x+d,y},c,float(k),.8f);
            line({x,y-d},{x,y+d},c,float(k),.8f);
        }
    }
    void panel(Rect r,float a=.95f) {
        fill(box(r.left,r.top+6,r.right-r.left,r.bottom-r.top),0x08091d,24,.36f);
        fill(r,night,24,a);
        border(inset(r,.7f),lilac,24,1.4f,.32f);
    }
    void title(float x,float y,float w) {
        if(logo) target->DrawBitmap(logo.Get(),box(x,y,w,w*896/960));
        else text(box(x,y,w,w*.87f),L"Neon Bubble Pop",int(w/9),cyan,900);
    }
    Action hit()const {
        for(auto [action,r]:buttons) if(inside(r,mouse())) return action;
        return None;
    }
    bool clickable()const override{return hit()!=None;}
    float button(Action act,Rect r){
        buttons.emplace_back(act,r);
        return fx?heat[act]:float(inside(r,mouse()) || focus==act);
    }
    void choice(Action act,Rect r,const wstring& label,bool primary=false,int size=19){
        float hot=button(act,r);
        if(primary){
            fill(box(r.left,r.top+4,r.right-r.left,r.bottom-r.top),0x572ea2,16);
            gradient(r,0x9368f6,0x6637d2,16);
        } else fill(r,buttonFill,16);
        fill(r,white,16,hot*.1f);
        border(inset(r,.7f),lilac,16,1.4f,.4f+.58f*hot);
        text(r,label,size,white,700);
    }
    void tool(Action act,float x,float y,wchar_t glyph) {
        auto r=box(x,y,48,48);
        float hot=button(act,r);
        fill(r,night,24,.86f);
        fill(r,lilac,24,hot*.24f);
        border(r,lilac,24,1.25f,.32f+hot*.62f);
        icon(r,glyph,20,white);
    }
    void toolsBar(float x,float y) {
        tool(Mute,x,y,audio.muted?0xe74f:0xe767);
        tool(Settings,x+56,y,0xe713);
        tool(Full,x+112,y,fullscreen?0xe73f:0xe740);
    }
    void atmosphere(bool playing){
        if(!fx) return;
        for(int i=0;i<54;++i){
            float x=(width*art::noise(15,i))-ox(),y=art::noise(45,i)*488;
            if(playing && x>18 && x<1062 && y>72) continue;
            float a=art::sq(.5f+.5f*std::sin(clockSec*(1.2f+art::noise(55,i))+i));
            if(a<.06f) continue;
            circle({x,y},1+a,white,a*.9f);
            if(i%3==0){
                line({x-a*7,y},{x+a*7,y},white,1,a*.8f);
                line({x,y-a*7},{x,y+a*7},white,1,a*.8f);
            }
        }
        if(!playing){
            for(int k=0;k<2;++k){
                float t=std::fmod(clockSec+k*3.3f,6.6f);
                if(t>1) continue;
                float x=(k?406.f:1120.f)-t*490,y=12+t*219;
                for(int j=1;j<=16;++j)
                    line({x+(j-1)*8,y-(j-1)*3.58f},{x+j*8,y-j*3.58f},white,1.8f,(1-j/16.f)*std::sin(t*art::pi));
            }
        }
    }
    void home(){
        atmosphere(false);
        float t=fx?clockSec:0;
        float opening=fx?art::sat(age/.55f):1;
        float lift=30*art::sq(1-opening)-5*std::sin(2*t);
        struct Satellite {float x,y,r;int c;};
        constexpr Satellite sats[]={{317,149,45,Pink},{748,116,29,Mint},{773,272,51,Cyan},
            {337,330,34,Gold},{712,357,22,Violet},{260,249,14,Cyan},{362,53,14,Mint},{828,194,13,Gold}};
        int j=0;
        for(auto b:sats) {
            ++j;
            float s=fx?art::sat((age-j*.026f)/.36f):1;
            float q=s-1;
            orb(b.x+std::sin(t*.8f+j)*6,b.y+std::sin(t*1.6f+j*2)*10+35*(1-s),
                b.r*(1+2.65f*q*q*q+1.65f*q*q),b.c);
        }
        title(338,26+lift,404);
        sparkle(278,191+lift,9,white);sparkle(730,207-lift,12,white);
        sparkle(634,363+lift,8,gold);
        fill(box(288,394,504,53),night,26,.83f);
        text(box(100,399,880,42),L"Ghép từ 3 bóng cùng màu để tạo chuỗi nổ",20,white,700);
        const wchar_t* names[]={L"Vô tận",L"Hành trình",L"Đua điểm"};
        wstring sub[]={L"Kỷ lục   "+number(best[Classic]),L"12 màn   ·   "+to_wstring(std::accumulate(stars.begin(),stars.end(),0))+L" / 36 sao",L"90 giây   ·   Kỷ lục   "+number(best[Rush])};
        for(int i=0;i<3;++i){
            float x=107+i*294,y=488;
            auto r=box(x,y,278,160);
            float hot=button(Action(ClassicBtn+i),r);
            Color accent=i==0?lilac:i==1?gold:pink;
            fill(box(x,y+7,278,160),0x0c0b27,26,.67f);
            if(!i) gradient(r,0x8957ee,0x5626ba,26);
            else gradient(r,0x282443,night,26);
            fill(r,accent,26,hot*.14f);
            border(inset(r,.9f),i?accent:white,26,1.8f,.48f+.48f*hot);
            fill(box(x+21,y+18,50,46),i?accent:white,15,.13f+.11f*hot);
            if(i) icon(box(x+21,y+18-hot*3,50,46),i==1?0xe735:0xe916,27,accent);
            else text(box(x+21,y+9-hot*3,50,54),L"∞",38,white,700);
            icon(box(x+215+hot*6,y+16,42,48),0xe72a,22,i?accent:white);
            text(box(x+22,y+69,237,42),names[i],27,white,800,left);
            text(box(x+23,y+112,237,31),sub[i],17,i?muted:white,600,left);
        }
        toolsBar(886,32);
        fill(box(326,700,428,56),night,28,.9f);
        text(box(336,700,408,56),L"Enter chơi Vô tận     ·     Tab chọn chế độ",17,white,600);
        choice(Quit,box(920,702,126,50),L"Thoát",false,17);
    }
    void mapScreen(){
        atmosphere(false);
        choice(Back,box(57,51,147,49),L"Quay lại");
        text(box(243,44,594,65),L"Hành trình",41,white,900);
        text(box(128,115,824,38),L"Dọn sạch bàn trước khi hết lượt. Bắn càng ít, càng nhiều sao.",20,white,600);
        for(int i=0;i<countLevels;++i){
            float x=58+245*(i%4),y=186+179*(i/4);
            auto r=box(x,y,228,159);
            float hot=button(Action(LevelBtn+i),r);
            panel(r);
            fill(r,lilac,24,.13f*hot);
            if(i==chosen || hot>.05f) border(r,i==chosen?gold:lilac,24,2,i==chosen?1:hot);
            text(box(x+16,y+10,62,32),i<9?L"0"+to_wstring(i+1):to_wstring(i+1),19,lilac,800,left);
            for(int n=0;n<3;++n) icon(box(x+120+n*28,y+14,24,24),n<stars[i]?0xe735:0xe734,18,n<stars[i]?gold:0x9993b9);
            float s=fx?art::sat((age-.026f*i)/.24f):1;
            for(int row=0;row<10;++row){
                auto pattern=levels[i].layout[row];
                for(int c=0;c<int(pattern.size());++c) if(pattern[c]!='.')
                    circle({x+114+6.4f*(c-5+.5f*(row%2)),y+41+5.5f*row+10*(1-s)},2.9f*s,palette[pattern[c]-'0']);
            }
            text(box(x+8,y+90,212,36),levels[i].name,21,white,700);
            text(box(x,y+123,228,27),to_wstring(levels[i].shots)+L" lượt bắn",16,muted,600);
        }
        fill(box(255,734,570,46),night,23,.88f);
        text(box(255,734,570,46),L"Dùng phím mũi tên để chọn màn, nhấn Enter để chơi",17,white,600);
    }
    void sidebars(){
        bool journey=g.mode==Journey,rush=g.mode==Rush;
        text(box(22,24,222,56),journey?levels[g.stage].name:rush?L"Đua điểm":L"Vô tận",26,white,800,left);
        panel(box(22,100,222,214));
        text(box(44,117,180,30),L"ĐIỂM",16,muted,700,left);
        line({44,218},{222,218},lilac,1,.31f);
        icon(box(43,231,24,28),0xe735,17,gold);
        text(box(75,231,138,28),L"KỶ LỤC",15,muted,700,left);
        text(box(44,258,180,40),number(std::max(g.score,best[g.mode])),24,gold,700,left);
        panel(box(22,332,222,177));
        wstring info=journey?L"Màn "+to_wstring(g.stage+1)+L" / 12":L"Cấp "+to_wstring(g.level);
        text(box(43,346,180,38),info,21,white,700,left);
        if(journey){
            text(box(43,393,182,43),to_wstring(levels[g.stage].shots-g.shots)+L" lượt còn lại",23,cyan,700,left);
            text(box(43,450,180,36),L"3 sao  ≤  "+to_wstring(levels[g.stage].gold)+L" phát",17,gold,600,left);
        } else {
            if(rush){
                int sec=int(std::ceil(g.timeLeft));
                text(box(43,381,180,44),to_wstring(sec/60)+(sec%60<10?L":0":L":")+to_wstring(sec%60),32,sec<=10?pink:cyan,800,left);
            }
            text(box(43,rush?426:399,185,rush?28:48),rush?L"Lượt trượt còn lại":L"Trần hạ khi hết\nlượt bắn trượt",16,muted,600,left);
            float pitch=181.f/g.interval();
            for(int i=0;i<g.interval();++i)
                fill(box(43+i*pitch,468,pitch-4,12),i<g.misses?(g.misses<2?pink:lilac):0x474364,6);
        }
        panel(box(836,100,222,306));
        text(box(841,116,212,36),L"NĂNG LƯỢNG",16,muted,700);
        text(box(841,287,212,40),g.special==Rainbow?L"Cầu vồng":L"Bom Nova",22,white,800);
        text(box(844,332,206,52),g.special==Rainbow?L"Ghép các màu chạm\nvào bóng cầu vồng":L"Phá mọi màu trong\nbán kính hai ô",16,muted,600);
        panel(box(836,424,222,85));
        text(box(858,424,103,85),L"COMBO",17,muted,700,left);
    }
    void hud(){
        tool(Pausing,836,28,0xe769);
        toolsBar(892,28);
        float ease=fx?std::sin(scorePulse*art::pi):0;
        text(box(42,143-ease*4,191,67),number(int(displayScore+.5f)),g.score<1000000?41:30,white,800,left);
        text(box(949,424-ease*3,88,85),L"×"+to_wstring(std::max(1,g.combo)),32+int(ease*4),pink,800,right);
        Point p{947,219};
        ring(p,55,0x393654,7);
        Color accent=g.special==Rainbow?cyan:gold;
        float end=displayCharge*.062832f;
        for(float a=0;a<end;a+=.115f){
            float b=std::min(end,a+.123f);
            line({p.x+55*std::sin(a),p.y-55*std::cos(a)},{p.x+55*std::sin(b),p.y-55*std::cos(b)},accent,7);
        }
        if(end>.01f) circle({p.x+55*std::sin(end),p.y-55*std::cos(end)},4,white);
        orb(p.x,p.y-9,26+(fx?1.5f*std::sin(clockSec*3):0),g.special);
        text(box(896,237,102,30),to_wstring(g.charge)+L"%",17,white,700);
        if(fps){
            fill(box(22,735,116,39),night,19,.9f);
            text(box(22,735,116,39),measured?to_wstring(measured)+L" FPS":L"— FPS",15,muted,700);
        }
        choice(Help,box(883,724,175,50),L"Cách chơi   F1",false,17);
    }
    void boardFrame(){
        auto frame=box(boardX-9,8,546,782);
        fill(box(boardX-11,16,550,781),0x0b0a22,30,.67f);
        gradient(frame,0x302856,0x1d1b42,27);
        border(inset(frame,1),lilac,27,2,.72f);
        gradient(box(boardX,16,528,756),0x10112a,0x191836,18);
        for(float x:{boardX,boardX+528}){
            line({x,38},{x,limit},lilac,3,.38f);
            for(int j=0;j<10;++j) line({x,72.f+j*56},{x,82.f+j*56},lilac,3,.78f);
        }
        for(int y=0;y<14;++y) for(int x=0;x<11-y%2;++x)
            circle({boardX+24+x*48+y%2*24,40+y*spacing},1.7f,lilac,.13f);
        gradient(box(boardX,limit+4,528,148),0x29234e,0x1e1b40,18);
    }
    void arena(){
        hud();
        atmosphere(true);
        target->PushAxisAlignedClip(box(boardX-5,15,538,768),D2D1_ANTIALIAS_MODE_ALIASED);
        bool low=false;
        for(int i=0;i<cells;++i) if(g.grid[i]!=Empty){
            Vec p=g.centerOf(i);
            float x=boardX+p.x,y=p.y-spacing*art::sq(g.slide/.18f);
            float r=22.7f,squash=0,flash=0;
            if(fx){
                float a=art::sat((g.elapsed-.021f*(i/cols)-.009f*(i%cols))/.27f)-1;
                r*=1+2.5f*a*a*a+1.5f*a*a;
                y-=22*a*a;
                if(pulse>0){
                    float dx=p.x-impact.x,dy=p.y-impact.y,d=art::len(dx,dy);
                    float t=std::max(0.f,(1-pulse)*.46f-d*.0009f);
                    float impulse=std::sin(t*32)*std::exp(-11*t)*art::sat(1-d/210);
                    x+=dx*impulse*.12f;
                    y+=(dy*.11f-6)*impulse;
                    squash=impulse*.21f;
                }
                if(g.pending && g.delays[i]>0){
                    flash=art::sat(1-g.delays[i]/19.f);
                    r*=1+flash*flash*.32f;
                }
            }
            if(p.y>525) low=true;
            if(r<=.01f) continue;
            orb(x,y,r,g.grid[i],1,squash);
            if(flash>0) circle({x,y},r*.97f,white,flash*flash*.61f);
        }
        float danger=low?(fx?.77f+.23f*std::sin(g.elapsed*8):1):.52f;
        line({boardX,limit},{boardX+528,limit},pink,8,danger*.12f);
        for(int i=0;i<22;++i) line({boardX+i*24,limit},{boardX+i*24+15,limit},pink,2,danger);
        if(g.ready()){
            if(lastAim!=g.angle){guide=g.trace(g.angle);lastAim=g.angle;}
            Color color=palette[g.current];
            float phase=fx?std::fmod(g.elapsed*55,20.f):0;
            for(float d=66+phase;d<guide.length;d+=20){
                int segment;
                auto p=guide.at(d,segment);
                circle({boardX+p.x,p.y},5,color,.14f);
                circle({boardX+p.x,p.y},2.8f,color,.96f);
                circle({boardX+p.x,p.y},1.3f,white);
            }
            if(guide.slot>=0){
                Vec p=g.centerOf(guide.slot);
                orb(boardX+p.x,p.y,22,g.current,.45f);
                ring({boardX+p.x,p.y},23,color,2);
                if(fx) ring({boardX+p.x,p.y},26+1.8f*std::sin(g.elapsed*6),color,1,.37f);
            }
        }
        if(g.ball!=Empty){
            if(fx) for(int i=7;i>=1;--i){
                int s;
                auto p=g.flight.at(std::max(0.f,g.travel-i*12),s);
                circle({boardX+p.x,p.y},22-i*2.5f,palette[g.ball],(8-i)*.057f);
                circle({boardX+p.x,p.y},9-i,white,(8-i)*.047f);
            }
            orb(boardX+g.projectile.x,g.projectile.y,23.5f,g.ball);
        }
        for(auto& f:particles){
            Point p{boardX+f.p.x,f.p.y};
            float a=f.life/f.total,b=1-a;
            Color color=palette[f.color];
            if(f.type==Particle::Dropped) orb(p.x,p.y,22*f.size,f.color,std::min(a*4,1.f));
            if(f.type==Particle::Ring){
                float r=14+f.size*(1-a*a*a);
                glow(p,r*1.68f,f.color,.92f*a);
                ring(p,r,color,6*a,.23f*a);
                ring(p,r-2,white,1.6f*a,a*.8f);
                if(b<.52f){
                    glow(p,r*1.08f,f.color,1-1.9f*b);
                    float length=r*(1-1.9f*b);
                    line({p.x-length,p.y},{p.x+length,p.y},white,3,a*a);
                    line({p.x,p.y-length},{p.x,p.y+length},white,3,a*a);
                }
            }
            if(f.type==Particle::Drop){
                float r=f.size*a;
                circle(p,r,color,a);
                circle({p.x-r*.28f,p.y-r*.28f},r*.36f,white,a);
            }
            if(f.type==Particle::Ray){
                Point q{p.x-f.v.x*.052f*a,p.y-f.v.y*.052f*a};
                line(p,q,color,5*a,a);
                line(p,q,white,2*a,a);
                circle(p,2*a,white,a);
            }
            if(f.type==Particle::Star){
                float r=f.size*std::sin(b*art::pi);
                float dx=std::cos(b*3+f.size)*r,dy=std::sin(b*3+f.size)*r;
                glow(p,r*2.1f,f.color,a);
                line({p.x-dx,p.y-dy},{p.x+dx,p.y+dy},white,1.8f,a);
                line({p.x+dy,p.y-dx},{p.x-dy,p.y+dx},white,1.8f,a);
                circle(p,r*.29f,white,a);
            }
        }
        for(auto& l:labels) {
            float x=clamp(l.p.x,123.f,405.f)+boardX,y=std::max(40.f,l.p.y);
            float a=std::min(1.f,l.life*4);
            int size=fx?21+int(4*art::sat((l.life-.68f)*7)):21;
            text(box(x-123,y-18,246,40),l.msg,size,night,900,center,a);
            text(box(x-123,y-20,246,40),l.msg,size,l.color,900,center,a);
        }
        target->PopAxisAlignedClip();
        float dx=std::sin(g.angle),dy=-std::cos(g.angle);
        float kick=fx?art::sq(recoil)*10:0;
        Point hub{540-dx*kick,704-dy*kick};
        Color current=palette[g.current];
        circle(hub,55,0x443770);
        ring(hub,54,lilac,2,.65f);
        ring(hub,46,night,10);
        for(int k=-6;k<=6;++k){
            float a=k*.225f;
            line({hub.x+std::sin(a)*44,hub.y-std::cos(a)*44},{hub.x+std::sin(a)*49,hub.y-std::cos(a)*49},0xced1ff,2,.8f);
        }
        for(int i:{-1,1}){
            Point p{hub.x+dx*59+dy*13*i,hub.y+dy*59-dx*13*i};
            line(hub,p,0x8873d3,13);
            line(hub,p,white,5);
            circle(p,6,current);
            circle(p,3,white);
        }
        circle(hub,38,night);
        ring(hub,36,current,3);
        float hot=screen==Match && g.ready()?button(Swap,box(310,650,130,123)):0;
        circle({375,704},34,night);
        ring({375,704},34,lilac,2,.52f+hot*.48f);
        float s=fx?swapping:0;
        orb(375+165*s,704+std::sin(s*art::pi)*31,22+6*s,g.next);
        orb(hub.x-165*s,hub.y-std::sin(s*art::pi)*31,28-6*s,g.current);
        text(box(305,740,140,28),L"Kế tiếp",16,muted,600);
        if(screen==Match && g.ready()) choice(Swap,box(633,678,142,52),L"Đổi bóng",false,18);
        else text(box(633,678,142,52),L"Đổi bóng",18,muted,600,center,.6f);
        text(box(633,731,142,28),L"Space",15,muted,600);
    }
    void overlay(){
        fill(box(-ox(),-oy(),width,height),0x07081d,0,.74f);
        if(screen==Guide){
            panel(box(262,135,556,530),.99f);
            text(box(270,160,540,52),L"Cách chơi",32,white,800);
            const wchar_t* a[]={L"Ngắm và bắn",L"Đổi bóng",L"Tạm dừng",L"Toàn màn hình"};
            const wchar_t* b[]={L"Chuột trái  /  ← → và Enter",L"Chuột phải  /  Space",L"Esc  /  P",L"F11"};
            for(int i=0;i<4;++i){
                text(box(300,229+i*47,166,43),a[i],18,muted,600,left);
                text(box(468,229+i*47,310,43),b[i],18,white,700,right);
            }
            line({300,427},{780,427},lilac,1,.48f);
            text(box(272,442,536,118),L"Ghép ít nhất 3 bóng cùng màu. Bật vào tường\nđể bắn vòng qua vật cản. Bóng mất liên kết với\ntrần sẽ rơi và giúp nạp năng lượng nhanh hơn.",18,white,500);
            choice(Back,box(330,582,420,52),L"Tiếp tục",true);
            return;
        }
        if(screen==Options){
            panel(box(294,57,492,686),.99f);
            text(box(309,74,462,62),L"Cài đặt",33,white,800);
            const wchar_t* names[]={L"Giới hạn FPS",L"Đồng bộ dọc",L"Chuyển động",L"Hiện FPS",L"Ký hiệu trên bóng",L"Âm thanh",L"Âm lượng"};
            wstring values[]={rates[rate]?to_wstring(rates[rate]):L"Tự do",vsync?L"Bật":L"Tắt",fx?L"Đầy đủ":L"Giảm",fps?L"Bật":L"Tắt",symbols?L"Bật":L"Tắt",audio.muted?L"Tắt":audio.available()?L"Bật":L"Lỗi thiết bị",to_wstring(volume)+L"%"};
            Action act[]={Rate,Sync,Effects,Counter,Symbols,Mute,Volume};
            for(int i=0;i<7;++i) {
                float y=154+i*63;
                text(box(337,y,224,48),names[i],19,white,600,left);
                choice(act[i],box(571,y,171,48),values[i],false,18);
            }
            text(box(319,596,442,36),hardware?L"Direct2D   ·   GPU":L"Direct2D   ·   Dự phòng",16,muted,600);
            choice(Back,box(338,653,404,54),L"Quay lại",true);
            return;
        }
        bool paused=screen==Pause,win=g.result==Cleared;
        panel(box(313,156,454,488),.99f);
        wstring heading=paused?L"Tạm dừng":win?L"Qua màn!":g.result==TimeUp?L"Hết giờ":g.result==NoShots?L"Hết lượt bắn":L"Bóng chạm vạch";
        text(box(320,182,440,58),heading,35,white,800);
        text(box(320,242,440,42),number(g.score)+L" điểm",26,cyan,700);
        if(win) {
            for(int i=0;i<3;++i) icon(box(472+48*i,292,40,39),i<g.stars()?0xe735:0xe734,30,i<g.stars()?gold:muted);
        } else text(box(320,292,440,39),to_wstring(g.shots)+L" phát bắn",18,muted,500);
        if(paused) {
            choice(Resume,box(356,353,368,54),L"Tiếp tục",true);
            choice(Settings,box(356,417,368,54),L"Cài đặt");
        } else {
            bool another=win && g.stage+1<countLevels;
            choice(another?Continue:Retry,box(356,353,368,54),another?L"Màn tiếp theo":L"Chơi lại",true);
            if(g.mode==Journey) choice(JourneyBtn,box(356,417,368,54),L"Chọn màn");
        }
        if(paused || (win && g.stage+1<countLevels)) choice(Retry,box(356,481,368,54),L"Chơi lại");
        choice(Back,box(356,550,368,54),L"Về menu");
    }
    void sceneTransform(){
        target->SetTransform(D2D1::Matrix3x2F::Translation(ox(),oy())*D2D1::Matrix3x2F::Scale(scale,scale));
    }
    void background(){
        target->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale));
        float w=std::max(width,height*16/9),h=w*9/16;
        if(backdrop) target->DrawBitmap(backdrop.Get(),box((width-w)/2,(height-h)/2,w,h));
        sceneTransform();
    }
    // Nền, đường biên và chữ tĩnh dùng lại cùng một bitmap cho đến khi
    // thông số trên bảng điểm thay đổi hoặc cửa sổ đổi kích thước.
    void matchLayer(){
        array<int,11> stats{g.mode,g.stage,g.score,g.combo,g.level,g.charge,g.special,
            g.shots,g.misses,int(std::ceil(g.timeLeft)),best[g.mode]};
        if(!cached) target->CreateCompatibleRenderTarget(&cached);
        if(cached && (!layer || stats!=lastStats)){
            layer.Reset();
            auto* window=target;
            target=cached.Get();
            target->BeginDraw();
            target->Clear(D2D1::ColorF(0x070622u));
            background();sidebars();boardFrame();
            if(SUCCEEDED(target->EndDraw())) cached->GetBitmap(&layer);
            target=window;
            lastStats=stats;
        }
        if(layer){
            target->SetTransform(D2D1::Matrix3x2F::Identity());
            target->DrawBitmap(layer.Get(),nullptr,1,D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
            sceneTransform();
        } else {background();sidebars();boardFrame();}
    }
    void draw() override {
        upload(artSet.sky,backdrop);upload(artSet.title,logo);
        for(int i=0;i<8;++i){
            upload(artSet.sprites[i],sprites[i]);
            upload(artSet.halos[i],halos[i]);
        }
        buttons.clear();
        if(screen==Home || (screen==Options && previous==Home)){background();home();}
        else if(screen==Map){background();mapScreen();}
        else {matchLayer();arena();}
        if(screen==Pause || screen==Options || screen==End || screen==Guide){
            buttons.clear();
            overlay();
        }
        for(auto [a,r]:buttons){
            if(pressed==a) fill(r,white,16,.18f);
            if(focus==a) border(inset(r,-3),gold,17,3);
        }
        if(fx && age<.19f && screen!=Match)
            fill(box(-ox(),-oy(),width,height),night,0,.48f*art::sq(1-age/.19f));
    }
    void label(Vec p,wstring s,Color color) {
        if(labels.size()>=8) labels.erase(labels.begin());
        labels.push_back({p,s,.83f,color});
    }
    void events(){
        int dropped=0,notes=0;
        int batch=0;
        for(int j=0;j<g.eventCount;++j) batch+=g.events[j].kind==Pop;
        for(int j=0;j<g.eventCount;++j){
            auto [kind,p,c,value]=g.events[j];
            if(kind==Pop){
                turnPoints+=value;
                if(notes<3){
                    int note=std::min(11,(g.combo-1)%4+wave+notes);
                    audio.play(Mixer::Plum+note,p.x,(g.bomb?.54f:.92f)/std::sqrt(float(std::min(3,batch))),notes*15);
                }
                ++notes;
                scorePulse=1;
            } else if(kind!=Fall) audio.play(kind,(kind==Stick || kind==Bounce || kind==Blast)?p.x:264);
            if(kind==Switch) swapping=.999f;
            if(kind==Launch){recoil=1;swapping=0;lastAim=50;}
            if(kind==Stick){impact=p;pulse=1;turnPoints=wave=0;}
            if(kind==Power) label({264,594},c==Rainbow?L"Cầu vồng sẵn sàng":L"Bom Nova sẵn sàng",gold);
            if(kind==Advance) label({264,393},L"Lên cấp "+to_wstring(g.level),cyan);
            if(kind==Slide) label({264,528},L"Hạ trần!",pink);
            if(kind==Fall) ++dropped;
            if(!fx) continue;
            if(kind==Fall) particles.push_back({p,{rnd()*215-108,-100-rnd()*145},1.45f,1.45f,1,c,Particle::Dropped});
            if(kind==Blast || kind==Pop || kind==Bounce){
                bool nova=kind==Blast,wall=kind==Bounce;
                float life=nova?.49f:wall?.17f:.31f;
                particles.push_back({p,{},life,life,nova?149.f:wall?16.f:37.f,c,Particle::Ring});
                int n=nova?37:wall?5:14;
                float offset=rnd()*6.283f;
                for(int i=0;i<n && particles.size()<620;++i){
                    float a=offset+(i+rnd()*.5f)*6.283f/n;
                    float v=(nova?555:230)+(nova?415:225)*rnd();
                    float ttl=.32f+.37f*rnd();
                    auto type=i%4==0?Particle::Star:i%3==0?Particle::Ray:Particle::Drop;
                    float size=type==Particle::Star?7+7*rnd():2+4*rnd();
                    if(type==Particle::Ray) ttl*=.58f;
                    particles.push_back({p,{v*std::cos(a),v*std::sin(a)-57},ttl,ttl,size,nova?int(rnd()*6):c,type});
                }
            }
        }
        if(notes){
            ++wave;
            if(!g.pending){
                wstring msg=L"+"+number(turnPoints);
                if(g.combo>=2) msg+=L"   ×"+to_wstring(g.combo);
                label({impact.x,impact.y+40},msg,g.combo>1?gold:white);
            }
        }
        if(dropped){
            audio.play(Fall,impact.x);
            label({264,466},L"Rơi tự do ×"+to_wstring(dropped),gold);
        }
        g.eventCount=0;
    }
    void update(){
        if(keyL!=keyR) g.angle=clamp(g.angle+(keyR?1:-1)*step*((GetKeyState(VK_SHIFT)&0x8000)?.37f:1.65f),-angleMax,angleMax);
        recoil=std::max(0.f,recoil-step*7);
        swapping=std::max(0.f,swapping-step*6);
        pulse=std::max(0.f,pulse-step/.46f);
        g.tick();
        events();
        scorePulse=std::max(0.f,scorePulse-step*4);
        displayScore=fx?std::lerp(displayScore,float(g.score),step*22):g.score;
        if(g.score-displayScore<.55f) displayScore=g.score;
        displayCharge=fx && g.charge>displayCharge?std::lerp(displayCharge,float(g.charge),step*16):g.charge;
        for(auto& f:particles){
            f.life-=step;
            f.p.x+=f.v.x*step;f.p.y+=f.v.y*step;
            if(f.type==Particle::Dropped){
                if((f.p.x<24 && f.v.x<0) || (f.p.x>504 && f.v.x>0)) f.v.x*=-.7f;
                if(f.p.y>=757) f.life=0;
                f.v.y+=1440*step;
            } else if(f.type!=Particle::Ring){
                f.v.x*=.983f;f.v.y=f.v.y*.983f+step*545;
            }
        }
        std::erase_if(particles,[](auto& f){return f.life<=0;});
        for(auto& t:labels){t.p.y-=step*59;t.life-=step;}
        std::erase_if(labels,[](auto& t){return t.life<=0;});
        if(g.result!=Playing){
            if(g.stars()>stars[g.stage]){
                stars[g.stage]=g.stars();
                prefs.save((L"Stars"+to_wstring(g.stage)).c_str(),g.stars());
            }
            finishTime+=step;
            if(finishTime<(fx?.58f:.18f)) return;
            audio.play(g.result==Cleared || g.result==TimeUp?Mixer::Win:Mixer::Lose);
            show(End);
        }
    }

    void save(){
        if(g.score>best[g.mode]){
            best[g.mode]=g.score;
            prefs.save((L"Best"+to_wstring(g.mode)).c_str(),g.score);
        }
    }
    void show(Screen next){
        if(screen==Match) save();
        screen=next;
        age=0;focus=pressed=None;heat.fill(0);
        resetClock=true;
        drag=keyL=keyR=false;
        if(GetCapture()==hwnd) ReleaseCapture();
        buttons.clear();
        repaint();
    }
    void start(Mode mode){
        save();
        g.start(mode,chosen,unsigned(Clock::now().time_since_epoch().count()));
        lastAim=50;
        particles.clear();labels.clear();
        recoil=swapping=pulse=finishTime=displayScore=displayCharge=scorePulse=0;
        show(Match);
        audio.play(Power);
    }
    void action(Action a){
        if(a!=Swap && a!=Mute && a!=Volume) audio.play(Mixer::Click);
        switch(a){
        case Help:show(Guide);break;
        case Volume:
            volume=volume>=100?20:volume+20;
            prefs.save(L"Volume",volume);audio.setVolume(volume);
            audio.play(Mixer::Plum+2);break;
        case Symbols:setSymbols(!symbols);prefs.save(L"Symbols",symbols);break;
        case ClassicBtn:start(Classic);break;
        case RushBtn:start(Rush);break;
        case JourneyBtn:show(Map);break;
        case Back:show(screen==Guide?Match:screen==Options?previous:Home);break;
        case Quit:PostMessageW(hwnd,WM_CLOSE,0,0);break;
        case Settings:previous=screen==Match?Pause:screen;show(Options);break;
        case Mute:
            audio.muted=!audio.muted;
            if(!sessionMute) prefs.save(L"Muted",audio.muted);
            if(audio.muted) audio.stop(); else {audio.init();audio.play(Switch);}
            break;
        case Full:toggleFullscreen();break;
        case Pausing:show(Pause);break;
        case Swap:g.swap();break;
        case Retry:start(g.mode);break;
        case Resume:show(Match);break;
        case Continue:chosen=g.stage+1;start(Journey);break;
        case Rate:rate=(rate+1)%int(std::size(rates));prefs.save(L"Rate",rate);break;
        case Sync:vsync=!vsync;prefs.save(L"VSync",vsync);resetDevice();break;
        case Effects:fx=!fx;prefs.save(L"Effects",fx);if(!fx)particles.clear();break;
        case Counter:fps=!fps;prefs.save(L"FPS",fps);break;
        default:if(a>=LevelBtn){chosen=a-LevelBtn;start(Journey);}break;
        }
        if(screen!=Match) repaint();
    }
    void key(WPARAM k) {
        if(screen==Match && g.result!=Playing) return;
        if(k==VK_TAB && !buttons.empty()){
            int n=int(buttons.size()),i=0;
            while(i<n && buttons[i].first!=focus) ++i;
            int dir=GetKeyState(VK_SHIFT)&0x8000?-1:1;
            if(i==n) i=dir<0?0:-1;
            focus=buttons[(i+dir+n)%n].first;
            repaint();return;
        }
        if(focus!=None && k==VK_RETURN){action(focus);return;}
        if(k==VK_F1 && (screen==Match || screen==Guide)) action(screen==Guide?Back:Help);
        else if(k=='M') action(Mute);
        else if(k==VK_F2 && (screen==Home || screen==Match || screen==Pause || screen==Options))
            action(screen==Options?Back:Settings);
        else if(k==VK_ESCAPE) action(screen==Home?Quit:screen==Match?Pausing:screen==Pause?Resume:Back);
        else if(k=='P' && (screen==Pause || screen==Match)) action(screen==Pause?Resume:Pausing);
        else if(k==VK_RETURN) {
            if(screen==Match) g.shoot();
            else if(screen==Map) start(Journey);
            else if(screen==Home) start(Classic);
            else if(screen==Pause) action(Resume);
            else if(screen==End) action(g.result==Cleared && chosen+1<countLevels?Continue:Retry);
        } else if(screen==Match) {
            if(k==VK_SPACE) g.swap();
            if(k==VK_LEFT || k=='A') keyL=true;
            if(k==VK_RIGHT || k=='D') keyR=true;
        } else if(screen==Map) {
            int delta=k==VK_LEFT?-1:k==VK_RIGHT?1:k==VK_UP?-4:k==VK_DOWN?4:0;
            focus=None;
            chosen=clamp(chosen+delta,0,countLevels-1);
            repaint();
        }
    }
    void aim(Point p){
        g.angle=clamp(std::atan2(p.x-540,std::max(.1f,launcher.y-p.y)),-angleMax,angleMax);
    }
    LRESULT handle(UINT msg,WPARAM wp,LPARAM lp) override {
        switch(msg){
        case WM_KEYDOWN:if(!(lp&(1LL<<30))) key(wp);return 0;
        case WM_KEYUP:
            if(wp==VK_LEFT || wp=='A') keyL=false;
            if(wp==VK_RIGHT || wp=='D') keyR=false;
            return 0;
        case WM_KILLFOCUS:
        case WM_ENTERSIZEMOVE:
            if(screen==Match && g.result==Playing) show(Pause);
            break;
        case WM_MOUSEMOVE:
            if(screen!=Match){if(!fx) repaint();else if(screen!=Home && age>=.8f) age=.6f;}
            else if(screen==Match && (drag || inside(box(boardX,15,528,635),mouse()))) aim(mouse());
            break;
        case WM_LBUTTONDOWN:
            if(screen==Match && g.result!=Playing) return 0;
            focus=None;
            if(auto a=hit();a!=None){pressed=a;SetCapture(hwnd);repaint();}
            else if(screen==Match && g.ready() && inside(box(boardX,15,528,635),mouse())){
                drag=true;SetCapture(hwnd);aim(mouse());
            }
            return 0;
        case WM_CAPTURECHANGED:drag=false;pressed=None;break;
        case WM_LBUTTONUP:
            if(pressed!=None){
                Action a=pressed;
                pressed=None;ReleaseCapture();
                if(hit()==a) action(a);
                repaint();
            } else if(drag){
                drag=false;ReleaseCapture();
                if(screen==Match && mouse().y<launcher.y){aim(mouse());g.shoot();}
            }
            return 0;
        case WM_RBUTTONUP:if(screen==Match) g.swap();return 0;
        }
        return Window::handle(msg,wp,lp);
    }
    void loop(){
#ifdef BUBBLE_BENCH
        Benchmark bench;
        start(Classic);
        g.start(Classic,0,451);
#endif
        HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
        if(!timer) timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
        auto last=Clock::now(),sample=last,next=last;
        int frames=0;
        double accumulator=0;
        while(running){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT) running=false;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(!running) break;
            bool animateMenu=fx && (screen==Home || (screen!=Match && age<.8f));
            if((screen!=Match && !animateMenu) || IsIconic(hwnd)){
#ifdef BUBBLE_BENCH
                break;
#endif
                resetClock=true;
                WaitMessage();
                continue;
            }
            auto now=Clock::now();
#ifdef BUBBLE_BENCH
            if(!bench.input(g,now)) break;
#endif
            if(resetClock){
                next=last=sample=now;accumulator=0;
                frames=measured=0;resetClock=false;
            }
            if(now<next){
                LARGE_INTEGER delay{};
                delay.QuadPart=-std::max(1LL,std::chrono::duration_cast<std::chrono::nanoseconds>(next-now).count()/100);
                if(timer && SetWaitableTimer(timer,&delay,0,nullptr,nullptr,FALSE))
                    MsgWaitForMultipleObjectsEx(1,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                else MsgWaitForMultipleObjectsEx(0,nullptr,1,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                continue;
            }
            // Giới hạn số bước bù khi cửa sổ bị khựng, đồng hồ đua vẫn tính thời gian thực.
            double delta=std::chrono::duration<double>(now-last).count();
            last=now;
            float dtUi=float(std::min(delta,.05));
            age+=dtUi;
            if(screen==Home || screen==Match || screen==Map) clockSec+=dtUi;
            Action hovered=hit();
            for(int i=1;i<int(heat.size());++i)
                heat[i]=std::lerp(heat[i],float(hovered==i || focus==i),std::min(1.f,dtUi*18));
            if(screen==Match && delta>.1 && g.mode==Rush) g.elapsed+=float(delta-.1);
            accumulator+=std::min(delta,.1);
            while(accumulator>=1./240 && screen==Match){
                update();
                accumulator-=1./240;
            }
            render();
            ++frames;
            auto after=Clock::now();
#ifdef BUBBLE_BENCH
            bench.record(after);
#endif
            double dt=std::chrono::duration<double>(after-sample).count();
            if(dt>=.75){
                measured=int(std::round(frames/dt));
                frames=0;sample=after;
            }
            int cap=screen==Match?rates[rate]:60;
            if(cap){
                auto interval=std::chrono::nanoseconds(1000000000/cap);
                next+=std::chrono::duration_cast<Clock::duration>(interval);
                if(after>next+interval) next=after;
            } else next=after;
        }
        if(timer) CloseHandle(timer);
    }
public:
    int run(int mode,const wstring& args){
        for(int i=0;i<countLevels;++i) stars[i]=clamp(prefs.read((L"Stars"+to_wstring(i)).c_str()),0,3);
        for(int i=0;i<3;++i) best[i]=std::max(0,prefs.read((L"Best"+to_wstring(i)).c_str()));
        rate=clamp(prefs.read(L"Rate",2),0,int(std::size(rates))-1);
        vsync=prefs.read(L"VSync")!=0;
        BOOL animate=TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animate,0);
        fx=prefs.read(L"Effects",animate?1:0)!=0;
        if(!prefs.read(L"Symbols",1)) setSymbols(false);
        volume=clamp(prefs.read(L"Volume",80),20,100);
        audio.setVolume(volume);
        fps=prefs.read(L"FPS",1)!=0;
        sessionMute=args.find(L"--mute")!=wstring::npos;
        audio.muted=sessionMute || prefs.read(L"Muted")!=0;
#ifdef BUBBLE_BENCH
        audio.muted=true;
        rate=args.find(L"144")!=wstring::npos?3:2;
        vsync=false;
        fx=true;
#endif
        if(!audio.muted) audio.init();
        particles.reserve(800);labels.reserve(8);buttons.reserve(16);
        if(!open(L"PixelDeckNeonBubblePop",L"Neon Bubble Pop",1160,900,740,550,mode)) return 1;
        loop();
#ifndef BUBBLE_BENCH
        save();
#endif
        return 0;
    }
};
}
#ifdef BUBBLE_BENCH
int main(int argc,char** argv){
    const wchar_t* args=argc>1 && std::string_view(argv[1])=="144"?L"144":L"120";
    int mode=SW_SHOWNOACTIVATE;
#else
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int mode){
#endif
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    int result=BubbleWindow().run(mode,args);
    CoUninitialize();
    return result;
}
