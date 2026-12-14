#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

namespace sky {
constexpr float pi=3.14159265f,planeX=282,ceiling=125,ground=648,launchY=516,interval=1.f/120;
constexpr int capacity=8;
constexpr float furyTime=1.8f;
constexpr const wchar_t* names[]={L"Đỉnh Ban Mai",L"Biển Hoàng Hôn",L"Đảo Trăng Non"};
enum Kind {Shard,Bird,Island,Balloon};
struct Object {
    Kind kind;
    double x;
    float y,phase=0;
    bool used=false;
};
struct Event {Kind kind;float x,y;int chain;};
struct Controls {int axis=0;bool follow=false;float target=360;};
struct Wind {float x=0,y=0;};
struct Flight {
    int crystals=0,charge=0,bursts=0,hits=0,section=0;
    bool launched=false,done=false;
    double distance=0,elapsed=0,nextWind=990;
    float y=launchY,vy=0,boost=0,bump=0,speed=0,angle=32;
    float reserve=210,steer=0,lastY=344,launchLift=0,launchDrive=0;
    Wind wind{},from{},to{};
    float changeTime=1;
    std::mt19937 rng;
    std::vector<Object> objects;
    int roll(int n){return int(rng()%n);}
    float altitude()const{return std::max(0.f,(ground-y)*.1f);}
    bool ready()const{return launched && !done && charge==capacity && boost<=0;}
    bool tired()const{return launched && reserve<42 && boost<=0;}
    void add(){
        // Giữ sáu viên đầu cố định để người chơi luyện góc phóng.
        int i=section++;
        double x=260.+i*720.;
        if(i==0){
            constexpr float intro[]={374,343,327,325,328,334};
            for(int j=0;j<6;++j)objects.push_back({Shard,x+j*109,intro[j]});
            return;
        }
        float finish=i==1?370.f:std::clamp(lastY+roll(249)-124,178.f,526.f);
        float arc=i==1?-12.f:float(roll(91)-45);
        for(int j=0;j<6;++j){
            float k=(j+1)/6.f;
            float h=lastY+(finish-lastY)*k*k*(3-2*k)+arc*std::sin(k*pi);
            objects.push_back({Shard,x+j*109,std::clamp(h,158.f,554.f)});
        }
        float centre=(lastY+finish)*.5f+arc;
        lastY=finish;
        Kind kind=i==1?Bird:i==2?Balloon:i==3?Island:Kind(1+roll(3));
        bool above=centre>366 || (centre>305 && roll(2));
        float oy=std::clamp(centre+(above?-181:181),kind==Bird?163.f:195.f,kind==Bird?585.f:539.f);
        // Từng đoạn có chim cắt ngang đường vàng, không chặn cả hai lối.
        if(kind==Bird && i>3 && roll(3)==0)oy=centre;
        objects.push_back({kind,x+318,oy,float(roll(628))*.01f});
        if(i%2 && centre<431 && (above || kind==Bird)){
            for(int j=0;j<4;++j)objects.push_back({Shard,x+90+j*115,555.f-14*j});
        }
    }
    void reset(uint32_t seed){
        *this=Flight{};rng.seed(seed);objects.reserve(64);
        while(section<4)add();
    }
    void aim(float degrees){
        if(!launched)angle=std::clamp(degrees,12.f,65.f);
    }
    void fire(){
        if(launched || done)return;
        launched=true;
        float r=angle*pi/180;
        vy=-510*std::sin(r);speed=510*std::cos(r);
        launchLift=vy;launchDrive=speed-(162+.46f*reserve);
    }
    bool rage(){
        if(!ready())return false;
        ++bursts;charge=0;boost=furyTime;
        // Nộ có thể hãm cú rơi sau va chạm, độ cao đã mất vẫn giữ nguyên.
        bump=std::min(bump,.58f);
        reserve=std::min(390.f,reserve+162);
        vy=std::min(vy,-128.f);steer=0;
        return true;
    }
    void updateWind(){
        if(distance>=nextWind){
            from=wind;changeTime=0;
            // Chuyển dần giữa các luồng gió, luôn có vận tốc tiến dương.
            to.x=(roll(2)?1.f:-1.f)*(32+roll(58));
            to.y=roll(5)?(roll(2)?1.f:-1.f)*(19+roll(30)):0.f;
            nextWind=distance+940+roll(700);
        }
        changeTime=std::min(1.f,changeTime+interval*1.22f);
        float k=changeTime*changeTime*(3-2*changeTime);
        wind={from.x+(to.x-from.x)*k,from.y+(to.y-from.y)*k};
    }
    // Dùng chung tích phân cho đường chấm trên bệ và máy bay sau khi thả.
    void glide(Controls keys){
        constexpr float dt=interval;
        elapsed+=dt;
        boost=std::max(0.f,boost-dt);bump=std::max(0.f,bump-dt);
        updateWind();
        float input=keys.follow?std::clamp((keys.target-y-4)*.027f,-1.f,1.f):float(keys.axis);
        steer+=(input-steer)*.105f;
        float lift=std::clamp(reserve/75.f,0.f,1.f);
        float control=steer<0?steer*196*lift:steer*208;
        float rush=std::min(1.f,boost*3);
        float sink=17+(1-lift)*39+std::abs(steer)*5;
        float target=sink+control+wind.y+launchLift-rush*82;
        vy+=(target-vy)*.084f;
        if(bump>.58f)vy=std::max(vy,260.f*(bump-.58f)/.27f);
        float previous=y;
        y=std::clamp(y+vy*dt,ceiling,ground);
        if(y==ceiling)vy=std::max(0.f,vy);
        // Đổi đà lấy độ cao. Chỉ hoàn lại một phần đà khi thực sự chúi xuống.
        float cost=control<0?control*dt:std::min(control*dt,std::max(0.f,y-previous))*.75f;
        reserve=std::clamp(reserve+cost,0.f,390.f);
        float cruise=162+.46f*reserve+launchDrive+wind.x+172*rush;
        speed+=(std::max(83.f,cruise)-speed)*.052f;
        launchLift*=.98985f;launchDrive*=.9925f;
        distance+=speed*dt;
        if(y>=ground)done=true;
    }
    static float objectY(const Object& o,double time){
        float amp=o.kind==Bird?42:o.kind==Balloon?10:o.kind==Island?5:0;
        return amp?o.y+amp*float(std::sin(time*(o.kind==Bird?2.2:1.5)+o.phase)):o.y;
    }
    template<class Emit> void step(Controls keys,Emit emit){
        if(done || !launched)return;
        glide(keys);
        if(done)return;
        while(260.+section*720.<distance+2500)add();
        for(auto& o:objects){
            if(o.kind==Bird)o.x-=56*interval;
            if(o.used)continue;
            float dx=float(o.x-distance),dy=objectY(o,elapsed)-y;
            if(o.kind==Shard){
                float radius=boost>0?82:51;
                if(dx*dx+dy*dy<radius*radius){
                    int before=charge;
                    o.used=true;++crystals;
                    charge=std::min(capacity,charge+1);
                    emit(Event{Shard,planeX+dx,y+dy,charge==capacity && charge>before?capacity:0});
                }
            }else if(bump<=0){
                float ax=dx/(o.kind==Island?111:o.kind==Bird?47:61);
                float ay=dy/(o.kind==Island?74:o.kind==Bird?26:78);
                if(ax*ax+ay*ay<1){
                    o.used=true;bump=.85f;++hits;
                    y=std::min(ground,y+(o.kind==Bird?24:45));
                    speed*=.65f;vy=260;
                    reserve=std::max(0.f,reserve-42);
                    emit(Event{o.kind,planeX,y,0});
                    if(y>=ground){done=true;break;}
                }
            }
        }
        std::erase_if(objects,[&](const Object& o){return o.x<distance-980;});
    }
};
}
