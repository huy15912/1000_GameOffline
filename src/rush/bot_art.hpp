#pragma once
#include "art.hpp"

namespace rush {
struct BotStyle{
    Color color;
    const wchar_t* role;
    int stats[4];
};
constexpr BotStyle portraits[]={
    {0x58e3bc,L"Tập sự",{2,3,2,2}}, {0x68caff,L"Thủ môn",{2,5,3,3}},
    {0xffad4b,L"Tiền đạo",{5,2,4,3}}, {0xda9bff,L"Đánh băng",{4,3,3,4}},
    {0xf481ce,L"Đánh lạc hướng",{3,3,4,5}}, {0x9f9bff,L"Đọc quỹ đạo",{4,4,5,3}},
    {0xff765f,L"Sát thủ",{5,2,5,4}}, {0xffd567,L"Nhạc trưởng",{3,4,4,5}}
};
static_assert(std::size(portraits)==botCount);
constexpr Color heat[]={0x55e6c1,0x55c8ff,0xb795ff,0xffae56,0xff7661};
constexpr const wchar_t* ranks[]={L"Chill",L"Casual",L"Skilled",L"Expert",L"Inferno"};

// Vẽ theo cùng một hệ tọa độ cho thẻ nhỏ, ảnh hồ sơ và màn chuẩn bị.
inline void helmet(Art& a,int b,Point p,float s){
    auto v=[=](float x,float y){return Point{p.x+x*s,p.y+y*s};};
    Color c=portraits[b].color,shade=tone(c,base,.5f),hi=tone(c,white,.58f);
    a.glow(p,54*s,c,.36f);
    if(!b){
        a.stroke(v(0,-19),v(0,-33),hi,3*s);
        a.dot(v(0,-33),4*s,c);
    }
    if(b==maestro)a.shape({v(-27,-18),v(-30,-33),v(-13,-25),v(0,-40),v(13,-25),v(30,-33),v(27,-18)},c);
    if(b==3 || b==5 || b==reaper)for(float d:{-1.f,1.f}){
        a.shape({v(d*12,-14),v(d*35,b==5?-37:-24),v(d*26,4)},shade);
        a.stroke(v(d*17,-16),v(d*35,b==5?-37:-24),c,3*s);
    }
    if(b==4){
        a.ring(v(0,-29),21*s,c,3*s,1,.26f);
        for(float d:{-1.f,1.f})a.shape({v(d*20,-10),v(d*41,-14),v(d*22,12)},c);
    }
    for(float d:{-1.f,1.f}){
        if(b==2 || b==1){
            a.shape({v(19*d,-12),v(35*d,b==2?-25:-12),v(35*d,6),v(20*d,19)},shade);
            a.stroke(v(32*d,-8),v(32*d,6),hi,3*s);
        }
        a.dot(v(25*d,2),7*s,shade,1,1.4f);
        a.dot(v(26*d,2),4*s,c);
    }
    float chin=(b==5 || b==reaper)?32:25;
    a.shape({v(-27,-10),v(-15,-23),v(13,-23),v(27,-10),v(24,13),v(11,chin),v(-11,chin),v(-24,13)},shade);
    a.shape({v(-27,-10),v(-15,-23),v(13,-23),v(27,-10),v(17,3),v(-18,3)},c);
    a.shape({v(-21,-14),v(-15,-23),v(12,-23),v(3,-17)},hi);
    a.shape({v(-24,-6),v(-17,-12),v(17,-12),v(24,-6),v(19,11),v(0,16),v(-19,11)},0x070f21);
    if(b==3 || b==5){
        a.dot(p,9*s,c);a.dot(p,6*s,base);a.dot(p,3*s,white);
        a.stroke(v(-16,0),v(-9,0),c,2*s);a.stroke(v(9,0),v(16,0),c,2*s);
    }else for(float d:{-1.f,1.f}){
        if(!b || b==1)a.dot(v(d*10,1),3.7f*s,hi,1,1.55f);
        else a.shape({v(d*18,-5),v(d*3,1),v(d*5,6),v(d*15,4)},hi);
        if(b==reaper)a.shape({v(d*18,10),v(d*5,16),v(d*8,29)},hi);
    }
    if(b==2 || b==1 || b==maestro)a.shape({v(-7,-23),v(7,-23),v(0,-8)},white);
    a.stroke(v(-5,20),v(5,20),c,2*s);
}

inline void heatTrail(Art& a,float x,float y,float w,int level,float clock,float burst,bool still){
    Color tint=heat[level-1];
    if(level<2 || still)return;
    // Hai dải lửa liên tục, chỉ có tàn lửa bay lên khỏi mép thanh.
    if(level>=4)for(int layer:{0,1}){
        Point contour[103]{{x,y}};
        for(int j=0;j<=100;++j){
            float u=j*.01f,z=clock*(layer?8.f:6.f);
            float wave=std::sin(j*1.27f+z)+.57f*std::sin(j*.8f-z*1.4f)+.45f*std::cos(j*2.f+z*.6f);
            float h=std::max(.05f,.48f+.24f*wave);
            float height=(level==5?30.f:19.f)*(layer?.55f:1.f)*h*h;
            contour[j+1]={x+w*u+height*.21f,y-2-height};
        }
        contour[102]={x+w,y};
        a.path(contour,103,layer?0xffdf74:level==5?0xff4624:0xff8124,layer?.9f:.72f);
    }
    for(int j=0;j<level*11;++j){
        float f=std::fmod(j*.618f,1.f);
        float u=std::fmod(clock*(.8f+(j%7)*.095f)+j*.387f,1.f);
        float h=level<4?9:level==4?17:25;
        Point q{x+w*f,y-3},tip{q.x+std::sin(j+u*4)*4,q.y-u*h*(.55f+.12f*(j%6))};
        if(level==3)a.stroke(q,tip,tint,1,1-u);
        a.dot(tip,1.8f,j%3?tint:white,1-u);
    }
    if(level==5 && burst>=0 && burst<.42f){
        float u=burst/.42f;
        for(int j=0;j<18;++j)
            a.dot({x+w+std::cos(j*2.4f)*u*45,y-std::abs(std::sin(j*2.4f))*u*49},2,tint,1-u);
    }
}

// Mô phỏng một pha đỡ và phản công. Mỗi bot có nhịp chạm, góc và đường ra riêng.
inline void tacticDemo(Art& a,int b,Point mid,float t,bool still){
    Color c=portraits[b].color;
    a.camera(mid.x,mid.y,1,.94f,0,0);
    a.loop({500,M},38,0x304568,1.5f);a.bar({500,M-91},{500,M+91},0x304568,1.5f);
    for(float d:{-1.f,1.f}){
        a.bar({232,M+d*92},{768,M+d*92},c,2,.55f);
        a.bar({500+d*268,M-34},{500+d*268,M+34},d<0?cyan:c,5);
    }
    float u=still?.72f:std::fmod(t,4.f)/4;
    float hit=b==reaper?574:b==2?603:b==1?700:661;
    float start=b==maestro || b==0?.61f:.42f;
    float duration=b==reaper || b==2?.18f:.32f;
    auto path=[=](float k){
        float in=clamp(k/.42f,0.f,1.f),out=clamp((k-start)/duration,0.f,1.f);
        float y=34-68*in+54*out;
        if(b==3)y-=74*(1-std::abs(2*out-1));
        if(b==maestro || b==5)y+=64*out*(1-out)*3;
        return V{310+(hit-310)*in-(hit-233)*out,M+y};
    };
    float step=clamp((u-.2f)/.2f,0.f,1.f);
    if(b==reaper)step=u<.39f?0:1;
    V pad={713+(hit+38-713)*step,M+16-50*step};
    if(b==reaper && u>.39f && u<.51f)a.bar({713,M+16},pad,c,16,(.51f-u)*5);
    if((b==maestro || !b) && u>.3f && u<start)a.loop(pad,58,c,3,.75f);
    if(b==1)a.bar({762,M-48},{762,M+48},cyan,4);
    a.striker({271,M+34},cyan,0,100,0,.68f);
    a.striker(pad,c,1,100,0,.68f);
    float opacity=clamp((start+duration+.16f-u)*7,0.f,1.f);
    if(opacity>0){
        for(int j=20;j>0;--j)a.disc(path(u-j*.003f),11-j*.45f,c,(1-j/21.f)*opacity*.72f);
        V disc=path(u);a.puck(disc,13,lime);
        if(b==4 && u>.42f)for(float d:{-1.f,1.f})a.puck({disc.x,disc.y+d*40},13,lime);
        if(u>start+duration)a.glow(a.proj(disc),75,c,opacity);
    }
}
}
