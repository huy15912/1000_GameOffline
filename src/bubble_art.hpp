#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdint>
#include <random>
#include <string_view>

namespace art {
constexpr unsigned palette[]={0x31baff,0xff5498,0x32df9b,0xffcb3b,0xa36bff,0xff7042,0x95deff,0xff9348};
constexpr float pi=3.14159265f;
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float sq(float x){return x*x;}
inline float len(float x,float y){return std::sqrt(x*x+y*y);}
struct Rgb {
    float r,g,b;
    Rgb(float r,float g,float b):r(r),g(g),b(b){}
    Rgb(unsigned c):r((c>>16)&255),g((c>>8)&255),b(c&255){}
    Rgb operator+(Rgb c)const{return {r+c.r,g+c.g,b+c.b};}
    Rgb operator*(float n)const{return {r*n,g*n,b*n};}
    uint32_t pack(float a=1) const {
        auto part=[a](float x){return unsigned(std::clamp(x,0.f,255.f)*a+.5f);};
        return (unsigned(255*a+.5f)<<24)|(part(r)<<16)|(part(g)<<8)|part(b);
    }
};
inline Rgb mix(Rgb x,Rgb y,float t){t=sat(t);return x*(1-t)+y*t;}
struct Image {
    int w,h;
    std::vector<uint32_t> pixels;
    Image(int w,int h):w(w),h(h),pixels(w*h){}
    uint32_t& at(int x,int y){return pixels[y*w+x];}
    void add(int x,int y,Rgb c){
        if(x>=0 && y>=0 && x<w && y<h) at(x,y)=(Rgb(at(x,y))+c).pack();
    }
};
inline float noise(int x,int y){
    unsigned n=x*94321u+y*32327u;
    n=(n^(n>>13))*1274126177u;
    return ((n^(n>>16))&65535)/65535.f;
}
inline float cloud(float x,float y){
    int i=int(std::floor(x)),j=int(std::floor(y));
    float u=x-i,v=y-j;
    u=u*u*(3-2*u);v=v*v*(3-2*v);
    return std::lerp(std::lerp(noise(i,j),noise(i+1,j),u),std::lerp(noise(i,j+1),noise(i+1,j+1),u),v);
}
// Cảnh hoàng hôn được tính một lần, phản chiếu theo mặt hồ.
inline Image sky(){
    Image img(1600,900);
    constexpr int horizon=713;
    for(int x=0;x<img.w;++x){
        float ridges[4];
        for(int k=0;k<4;++k){
            float u=x*.006f+k*11.73f;
            ridges[k]=576+43*k+27*std::sin(u*1.8f)-73*cloud(u,8)-24*cloud(3*u,9)
                -7*cloud(13*u,2)+76*sq(std::sin(x*.002f));
        }
        for(int y=0;y<img.h;++y){
            float u=x/1600.f,v=y/float(horizon);
            float haze=cloud(x*.005f,y*.009f)*.65f+cloud(x*.016f,y*.024f)*.35f;
            float belt=sq(sat(1-std::abs(v+.66f*u-.67f+haze*.25f)*2.2f));
            Rgb c=mix(0x0e0d27,0x37306f,v)+Rgb(0x355eb3)*(belt*sq(haze)*.56f);
            c=mix(c,0x9063cc,sq(sat((v-.27f)*1.57f)));
            c=mix(c,0xff9398,sat((v-.59f)*2.85f)*(.83f+.16f*haze));
            float dx=x-1210,dy=y-550;
            float d=len(dx,dy);
            c=c+Rgb(0xff8268)*(.82f/(1+sq(d/183)));
            if(d<89) c=mix(0xfff9ca,0xffbb93,(dy+89)/178);
            float w=cloud(x*.003f,y*.063f)+.22f*cloud(x*.012f,y*.16f);
            c=mix(c,0xffb8bd,sat((w-.84f)*5)*sat(v-.26f));
            constexpr unsigned tones[]={0x80528e,0x503c80,0x34295e,0x201b48};
            for(int k=0;k<4;++k) if(y>ridges[k])
                c=mix(tones[k],0xc680aa,sat((y-ridges[k])*.006f)*(.58f-.1f*k));
            if(y>=horizon){
                int j=y-horizon;
                float ripple=cloud(x*.024f,y*1.4f);
                int yy=std::clamp(int(horizon-1-j*.95f-ripple*(5+j*.105f)),0,horizon-1);
                c=mix(Rgb(img.at(x,yy)),0x19163f,.19f+j*.004f);
                float ref=sat(1-std::abs(dx)/(58+j*.96f))*sat((ripple-.42f)*2.9f);
                c=c+Rgb(0xffa27c)*(ref*.93f)+Rgb(0x8365db)*(.23f*ripple);
            }
            img.at(x,y)=(c+Rgb(0x040404)*(noise(x,y)-.5f)).pack();
        }
    }
    std::mt19937 rnd(835);
    for(int i=0;i<1360;++i){
        int x=rnd()%1600,y=rnd()%536;
        Rgb light=mix(0x9699fc,0xfff1ce,noise(x,y))*((.28f+.65f*noise(y,x))*sat(1.55f-y*.003f));
        img.add(x,y,light);
        if(i%15==0) for(int j=-9;j<=9;++j) for(int k=-9;k<=9;++k)
            img.add(x+j,y+k,light*(.69f/(1.f+j*j+k*k)+(i%45==0 && (!j || !k)?.74f*sq(1-(std::abs(j)+std::abs(k))*.1f):0)));
    }
    // Hai dải thông tạo chiều sâu ở mép hồ.
    for(int k=0;k<2;++k){
        unsigned ink=k?0x0e102b:0x191841;
        for(int x=0;x<1600;++x){
            float u=x/1600.f;
            int y=int(726+96*k+178*std::sin(u*3.14f)-78*cloud(x*.008f,k));
            for(int j=y;j<img.h;++j) img.at(x,j)=0xff000000|ink;
            if(x%5 || y>1030 || rnd()%4==0) continue;
            int h=int((35+rnd()%120)*sq(2*u-1))+int(rnd()%13);
            for(int j=0;j<h;++j){
                int w=int((.045f+.135f*(j%13)/13)*(j+1)*(.68f+noise(x,j)*.45f));
                for(int a=-w;a<=w;++a){
                    int b=y-h+j+std::abs(a)/2;
                    if(b<img.h && x+a>=0 && x+a<img.w) img.at(x+a,b)=0xff000000|ink;
                }
            }
        }
    }
    return img;
}
inline Rgb spectrum(float phase){
    return Rgb(128+127*std::cos(phase),128+127*std::cos(phase-2.094f),128+127*std::cos(phase+2.094f));
}
// Các điểm ảnh dùng alpha nhân trước theo định dạng BGRA của Direct2D.
inline Image halo(unsigned color){
    Image image(96,96);
    for(int y=0;y<96;++y) for(int x=0;x<96;++x){
        float d=len(x-47.5f,y-47.5f)/48;
        float k=sat(1-d);
        image.at(x,y)=mix(color,0xfffbff,sq(k)).pack(k*k);
    }
    return image;
}
inline bool symbol(int type,float x,float y) {
    float d=len(x,y),a=std::atan2(x,-y);
    switch(type){
    case 0:return std::abs(x)*1.25f+std::abs(y)<.42f;
    case 1:return len(std::abs(x)-.156f,y+.117f)<.193f || (y>.011f && std::abs(x)+.91f*y<.310f);
    case 2:return d<.16f || len(std::abs(x)-.154f,std::abs(y)-.154f)<.165f;
    case 3:return d<.42f-.23f*std::abs(std::remainder(a,1.256637f))/.62832f;
    case 4:return d<.354f && len(x-.16f,y+.137f)>.303f;
    default:return d<.33f+.065f*std::cos(a*6) && d>.11f;
    }
}
inline Image orb(int type,bool symbols=true) {
    Image img(256,256);
    constexpr unsigned light[]={0x94f6ff,0xffb4da,0xacfca8,0xfff497,0xddbcff,0xffcca4};
    constexpr unsigned dark[]={0x286aca,0xbe286a,0x078774,0xe59130,0x6333cc,0xd8383e};
    for(int j=0;j<256;++j) for(int i=0;i<256;++i){
        float x=(i-127.5f)/96,y=(j-127.5f)/96,d=len(x,y);
        Rgb base=type==6?spectrum(std::atan2(y,x)+1.75f*d):Rgb(palette[type]);
        if(d>1){
            img.at(i,j)=mix(0x0c0c26,base,sat((d-1)*7)).pack(.78f*sq(sat(1-(d-1)*4.4f)));
            continue;
        }
        Rgb c=mix(type<6?Rgb(dark[type]):Rgb(0x5a327a),base,sat(1.2f-sq((y+.43f)*.84f)-d*.36f));
        c=mix(c,type<6?Rgb(light[type]):Rgb(0xfff3ff),sat((.21f-y)*.68f-.25f*x));
        c=c+base*(.42f*sq(sat(1-std::abs(d-.8f)*5))*sat(y*2));
        if(type==6) c=mix(base,0xffffff,.19f+.81f*sq(1-d));
        if(type==7){
            c=mix(0x361a54,0xd64d50,d*d)+base*sat((d-.75f)*4);
            float a=std::atan2(y,x);
            float k=.21f+.38f*std::pow(std::abs(std::cos(a*4)),5.f);
            c=c+base*(.8f*sat(1-std::abs(d-.68f)*14)+sat(1-d*1.5f));
            c=mix(c,0xffec96,sat((k-d)*55));
            c=mix(c,0xffffff,sat((k*.76f-d)*55));
        } else if(type<6 && symbols) {
            if(symbol(type,x,y-.088f)) c=mix(c,dark[type],.55f);
            if(symbol(type,x,y-.048f)) c=mix(c,0xffffff,.76f);
        }
        float gleam=sat(1-len((x+.15f)*1.2f,(y+.73f)*2.44f));
        c=mix(c,0xffffff,.43f*gleam);
        c=mix(c,0xffffff,.92f*sat((.203f-len((x+.4f)*.94f,(y+.57f-.51f*(x*-.99f-.4f))*2.18f))*46));
        c=mix(c,0xffffff,.95f*sat((.058f-len(x+.089f,y+.696f))*59));
        c=mix(c,0xffffff,sat(1-std::abs(d-.856f)*20)*.38f*sat(y*2)*sat(x*4));
        c=mix(c,0xfffaff,sat((d-.927f)*26)*(.25f+.26f*sat(-y)));
        img.at(i,j)=c.pack(sat((1-d)*85));
    }
    return img;
}
// Logo vẽ theo khoảng cách đến nét chữ bo tròn, có viền và lớp nổi.
inline float stroke(char ch,float x,float y){
    auto bar=[&](float x1,float y1,float x2,float y2){
        float a=x2-x1,b=y2-y1;
        float t=sat(((x-x1)*a+(y-y1)*b)/(a*a+b*b));
        return len(x-x1-t*a,y-y1-t*b);
    };
    auto bowl=[&](float cy,float r){
        return std::abs(len(std::max(0.f,x-.37f),y-cy)-r)+(x<0?-x:0);
    };
    float l=bar(0,0,0,1),r=bar(.69f,0,.69f,1),base=bar(0,1,.65f,1);
    switch(ch){
    case 'N':return std::min({l,r,bar(0,0,.69f,1)});
    case 'O':return std::abs(len(x-.345f,std::max(0.f,std::abs(y-.5f)-.155f))-.345f);
    case 'B':return std::min({l,bowl(.245f,.245f),bowl(.745f,.255f)});
    case 'P':return std::min(l,bowl(.30f,.30f));
    case 'L':return std::min(l,base);
    case 'U':return std::min({bar(0,0,0,.655f),bar(.69f,0,.69f,.655f),std::abs(len(x-.345f,std::max(0.f,y-.655f))-.345f)+std::max(0.f,.655f-y)});
    default:return std::min({l,base,bar(0,0,.65f,0),bar(0,.5f,.52f,.5f)});
    }
}
inline Image logo() {
    Image img(960,896);
    for(int j=0;j<img.h;++j) for(int i=0;i<img.w;++i) {
        float x=i-480.f,y=j-448.f+.095f*x;
        Rgb c=0x130938;
        float alpha=0;
        for(int k=0;k<3;++k) {
            std::string_view word=k==0?"NEON":k==1?"BUBBLE":"POP";
            float unit=k==0?161:k==1?128:184;
            float v=(y+(k==0?339:k==1?101:-86))/unit;
            float u=(x+y*.099f)/unit+(word.size()-1)*.56f+.345f;
            if(v<-.63f || v>1.78f) continue;
            int n=std::clamp(int((u+.214f)/1.12f),0,int(word.size())-1);
            float d=2,e=2;
            for(int m=std::max(n-1,0);m<=std::min(n+1,int(word.size())-1);++m){
                d=std::min(d,stroke(word[m],u-1.12f*m,v));
                e=std::min(e,stroke(word[m],u-1.12f*m,v-.09f));
            }
            Rgb tint=k==0?0xa790ff:k==1?0xffdb71:0xff4779;
            float glow=.32f*sq(sat((.60f-d)*2.65f));
            if(glow>alpha){alpha=glow;c=tint;}
            if(std::min(d,e)<.278f) {alpha=1;c=0x170d48;}
            if(e<.209f) c=k==0?0x5734c0:k==1?0xe88c3d:0xab1e64;
            if(d<.185f) {
                c=mix(0xffffff,tint,(v+.07f)*1.29f);
                if(k==2) c=mix(0xffb5be,0xff1965,v+.12f);
                c=mix(c,0xffffff,sat(1-std::abs(v-.06f)*8)*.43f+sat((d-.145f)*30)*.44f);
            }
        }
        img.at(i,j)=c.pack(alpha);
    }
    return img;
}
}
