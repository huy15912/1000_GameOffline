#include "gemvale/sprites.hpp"
#include "gemvale/match.hpp"
#include "gemvale/sounds.hpp"

namespace {
using valeart::sat;
using valeart::mix;
using Sound=bubble::Mixer;
constexpr Color cream=0xfff3d6, gold=0xffd475, mint=0x96f59a, deep=0x18152a;
constexpr Color colors[]={0x49fff5,0xff595f,0x59ec84,0xffc542,0xcf99ff,0xff8738,0xfff6b7,0xb6eeff};
constexpr int caps[]={60,90,120,144,165,240};
enum Page {Home,Map,Play};
enum Modal {None,Pause,Guide,Settings,Result};
enum Action {Begin=1,Atlas,Manual,Options,Audio,Back,Stop,Again,Next,Resume,ExitHome,Hint,Pick,
             PrevPage,NextPage,Volume,Effects,Rate,ShowFPS,Sync,Full,Level=100};
struct Button {Rect area;int id;};
struct Spark {float x,y,vx,vy,t,life,r;Color color;};
struct Label {float x,y,time;wstring msg;Color color;};
struct Pickup {int type;float x,y,dest,age;};
Rect square(float x,float y,float s){return box(x-s/2,y-s/2,s,s);}
Rect shift(Rect b,float x,float y){return {b.left+x,b.top+y,b.right+x,b.bottom+y};}
float smooth(float t){t=sat(t);return t*t*(3-2*t);}
Point pos(int i){return {430.f+80*gem::xof(i),156.f+80*gem::yof(i)};}
wstring number(int n){
    wstring v=to_wstring(n);
    for(int k=int(v.size())-3;k>0;k-=3)v.insert(k,L".");
    return v;
}

class Gemvale final:public Window {
    gem::Game g;
    Preferences prefs{L"Gemvale"};
    bubble::Audio sfx;
    std::array<ComPtr<ID2D1Bitmap>,28> images;
    std::array<valeart::Valley,3> landscapes{valeart::Valley(0),valeart::Valley(1),valeart::Valley(2)};
    valeart::Canvas frame{480,270};
    std::array<int,3> displayed{};
    double sceneryTime=0;
    std::array<int,gem::levelCount> stars{},best{};
    std::mt19937 dust{3891};
    vector<Button> buttons;
    vector<Spark> sparks;
    vector<Label> labels;
    vector<Pickup> pickups;
    Page page=Home;
    Modal modal=None,under=None;
    int chapter=0,unlocked=0,vol=65,rate=2,fps=0,focus=-1,held=-1,selected=-1,cursor=27,pressed=-1;
    float clock=0,elapsed=0,idle=0,entrance=0,dialog=0,period=0;
    bool motion=true,showFPS=false,digging=false,keyboard=false,climbed=false;
    Point origin{};
    std::pair<int,int> suggested{-1,-1};
    float logicalScale(float w,float h)const override{return std::min(w/1120,h/800);}
    Point mouse()const{return {pointer.x-(width-1120)/2,pointer.y-(height-800)/2};}
    int cell()const{
        Point m=mouse();
        if(!inside(box(390,116,640,640),m))return -1;
        return int((m.y-116)/80)*8+int((m.x-390)/80);
    }
    int hit()const{
        for(auto& b:buttons)if(inside(b.area,mouse()))return b.id;
        return -1;
    }
    bool active()const{return page==Play && modal==None && g.phase==gem::Ready;}
    bool clickable()const override{return hit()!=-1 || (active() && cell()!=-1);}
    void discardImages()override{for(auto& i:images)i.Reset();}
    bool load(){
        ComPtr<IWICImagingFactory> factory;
        if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return false;
        for(int i=0;i<28;++i){
            auto a=i<24?valeart::sprite(factory.Get(),i):i==24?valeart::wordmark():valeart::Canvas(0,0);
            if(i>=25){
                landscapes[i-25].render(a,0);
                displayed[i-25]=0;
            }
            auto format=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
            if(!a.w || FAILED(target->CreateBitmap(D2D1::SizeU(a.w,a.h),a.data.data(),4*a.w,format,&images[i])))return false;
        }
        return true;
    }
    void image(int i,Rect r,float a=1){
        target->DrawBitmap(images[i].Get(),r,sat(a),D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    }
    void item(int i,float x,float y,float s,float a=1){if(s>0)image(i,square(x,y,s),a);}
    void logo(float x,float y,float w){image(24,box(x-w/2,y-w*.135f,w,w*.27f));}
    void title(Rect r,const wstring& s,int size,Color c=cream,int weight=800){
        text(shift(r,0,size>25?3:2),s,size,0x181323,weight);
        text(r,s,size,c,weight);
    }
    void cut(Rect r,Color color,float d=5,float a=1){
        fill({r.left+d,r.top,r.right-d,r.bottom},color,0,a);
        fill({r.left,r.top+d,r.left+d,r.bottom-d},color,0,a);
        fill({r.right-d,r.top+d,r.right,r.bottom-d},color,0,a);
    }
    void panel(Rect r,Color face=0x242138){
        cut(shift(r,0,6),0x110c20,10,.53f);
        cut(r,0x211329,10);
        cut(inset(r,4),0x733230,7);
        cut(inset(r,5),0xe69343,7);
        cut(inset(r,8),0x994927,5);
        cut(inset(r,12),0x371e29,4);
        cut(inset(r,16),face,3);
        fill({r.left+13,r.top+5,r.right-13,r.top+8},0xffd783);
        fill({r.left+14,r.bottom-9,r.right-14,r.bottom-5},0x713227);
        for(float x:{r.left+10,r.right-10})for(float y:{r.top+10,r.bottom-10}){
            fill(square(x,y,10),0x502028);fill(square(x,y-1,6),0xffba4b);fill(square(x-1,y-2,4),0xfff3a4);
        }
    }
    bool registerButton(Rect r,int id){
        if(id<=0 || (modal!=None && !drawingModal))return false;
        buttons.push_back({r,id});
        bool tab=focus==id;
        if(tab)border(inset(r,-3),0xffee99,4,3);
        return tab || (focus<0 && inside(r,mouse()));
    }
    bool drawingModal=false;
    Rect keycap(Rect r,int id,bool primary=false){
        bool hot=registerButton(r,id);
        Color face=primary?(hot?0x43ad5d:0x288749):(hot?0x565481:0x393857);
        if(!id)face=0x393345;
        float h=(pressed==id && id>0)?3:0;
        r.top+=h;
        cut(r,deep,6);
        cut(inset(r,3),primary?0x124433:0x252038,4);
        Rect front=inset(r,4);front.bottom-=4-h;
        cut(front,face,3);
        fill({front.left+3,front.top,front.right-3,front.top+3},primary?0x92e86b:hot?0xc4bcff:0x777496);
        if(hot)border(inset(r,2),primary?0xbdff96:gold,4,2);
        return front;
    }
    void button(Rect r,int id,const wstring& s,int art=-1,bool primary=false,int sz=21){
        auto b=keycap(r,id,primary);
        if(art>=0){item(art,b.left+32,middle(b).y,40);b.left+=38;}
        title(b,s,sz,id?cream:0x968eaa);
    }
    void iconKey(float x,float y,int id,int glyph,float s=55){
        auto b=keycap(square(x,y,s),id);
        icon(b,wchar_t(glyph),22,id?cream:0x88819a);
    }
    void audioKey(float x,float y){iconKey(x,y,Audio,sfx.muted?0xe74f:0xe767);}
    void dots(float x,float y,int n,float s){
        for(int i=0;i<3;++i){
            auto b=square(x+(i-1)*s,y,s);
            icon(shift(b,0,3),0xe735,int(s*.82f),deep);
            icon(b,0xe735,int(s*.82f),i<n?gold:0x59546b);
        }
    }
    void twinkle(float x,float y,float s,float a){
        fill(box(x-s,y-1.5f,s*2,3),gold,0,a);
        fill(box(x-1.5f,y-s,3,s*2),cream,0,a);
        fill(square(x,y,s*.71f),0xfffee3,0,a);
    }
    Rect viewport()const{return box(560-width/2,400-height/2,width,height);}
    void background(){
        int region=page==Play?g.level/6:chapter;
        // Cập nhật riêng bitmap nền ở 30 Hz, giữ nguyên nhịp vẽ nút và bàn chơi.
        int next=motion?int(sceneryTime*30):0;
        if(next!=displayed[region] && (page!=Play || !motion)){
            landscapes[region].render(frame,next/30.f);
            if(SUCCEEDED(images[25+region]->CopyFromMemory(nullptr,frame.data.data(),frame.w*4)))
                displayed[region]=next;
        }
        float w=std::max(width,height*16/9),h=w*9/16;
        image(25+region,box(560-w/2,400-h/2,w,h));
        if(page==Play)fill(viewport(),0x101129,0,.37f);
        float t=motion?clock:0;
        for(int i=0;i<26;++i){
            float x=560+w*(std::fmod(i*.61803f,1.f)-.5f)+14*std::sin(i+t*.7f);
            float y=400+h/2-std::fmod(103.f*i+t*(8+i%10),h);
            float a=.52f+.43f*std::sin(i+t*2);
            if(i%5==1)twinkle(x,y,6,a*.72f);
            else fill(square(x,y,3+i%2),valeart::skies[region].sun,0,a*.82f);
        }
    }
    void home(){
        float t=motion?clock:0;
        for(int sign:{-1,1}){
            float x=560+sign*382,y=sign<0?105:111;
            for(float i=y-29;i>400-height/2-15;i-=13){
                fill(square(x,i,10),0x31212d);fill(square(x-1,i-1,5),0xad8064);
                fill(box(x-2,i-8,4,13),0x4e3444);
            }
            for(int i=1;i<=6;++i)
                cut(square(x,y+12,36+i*10),0xffb443,8+i*2,.036f+.006f*std::sin(t*3+sign));
            item(11,x,y,86);
        }
        audioKey(993,52);iconKey(1058,52,Options,0xe713);
        float y=218+std::sin(t*1.9f)*4;
        item(0,560,y-105,108);
        logo(560,y+10,748);
        for(int i=0;i<4;++i)twinkle(232+i*218,y+(i%2?23:-43),10,.5f+.5f*std::sin(i*3+t*3));
        cut(box(393,310,334,42),0x231932,6,.93f);
        title(box(395,310,330,41),L"THUNG LŨNG NGỌC",20,gold);
        button(box(384,420,352,84),Begin,unlocked?L"Chơi tiếp":L"Bắt đầu",8,true,30);
        button(box(384,514,171,67),Atlas,L"Bản đồ",12);
        button(box(565,514,171,67),Manual,L"Cách chơi",10,false,19);
        cut(box(405,604,310,42),0x141629,6,.88f);
        title(box(405,604,310,42),L"Màn "+to_wstring(unlocked+1)+L"   ·   "+gem::levels[unlocked].title,19);
    }
    void atlas(){
        iconKey(66,60,ExitHome,0xe72b);audioKey(1054,60);
        int sum=0;
        for(auto n:stars)sum+=n;
        panel(box(323,42,474,135));
        item(chapter==0?18:chapter==1?13:17,390,109,59);
        item(chapter==0?19:chapter==1?11:20,730,109,58);
        title(box(343,63,434,35),L"VÙNG "+to_wstring(chapter+1)+L" / 3",18,gold);
        title(box(343,91,434,59),gem::regions[chapter],34);
        constexpr Point nodes[]={{153,515},{304,366},{471,479},{639,320},{804,450},{963,279}};
        for(int k=1;k<6;++k){
            auto a=nodes[k-1],b=nodes[k];
            for(int i=1;i<15;++i){
                float f=i/15.f,x=a.x+(b.x-a.x)*f,y=a.y+(b.y-a.y)*smooth(f);
                fill(square(x,y,12),deep);fill(square(x,y,7),chapter*6+k<=unlocked?gold:0x8b849b);
            }
        }
        for(int k=0;k<6;++k){
            auto [x,y]=nodes[k];
            int i=chapter*6+k;
            bool open=i<=unlocked;
            Rect b=keycap(square(x,y,92),open?Level+i:0,open);
            if(open)title(b,to_wstring(i+1),37);
            else icon(b,0xe72e,28,0xc6bed2);
            if(i==unlocked)item(8,x,y-83+(motion?4*std::sin(clock*3):0),64);
            cut(box(x-53,y+44,106,38),deep,5);
            dots(x,y+62,stars[i],30);
            if(open){
                cut(box(x-86,y+87,172,34),deep,4,.9f);
                title(box(x-86,y+87,172,34),gem::levels[i].title,18);
            }
        }
        iconKey(404,712,chapter?PrevPage:0,0xe76b,64);
        iconKey(716,712,chapter<2?NextPage:0,0xe76c,64);
        cut(box(454,680,212,64),deep);
        icon(box(478,690,50,44),0xe735,29,gold);
        title(box(519,683,125,55),to_wstring(sum)+L" / 54",27);
    }
    void bar(Rect r,float fraction,Color color){
        fill(r,deep);
        r=inset(r,2);r.right=r.left+(r.right-r.left)*sat(fraction);
        if(fraction>0){
            fill(r,color);
            fill({r.left,r.top,r.right,r.top+2},mix(color,0xffffff,.46f));
        }
    }
    void hud(){
        logo(201,53,266);
        cut(box(374,27,365,57),deep,6,.91f);
        text(box(395,32,92,45),L"MÀN "+to_wstring(g.level+1),18,gold,800,left);
        text(box(489,29,238,50),g.spec().title,24,cream,700,left);
        iconKey(818,55,Manual,0xe897);audioKey(885,55);
        iconKey(952,55,Options,0xe713);iconKey(1019,55,Stop,0xe769);
        panel(box(61,100,280,151));
        text(box(81,125,99,27),L"LƯỢT",16,gold,800);
        title(box(81,146,99,80),to_wstring(g.moves),48,g.moves<=4?0xff927c:cream);
        fill(box(183,130,2,88),0x51425b);
        text(box(190,125,128,27),L"ĐIỂM",16,gold,800);
        title(box(190,151,128,62),number(g.score),28);
        panel(box(61,270,280,309));
        title(box(85,291,232,40),L"MỤC TIÊU",20,gold);
        float y=g.iceTotal?371:398;
        for(int i:{g.spec().a,g.spec().b,gem::ice}){
            int n=g.need(i),t=std::min(g.taken[i],n);
            if(!n)continue;
            cut(box(88,y-31,226,65),0x342e49,4);
            float bump=0;
            for(auto& p:pickups)if(p.type==i)bump=std::max(bump,1-std::abs(p.age-.44f)*10);
            item(i,127,y,54+11*bump);
            text(box(165,y-29,115,42),to_wstring(t)+L" / "+to_wstring(n),23,n==t?mint:cream,750,left);
            if(n==t)icon(box(270,y-24,33,35),0xe73e,19,mint);
            bar(box(165,y+13,130,11),float(t)/n,n==t?mint:colors[i]);
            y+=g.iceTotal?75:94;
        }
        bool ready=g.charge==gem::chargeMax;
        auto r=keycap(box(61,600,280,94),ready && active()?Pick:0,ready);
        if(digging)border(inset(r,1),gold,4,3);
        item(8,109,644,64);
        text(box(152,608,172,35),digging?L"Chọn ô đào":ready?L"Đào 3 × 3   [Q]":L"Cuốc kim cương",19,ready?cream:0xede4fc,700,left);
        bar(box(151,646,162,13),float(g.charge)/gem::chargeMax,0x41dfcc);
        text(box(151,659,162,22),ready?L"Không tốn lượt":to_wstring(g.charge)+L" / 36",15,cream,700);
        button(box(61,710,280,62),Hint,L"Gợi ý    [H]",10);
    }
    void special(gem::Power power,float x,float y,float size){
        float d=size*.53f;
        if(power==gem::Bloom){
            cut(square(x,y,d*2),0xf86273,7,.48f);
            for(int j:{-1,1})for(int k:{-1,1})fill(square(x+j*d*.86f,y+k*d*.86f,9),gold);
        }else if(power==gem::Prism){
            circle({x,y},size*.54f,0xb97bff,.46f);twinkle(x,y,size*.62f,.75f);
        }else if(power){
            bool row=power==gem::Across;
            fill(row?box(x-d,y-7,d*2,14):box(x-7,y-d,14,d*2),0xffc149,0,.68f);
            for(int j:{-1,1})for(int k=0;k<3;++k){
                float a=j*(d+2-3*k),b=3.f+6*k;
                fill(row?box(x+a,y-b/2,3,b):box(x-b/2,y+a,b,3),0xffef95);
            }
        }
    }
    void board(){
        panel(box(374,100,672,672),deep);
        target->PushAxisAlignedClip(box(390,116,640,640),D2D1_ANTIALIAS_MODE_ALIASED);
        int hover=keyboard?cursor:cell();
        float u=period>0?sat(elapsed/period):1;
        float pulse=motion?.5f+.5f*std::sin(clock*5):.75f;
        for(int i=0;i<64;++i){
            auto [x,y]=pos(i);
            Rect b=square(x,y,78);
            Color tile=(gem::xof(i)+gem::yof(i))%2?0x302d48:0x393553;
            bool area=digging && hover>=0 && std::abs(gem::xof(hover)-gem::xof(i))<=1 && std::abs(gem::yof(hover)-gem::yof(i))<=1;
            bool hot=active() && (hover==i || area);
            bool hint=i==suggested.first || i==suggested.second;
            fill(b,tile);
            fill(box(x-39,y-39,78,2),0xffffff,0,.06f);
            if(g.frost[i]){
                image(7,b,.76f);border(inset(b,2),0xa1efff,0,4);
                fill(box(x-35,y-34,25,4),0xf0ffff);
            }
            if(g.phase==gem::Popping && g.wave.clear[i])fill(b,colors[g.tiles[i].item],0,.55f*(1-u));
            if(hot || i==selected || hint){
                Color c=i==selected || area?gold:hint?mint:cream;
                fill(b,c,0,i==selected?.27f:.11f);
                border(inset(b,2),c,0,i==selected || hint?4:2,hint?.6f+.4f*pulse:.95f);
            }
        }
        for(int i=0;i<64;++i){
            auto [x,y]=pos(i);
            auto tile=g.tiles[i];
            float size=64,alpha=1;
            if(g.phase==gem::Sliding || g.phase==gem::Returning){
                if(i==g.src || i==g.dst){
                    auto p=pos(i==g.src?g.dst:g.src);
                    x+=(p.x-x)*smooth(u);y+=(p.y-y)*smooth(u);
                    size+=(i==g.src?12:-10)*std::sin(u*3.14159f);
                }
            }else if(g.phase==gem::Popping && g.wave.clear[i]){
                size*=motion?1+.25f*std::sin(u*3.14159f)-smooth((u-.28f)/.72f):1;
                alpha=1-smooth((u-.39f)/.61f);
            }else if(g.phase==gem::Falling && g.fall[i]){
                float f=sat(u/.83f);
                y-=80*g.fall[i]*(1-f*f);
                if(motion && u>.83f)y-=6*std::sin((u-.83f)*18.48f);
            }else if(g.phase==gem::Shuffling)size*=smooth(u);
            else if(active() && (i==selected || i==hover))size+=5;
            if(motion && entrance<.47f)size*=smooth((entrance-(gem::xof(i)+gem::yof(i))*.014f)/.25f);
            if(size<1)continue;
            fill(box(x-size*.32f,y+size*.37f,size*.64f,6),0x090b1f,0,.38f*alpha);
            special(tile.power,x,y,size);
            item(tile.item,x,y,size,alpha);
        }
        if(g.phase==gem::Popping && motion)for(int i=0;i<64;++i)if(g.wave.clear[i]){
            auto [x,y]=pos(i);
            float a=std::sin(u*3.14159f);
            auto p=g.tiles[i].power;
            if(p==gem::Across || p==gem::Down)fill(p==gem::Across?box(390,y-8,640,16):box(x-8,116,16,640),cream,0,a);
            twinkle(x,y,32*a,a);
        }
        // Băng tan thêm do combo có vòng sáng riêng, không che món bên dưới.
        if(g.phase==gem::Popping && motion)for(int i=0;i<64;++i)if(g.wave.thaw[i]){
            auto [x,y]=pos(i);
            float radius=19+28*smooth(u),a=std::sin(3.14159f*u);
            border(square(x,y,2*radius),0xa2fbff,0,4,a);
            for(int dx:{-1,1})for(int dy:{-1,1})
                twinkle(x+dx*radius,y+dy*radius,13*a,a);
        }
        target->PopAxisAlignedClip();
        for(auto& p:pickups){
            float t=smooth(p.age/.44f);
            float x=p.x+(127-p.x)*t,y=p.y+(p.dest-p.y)*t-108*std::sin(3.14159f*t);
            if(t<1){
                for(int k=1;k<6;++k)fill(square(x+k*8,y+k*3,12-k*2),colors[p.type],0,.75f);
                item(p.type,x,y,33+10*t,sat(12*p.age));
            }else twinkle(127,p.dest,36,sat((.54f-p.age)*10));
        }
        for(auto& p:sparks)fill(square(p.x,p.y,p.r),p.color,0,sat(p.t/p.life*2));
        for(auto& l:labels){
            float x=clamp(l.x,498.f,925.f),y=std::max(138.f,l.y-(motion?(.83f-l.time)*72:0));
            float w=20+7.2f*l.msg.size();
            auto r=box(x-w,y-21,2*w,42);
            cut(r,deep,6,.80f*sat(l.time*6));
            text(r,l.msg,22,l.color,800,center,sat(l.time*6));
        }
        if(g.phase==gem::Shuffling){
            cut(box(533,392,354,76),deep);
            title(box(533,392,354,76),L"Đang đảo bàn…",24,gold);
        }
    }
    void popup(){
        drawingModal=true;
        fill(viewport(),0x08091b,0,.69f);
        if(modal==Guide){
            panel(box(203,64,714,672));
            title(box(245,91,630,56),L"Sổ tay thợ mỏ",33,gold);
            iconKey(857,119,Back,0xe711,48);
            int k=0;
            auto row=[&](int i,const wchar_t* head,const wchar_t* detail,gem::Power p=gem::Plain){
                float y=193+78*k++;
                cut(square(277,y,67),0x3f3955);
                special(p,277,y,49);item(i,277,y,52);
                text(box(333,y-32,543,33),head,21,cream,700,left);
                text(box(333,y+1,543,33),detail,18,0xdddaf3,500,left);
            };
            row(1,L"Ghép 3 món giống nhau theo hàng hoặc cột",L"Kéo hoặc bấm hai ô kề nhau. Đổi sai không mất lượt.");
            row(2,L"Ghép 4 tạo tia",L"Ghép tiếp ô có mũi tên để quét cả hàng hoặc cột.",gem::Across);
            row(4,L"Ghép hình L hoặc T",L"Ô viền đỏ sẽ phá vùng 3 × 3 khi được ghép.",gem::Bloom);
            row(6,L"Ghép 5 thẳng hàng tạo sao",L"Đổi sao với một món để thu tất cả món cùng loại.");
            row(7,L"Ghép trên băng để làm tan băng",L"Từ combo ×2, mỗi nhịp làm tan thêm tối đa 2 ô băng.");
            row(8,L"Dùng cuốc khi đã thu đủ 36 món",L"Nhấn Q, chọn một ô để đào vùng 3 × 3 miễn phí.");
            title(box(226,631,668,33),L"H   Gợi ý      ·      Esc   Tạm dừng      ·      F2   Cài đặt      ·      M   Âm thanh",17,gold);
            text(box(234,661,652,26),L"Thắng khi còn ít nhất 2 lượt để nhận 3 sao.",17,mint,700);
            text(box(234,689,652,24),L"Vật phẩm và khối từ Faithful 32x    •    https://faithfulpack.net/",15,0xd4c8df);
        }else if(modal==Settings){
            panel(box(286,89,548,622));
            title(box(325,118,470,58),L"Cài đặt",32,gold);
            iconKey(775,145,Back,0xe711,48);
            int k=0;
            auto row=[&](const wchar_t* name,int id,wstring value){
                float y=192+72*k++;
                text(box(335,y,240,60),name,21,cream,650,left);
                button(box(574,y,208,60),id,value,-1,false,19);
            };
            row(L"Âm thanh   [M]",Audio,sfx.muted?L"Tắt":sfx.available()?L"Bật":L"Mất kết nối");
            row(L"Âm lượng",Volume,to_wstring(vol)+L"%");
            row(L"Hiệu ứng",Effects,motion?L"Đầy đủ":L"Giảm chuyển động");
            row(L"Giới hạn FPS",Rate,to_wstring(caps[rate]));
            row(L"Đồng bộ dọc",Sync,vsync?L"Bật":L"Tắt");
            row(L"Hiện FPS",ShowFPS,showFPS?L"Bật":L"Tắt");
            row(L"Toàn màn hình   [F11]",Full,fullscreen?L"Bật":L"Tắt");
        }else{
            bool pause=modal==Pause,won=g.phase==gem::Won;
            panel(box(313,135,494,532));
            title(box(340,170,440,65),pause?L"Tạm dừng":won?(g.level==17?L"Chinh phục Gemvale!":L"Qua màn!"):L"Hết lượt",34,gold);
            if(pause)item(21,560,280,80);
            else if(won){
                dots(560,279,motion?std::min(g.stars(),int(dialog*7)+1):g.stars(),64);
                if(motion)for(int j=0;j<64;++j){
                    float t=sat((dialog-(j%7)*.04f)/1.36f);
                    if(t<=0 || t>=1)continue;
                    float x=560+(j%2?-1:1)*(126+(j*103%312)*t);
                    float y=267-(437+(j*97%384))*t+984*t*t;
                    fill(square(x,y,5+j%6),colors[j%7],0,1-t*t);
                }
            }
            else item(8,560,279,74);
            title(box(343,322,434,47),L"Màn "+to_wstring(g.level+1)+L"   ·   "+g.spec().title,22);
            title(box(343,372,434,43),number(g.score)+L" điểm",27,mint);
            text(box(345,415,430,32),pause?L"Còn "+to_wstring(g.moves)+L" lượt":
                climbed?L"Kỷ lục mới!":L"Kỷ lục   "+number(best[g.level]),18,cream);
            bool next=won && g.level<17;
            button(box(365,471,390,76),pause?Resume:next?Next:won?Atlas:Again,
                pause?L"Tiếp tục":next?L"Màn tiếp theo":won?L"Xem bản đồ":L"Thử lại",-1,true,25);
            button(box(365,559,190,64),pause||won?Again:ExitHome,pause||won?L"Chơi lại":L"Trang chủ");
            button(box(565,559,190,64),won && !next?ExitHome:Atlas,won && !next?L"Trang chủ":L"Bản đồ");
        }
        drawingModal=false;
    }
    void draw()override{
        if(!images.back() && !load()){PostMessageW(hwnd,WM_CLOSE,0,0);return;}
        target->SetTransform(D2D1::Matrix3x2F::Translation(width*.5f-560,height*.5f-400)*D2D1::Matrix3x2F::Scale(scale,scale));
        target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        buttons.clear();
        background();
        if(page==Home)home();
        if(page==Map)atlas();
        if(page==Play){hud();board();}
        if(modal!=None)popup();
        if(showFPS){
            auto v=viewport();
            fill(box(v.left,v.top,90,25),deep,0,.88f);
            text(box(v.left,v.top,90,25),to_wstring(fps)+L" FPS",15,mint,700);
        }
    }
    void resetInput(){
        held=pressed=focus=selected=-1;digging=keyboard=false;
        idle=0;suggested={-1,-1};
        if(GetCapture()==hwnd)ReleaseCapture();
    }
    void show(Modal m){
        under=m==Settings || m==Guide?modal:None;
        modal=m;dialog=0;
        resetInput();buttons.clear();repaint();
    }
    void go(Page p){
        page=p;show(None);
        labels.clear();sparks.clear();pickups.clear();entrance=elapsed=period=0;
    }
    void start(int i){
        g.start(i);chapter=g.level/6;cursor=27;
        go(Play);sfx.play(bubble::Advance,264,.74f);
    }
    void back(){
        if(modal==Guide || modal==Settings)show(under);
        else if(modal==Pause)show(None);
        else if(modal==Result)go(Map);
        else if(page==Play){
            if(digging || selected>=0)resetInput();
            else show(Pause);
        }else if(page==Map){chapter=unlocked/6;go(Home);}
        else PostMessageW(hwnd,WM_CLOSE,0,0);
    }
    void guide(){
        if(!active())return;
        resetInput();suggested=g.suggest();
        idle=8;sfx.play(bubble::Switch,264,.5f);
    }
    void action(int id){
        if(id<0)return;
        if(id!=Audio && id!=Volume && id!=Begin && id!=Hint)sfx.play(Sound::Click,264,.56f);
        if(id>=Level && id<=Level+unlocked){start(id-Level);return;}
        switch(id){
        case Begin:start(unlocked);break;
        case Atlas:chapter=(page==Play?g.level:unlocked)/6;go(Map);break;
        case ExitHome:chapter=unlocked/6;go(Home);break;
        case Again:start(g.level);break;
        case Next:start(g.level+1);break;
        case PrevPage:case NextPage:chapter=clamp(chapter+(id==PrevPage?-1:1),0,2);go(Map);break;
        case Manual:show(Guide);break;
        case Options:show(Settings);break;
        case Back:back();break;
        case Stop:show(Pause);break;
        case Resume:show(None);break;
        case Hint:guide();break;
        case Pick:
            if(active() && g.charge==gem::chargeMax){
                bool was=digging;resetInput();digging=!was;
            }
            break;
        case Volume:case Audio:
            if(id==Volume){vol=vol>=100?10:vol+10;sfx.setVolume(vol);prefs.save(L"Volume",vol);sfx.muted=false;}
            else sfx.muted=!sfx.muted;
            if(sfx.muted)sfx.stop();else {sfx.init();sfx.play(Sound::Plum+3,264,.82f);}
            prefs.save(L"Muted",sfx.muted);break;
        case Full:toggleFullscreen();break;
        case Effects:motion=!motion;sparks.clear();pickups.clear();prefs.save(L"Motion",motion);break;
        case Rate:rate=(rate+1)%int(std::size(caps));prefs.save(L"Rate",rate);break;
        case ShowFPS:showFPS=!showFPS;prefs.save(L"FPS",showFPS);break;
        case Sync:vsync=!vsync;prefs.save(L"Sync",vsync);resetDevice();break;
        }
    }
    void explode(){
        float cx=0,cy=0;
        bool ice=false;
        std::array<int,8> found{};
        std::array<Point,8> sum{};
        for(int i=0;i<64;++i)if(g.wave.clear[i] || g.wave.thaw[i]){
            auto [x,y]=pos(i);
            if(g.wave.clear[i]){cx+=x;cy+=y;}
            ice|=g.frost[i];
            for(int t:{g.tiles[i].item,gem::ice}){
                if(t==gem::ice && !g.frost[i])continue;
                if(t!=gem::ice && g.wave.thaw[i])continue;
                ++found[t];sum[t].x+=x;sum[t].y+=y;
            }
            if(motion)for(int j=0;j<13;++j){
                float angle=dust()%628*.01f,speed=62+dust()%224;
                float t=.26f+.001f*float(dust()%330);
                Color c=j%4?colors[g.tiles[i].item]:cream;
                if(g.wave.thaw[i])c=0x62dafa;
                if(g.frost[i] && j%2)c=0xcff8ff;
                sparks.push_back({x,y,speed*std::sin(angle),speed*std::cos(angle)-97,t,t,float(dust()%8+3),c});
            }
        }
        // Mỗi loại chỉ bay về mục tiêu một lần, kể cả khi dọn cả bàn.
        float dest=g.iceTotal?371:398;
        for(int t:{g.spec().a,g.spec().b,gem::ice}){
            if(motion && found[t] && g.taken[t]-found[t]<g.need(t))
                pickups.push_back({t,sum[t].x/found[t],sum[t].y/found[t],dest,0});
            dest+=g.iceTotal?75:94;
        }
        cx/=g.wave.removed;cy/=g.wave.removed;
        wstring msg=g.chain>1?L"×"+to_wstring(g.chain)+L"    ":L"";
        Color bonus=g.chain>=4?0xffacf1:g.chain==3?0x87fff3:g.chain==2?gold:cream;
        labels.push_back({cx,cy,.83f,msg+L"+"+number(g.gained),bonus});
        float pan=(cx-390)*.825f;
        gem::chime([this](int k,float x,float gain,int delay){sfx.play(k,x,gain,delay);},
                   pan,g.chain,g.wave.boost,g.wave.removed>=4 || ice);
    }
    void phaseChanged(){
        elapsed=idle=0;
        switch(g.phase){
        case gem::Sliding:period=.135f;sfx.play(bubble::Slide,264,.45f);break;
        case gem::Returning:period=.15f;sfx.play(bubble::Bounce,264,.55f);break;
        case gem::Popping:period=.224f;explode();break;
        case gem::Falling:period=.198f+.021f*(*std::max_element(g.fall.begin(),g.fall.end()));break;
        case gem::Shuffling:period=.72f;break;
        case gem::Won:case gem::Lost:{
            bool win=g.phase==gem::Won;
            climbed=g.score>best[g.level];
            if(climbed){
                best[g.level]=g.score;
                prefs.save((L"Best"+to_wstring(g.level)).c_str(),g.score);
            }
            if(win && g.stars()>stars[g.level]){
                stars[g.level]=g.stars();
                prefs.save((L"Stars"+to_wstring(g.level)).c_str(),g.stars());
                unlocked=std::max(unlocked,std::min(17,g.level+1));
            }
            sfx.play(win?Sound::Win:Sound::Lose,264,.77f);
            show(Result);break;
        }
        default:period=0;break;
        }
        if(!motion)period*=.6f;
    }
    void pickCell(int i){
        if(!active() || i<0)return;
        cursor=i;idle=0;suggested={-1,-1};
        if(digging){if(g.dig(i)){resetInput();phaseChanged();}}
        else if(g.swap(selected,i)){selected=-1;phaseChanged();}
        else {selected=selected==i?-1:i;sfx.play(bubble::Stick,264,.5f);}
    }
    void tick(float dt){
        clock+=dt;
        if(modal!=None){dialog+=dt;return;}
        if(motion && page!=Play)sceneryTime+=dt;
        if(page!=Play)return;
        entrance+=dt;
        for(auto& p:pickups)p.age+=dt;
        std::erase_if(pickups,[](auto& p){return p.age>=.54f;});
        for(auto& p:sparks){p.t-=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=750*dt;}
        std::erase_if(sparks,[](auto& p){return p.t<=0;});
        for(auto& l:labels)l.time-=dt;
        std::erase_if(labels,[](auto& l){return l.time<=0;});
        if(active()){
            idle+=dt;
            if(idle>5 && suggested.first<0 && !digging && selected<0 && held<0)suggested=g.suggest();
        }else{
            elapsed+=dt;
            if(elapsed>=period){g.advance();phaseChanged();}
        }
    }
    void key(int k){
        if(k==VK_ESCAPE){back();return;}
        if(k=='M'){action(Audio);return;}
        if(k==VK_F1 || k==VK_F2){
            if(modal==Guide || modal==Settings)back();
            else action(k==VK_F1?Manual:Options);
            return;
        }
        if(k==VK_TAB && !buttons.empty()){
            int n=int(buttons.size()),d=GetKeyState(VK_SHIFT)<0?-1:1,i=d<0?0:-1;
            for(int j=0;j<n;++j)if(buttons[j].id==focus)i=j;
            focus=buttons[(i+d+n)%n].id;
            return;
        }
        bool enter=k==VK_RETURN || k==VK_SPACE;
        if(enter && focus>0){action(focus);return;}
        if(modal!=None){
            if(modal==Pause && (enter || k=='P'))show(None);
            else if(enter && modal==Result)action(g.phase==gem::Lost?Again:g.level==17?Atlas:Next);
            else if(enter)back();
            return;
        }
        if(page==Home){if(enter)action(Begin);return;}
        if(page==Map){
            if(k==VK_LEFT && chapter>0)action(PrevPage);
            if(k==VK_RIGHT && chapter<2)action(NextPage);
            if(enter && chapter*6<=unlocked)start(std::min(unlocked,chapter*6+5));
            return;
        }
        if(k=='P'){show(Pause);return;}
        if(!active())return;
        if(k=='H'){guide();return;}
        if(k=='Q'){action(Pick);keyboard=true;return;}
        if(k>=VK_LEFT && k<=VK_DOWN){
            focus=-1;keyboard=true;
            int dest=cursor+(k==VK_LEFT?-1:k==VK_RIGHT?1:k==VK_UP?-8:8);
            if(gem::adjacent(cursor,dest))cursor=dest;
        }
        if(enter){keyboard=true;pickCell(cursor);}
    }
    void drag(){
        if(!active() || held<0 || digging)return;
        float dx=mouse().x-origin.x,dy=mouse().y-origin.y;
        if(std::max(std::abs(dx),std::abs(dy))<24)return;
        int dest=held+(std::abs(dx)>std::abs(dy)?(dx<0?-1:1):(dy<0?-8:8));
        if(gem::adjacent(held,dest)){
            selected=held;held=-1;pickCell(dest);
            ReleaseCapture();
        }
    }
    LRESULT handle(UINT msg,WPARAM wp,LPARAM lp)override{
        switch(msg){
        case WM_KEYDOWN:
            if(!(lp&(1LL<<30)) || (wp>=VK_LEFT && wp<=VK_DOWN))key(int(wp));
            return 0;
        case WM_MOUSEMOVE:keyboard=false;focus=-1;drag();return 0;
        case WM_RBUTTONUP:if(active())resetInput();return 0;
        case WM_LBUTTONDOWN:
            keyboard=false;focus=-1;pressed=hit();
            if(pressed<0 && active()){held=cell();origin=mouse();}
            if(held>=0 || pressed>0)SetCapture(hwnd);
            return 0;
        case WM_LBUTTONUP:{
            drag();
            int id=pressed,from=held;
            held=pressed=-1;
            if(GetCapture()==hwnd)ReleaseCapture();
            if(id>0 && hit()==id)action(id);
            else if(from>=0 && cell()==from)pickCell(from);
            return 0;
        }
        case WM_CAPTURECHANGED:held=pressed=-1;break;
        case WM_KILLFOCUS:if(page==Play && modal==None)show(Pause);break;
        }
        return Window::handle(msg,wp,lp);
    }
    void loop(){
        HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
        if(!timer)timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
        auto last=Clock::now(),sample=last,next=last;
        int frames=0;
        while(running){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)running=false;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(!running)break;
            if(IsIconic(hwnd)){
                WaitMessage();last=sample=next=Clock::now();frames=0;continue;
            }
            auto now=Clock::now();
            if(now<next){
                LARGE_INTEGER delay{};
                delay.QuadPart=-std::max(1LL,std::chrono::duration_cast<std::chrono::nanoseconds>(next-now).count()/100);
                if(timer && SetWaitableTimer(timer,&delay,0,nullptr,nullptr,FALSE))
                    MsgWaitForMultipleObjectsEx(1,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                else MsgWaitForMultipleObjectsEx(0,nullptr,1,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                continue;
            }
            tick(std::min(.06f,std::chrono::duration<float>(now-last).count()));
            last=now;render();++frames;
            auto after=Clock::now();
            double duration=std::chrono::duration<double>(after-sample).count();
            if(duration>=.8){fps=int(std::round(frames/duration));frames=0;sample=after;}
            int hz=modal!=None?30:page==Play?caps[rate]:60;
            next+=std::chrono::nanoseconds(1000000000/hz);
            if(next<after)next=after;
        }
        if(timer)CloseHandle(timer);
    }
public:
    int run(int mode,const wstring& args){
        for(int i=0;i<gem::levelCount;++i){
            stars[i]=clamp(prefs.read((L"Stars"+to_wstring(i)).c_str()),0,3);
            best[i]=std::max(0,prefs.read((L"Best"+to_wstring(i)).c_str()));
            if(stars[i] && unlocked==i && i<17)++unlocked;
        }
        chapter=unlocked/6;
        BOOL animation=TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animation,0);
        motion=prefs.read(L"Motion",animation)!=0;
        rate=clamp(prefs.read(L"Rate",2),0,int(std::size(caps))-1);
        vsync=prefs.read(L"Sync")!=0;
        showFPS=prefs.read(L"FPS")!=0;
        vol=clamp(prefs.read(L"Volume",60),10,100);
        sfx.muted=prefs.read(L"Muted") || args.find(L"--mute")!=wstring::npos;
        sfx.setVolume(vol);
        if(!sfx.muted)sfx.init();
        sparks.reserve(1024);buttons.reserve(18);labels.reserve(4);
        if(!open(L"PixelDeckGemvale",L"Gemvale",1220,900,790,578,mode))return 1;
        loop();return 0;
    }
};
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int mode){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    int result=Gemvale().run(mode,args);
    CoUninitialize();
    return result;
}
