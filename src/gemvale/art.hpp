#pragma once
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
#include <cmath>
#include <random>

namespace valeart {
using Ink=unsigned;
inline float sat(float v){return std::clamp(v,0.f,1.f);}
inline Ink mix(Ink a,Ink b,float v){
    v=sat(v);
    auto ch=[=](int s){return unsigned(((a>>s)&255)*(1-v)+((b>>s)&255)*v+.5f)<<s;};
    return ch(0)|ch(8)|ch(16);
}
struct Canvas{
    int w,h;
    std::vector<Ink> data;
    Canvas(int w,int h):w(w),h(h),data(w*h){}
    void dot(int x,int y,Ink color){
        if(x>=0 && x<w && y>=0 && y<h)data[y*w+x]=0xff000000|color;
    }
    void rect(int x,int y,int width,int height,Ink color){
        for(int j=std::max(0,y);j<std::min(h,y+height);++j)
            for(int i=std::max(0,x);i<std::min(w,x+width);++i)dot(i,j,color);
    }
    void oval(int x,int y,int rx,int ry,Ink color){
        for(int j=-ry;j<=ry;++j){
            int r=int(rx*std::sqrt(std::max(0.f,1.f-float(j*j)/(ry*ry)))+.5f);
            rect(x-r,y+j,2*r+1,1,color);
        }
    }
};
struct Sky {
    Ink zenith,low,sun,cloud,under,peak,slope,trees,water,rock,grass,leaf;
};
constexpr Sky skies[]={
    {0x3864c5,0xffdba4,0xfff6c7,0xfff6df,0xf6adb0,0x9283b9,0x5176a1,0x245268,0x3fb6c8,0x362942,0xaed956,0x1d7b54},
    {0x493a91,0xffa55e,0xffe9a8,0xffc088,0xd45f88,0xaf567a,0x76416b,0x442d58,0x965595,0x31233c,0xffb54d,0xb95042},
    {0x10153e,0x5ac9d1,0xf6ffff,0x9da5ec,0x735eae,0x5e66ab,0x394779,0x223559,0x4270ad,0x1b193c,0xc1f5f9,0x346982}
};
// Lưu hình dạng và màu sắc một lần. Đồng hồ hoạt cảnh không dùng RNG của bàn chơi.
class Valley {
    static constexpr int width=480,horizon=183,height=270;
    const int region;
    const Sky p;
    const int sun;
    Canvas sky{width,horizon},ridge{width,horizon},banks{width,height},front{width,height};
    struct Cloud {
        int x,y,b;
        std::array<std::pair<int,int>,9> puffs{};
    };
    struct Glint {int x,y,length;Ink color;};
    struct Falls {
        std::array<int,15> streak{};
        std::array<std::pair<int,int>,22> foam{};
    };
    std::vector<Cloud> clouds;
    std::vector<Glint> glints;
    std::array<int,height-horizon> current{};
    std::array<Falls,2> falls;
    std::vector<unsigned char> grain;

