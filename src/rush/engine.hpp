#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <random>
#include <string>
#include <vector>
namespace rush {
using std::clamp;
constexpr float dt=1.f/240,pi=3.14159265f,W=1000,H=510,M=255,R=37;
constexpr float serveSpeed=395,maxSpeed=1740;
constexpr const wchar_t* tempos[]={L"Nhanh",L"Động năng"};
constexpr int goalOptions[]={3,5,7,9};
constexpr const wchar_t* arenas[]={L"Classic",L"Neon Circuit",L"Frozen Lake",L"Black Hole",L"Portal",L"Pinball",L"Storm",L"Volcano",L"Space Station",L"Dynamic Arena"};
constexpr const wchar_t* details[]={L"Mặt bàn chuẩn, phản xạ đều",L"Dải đèn tăng tốc ở hai biên",L"Mặt băng ít ma sát",L"Lực hút bẻ cong đường đĩa",L"Hai cổng dịch chuyển nối nhau",L"Bốn đệm nảy giữa sân",L"Gió chéo đổi chiều",L"Vùng nhiệt đẩy đĩa vọt đi",L"Hai vệ tinh di chuyển",L"Biên sân co giãn theo nhịp"};
constexpr const wchar_t* rules[]={L"Classic",L"Arcade",L"Chaos",L"Multi Puck",L"One Shot",L"Survival"};
constexpr const wchar_t* ruleInfo[]={L"Thuần vật lý, tắt kỹ năng",L"Đánh trả để tích lực dùng Q / E",L"Biến cố mới sau mỗi 15 giây",L"Ba đĩa thật trên sân",L"Ai thắng 3 pha trước sẽ thắng",L"Mỗi bên có 5 mạng"};
constexpr const wchar_t* bots[]={L"Rookie",L"Guardian",L"Striker",L"Trickster",L"Phantom",L"Nightmare"};
constexpr const wchar_t* plays[]={L"Phản ứng chậm, dễ tập đánh",L"Giữ góc và bảo vệ cầu môn",L"Áp sát và ép sân",L"Đánh chéo, bật tường",L"Đổi hướng và giả động tác",L"Đón trước đường đĩa"};
constexpr int Magnet=2,CurveShot=3,Illusion=4,Frost=5;
constexpr int Dash=6,Overdrive=7,IceLock=8,Flash=9,skillCount=10,iceSteps=720,dashSteps=60;
constexpr int previewSteps=72,holdSteps=240;
constexpr float bendDistance=340,shortPreview=145;
constexpr float catchRange=145,turnLimit=55*pi/180;
constexpr int furySteps=960,blinkSteps=24;
constexpr float rageSpeed=2400;
constexpr float dashFactor=1.75f;
constexpr float flashBoost=1.2f;
constexpr const wchar_t* names[]={L"Power Shot",L"Shield",L"Magnet",L"Curve Shot",L"Illusion",L"Frost",L"Dash",L"Overdrive",L"Ice Lock",L"Flash"};
constexpr const wchar_t* effect[]={L"Tăng lực cú kế tiếp",L"Chắn cầu môn 2 giây",L"Bắt đĩa, bấm lại để phóng",L"Tích 4 giây, đánh để sút cong",L"Hai đĩa ảo bay độc lập",L"Giảm ngay 75% tốc đĩa tới",L"Tăng tốc đĩa trong 0,25 giây",L"Cuồng nộ 4 giây, cứu một pha phản lưới",L"Đóng băng 3 giây, tích lực từng cú đánh",L"Chặn hoặc đánh bồi trên nửa sân nhà"};
constexpr const wchar_t* events[]={L"Đĩa khổng lồ",L"Mở rộng cầu môn",L"Thêm hai đĩa",L"Tắt đèn",L"Tường lò xo",L"Tăng tốc liên hoàn",L"Gôn di động"};
constexpr int cost[]={45,60,45,35,50,45,30,65,50,45};
constexpr float life[]={6,2,1,4,3,2,.25f,4,3,.32f};
struct V{
    float x=0,y=0;
    V operator+(V b)const{return {x+b.x,y+b.y};}
    V operator-(V b)const{return {x-b.x,y-b.y};}
    V operator*(float s)const{return {x*s,y*s};}
    float dot(V b)const{return x*b.x+y*b.y;}
    float len()const{return std::sqrt(dot(*this));}
    V unit()const{float l=len();return l<.01f?V{1,0}:*this*(1/l);}
    V cap(float v)const{return len()>v?unit()*v:*this;}
};
struct Gear{int skill[2]={0,1},skin=0,trail=0,burst=0;};
inline V rotate(V v,float angle){
    float c=std::cos(angle),s=std::sin(angle);
    return {v.x*c-v.y*s,v.x*s+v.y*c};
}
struct Config{
    int mode=1,first=0,round=0,goals=1,bot=0,tempo=0;
    int map()const{return (first+round/3)%10;}
    int next()const{return (map()+1)%10;}
    int limit()const{return mode==4?3:mode==5?5:goalOptions[goals];}
    bool powers()const{return mode!=0 && mode!=4;}
};
struct Player{
    V p,v;
    float charge=50,fx[skillCount]{},peak=0;
    int score=0,saves=0,hits=0,used=0;
    int fury=0,guard=0,blink=0,pass=-1,landing=0;
    int ignoreMask()const{return landing | (pass<0?0:1<<pass);}
    float brokeAt=-2;
    V flashFrom{},flashTo{};
};
struct Disc{
    V p,v;
    float spin=0,warp=0;
    int owner=-1;
    float momentum=0,lastHit=-1,lastBank=-1;
    V stored{};
    int ice=0,dash=0,iceStriker=-1;
    int holder=-1,slow=-1,preview=0;
    float turn=0,arcLeft=0;
    void clearCurve(){preview=0;turn=arcLeft=0;}
    V travel()const{
        if(ice || holder>=0)return {};
        if(preview)return v*.06f;
        return v*((dash?dashFactor:1.f)*(slow>=0?.25f:1.f));
    }
};
enum Phase{Serve,Live,Goal,Replay,Over};
struct Frame{
    Player side[2];Disc puck[3];
    // Đĩa ảo tách khỏi danh sách vật lý, không thể ghi bàn hay cản đĩa thật.
    Disc ghost[4];
    int source[2]={-1,-1};
    const Disc* visible(int k)const{
        if(k<3)return k<count?&puck[k]:nullptr;
        return ghost[k-3].owner>=0?&ghost[k-3]:nullptr;
    }
    int held(int i)const{
        for(int j=0;j<count;++j)if(puck[j].holder==i)return j;
        return -1;
    }
    int windingShot(int i)const{
        for(int j=0;j<count;++j)if(puck[j].preview && puck[j].owner==i)return j;
        return -1;
    }
    int count=1,rally=0,record=0,event=-1,next=0,serial=0,noise=0;
    float time=0,until=15,remain=0,force=0;
    V impact;
    float radius()const{return event==0?31:19;}
    float ceiling(const Disc& d)const{
        return d.owner>=0 && d.owner<2 && side[d.owner].fury?rageSpeed:maxSpeed;
    }
    float gap()const{return event==1?121:81;}
    float gate()const{return M+(event==6?std::sin(time*2.35f)*86:0);}
    float edge(int map)const{return map==9?27*(1-std::cos(time*1.2f)):0;}
    V wind()const{return {std::sin(time*1.05f)*290,std::cos(time*.84f)*425};}
    V point(int map,int i)const{
        if(map==4)return i?V{655,382}:V{345,128};
        if(map==5)return {i%2?625.f:375.f,i<2?120.f:390.f};
        if(map==7)return {float(205+((int(time/4)*173+i*317)%590)),i?365.f:145.f};
        return {i?617.f:383.f,M+std::sin(2*time+i*pi)*149};
    }
    void sound(int id,V where,float strength=1){++serial;noise=id;impact=where;force=strength;}
};
// round là số ván đã xong lúc bắt đầu trận. Giữ sân cũ đến hết cảnh ghi bàn và phát lại.
inline Config tableAt(Config start,const Frame& f,int phase){
    int played=f.side[0].score+f.side[1].score;
    if(played>0 && (phase==Goal || phase==Replay || phase==Over))--played;
    start.round+=played;
    return start;
}
// Chỉ dùng diễn biến đã xảy ra trong trận Single hiện tại.
struct Adaptation{
    bool enabled=false;
    float form=0,lastReturn=-1;
    void observe(float sample,float weight){
        if(enabled)form=clamp(form+(sample-form)*weight,-1.f,1.f);
    }
    void returned(float time,float incoming,float outgoing,bool save,int rally){
        // Gom các đĩa được đỡ cùng lúc thành một lần đánh giá.
        if(!enabled || time-lastReturn<.23f)return;
        lastReturn=time;
        float fast=clamp((incoming-480)/620,0.f,1.f);
        float attack=clamp((outgoing-650)/850,0.f,1.f);
        observe(.06f+.52f*fast+.16f*attack+(save?.12f:0)+(rally>=5?.14f:0),.19f);
    }
    float level()const{return .5f+.5f*form;}
};
struct Match{
    Adaptation adapt;
    Config cfg; Gear gear[2]; Frame f;
    int phase=Serve,scorer=-1;
    float timer=0,aiWait=0,vertical[3]{};
    V previous[2];
    bool replay=false;
    V aim[2];
    struct Release{int rail=0;float time=0;};
    Release release[2];
    int pinch[3]{};
    bool pressing[3][2]{};
    float aiSkill=0;
    int holdLeft[2]{},botFollow=-1;
    float followUntil=0;
    bool solo=true;
    std::mt19937 rng{91};
    std::deque<Frame> tape;
    int tick=0;
    Config table()const{return tableAt(cfg,f,phase);}
    int randN(int n){return int(rng()%n);}
    void serve(){
        botFollow=-1;
        for(auto& g:f.ghost)g={};
        for(int i:{0,1}){f.source[i]=-1;holdLeft[i]=0;}
        phase=Serve;timer=1.55f;aiWait=0;tape.clear();f.rally=0;
        for(auto& n:vertical)n=0;
        aiSkill=adapt.enabled?1.35f-.65f*adapt.level():2.8f;
        for(auto& n:pinch)n=0;
        for(auto& pair:pressing)pair[0]=pair[1]=false;
        for(auto& r:release)r={};
        f.count=cfg.mode==3 || f.event==2?3:1;
        for(int i:{0,1}){
            auto& s=f.side[i];s.v={};aim[i]=s.p={i?878.f:122.f,M};
            for(auto& x:s.fx)x=0;
            s.fury=s.guard=s.blink=s.landing=0;s.pass=-1;s.brokeAt=-2;
        }
        for(int i=0;i<3;++i)f.puck[i]={{500,M+(i==0?0:i==1?-98:98.f)},{0,0}};
    }
    void begin(Config c,Gear a,Gear b,bool single,bool scaleBot=false){
        adapt={single && scaleBot};
        if(adapt.enabled){
            // Mỗi cặp tốn tối đa 100 năng lượng, cả hai kỹ năng đều đi qua cast().
            constexpr int pairs[][2]={{2,5},{3,6},{0,3},{5,0},{6,4},{7,3}};
            for(int j:{0,1})b.skill[j]=pairs[c.bot][j];
        }
        cfg=c;solo=single;gear[0]=a;gear[1]=b;scorer=-1;
        f={};f.next=randN(7);tick=0;serve();
    }
    // Xét tâm đĩa, tính cả vạch giữa cho hai bên. Ưu tiên cứu gôn trước khi đánh bồi.
    static int intercept(const Frame& scene,int side,int map,V& pad){
        if(scene.held(side)>=0)return -1;
        float sign=side?-1.f:1.f,best=1e8f;
        float reach=R+scene.radius(),edge=scene.edge(map);
        int chosen=-1;
        for(int j=0;j<scene.count;++j){
            auto& d=scene.puck[j];
            if(d.ice || d.preview || d.holder>=0 || d.v.len()<1)continue;
            float towards=-sign*d.travel().x,dist=side?W-d.p.x:d.p.x;
            bool defend=towards>0;
            if(dist>W*.5f)continue;
            float rank=defend?std::min(9.f,dist/towards):10.f+(W-dist)/W;
            if(rank>=best)continue;
            V p=bound(d.p,side,edge);
            float dy=p.y-d.p.y;
            p.x=d.p.x-sign*std::sqrt(std::max(0.f,reach*reach-dy*dy));
            if(p.x<R || p.x>W-R || (p.x-W*.5f)*sign>-R || (scene.side[1-side].p-p).len()<2*R)continue;
            bool clear=true;
            for(int k=0;k<scene.count;++k)if(j!=k && (scene.puck[k].p-p).len()<reach)clear=false;
            if(clear){pad=p;chosen=j;best=rank;}
        }
        return chosen;
    }
    void startCurve(int i,Disc& d){
        auto& charge=f.side[i].fx[CurveShot];
        float sign=i?-1.f:1.f;
        if(charge<=0 || sign*d.v.x<=0)return;
        // Đánh ở nửa trên thì cong xuống và ngược lại. Chặn góc quay về sân nhà.
        float angle=std::atan2(d.v.y,sign*d.v.x);
        float bend=(d.p.y<M?1.f:-1.f)*turnLimit*charge/life[CurveShot];
        d.turn=sign*(clamp(angle+bend,-pi*.5f,pi*.5f)-angle)/bendDistance;
        d.arcLeft=bendDistance;d.preview=previewSteps;d.spin=0;charge=0;
        if(d.dash)for(auto& player:f.side)
            if(player.fx[Dash]>0)player.fx[Dash]+=previewSteps*dt;
    }
    void counter(int i,int j,V pad){
        auto& s=f.side[i];auto& d=f.puck[j];
        s.flashFrom=s.p;s.flashTo=pad;s.blink=blinkSteps;s.pass=j;
        previous[i]=s.p=pad;s.v={};release[i]={};
        for(auto& pair:pressing)pair[i]=false;
        // Trả đĩa về phía đối phương, không lấy quãng dịch chuyển làm vận tốc vợt.
        float sign=i?-1.f:1.f,speed=std::max(520.f,d.v.len());
        V dir=V{sign,.4f*d.v.y/speed}.unit();
        bool attack=d.v.x*sign>=0;
        if(attack){
            // Rê lên/xuống để chọn điểm trong miệng gôn, không cần đưa chuột sang sân địch.
            float y=f.gate()+clamp((aim[i].y-M)/190.f,-1.f,1.f)*f.gap()*.68f;
            dir=(V{i?0.f:W,y}-d.p).unit();
            speed*=flashBoost;
        }
        bool save=!attack && (i?pad.x>785:pad.x<215);
        if(d.owner!=i){
            ++s.hits;++f.rally;f.record=std::max(f.rally,f.record);
            if(save)++s.saves;
        }
        d.owner=i;d.spin=0;d.clearCurve();d.slow=-1;
        if(cfg.tempo){speed=std::max(speed,d.momentum)+115;d.lastHit=f.time;}
        d.v=dir*speed;
        boostHit(i,d);
        startCurve(i,d);
        if(cfg.tempo)d.momentum=d.v.len();
        s.peak=std::max(s.peak,d.v.len());
    }
    void boostHit(int i,Disc& d){
        auto& s=f.side[i];
        if(s.fx[0]>0){s.fx[0]=0;d.v=d.v*1.8f;}
        if(f.event==5)d.v=d.v*1.05f;
        if(s.fury)d.v=d.v*1.35f;
        d.v=d.v.cap(s.fury?rageSpeed:maxSpeed);
    }
    static int targetDisc(const Frame& scene,int i,int skill){
        float best=1e9f,sign=i?-1.f:1.f;
        int pick=-1;
        for(int j=0;j<scene.count;++j){
            auto& d=scene.puck[j];
            if(d.ice || d.preview || d.holder>=0 || d.v.len()<1)continue;
            float distance=(d.p-scene.side[i].p).len();
            if(skill==Magnet){
                if(distance>catchRange || (d.p.x-W/2)*sign>0)continue;
            }else if(skill==Frost){
                if(sign*d.v.x>=0 || d.slow>=0)continue;
            }else if(d.owner!=i || sign*d.v.x<=0)continue;
            if(distance<best){best=distance;pick=j;}
        }
        return pick;
    }
    static V magnetDir(int i,float y){
        return V{i?-1.f:1.f,clamp((y-M)/210.f,-1.f,1.f)*.8f}.unit();
    }
    static V socketPos(const Frame& scene,int i){
        return scene.side[i].p+V{(i?-1.f:1.f)*(R+scene.radius()+1),0};
    }
    static V carrying(V pad,int i,float radius){
        float x=W/2-R-2*radius-2;
        pad.x=i?std::max(pad.x,W-x):std::min(pad.x,x);
        return pad;
    }
    void launch(int i,int j){
        auto& s=f.side[i];auto& d=f.puck[j];
        holdLeft[i]=0;s.fx[Magnet]=0;
        d.holder=-1;d.v=magnetDir(i,s.p.y)*d.stored.len();d.stored={};
        d.lastHit=f.time;boostHit(i,d);
        startCurve(i,d);
        if(cfg.tempo)d.momentum=d.v.len();
        s.peak=std::max(s.peak,d.v.len());
        pressing[j][i]=true;
        f.sound(2,d.p);
    }
    void split(int i,int j){
        auto& d=f.puck[j];
        f.source[i]=j;
        for(int k:{0,1}){
            auto& g=f.ghost[2*i+k];
            g=d;
            g.clearCurve();
            g.v=rotate(d.v,(k?1:-1)*(15+randN(20))*pi/180);
        }
    }
    bool cast(int i,int slot){
        if(phase!=Live || !cfg.powers() || slot<0 || slot>1)return false;
        auto& s=f.side[i];int n=gear[i].skill[slot];
        if(n==Magnet && f.held(i)>=0){launch(i,f.held(i));return true;}
        if(n<0 || n>=skillCount || s.charge<cost[n] || s.fx[n]>0)return false;
        V origin=s.p;
        float duration=life[n];
        if(n==CurveShot){
            if(f.windingShot(i)>=0)return false;
            // Giá trị dương đánh dấu đã bật. Riêng Curve Shot đếm lên và giữ ở mức đầy.
            duration=.000001f;
        }else if(n>=Magnet && n<=Frost){
            int j=targetDisc(f,i,n);
            if(j<0)return false;
            auto& d=f.puck[j];origin=d.p;
            if(n==Magnet){
                if(s.blink)return false;
                s.p=carrying(s.p,i,f.radius());
                d.p=socketPos(f,i);d.stored=d.v;d.v={};
                d.holder=i;d.owner=i;d.slow=-1;d.clearCurve();d.spin=0;
                holdLeft[i]=holdSteps;
                pressing[j][0]=pressing[j][1]=false;
                pinch[j]=0;
            }else if(n==Illusion)split(i,j);
            else{
                for(int k=0;k<f.count;++k){
                    auto& p=f.puck[k];
                    if(!p.ice && p.holder<0 && p.slow<0 && (i?p.v.x:-p.v.x)>0)p.slow=i;
                }
                for(auto& p:f.ghost)if(p.owner>=0 && p.slow<0 && (i?p.v.x:-p.v.x)>0)p.slow=i;
            }
        }
        if(n==Overdrive){s.fury=furySteps;s.guard=1;s.brokeAt=-2;}
        if(n==Flash){
            V pad;
            int j=intercept(f,i,table().map(),pad);
            if(j<0)return false;
            counter(i,j,pad);origin=pad;
        }
        if(n==IceLock || n==Dash){
            int j=0;
            for(int k=1;k<f.count;++k)
                if((f.puck[k].p-s.p).len()<(f.puck[j].p-s.p).len())j=k;
            if(n==Dash && f.windingShot(i)>=0)j=f.windingShot(i);
            auto& d=f.puck[j];origin=d.p;
            if(n==IceLock){
                if(d.ice || d.holder>=0 || d.preview)return false;
                d.clearCurve();d.slow=-1;
                d.stored=d.v;d.v={};d.spin=0;d.ice=iceSteps;d.iceStriker=-1;
                if(d.dash)for(auto& player:f.side)
                    if(player.fx[Dash]>0)player.fx[Dash]+=iceSteps*dt;
            }else{
                if(d.dash)return false;
                d.dash=dashSteps;
                for(int side:{0,1})if(f.source[side]==j)
                    for(int k:{0,1})f.ghost[2*side+k].dash=dashSteps;
                duration+=(d.ice+d.preview)*dt;
            }
        }
        s.charge-=cost[n];s.fx[n]=duration;++s.used;
        f.sound(3,origin);return true;
    }
    void adaptiveSkill(const Disc& d){
        if(!cfg.powers() || aiSkill>0)return;
        const Player& bot=f.side[1];
        float dx=bot.p.x-d.p.x;
        if(d.v.x<100 || dx<0 || dx>110+d.v.x*.26f)return;
        int q=gear[1].skill[0],e=gear[1].skill[1];
        if(bot.fx[q]>0 || bot.fx[e]>0)return;
        float level=adapt.level();
        aiSkill=.7f;
        // Tích đủ lực cho cả cặp. Đôi khi dùng lẻ để cứu một cú sút sớm.
        if(bot.charge>=cost[q]+cost[e] && randN(100)<8+76*level){
            // Hãm trước rồi mới bắt, vì Frost không tác động lên đĩa đang giữ.
            int first=q==Magnet && e==Frost?1:0;
            for(int slot:{first,1-first}){
                int skill=gear[1].skill[slot];
                if(skill==Dash && gear[1].skill[1-slot]==CurveShot){
                    botFollow=slot;followUntil=f.time+.75f;
                    continue;
                }
                if(!cast(1,slot) && (skill==Illusion || skill==Magnet)){
                    botFollow=slot;followUntil=f.time+.75f;
                }
            }
            aiSkill=5.5f-2.5f*level;
        }else if(randN(100)<12+14*level && cast(1,randN(2))){
            aiSkill=4.5f-1.6f*level;
        }
    }
    void followShot(){
        if(botFollow<0)return;
        if(f.time<=followUntil && gear[1].skill[botFollow]==Dash && f.windingShot(1)<0)return;
        if(f.time>followUntil || cast(1,botFollow))botFollow=-1;
    }
    void ai(){
        auto& s=f.side[1];int b=cfg.bot;
        if(phase!=Live)return;
        aiSkill-=dt;
        followShot();
        if((aiWait-=dt)>0)return;
        constexpr float delay[]={.38f,.26f,.245f,.205f,.19f,.18f};
        constexpr int err[]={111,74,88,67,74,78};
        aiWait=delay[b];Disc d=f.puck[0];float threat=-1e6f;
        for(int j=0;j<f.count;++j){
            auto& k=f.puck[j];float v=k.p.x+k.v.x*.21f;
            if(v>threat){threat=v;d=k;}
        }
        if(f.source[0]>=0 && (f.ghost[0].owner>=0 || f.ghost[1].owner>=0)){
            // Chỉ đổi mục tiêu ở nhịp quan sát của bot. Bot giỏi vẫn có thể bị lừa.
            int chance=clamp(67-b*8-int(12*adapt.form),14,78);
            if(randN(100)<chance){
                int pick=randN(2);
                d=f.ghost[f.ghost[pick].owner>=0?pick:1-pick];
            }
        }
        if(d.preview)d.v=d.travel();
        else if(d.slow>=0)d.v=d.v*.25f;
        float fast=clamp((d.v.x-540)/620,0.f,1.f);
        float form=adapt.form;
        aiWait*=1-form*(.25f+.18f*fast);
        V p=d.p;
        float x=b==1?902:b==2?660:b==5?875:855;
        float y=M+(p.y-M)*.42f;
        if(b==4)y+=55*std::sin(f.time*7);
        if(p.x>464 || d.v.x>50){
            if(b!=1 && (d.v.x<85 || p.x>660))x=std::max(550.f,p.x-44);
            if(p.x>s.p.x+22)x=922;
            constexpr float foresight[]={0,.135f,.055f,.10f,.16f,.21f};
            float horizon=std::max(0.f,foresight[b]+form*(.075f+.085f*fast));
            float t=clamp((x-p.x)/std::max(d.v.x,95.f),0.f,horizon);
            y=p.y+d.v.y*t;
            float lo=f.radius()+f.edge(table().map());
            for(int i=0;i<5 && (y<lo || y>H-lo);++i)y=y<lo?2*lo-y:2*(H-lo)-y;
            if(b==3)y+=p.y>M?28:-28;
            if(b==5 && p.x>680)y+=(p.y-M)*.1f;
        }
        // Vẫn có sai số khi bắt đĩa nhanh, kể cả khi đang ở mức thích nghi cao nhất.
        int error=int(err[b]*(1-form*(.18f+.1f*fast)));
        if(adapt.enabled)error=std::max(error,72);
        aim[1]={x,y+randN(error*2+1)-error};
        // Khi đĩa đã lọt ra sau, tránh ép sát góc rồi đánh liên tục vào tường.
        if(p.x>908 && (p.y<96 || p.y>H-96)){
            aim[1]={794,M+(p.y-M)*.43f};
            return;
        }
        if(f.held(1)>=0){
            aim[1]={710,f.side[0].p.y>M?150.f:360.f};
            if(holdLeft[1]<120)launch(1,f.held(1));
        }else if(adapt.enabled)adaptiveSkill(d);
        else if(b && aiSkill<=0 && randN(100)<3+b && cast(1,randN(2)))aiSkill=6.5f-.55f*b;
    }
    static V bound(V v,int i,float edge){
        return {clamp(v.x,i?500+R:R,i?W-R:500-R),clamp(v.y,R+edge,H-R-edge)};
    }
    void move(int i,int remaining){
        auto& s=f.side[i];float edge=f.edge(table().map());
        previous[i]=s.p;
        for(int k=0;k<skillCount;++k){
            float& x=s.fx[k];
            if(k==CurveShot && x>0)x=x+dt>=life[k]-dt*.5f?life[k]:x+dt;
            else x=std::max(0.f,x-dt);
        }
        V target=bound(aim[i],i,edge);
        if(f.held(i)>=0)target=carrying(target,i,f.radius());
        if(s.pass>=0){
            auto& d=f.puck[s.pass];
            float dir=i?-1.f:1.f;
            if(s.pass>=f.count || d.owner!=i || dir*d.v.x<=0 || dir*(d.p.x-W*.5f)>f.radius())s.pass=-1;
        }
        if(s.landing){
            s.landing&=(1<<f.count)-1;
            for(int j=0;j<f.count;++j)
                if((f.puck[j].p-s.p).len()>R+f.radius()+1)s.landing&=~(1<<j);
        }
        if(s.blink>0){
            // Về đúng vị trí chuột mới nhất mà không quét vợt qua đường về.
            if(--s.blink==0){
                s.p=target;
                // Khi trở về trùng đĩa khác, chờ tách hẳn trước khi tính va chạm với đĩa đó.
                for(int j=0;j<f.count;++j)
                    if((f.puck[j].p-target).len()<R+f.radius())s.landing|=1<<j;
            }else s.p=bound(s.p,i,edge);
            previous[i]=s.p;s.v={};return;
        }
        // Nhường đúng một hành lang thoát đĩa. Vẫn cho phép rê dọc theo thành.
        auto& block=release[i];
        if((block.time-=dt)>0){
            float space=R+2*f.radius()+10;
            if(block.rail==1)target.y=std::max(target.y,edge+space);
            if(block.rail==2)target.y=std::min(target.y,H-edge-space);
            if(block.rail==3)target.x=std::max(target.x,space);
            if(block.rail==4)target.x=std::min(target.x,W-space);
        }
        constexpr float pace[]={315,495,600,588,710,803};
        bool bot=solo && i==1;
        if(bot){
            float speed=pace[cfg.bot]*(1+.25f*adapt.form);
            s.v=((target-s.p)*(1/dt)).cap(speed*(s.fx[7]>0?1.45f:1));
            s.p=s.p+s.v*dt;
        }else{
            // Nội suy trong chính khung hình này. Tách lực truyền cho đĩa khỏi quãng rê.
            V delta=(target-s.p)*(1.f/remaining);
            float limit=s.fx[7]>0?1550*1.45f:1550.f;
            s.v=(delta*(1/dt)).cap(limit);
            s.p=remaining==1?target:s.p+delta;
        }
        s.p.y=clamp(s.p.y,R+edge,H-edge-R);
    }
    void point(int i){
        scorer=i;phase=Goal;timer=.72f;f.side[i].score++;
        adapt.observe(i==0?1.f:-1.f,i==0?.29f:.37f);
        f.side[1-i].charge=std::min(100.f,f.side[1-i].charge+23);
        f.sound(4,{i?0:W,f.gate()});
    }
    void after(){
        if(f.side[scorer].score>=cfg.limit())phase=Over;
        else serve();
    }
    void skip(){if(phase==Replay)after();}
    void setReplay(bool enabled){
        replay=enabled;
        if(!enabled){tape.clear();skip();}
    }
    Frame view()const{
        if(phase!=Replay || tape.empty())return f;
        Frame shown=tape[std::min(tape.size()-1,size_t(std::max(0.f,float(tape.size())-timer*48)))];
        // Chỉ tua lại diễn biến trên sân. Bảng điểm vẫn giữ bàn vừa ghi.
        for(int i:{0,1})shown.side[i].score=f.side[i].score;
        return shown;
    }
    void chaos(){
        f.until-=dt;
        if(f.event>=0 && (f.remain-=dt)<=0){
            for(int i:{0,1}){
                if(f.held(i)>0){holdLeft[i]=0;f.side[i].fx[Magnet]=0;}
                if(f.source[i]>0)clearGhosts(i);
            }
            f.event=-1;f.count=1;
        }
        if(f.until<=0){
            f.until+=15;f.event=f.next;f.remain=9;f.next=(f.event+1+randN(6))%7;
            if(f.event==2){
                f.count=3;f.puck[1]={{500,145},{336,166}};f.puck[2]={{500,365},{-336,-166}};
                for(int j:{1,2})pressing[j][0]=pressing[j][1]=false;
            }
            f.sound(3,{500,M});
        }
    }
    // Mỗi đĩa giữ riêng mức tốc đã tích. Chỉ tính một lần khi vợt tì sát hoặc đĩa chạm cả hai cạnh góc.
    void bank(Disc& d,float edge){
        if(!cfg.tempo || f.time-d.lastBank<.08f)return;
        d.lastBank=f.time;
        float x=std::min(d.p.x,W-d.p.x)-f.radius(),y=std::min(d.p.y,H-d.p.y)-edge;
        float corner=clamp(1-std::max(x,y)/112.f,0.f,1.f);
        d.momentum=std::min(f.ceiling(d),std::max(d.momentum,d.v.len())+50+115*corner);
        d.v=d.v.unit()*d.momentum;
    }
    // Tìm va chạm sớm nhất theo chuyển động tương đối, kể cả khi điểm cuối đã qua hẳn đĩa.
    struct Touch{int disc=-1;float time=1;V normal{};};
    Touch touch[2];
    static Touch firstTouch(const Frame& frame,V from,V to,float elapsed,int ignore=0){
        Touch hit;
        float radius=R+frame.radius();
        for(int j=0;j<frame.count;++j){
            if(ignore & (1<<j))continue;
            auto& d=frame.puck[j];
            if(d.holder>=0)continue;
            V rel=d.p-from,travel=to-from-d.travel()*elapsed;
            float a=travel.dot(travel),b=rel.dot(travel),c=rel.dot(rel)-radius*radius;
            if(a<1e-9f || b<=0)continue;
            float det=b*b-a*c;
            if(det<0)continue;
            float t=c<=0?0:c/(b+std::sqrt(det));
            if(t>hit.time)continue;
            hit={j,t,(rel-travel*t).unit()};
        }
        return hit;
    }
    void resolvePad(int i){
        auto& s=f.side[i];
        V from=previous[i],path=s.p-from;
        for(int j=0;j<f.count;++j){
            if(s.ignoreMask() & (1<<j))continue;
            auto& d=f.puck[j];
            V rel=d.p-from;
            float gap=rel.len()-R-f.radius();
            // Khi đang tì, cho vợt đi theo đĩa hoặc trượt ngang. Tách ra rồi mới đánh bồi.
            if(gap>5 || (!d.ice && d.owner!=i))pressing[j][i]=false;
            if(!pressing[j][i])continue;
            V n=rel.unit();
            float advance=std::max(0.f,gap+d.travel().dot(n)*dt-.15f);
            float push=path.dot(n);
            if(push>advance){
                // Đi thẳng theo hướng rê khi đang đẩy gần chính tâm. Chiếu lên tiếp tuyến
                // ở mọi bước sẽ khuếch đại sai số nhỏ thành cú trượt vòng qua đĩa.
                V lateral=path-n*push;
                path=lateral.dot(lateral)<.01f*push*push?path*(advance/push):lateral+n*advance;
            }
        }
        V to=bound(from+path,i,f.edge(table().map()));
        touch[i]=firstTouch(f,from,to,dt,s.ignoreMask());
        s.p=from+(to-from)*touch[i].time;
    }
    void contact(Disc& d,int index,int i,float r){
        if(d.preview && d.owner==i)return;
        if(f.side[i].ignoreMask() & (1<<index))return;
        Player& s=f.side[i];V delta=d.p-s.p;
        const float reach=r+R;
        bool hit=touch[i].disc==index;
        if(!hit && delta.dot(delta)>=reach*reach)return;
        V n=hit?touch[i].normal:delta.unit();
        V before=d.travel();
        float strike=(before-s.v).dot(n);
        if(d.ice){
            // Băng cố định tâm đĩa. Chỉ cú đánh mới thay đổi tổng véc-tơ, không cộng lực khi tì.
            if(delta.len()<reach)s.p=bound(d.p-n*reach,i,f.edge(table().map()));
            if(strike>=0 || pressing[index][i])return;
            pressing[index][i]=true;
            float force=clamp(-strike*.85f,200.f,1450.f);
            if(s.fx[0]>0){force*=1.8f;s.fx[0]=0;}
            d.stored=d.stored+n*force;
            d.iceStriker=d.owner=i;
            f.sound(2,d.p,clamp(force/1250,.25f,1.f));
            return;
        }
        // Không phát thêm âm thanh, tiêu kỹ năng hay cộng động năng khi chỉ đang tì.
        if(strike>=0 || (pressing[index][i] && d.v.dot(n)>=0)){
            if(delta.len()<reach)d.p=s.p+n*(reach+.15f);
            return;
        }
        pressing[index][i]=true;
        float incoming=d.v.len();
        bool frosted=d.slow>=0;
        d.slow=-1;d.clearCurve();
        V tangent{-n.y,n.x};
        d.spin=clamp(s.v.dot(tangent)*.0012f,-1.4f,1.4f);
        bool save=(i?d.v.x:-d.v.x)>190 && (i?s.p.x>785:s.p.x<215);
        // Phản xạ vận tốc thật rồi quy về vận tốc nền để Dash không nhân lực lần nữa.
        float boost=d.dash?dashFactor:1.f;
        d.v=(before-n*(1.93f*strike)+tangent*(s.v.dot(tangent)*.14f))*(1/boost);
        if(solo && i==1){
            // Giới hạn riêng lực trả bóng của máy, giữ nguyên vật lý đánh của người chơi.
            constexpr float power[]={435,615,795,756,885,980};
            d.v=(d.v*.77f).cap(power[cfg.bot]*(1+.13f*adapt.form));
            d.spin*=.58f;
        }
        if(d.v.len()<1)d.v=n;
        if(frosted && !cfg.tempo)d.v=d.v.unit()*std::max(incoming,d.v.len());
        if(cfg.tempo){
            float swing=clamp(s.v.dot(n)/1550,0.f,1.f);
            float start=std::max({serveSpeed,d.momentum,incoming});
            d.momentum=std::min(s.fury?rageSpeed:maxSpeed,start+115+90*swing);
            d.lastHit=f.time;
            d.v=d.v.unit()*d.momentum;
        }
        boostHit(i,d);
        if(d.v.len()<280)d.v=n*280;
        startCurve(i,d);
        if(d.owner!=i){
            d.owner=i;++s.hits;++f.rally;
            if(i==0)adapt.returned(f.time,incoming,d.v.len(),save,f.rally);
            if(save)++s.saves;
            f.record=std::max(f.record,f.rally);
            s.charge=std::min(100.f,s.charge+13+(save?13:0)+(f.rally>4?5:0));
        }
        // Chỉ đi phần thời gian còn lại với vận tốc mới, không dịch đĩa đến cuối cú rê.
        if(hit)d.p=d.p+(d.travel()-before)*(dt*(1-touch[i].time));
        if((d.p-s.p).len()<reach)d.p=s.p+n*(reach+.001f);
        s.peak=std::max(s.peak,d.v.len());
        f.sound(2,d.p,clamp(d.v.len()/1250,.25f,1.f));
    }
    void freePuck(Disc& d,int index,float r,float edge){
        // Sau khi ép đĩa vào trong sân, kiểm tra xem tường có đẩy nó xuyên ngược vào vợt.
        int side=d.p.x>500;
        auto& s=f.side[side];
        if(s.ignoreMask() & (1<<index))return;
        bool horizontal=d.p.y<=edge+.2f || d.p.y>=H-edge-.2f;
        bool vertical=d.p.x<=r+.2f || d.p.x>=W-r-.2f;
        if(!(horizontal || vertical) || (d.p-s.p).len()>=r+R-.1f){
            pinch[index]=0;
            return;
        }
        if(++pinch[index]<3)return;
        pinch[index]=0;
        int rail=horizontal?(d.p.y<M?1:2):(side?4:3);
        release[side]={rail,.24f};
        float space=R+2*r+10,wall=edge-r;
        if(rail==1)s.p.y=wall+space;
        if(rail==2)s.p.y=H-wall-space;
        if(rail==3)s.p.x=space;
        if(rail==4)s.p.x=W-space;
        // Cho đĩa trượt khỏi điểm kẹp theo thành, không đổi điểm hay đưa về giữa sân.
        float dx=side?-1.f:1.f,dy=d.p.y>M?-1.f:1.f;
        d.v=horizontal?V{dx*425,dy*26}:V{dx*26,dy*425};
        d.spin=0;s.v={};
    }
    void accelerate(Disc& d){
        if(d.preview)return;
        int map=table().map();
        d.warp=std::max(0.f,d.warp-dt);
        if(d.slow>=0 && (f.side[d.slow].fx[Frost]<=0 || (d.slow?d.v.x:-d.v.x)<=0))d.slow=-1;
        // Tính góc theo quãng đường để Dash không làm thay đổi độ cong.
        if(d.arcLeft>0){
            float step=std::min(d.arcLeft,d.travel().len()*dt);
            d.v=rotate(d.v,d.turn*step);
            d.arcLeft-=step;
        }
        if(map==3){
            V v=V{500,M}-d.p;
            d.v=d.v+v.unit()*(dt*2350/(1+v.dot(v)*.000065f));
        }
        if(map==6)d.v=d.v+f.wind()*dt;
        d.v=d.v+V{-d.v.y,d.v.x}*(dt*d.spin);
        d.spin*=.995f;
        // Chỉ giảm tốc dịch chuyển, không bào mòn vận tốc gốc trong lúc hãm.
        d.v=d.v.cap(f.ceiling(d))*(d.slow>=0?1.f:map==2?.99995f:.99953f);
    }
    void clearGhosts(int i){
        f.ghost[2*i]={};f.ghost[2*i+1]={};f.source[i]=-1;
        f.side[i].fx[Illusion]=0;
    }
    void illusions(){
        for(int side:{0,1}){
            if(f.source[side]<0)continue;
            if(f.side[side].fx[Illusion]<=0){clearGhosts(side);continue;}
            for(int k:{0,1}){
                auto& g=f.ghost[2*side+k];
                if(g.owner<0)continue;
                accelerate(g);
                bool hit=false;
                for(int i:{0,1}){
                    // Quét chuyển động tương đối để vợt lướt nhanh vẫn phá được bóng ảo.
                    V start=g.p-previous[i],delta=g.travel()*dt-(f.side[i].p-previous[i]);
                    float u=clamp(-start.dot(delta)/std::max(.0001f,delta.dot(delta)),0.f,1.f);
                    if((start+delta*u).len()<=R+f.radius() && (i!=side || u>0))hit=true;
                }
                if(hit){g={};continue;}
                play(g,-1);
                if(g.dash)--g.dash;
            }
            if(f.ghost[2*side].owner<0 && f.ghost[2*side+1].owner<0)clearGhosts(side);
        }
    }
    void play(Disc& d,int index){
        if(d.holder>=0)return;
        bool real=index>=0;
        int map=table().map();float r=f.radius(),edge=f.edge(map)+r;
        d.p=d.p+d.travel()*dt;
        if(real)for(int i:{0,1})contact(d,index,i,r);
        if(d.ice)return;
        if(map==4 || map==5 || map==7 || map==8){
            for(int k=0;k<(map==5?4:2);++k){
                V c=f.point(map,k),v=d.p-c;
                if(map==4){
                    if(v.len()<39 && d.warp<=0){
                        d.p=f.point(map,1-k)+d.v.unit()*47;d.warp=.48f;if(real)f.sound(3,d.p);
                    }
                }else if(map==7){
                    if(v.len()<72 && std::fmod(f.time,4.f)>1 && d.warp<=0){
                        d.v=d.v+v.unit()*655;d.warp=.45f;if(real)f.sound(3,c);
                    }
                }else if(v.len()<r+27){
                    V n=v.unit();d.p=c+n*(r+27);
                    if(d.v.dot(n)<0){d.v=d.v-n*(2.06f*d.v.dot(n));d.v=d.v+n*50;if(real)f.sound(1,d.p);}
                }
            }
        }
        if(d.p.y<edge || d.p.y>H-edge){
            bool top=d.p.y<edge;
            d.p.y=top?edge:H-edge;
            if((top?d.v.y:-d.v.y)<0){
                float factor=f.event==4?1.27f:map==1 && std::abs(d.p.x-500)<263?1.31f:.985f;
                d.v.y*=-1;d.v=d.v*factor;bank(d,edge);d.spin*=-.58f;d.turn=-d.turn;
                if(real)f.sound(1,d.p,.6f);
            }
        }
        if(d.p.x<r || d.p.x>W-r){
            int side=d.p.x>500;
            // Điểm cuối của dự báo là biên gôn, không tính bàn hay bật ngược.
            if(index==-2){d.p.x=side?W-r:r;return;}
            if(std::abs(d.p.y-f.gate())<f.gap()-r*.3f && f.side[side].fx[1]<=0){
                if(!real){d={};return;}
                auto& defender=f.side[side];
                if(d.owner!=side || !defender.fury || !defender.guard){point(1-side);return;}
                // Không đặt lại đĩa hoặc cộng lực nảy thành khi khiên cứu phản lưới.
                defender.guard=0;defender.brokeAt=f.time;
                d.p.x=side?W-r:r;d.v.x=std::abs(d.v.x)*(side?-1.f:1.f);
                d.spin=-d.spin;d.turn=-d.turn;f.sound(3,d.p);return;
            }
            d.p.x=side?W-r:r;
            if((side?d.v.x:-d.v.x)>0){
                d.v.x*=-1;d.spin*=-.6f;d.turn=-d.turn;if(real)f.sound(1,d.p,.6f);
                if(f.event==4)d.v=d.v*1.25f;
                bank(d,edge);
            }
        }
        if(real)freePuck(d,index,r,edge);
        if(d.v.len()>.01f && d.v.len()<124)d.v=d.v.unit()*124;
        d.v=d.v.cap(f.ceiling(d));
    }
    // Mô phỏng riêng trên bản sao sân. Không đoán trước thao tác của vợt hay đĩa khác.
    static std::vector<V> forecast(const Frame& scene,Config table,Disc d,int viewer){
        std::vector<V> path;
        if(!d.preview)return path;
        bool full=d.owner==viewer;
        Match sim;sim.f=scene;sim.cfg=table;sim.phase=Live;
        for(auto& s:sim.f.side)s.score=0;
        path.reserve(full?140:16);
        path.push_back(d.p);
        float distance=0;
        for(int step=0;step<240*10;++step){
            V from=d.p;
            sim.f.time+=dt;
            sim.accelerate(d);
            sim.play(d,-2);
            if(d.preview)--d.preview;
            else if(d.dash)--d.dash;
            auto delta=d.p-from;
            float length=delta.len();
            if(!full && distance+length>=shortPreview){
                if(length<80)path.push_back(from+delta.unit()*(shortPreview-distance));
                break;
            }
            distance+=length;
            bool end=d.p.x<=sim.f.radius() || d.p.x>=W-sim.f.radius();
            if(end || (d.p-path.back()).len()>=10)path.push_back(d.p);
            if(end || distance>=3200)break;
        }
        return path;
    }
    void step(int remaining=1){
        if(phase==Over)return;
        if(phase==Goal || phase==Replay){
            timer-=dt;
            if(timer<=0){
                if(phase==Goal && replay && !tape.empty()){phase=Replay;timer=tape.size()/48.f;}
                else after();
            }
            return;
        }
        if(solo)ai();
        for(int i:{0,1})move(i,remaining);
        if(phase==Serve){
            // Chặn vợt ở mép đĩa trong thời gian đếm ngược, chưa truyền lực khi chưa giao.
            for(int i:{0,1}){
                V from=previous[i],to=f.side[i].p;
                f.side[i].p=from+(to-from)*firstTouch(f,from,to,0).time;
            }
            if((timer-=dt)<=0){
                phase=Live;
                int dir=scorer<0?(randN(2)?1:-1):scorer? -1:1;
                for(int i=0;i<f.count;++i)f.puck[i].v={dir*(i==1?-serveSpeed:serveSpeed),float(randN(278)-139)};
            }
            return;
        }
        f.time+=dt;
        if(cfg.mode==2)chaos();
        bool previewing[3]{};
        for(int j=0;j<f.count;++j)previewing[j]=f.puck[j].preview>0;
        for(int i=0;i<f.count;++i)if(!f.puck[i].ice && f.puck[i].holder<0)accelerate(f.puck[i]);
        for(int i:{0,1})resolvePad(i);
        for(int i:{0,1})if(int j=f.held(i);j>=0){
            f.side[i].p=carrying(f.side[i].p,i,f.radius());
            f.puck[j].p=socketPos(f,i);
        }
        illusions();
        if(replay && (++tick%4)==0){tape.push_back(f);if(tape.size()>180)tape.pop_front();}
        for(int i=0;i<f.count;++i){
            play(f.puck[i],i);if(phase!=Live)return;
            for(int j=0;j<i;++j){
                auto& a=f.puck[i];auto& b=f.puck[j];
                V v=a.p-b.p;float overlap=2*f.radius()-v.len();
                if(overlap<=0)continue;
                bool fixedA=a.ice || a.holder>=0,fixedB=b.ice || b.holder>=0;
                if(fixedA || fixedB){
                    if(fixedA && fixedB)continue;
                    auto& moving=fixedA?b:a;
                    V out=v.unit()*(fixedA?-1.f:1.f);
                    moving.p=moving.p+out*overlap;
                    float speed=moving.v.dot(out);
                    if(speed<0)moving.v=moving.v-out*(2*speed);
                    continue;
                }
                V n=v.unit();a.p=a.p+n*(overlap*.5f);b.p=b.p-n*(overlap*.5f);
                float k=(a.v-b.v).dot(n);
                if(k<0){a.v=a.v-n*k;b.v=b.v+n*k;f.sound(1,a.p);}
            }
        }
        // Chỉ hỗ trợ khi gần như trượt dọc. Giữ hướng hiện tại, không bẻ lái ngẫu nhiên.
        for(int i=0;i<f.count;++i){
            auto& p=f.puck[i];
            if(p.preview){
                if(previewing[i])--p.preview;
                vertical[i]=0;
                continue;
            }
            if(p.holder>=0){
                int side=p.holder;
                vertical[i]=0;
                f.side[side].fx[Magnet]=(--holdLeft[side])*dt;
                if(!holdLeft[side])launch(side,i);
                continue;
            }
            if(p.ice){
                vertical[i]=0;
                if(--p.ice==0){
                    p.v=p.stored.cap(f.ceiling(p));p.stored={};
                    if(cfg.tempo)p.momentum=p.v.len();
                    // Chỉ tiêu Curve của người thực sự đánh trong băng, theo tổng lực khi tan.
                    if(p.iceStriker>=0)startCurve(p.iceStriker,p);
                    p.iceStriker=-1;
                    f.sound(3,p.p);
                }
                continue;
            }
            if(p.dash)--p.dash;
            if(p.v.len()>.01f && std::abs(p.v.x)<65)vertical[i]+=dt;
            else vertical[i]=0;
            if(vertical[i]>2.4f)p.v.x+=std::copysign(180*dt,p.v.x);
            p.v=p.v.cap(f.ceiling(p));
        }
        for(int side:{0,1})if(f.side[side].fx[Frost]>0){
            bool active=false;
            for(int j=0;j<7;++j)if(auto d=f.visible(j);d && d->slow==side)active=true;
            if(!active)f.side[side].fx[Frost]=0;
        }
        for(auto& s:f.side)if(s.fury){
            s.fx[Overdrive]=(--s.fury)*dt;
            if(!s.fury)s.guard=0;
        }
    }
};
}