    static void overlay(Canvas& out,const Canvas& layer){
        for(size_t i=0;i<layer.data.size();++i)if(layer.data[i])out.data[i]=layer.data[i];
    }
public:
    explicit Valley(int id):region(id),p(skies[id]),sun(id==1?325:id==2?154:315){
        std::mt19937 rng(198+region);
        auto r=[&](int n){return int(rng()%n);};
        int sy=region==2?26:116;
        if(region==2)grain.resize(width*120);
        for(int y=0;y<height;y++)for(int x=0;x<width;x++){
            // Giữ cùng chuỗi sinh cảnh khi chuyển từ nền tĩnh sang nhiều lớp.
            if(region==2){
                int noise=r(12);
                if(y<120)grain[y*width+x]=noise;
            }
            if(y>=horizon)continue;
            float d=std::hypot(float(x-sun),float(y-sy));
            Ink color=mix(p.zenith,p.low,y/144.f);
            if(!region)color=mix(mix(p.zenith,0x7bcfea,y/80.f),p.low,(y-76)/58.f);
            sky.dot(x,y,mix(color,p.sun,.78f*std::exp(-d/38)));
        }
        if(region==2)for(int i=0;i<430;++i)sky.dot(r(480),r(115),mix(p.zenith,0xffffff,.35f+r(65)*.01f));
        if(region==2){
            // Giữ bầu trời thật trong phần khuyết, kể cả khi có cực quang.
            for(int y=-12;y<=12;++y)for(int x=-12;x<=12;++x)
                if(x*x+y*y<=144 && (x-5)*(x-5)+(y+4)*(y+4)>110)
                    sky.dot(sun+x,sy+y,p.sun);
        }else sky.oval(sun,sy,16,16,p.sun);
        for(int i=0;i<22;++i){
            int x=r(510)-25,y=19+r(103),b=2+r(8);
            if(x-23<sun+17 && x+b*8+17>sun-17 && y+6>sy-17 && y-21<sy+17)continue;
            Cloud cloud{x,y,b};
            for(auto& [px,h]:cloud.puffs){px=r(b*7);h=2+r(b+1);}
            clouds.push_back(cloud);
        }
        // Các sườn núi phân lớp, đỉnh đón nắng và rừng chìm dần trong sương.
        for(int k=0;k<4;++k){
            Ink plane=k==0?p.peak:k==1?mix(p.peak,p.slope,.57f):k==2?p.slope:p.trees;
            int prev=160;
            for(int x=0;x<480;++x){
                float u=x+k*64;
                int y=103+k*23+int(17*std::sin(u*.041f)+8*std::sin(u*.105f)+2*std::sin(u*.313f));
                y+=int(std::max(0.f,35-std::abs(x-243)*.44f));
                y=(y/2)*2;
                if(k<2){
                    ridge.rect(x,y,1,220-y,plane);
                    if(prev<=y)ridge.rect(x,y,1,4+r(16),mix(plane,p.cloud,.22f));
                    if(y<102 && region!=1)ridge.rect(x,y,1,2+r(6),mix(p.cloud,0xffffff,.2f));
                }else{
                    ridge.rect(x,y,1,223-y,plane);
                    int h=2+r(k==2?7:13);
                    if(x%3==0)for(int a=0;a<h;++a)ridge.rect(x-a/4,y-h+a,1+2*(a/4),1,plane);
                }
                prev=y;
            }
        }
        for(int y=horizon;y<height;++y){
            float depth=(y-horizon)/87.f;
            current[y-horizon]=r(7)-3;
            if(y%3!=0)continue;
            int span=15+int(17*depth);
            for(int k=0;k<3;++k){
                int length=3+r(12),x=sun+r(span*2)-span;
                glints.push_back({x-length/2,y,length,mix(p.water,p.sun,.24f+.12f*r(5))});
            }
        }
        for(int j=0;j<136;++j){
            Ink color=mix(p.water,p.cloud,.07f+r(5)*.065f);
            int length=2+r(14),y=185+r(83);
            glints.push_back({r(480),y,length,color});
        }
        auto pine=[&](Canvas& c,int x,int y,int height,Ink dark,Ink bright){
            c.rect(x-1,y-height,3,height+2,mix(dark,0x381c35,.4f));
            for(int k=4;k>=0;--k){
                int h=height*(k+2)/13,top=y-height+k*height/9;
                for(int j=0;j<h;++j){
                    int w=j*2/3;
                    c.rect(x-w,top+j,2*w+1,1,dark);
                    c.rect(x-w,top+j,w+1,1,mix(dark,bright,.45f));
                    c.rect(x-w,top+j,1+r(2),1,bright);
                }
            }
        };
        for(int side:{0,1}){
            auto cliff=[&](int x,int y,int w,int h,bool foreground){
                Canvas& c=foreground?front:banks;
                Ink rock=foreground?p.rock:mix(p.rock,p.slope,.26f);
                c.rect(x,y,w,h,rock);
                for(int j=0;j<w;j+=4){
                    int depth=6+r(h-5);
                    c.rect(x+j,y,std::min(4,w-j),depth,mix(rock,0xbc7891,r(6)*.06f));
                    for(int z=0;z<3;++z)c.rect(x+j,y+r(h),3,3,mix(rock,0x956875,r(8)*.055f));
                }
                c.rect(x,y,w,10,mix(rock,0x99593c,.65f));
                for(int j=0;j<w;++j){
                    c.rect(x+j,y,1,5+r(7),mix(p.leaf,rock,.36f));
                    c.rect(x+j,y-1,1,4+r(3),p.leaf);
                    c.rect(x+j,y-2,1,2+r(3),p.grass);
                    if(r(4)==1)c.rect(x+j,y-2-r(3),1,3,p.grass);
                }
            };
            for(int i=0;i<7;++i){
                int x=side?448-i*28:i*28;
                int y=105+i*13+(i%3)*8;
                cliff(x,y,34,204-y,false);
                if(i!=4)pine(banks,x+15,y-2,24+r(43),p.trees,p.leaf);
            }
            for(auto& length:falls[side].streak)length=r(23);
            for(auto& [x,y]:falls[side].foam){y=r(4);x=r(23)-4;}
            auto& c=front;
            for(int i=0;i<5;++i){
                int px=side?439-36*i:36*i;
                int py=173+i*17;
                cliff(px,py,42,270-py,true);
                if(i<3)pine(front,px+14,py-4,52+r(35),mix(p.trees,0x0c1a24,.54f),p.leaf);
                // Cỏ bám mặt đất trên cùng lưới pixel với vách đá. Từng vùng
                // dùng một màu lá, ngọn và bóng lấy ngay từ phong cảnh.
                Ink stem=mix(p.leaf,p.trees,.33f);
                Ink blade=mix(p.leaf,p.grass,.56f);
                Ink tip=mix(p.grass,p.sun,.52f);
                auto tuft=[&](int base,int height){
                    int y=py-2;
                    c.rect(base-4,y+1,9,1,blade);
                    for(int dir:{-1,0,1}){
                        int h=height-(dir?2+r(2):0);
                        for(int row=0;row<h;++row){
                            int x=base+dir*(1+row/2);
                            c.rect(x-1,y-row,2,1,row==h-1?tip:row<h/2?stem:blade);
                        }
                    }
                    c.rect(base+1,y-1,2,2,p.grass);
                };
                int anchor=px+10+r(6);
                tuft(anchor,6+r(4));
                tuft(anchor+7,4+r(2));
                tuft(px+29+r(3),5+r(3));
            }
            // Vòm lá và dây leo ở tiền cảnh.
            for(int i=0;i<7;++i){
                int dist=7+16*i+r(6),x=side?479-dist:dist;
                int top=std::max(0,42-i*8),n=15+r(30);
                c.rect(x,top,1,n,p.trees);
                for(int j=0;j<n;j+=5){
                    int a=x-(j%2?0:3);
                    c.rect(a,top+j,4,3,p.leaf);
                    c.rect(a+1,top+j,2,1,mix(p.grass,p.leaf,.48f));
                }
            }
            for(int layer=0;layer<3;++layer)for(int i=0;i<33;++i){
                int dist=i*4,x=side?479-dist:dist;
                int y=54-int(dist*.48f)+r(11)-layer*9;
                if(y<=0)continue;
                Ink base=layer==0?p.trees:layer==1?mix(p.trees,p.leaf,.63f):p.leaf;
                c.rect(x-7,0,15,y,base);
                c.rect(x-4,y,9,3,base);
                for(int j=0;j<4;++j){
                    int a=x-7+r(13),b=y-r(10);
                    c.rect(a,b,3+r(4),2,mix(base,p.grass,.12f+.08f*r(4)));
                }
            }
        }
    }
private:
    static float cycle(float v){return v-std::floor(v);}
    void northernLights(Canvas& c,float t)const{
        // Các nếp chuyển động lệch pha, chân sáng rõ và phần trên loãng dần.
        for(int x=0;x<width;++x){
            float bend=std::sin(.042f*x-.39f*t);
            float fold=std::sin(.079f*x+.52f*t+1.1f*bend);
            float edge=51+15*bend+9*fold+5*std::sin(.017f*x-.67f*t);
            float ray=.84f+.09f*std::sin(x*.76f-t*.85f)+.07f*std::sin(x*.37f+t*.56f);
            float glow=(.5f+.08f*std::sin(.063f*x-t*.76f))*ray;
            Ink green=mix(0x51ffc0,0x59edff,.45f+.43f*fold);
            for(int y=std::max(0,int(edge)-40);y<std::min(120,int(edge)+20);++y){
                int i=y*width+x;
                if((c.data[i]&0xffffff)==p.sun)continue;
                float d=y-edge;
                float strength=sat(1-std::abs(d)/(d<0?39.f:17.f));
                float amount=strength*strength*(3-2*strength)*(glow+grain[i]*.005f);
                Ink tint=mix(green,0xab8bff,sat((-d-3)/25)*.75f);
                c.dot(x,y,mix(c.data[i],tint,amount));
            }
        }
    }
    void drift(Canvas& c,float t)const{
        for(auto& cloud:clouds){
            // Mây gần trôi nhanh hơn. Chỉ vòng lại khi cả cụm đã ra khỏi khung.
            float speed=2.8f+.63f*cloud.b;
            int x=int(std::fmod(cloud.x+120.f+t*speed,640.f))-120,y=cloud.y;
            for(auto [dx,h]:cloud.puffs){
                c.oval(x+dx,y-h/2,2*h,h,p.under);
                c.oval(x+dx,y-h/2-3,2*h,h,p.cloud);
            }
            c.rect(x-6,y+2,cloud.b*8,2,p.under);
            c.rect(x+12,y+5,cloud.b*5,1,p.cloud);
        }
    }
    void lake(Canvas& c,float t)const{
        // Lấy mẫu từ chính bầu trời và rừng của khung hình này. Gợn nước
        // càng gần người xem càng rộng, từng hàng phản chiếu lệch pha nhau.
        for(int y=horizon;y<height;++y){
            float depth=(y-horizon)/87.f;
            float wave=std::sin(y*.47f-t*2.55f)+.55f*std::sin(y*.89f-t*1.62f);
            int offset=current[y-horizon]+int(std::round((1.8f+2.2f*depth)*wave));
            int yy=std::min(horizon-1,182-(y-horizon)*2+int(2*wave));
            float tint=.61f+depth*.22f+.018f*wave;
            float shade=depth*depth*.48f;
            for(int x=0;x<width;++x){
                Ink reflection=c.data[yy*width+std::clamp(x+offset,0,width-1)];
                Ink water=mix(reflection,p.water,tint);
                c.dot(x,y,mix(water,p.trees,shade));
            }
        }
        for(auto& g:glints){
            float phase=t*(1.25f+g.length*.063f)+g.x*.23f+g.y*.48f;
            float a=.5f+.5f*std::sin(phase);
            int span=int(g.length*(.22f+.9f*a)),x=g.x+int(4*std::sin(.37f*g.y-t*1.7f));
            int y=g.y+int(std::round(1.15f*std::cos(phase)));
            Ink surface=c.data[y*width+std::clamp(x,0,width-1)];
            c.rect(x+(g.length-span)/2,y,span,1,mix(surface,g.color,.15f+a*.85f));
        }
    }
    void waterfall(Canvas& c,int side,float t)const{
        constexpr int lip=163,pool=202;
        int x=side?353:112;
        auto& stream=falls[side];
        float time=t+side*1.73f;
        Ink white=mix(p.water,0xffffff,.87f);
        // Mỗi dải nước tăng tốc theo độ cao đã rơi, các vệt sáng dài ra dần.
        for(int j=0;j<15;++j){
            int seed=stream.streak[j];
            Ink base=mix(p.water,0xddffff,.34f+.26f*std::sin(.91f*j));
            c.rect(x+j,lip,1,pool-lip+1,base);
            c.rect(x+j,lip,1,2+seed/3,mix(base,white,.57f));
            float flow=time*(1.15f+.042f*(j%4))+seed*.18f;
            for(int k=0;k<2;++k){
                float u=cycle(flow+.5f*k);
                int bottom=lip+int((.32f*u+.68f*u*u)*(pool-lip+10));
                int top=std::max(lip,bottom-int(2+7*u));
                int length=std::min(pool,bottom)-top;
                if(length>0)c.rect(x+j,top,1,length,mix(base,white,k?.61f:.34f));
            }
        }
        // Các cung sóng lan từ chân thác vào hồ, sau đó bị bờ gần che khuất.
        for(int ring=0;ring<3;++ring){
            float u=cycle(time*.62f+ring/3.f);
            int rx=10+int(u*22),ry=2+int(u*8);
            for(int dx=-rx;dx<=rx;++dx){
                int y=pool+int(ry*std::sqrt(std::max(0.f,1-float(dx*dx)/(rx*rx))));
                int px=x+7+dx;
                c.dot(px,y,mix(c.data[y*width+px],white,.65f*(1-u)));
            }
        }
        for(auto [dx,dy]:stream.foam){
            int rise=int(std::round(1.2f*std::sin(time*7+dx*.7f+dy)));
            c.oval(x+dx,pool-dy+rise,3,2,mix(p.water,white,.75f+dy*.08f));
        }
        // Hạt bọt bắn thành đường parabol ngắn, hai thác không lặp cùng nhịp.
        for(int j=0;j<10;++j){
            float u=cycle(time*(1.4f+.13f*(j%4))+j*.37f);
            int dx=(j%2?1:-1)*int(3+u*(9+j%5));
            int dy=int(4*u*(1-u)*(7+j%6));
            c.rect(x+7+dx,pool-2-dy,1+j%2,1+j%2,white);
        }
    }
public:
    void render(Canvas& c,float seconds)const{
        if(c.w!=width || c.h!=height)c=Canvas(width,height);
        std::copy(sky.data.begin(),sky.data.end(),c.data.begin());
        if(region==2)northernLights(c,seconds);
        drift(c,seconds);
        overlay(c,ridge);
        lake(c,seconds);
        overlay(c,banks);
        for(int side:{0,1})waterfall(c,side,seconds);
        overlay(c,front);
    }
};

inline Canvas valley(int region){
    Canvas c(480,270);
    Valley(region).render(c,0);
    return c;
}
// Chữ khối tự vẽ, mỗi hàng 7 bit. Viền đồng và cạnh dưới tạo chiều dày.
inline Canvas wordmark(){
    Canvas c(244,66);
    // Nối phần bóng chữ để ánh trời và viên ngọc không lọt qua khe hẹp.
    c.rect(18,38,209,20,0x201526);
    c.rect(79,56,77,4,0x201526);
    c.rect(116,5,12,22,0x201526);
    constexpr int glyphs[7][9]={
        {62,127,99,96,111,103,99,127,62},
        {127,127,96,96,126,96,96,127,127},
        {99,119,127,127,107,99,99,99,99},
        {99,99,99,99,99,119,54,62,28},
        {28,62,119,99,99,127,127,99,99},
        {96,96,96,96,96,96,96,127,127},
        {127,127,96,96,126,96,96,127,127}
    };
    for(int layer=0;layer<5;++layer){
        for(int k=0;k<7;++k)for(int y=0;y<9;++y)for(int x=0;x<7;++x)if(glyphs[k][y]&(64>>x)){
            int u=9+k*33+x*4,v=8+y*4+std::abs(k-3);
            if(!layer)c.rect(u-5,v-4,14,23,0x201526);
            if(layer==1)c.rect(u-3,v-2,10,17,0x673039);
            if(layer==2)c.rect(u-1,v+2,6,10,0xa95030);
            if(layer==3)c.rect(u-1,v-1,6,7,0x422137);
            if(layer==4){
                Ink face=y<4?mix(0xffffdb,0xffdc78,y*.25f):mix(0xffc44c,0xf38128,(y-4)*.25f);
                c.rect(u,v,4,4,face);
                if(y==0 || !(glyphs[k][y-1]&(64>>x)))c.rect(u,v,4,1,0xffffdf);
                if(!x || !(glyphs[k][y]&(128>>x)))c.rect(u,v,1,4,0xffe992);
            }
        }
    }
    return c;
}
}
