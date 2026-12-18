#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <limits>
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
constexpr const wchar_t* ruleInfo[]={L"Thuần vật lý, tắt kỹ năng",L"Đánh trả để tích lực dùng kỹ năng",L"Biến cố mới sau mỗi 15 giây",L"Ba đĩa thật trên sân",L"Ai thắng 3 pha trước sẽ thắng",L"Mỗi bên có 5 mạng"};
constexpr const wchar_t* bots[]={L"Rookie",L"Guardian",L"Striker",L"Trickster",L"Phantom",L"Nightmare",L"Reaper",L"Maestro"};
constexpr const wchar_t* plays[]={L"Phản ứng chậm, dễ tập đánh",L"Giữ góc và bảo vệ cầu môn",L"Áp sát và ép sân",L"Đánh chéo, bật tường",L"Đổi hướng và giả động tác",L"Đón trước đường đĩa",L"Ép sân, đánh bồi vào góc trống",L"Giữ nhịp và dụ đối thủ lệch gôn"};
constexpr int reaper=6,maestro=7,botCount=int(std::size(bots));
constexpr int PowerShot=0,Magnet=2,CurveShot=3,Illusion=4,Frost=5;
constexpr float powerFactor=1.8f;
constexpr int Dash=6,Overdrive=7,IceLock=8,Flash=9,ResetSpeed=10,Donate=11,Silence=12,Gravity=13,Gamble=14,Mine=15,AllIn=16,Expansion=17,skillCount=18,iceSteps=720,dashSteps=60;
constexpr int previewSteps=72,holdSteps=1200,powerSteps=240;
constexpr float frostCap=1000;
constexpr int frostDrain=5,frostRestSteps=480;
inline float launchFactor(float secondsLeft){return .8f+.8f*clamp(secondsLeft/5.f,0.f,1.f);}
constexpr float bendDistance=340,shortPreview=145;
constexpr float catchRange=145,turnLimit=55*pi/180;
constexpr int furySteps=960,blinkSteps=24;
constexpr float rageSpeed=2400;
constexpr float dashFactor=1.75f;
constexpr float flashBoost=1.2f;
constexpr const wchar_t* names[]={L"Power Shot",L"Shield",L"Magnet",L"Curve Shot",L"Illusion",L"Frost",L"Dash",L"Overdrive",L"Ice Lock",L"Flash",L"Reset",L"Donate",L"Silence",L"Gravity",L"Gamble",L"Mine",L"All In",L"Expansion"};
constexpr const wchar_t* effect[]={L"Lực x1,8 và vượt trần 1 giây",L"Chắn cầu môn 2 giây",L"Bật sẵn, hút 4 giây khi đĩa vào sân",L"Tích 4 giây, đánh để sút cong",L"Hai đĩa ảo bay độc lập",L"Tốn 5 nộ/giây, tối đa 10 giây",L"Tăng tốc đĩa trong 0,25 giây",L"Cuồng nộ 4 giây, cứu một pha phản lưới",L"Đóng băng 3 giây, tích lực từng cú đánh",L"Chặn hoặc đánh bồi trên nửa sân nhà",L"Về tốc giao bóng",L"Cướp nộ và trần nộ trong 2 ván",L"Khóa kỹ năng 1,5 giây",L"Hút đĩa trong 3 giây",L"Cược nộ",L"Tối đa 3 mìn, trần tốc ×2",L"Đốt nộ, lực ×2 đến ×3",L"Mở rộng sân 50%"};
constexpr const wchar_t* events[]={L"Đĩa khổng lồ",L"Mở rộng cầu môn",L"Thêm hai đĩa",L"Tắt đèn",L"Tường lò xo",L"Tăng tốc liên hoàn",L"Gôn di động"};
constexpr int cost[]={45,60,45,35,50,50,30,65,50,45,20,30,50,40,25,35,20,100};
constexpr float life[]={6,2,4,4,3,10,.25f,4,3,.32f,3,.3f,3,3,.3f,.2f,0,0};
inline float allInFactor(float n){return 2+clamp((n-20)/80,0.f,1.f);}
static_assert(std::size(names)==skillCount && std::size(cost)==skillCount && std::size(life)==skillCount);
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
enum Passive {Spammer,Parry,Gambler,Momentum,LastStand,BankMaster,Capacitor,Precision,
              Berserker,QuickDraw,Insurance,Echo,Payback,Oracle,Juggernaut,passiveCount};
constexpr float centerRadius=90,revengeSpeed=2000;
constexpr int parrySteps=72,parryHit=24,parryMiss=168;
constexpr int echoRestSteps=1440,echoLinkSteps=240;
struct Gear{int skill[2]={0,1},skin=0,trail=0,burst=0,passive=-1;};
// Cặp đầu là combo minh họa. Các cặp còn lại đổi theo trận, không ghi đè lượt cấm/chọn.
inline Gear botGear(int b,int variant){
    constexpr int pairs[][4][2]={
        {{Magnet,Frost},{1,Dash},{PowerShot,1},{IceLock,Dash}},
        {{1,Dash},{Magnet,1},{IceLock,1},{Magnet,Frost}},
        {{PowerShot,Dash},{Flash,PowerShot},{CurveShot,Dash},{Overdrive,Dash}},
        {{CurveShot,Dash},{Magnet,CurveShot},{CurveShot,PowerShot},{CurveShot,Illusion}},
        {{Illusion,Dash},{Flash,Illusion},{CurveShot,Illusion},{IceLock,Flash}},
        {{Overdrive,CurveShot},{PowerShot,CurveShot},{Magnet,PowerShot},{Overdrive,Dash}},
        {{Flash,Dash},{IceLock,Flash},{PowerShot,Dash},{CurveShot,Dash}},
        {{Magnet,CurveShot},{CurveShot,Illusion},{Frost,Overdrive},{Magnet,PowerShot}}
    };
    static_assert(std::size(pairs)==botCount && std::size(plays)==botCount);
    auto& pair=pairs[b][variant];
    return {{pair[0],pair[1]},1,2,1};
}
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
    int16_t fury=0;
    int8_t guard=0,blink=0,pass=-1,landing=0;
    int16_t magnetWaiting=0,frostCooldown=0;
    int16_t parry=0,echo=0,link=0;
    int8_t passive=-1,pay=0,layers=0,prior=-1;
    struct Trap{V p;int ticks=0;};
    Trap mines[3]{};
    V gravity{};
    float reserve=0,extra=0,stolen=0,bonus=0;
    int16_t silent=0;
    int8_t donations=0,drainRounds=0,wide=0,extensions=0;
    int8_t wager=0;
    int mineCount()const{int n=0;for(auto& m:mines)n+=m.ticks>0;return n;}
    void spend(float n){charge=std::max(0.f,charge-n);bonus=std::min(bonus,charge);}
    float capacity()const{return extra+(passive==Spammer?150:pay==1?200:100);}
    void gain(float amount){
        float total=charge+amount*(pay==1?2:1);
        if(passive==Capacitor && total>capacity())reserve=std::min(30.f,reserve+total-capacity());
        charge=std::min(capacity(),total);
    }
    // Trong 120 đơn vị sát gôn giữ nguyên kích thước. Tăng dần đến 110% ở mốc 215.
    float radiusAt(float x)const{
        return passive==Juggernaut?R*(1+.1f*clamp((std::min(x,W-x)+250*extensions-120)/95,0.f,1.f)):R;
    }
    float radius()const{return radiusAt(p.x);}
    bool enraged()const{return passive==Berserker && charge<25;}
    void advance(){
        if(parry>0){if(!--parry)parry=-parryMiss;}
        else if(parry<0)++parry;
        if(echo)--echo;
        if(link)--link;
    }
    int ignoreMask()const{return landing | (pass<0?0:1<<pass);}
    float brokeAt=-2;
    V flashFrom{},flashTo{};
};
struct Disc{
    V p,v;
    float spin=0,warp=0;
    int8_t owner=-1,banks=0,entry=0;
    float momentum=0,lastHit=-1,lastBank=-1;
    V stored{};
    int16_t ice=0;
    int8_t dash=0,preview=0;
    static_assert(iceSteps<=32767 && dashSteps<=127 && previewSteps<=127);
    // Gói LAN chứa cả bảy đĩa. Dùng một byte cho mỗi chỉ số phe.
    int8_t iceStriker=-1,holder=-1,slow=-1,frostBoost=-1;
    int16_t power=0,frostLimit=int16_t(maxSpeed);
    float launchLimit=0;
    float turn=0,arcLeft=0;
    bool unlimited=false,mineBoost=false;
    void clearCurve(){preview=0;turn=arcLeft=0;}
    V travel()const{
        if(ice || holder>=0)return {};
        V speed=v*(preview?.06f:dash?dashFactor:1.f);
        if(slow>=0)return speed.cap(frostCap);
        // Chỉ phần thưởng Frost bị chặn. Không cắt tốc riêng của Dash hoặc Power Shot.
        if(frostBoost<0 || speed.len()>=frostLimit)return speed;
        return (speed*1.1f).cap(float(frostLimit));
    }
};
enum Phase{Serve,Live,Goal,Replay,Over};
struct Frame{
    Player side[2];Disc puck[3];
    // Mở đều hai đầu để giữ tâm và phép đối xứng cho khách LAN.
    float margin()const{return 250.f*((side[0].wide>0)+(side[1].wide>0));}
    float leftX()const{return -margin();}
    float rightX()const{return W+margin();}
    float width()const{return W+2*margin();}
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
    int serveGuard=0;
    float time=0,until=15,remain=0,force=0;
    V impact;
#ifdef PUCK_RUSH_CONTACT_LAB
    bool growPuck=false; // Log Lab cũ dùng kích thước cố định.
#endif
    // Chỉ nhịp Động năng tích momentum. Từng đĩa có kích thước riêng, kể cả đĩa ảo.
    float growth(const Disc& d)const{
#ifdef PUCK_RUSH_CONTACT_LAB
        if(!growPuck)return 0;
#endif
        return clamp((d.momentum-700)/(maxSpeed-700),0.f,1.f);
    }
    float radius(const Disc& d)const{return (event==0?31.f:19.f)*(1+.10f*growth(d));}
    float visualRadius(const Disc& d)const{return (event==0?31.f:19.f)*(1+.20f*growth(d));}
    float radius()const{return radius(puck[0]);}
    float visualRadius()const{return visualRadius(puck[0]);}
    float baseCeiling(const Disc& d,int striker=-1)const{
        int i=striker<0?d.owner:striker;
        if(i<0 || i>1)return maxSpeed;
        return side[i].fury?rageSpeed:side[i].pay==1?revengeSpeed:maxSpeed;
    }
    float ceiling(const Disc& d,int striker=-1)const{
        if(d.unlimited || d.power>0)return std::numeric_limits<float>::max();
        if(d.mineBoost)return baseCeiling(d,striker)*2;
        return std::max(d.launchLimit,baseCeiling(d,striker));
    }
#ifdef PUCK_RUSH_CONTACT_LAB
    float gap()const{return 0;}
#else
    float gap()const{return event==1?121:81;}
#endif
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
    struct Release{int rail=0;float time=0;int disc=0;};
    Release release[2];
    int pinch[3]{};
    bool pressing[3][2]{};
    float aiSkill=0;
    int holdLeft[2]{},botFollow=0;
    float followUntil=0;
    bool solo=true;
    float guardBias=0;
    int lastHits=0;
    std::mt19937 rng{91};
    std::deque<Frame> tape;
    int tick=0;
    Config table()const{return tableAt(cfg,f,phase);}
    int randN(int n){return int(rng()%n);}
    void syncCapacity(){
        for(int i:{0,1}){
            auto& s=f.side[i];
            s.extra=s.stolen-f.side[1-i].stolen;
            s.charge=std::min(s.capacity(),s.charge);
            s.bonus=std::min(s.charge,s.bonus);
            if(s.fx[Frost]>0 && s.charge<=0)endFrost(s);
        }
    }
    void syncWidth(){for(auto& s:f.side)s.extensions=int(f.margin()/250);}
    void fitCourt(){
        syncWidth();
        for(int i:{0,1}){
            auto& p=f.side[i];
            p.p=padBound(f,p.p,i,f.edge(table().map()));
            aim[i]=padBound(f,aim[i],i,f.edge(table().map()));
            p.flashTo=padBound(f,p.flashTo,i,f.edge(table().map()));
            for(auto& m:p.mines)m.p.x=clamp(m.p.x,f.leftX()+20,f.rightX()-20);
            p.gravity.x=clamp(p.gravity.x,f.leftX(),f.rightX());
        }
        for(int j=0;j<7;++j){
            auto& d=j<3?f.puck[j]:f.ghost[j-3];
            if(!f.visible(j))continue;
            float r=f.radius(d);
            d.p.x=clamp(d.p.x,f.leftX()+r,f.rightX()-r);
            if(d.holder>=0)d.p=socketPos(f,d.holder,j);
        }
    }
    void serve(){
        for(auto& s:f.side){
            if(s.drainRounds && !--s.drainRounds){s.stolen=0;s.bonus=0;}
            s.silent=0;
            for(auto& m:s.mines)m={};
        }
        syncCapacity();
        for(auto& s:f.side)if(s.wide && --s.wide){
            if(s.charge>=10)s.spend(10);else s.wide=0;
        }
        syncWidth();botFollow=0;
        for(auto& g:f.ghost)g={};
        for(int i:{0,1}){f.source[i]=-1;holdLeft[i]=0;}
        phase=Serve;timer=1.55f;aiWait=0;tape.clear();f.rally=0;f.serveGuard=0;
        for(auto& n:vertical)n=0;
        aiSkill=2.6f-2.25f*adapt.level();
        for(auto& n:pinch)n=0;
        for(auto& pair:pressing)pair[0]=pair[1]=false;
        grace={};touch[0]=touch[1]={};
        for(auto& r:release)r={};
        f.count=cfg.mode==3 || f.event==2?3:1;
        for(int i:{0,1}){
            auto& s=f.side[i];s.v={};aim[i]=s.p={i?f.rightX()-122:f.leftX()+122,M};
            s.passive=cfg.powers()?gear[i].passive:-1;
            s.layers=0;s.reserve=0;s.parry=s.link=0;s.prior=-1;
            for(int k=0;k<skillCount;++k)if(k!=ResetSpeed && k!=Silence)s.fx[k]=0;
            s.fury=s.guard=s.blink=s.landing=s.magnetWaiting=0;s.pass=-1;s.brokeAt=-2;
        }
        for(int i=0;i<3;++i)f.puck[i]={{500,M+(i==0?0:i==1?-98:98.f)},{0,0}};
    }
    void begin(Config c,Gear a,Gear b,bool single,bool scaleBot=false,bool drafted=false,int difficulty=3){
        adapt={single && scaleBot,single?(clamp(difficulty,1,5)-3)*.5f:0.f};
        guardBias=0;lastHits=0;
        if(single && !drafted && b.passive<0 && scaleBot)b=botGear(c.bot,0);
        cfg=c;solo=single;gear[0]=a;gear[1]=b;scorer=-1;
        f={};f.next=randN(7);tick=0;serve();
    }
    // Xét tâm đĩa, tính cả vạch giữa cho hai bên. Ưu tiên cứu gôn trước khi đánh bồi.
    static int intercept(const Frame& scene,int side,int map,V& pad){
        if(scene.held(side)>=0)return -1;
        float sign=side?-1.f:1.f,best=1e8f;
        float edge=scene.edge(map);
        int chosen=-1;
        for(int j=0;j<scene.count;++j){
            auto& d=scene.puck[j];
            if(d.ice || d.preview || d.holder>=0 || d.v.len()<1)continue;
            float towards=-sign*d.travel().x,dist=side?scene.rightX()-d.p.x:d.p.x-scene.leftX();
            bool defend=towards>0;
            if(dist>scene.width()*.5f)continue;
            float rank=defend?std::min(9.f,dist/towards):10.f+(scene.width()-dist)/scene.width();
            if(rank>=best)continue;
            V p=padBound(scene,d.p,side,edge);
            for(int k=0;k<4;++k){
                float reach=scene.side[side].radiusAt(p.x)+scene.radius(d),dy=p.y-d.p.y;
                p.x=d.p.x-sign*std::sqrt(std::max(0.f,reach*reach-dy*dy));
            }
            float radius=scene.side[side].radiusAt(p.x);
            if(p.x<scene.leftX()+radius || p.x>scene.rightX()-radius || (p.x-W*.5f)*sign>-radius ||
               (scene.side[1-side].p-p).len()<radius+scene.side[1-side].radius())continue;
            bool clear=true;
            for(int k=0;k<scene.count;++k)if(j!=k && (scene.puck[k].p-p).len()<radius+scene.radius(scene.puck[k]))clear=false;
            if(clear){pad=p;chosen=j;best=rank;}
        }
        return chosen;
    }
    bool tryParry(int i){
        auto& s=f.side[i];
        if(phase!=Live || s.passive!=Parry || s.parry)return false;
        s.parry=parrySteps;return true;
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
        cutBoost(d);
        previous[i]=s.p=pad;s.v={};release[i]={};
        for(auto& pair:pressing)pair[i]=false;
        // Trả đĩa về phía đối phương, không lấy quãng dịch chuyển làm vận tốc vợt.
        float sign=i?-1.f:1.f,speed=std::max(520.f,d.v.len());
        V dir=V{sign,.4f*d.v.y/speed}.unit();
        bool attack=d.v.x*sign>=0;
        if(attack){
            // Rê lên/xuống để chọn điểm trong miệng gôn, không cần đưa chuột sang sân địch.
            float y=f.gate()+clamp((aim[i].y-M)/190.f,-1.f,1.f)*f.gap()*.68f;
            dir=(V{i?f.leftX():f.rightX(),y}-d.p).unit();
            speed*=flashBoost;
        }
        bool save=!attack && (i?pad.x>f.rightX()-215:pad.x<f.leftX()+215);
        if(d.owner!=i){
            ++s.hits;++f.rally;f.record=std::max(f.rally,f.record);
            if(save)++s.saves;
        }
        d.owner=i;d.banks=d.entry=0;d.spin=0;d.clearCurve();d.launchLimit=0;d.frostBoost=-1;
        if(cfg.tempo){speed=std::max(speed,d.momentum)+115;d.lastHit=f.time;}
        d.v=dir*speed;
        boostHit(i,d);
        startCurve(i,d);
        if(cfg.tempo)d.momentum=d.v.len();
        s.peak=std::max(s.peak,d.v.len());
    }
    // Cùng một lần kích hoạt cho cú vợt, Flash, Magnet hoặc cú đánh vào băng.
    void cutBoost(Disc& d)const{
        if(!d.unlimited && !d.mineBoost)return;
        if(d.unlimited){d.power=0;d.launchLimit=0;}
        d.unlimited=d.mineBoost=false;
        d.v=d.v.cap(f.ceiling(d));d.momentum=std::min(d.momentum,f.ceiling(d));
    }
    float takePower(int i,Disc& d){
        auto& factor=f.side[i].fx[AllIn];
        float mult=1;
        if(factor>0){mult=factor;factor=0;d.unlimited=true;}
        float& ready=f.side[i].fx[PowerShot];
        if(ready<=0)return mult;
        ready=0;d.power=powerSteps;d.launchLimit=0;
        return mult*powerFactor;
    }
    void boostHit(int i,Disc& d){
        auto& s=f.side[i];
        d.v=d.v*takePower(i,d);
        if(f.event==5)d.v=d.v*1.05f;
        if(s.fury)d.v=d.v*1.35f;
        d.v=d.v.cap(f.ceiling(d,i));
    }
    static bool magnetCandidate(const Disc& d,int i){
        if(d.ice || d.preview || d.holder>=0 || d.v.len()<1)return false;
        float sign=i?-1.f:1.f;
        // Ngay lúc giao, chỉ bên nhận mới tính là đĩa đã vào sân.
        return (d.p.x-W/2)*sign<0 || (d.p.x==W/2 && d.v.x*sign<=0);
    }
    static int targetDisc(const Frame& scene,int i,int skill){
        float best=1e9f,sign=i?-1.f:1.f;
        int pick=-1;
        for(int j=0;j<scene.count;++j){
            auto& d=scene.puck[j];
            if(d.ice || d.preview || d.holder>=0 || d.v.len()<1)continue;
            float distance=(d.p-scene.side[i].p).len();
            if(skill==Magnet){
                if(distance>catchRange || !magnetCandidate(d,i))continue;
            }else if(d.owner!=i || sign*d.v.x<=0)continue;
            if(distance<best){best=distance;pick=j;}
        }
        return pick;
    }
    static V magnetDir(int i,float y){
        return V{i?-1.f:1.f,clamp((y-M)/210.f,-1.f,1.f)*.8f}.unit();
    }
    static V socketPos(const Frame& scene,int i,int j=0){
        return scene.side[i].p+V{(i?-1.f:1.f)*(scene.side[i].radius()+scene.radius(scene.puck[j])+1),0};
    }
    static V carrying(V pad,int i,float radius,float padSize=R){
        float x=W/2-padSize-2*radius-2;
        pad.x=i?std::max(pad.x,W-x):std::min(pad.x,x);
        return pad;
    }
    void launch(int i,int j){
        auto& s=f.side[i];auto& d=f.puck[j];
        float speed=d.stored.len()*launchFactor(holdLeft[i]*dt);
        holdLeft[i]=0;s.fx[Magnet]=0;
        d.holder=-1;d.v=magnetDir(i,s.p.y)*speed;d.stored={};d.banks=d.entry=0;
        d.launchLimit=speed;d.frostBoost=-1;
        d.lastHit=f.time;boostHit(i,d);
        frostZone(d);
        startCurve(i,d);
        if(cfg.tempo)d.momentum=d.v.len();
        s.peak=std::max(s.peak,d.v.len());
        pressing[j][i]=true;
        f.sound(2,d.p);
    }
    // Khi vượt vạch, giữ hướng đánh và cộng đúng một lần vào tốc độ di chuyển.
    void frostZone(Disc& d)const{
        int side=d.p.x<W*.5f?0:d.p.x>W*.5f?1:(d.v.x<0?0:1);
        if(d.slow>=0 && side!=d.slow && f.side[d.slow].fx[Frost]>0)d.frostBoost=d.slow;
        if(d.frostBoost==side)d.frostBoost=-1;
        d.frostLimit=int16_t(f.baseCeiling(d));
        d.slow=f.side[side].fx[Frost]>0?side:-1;
    }
    static void endFrost(Player& s){
        s.fx[Frost]=0;
        s.frostCooldown=frostRestSteps;
    }
    static void tickFrost(Player& s){
        if(s.frostCooldown>0)--s.frostCooldown;
        if(s.fx[Frost]<=0)return;
        // Tính theo bước vật lý, thu đúng một lần mỗi giây kể cả giây thứ 10.
        int left=int(std::lround(s.fx[Frost]/dt))-1;
        if(left%240==0)s.spend(frostDrain);
        if(left<=0 || s.charge<=0)endFrost(s);
        else s.fx[Frost]=left*dt;
    }
    void refreshFrost(){
        for(int k=0;k<f.count;++k)frostZone(f.puck[k]);
        for(auto& g:f.ghost)if(g.owner>=0)frostZone(g);
    }
    void attract(int i,bool sweep){
        auto& s=f.side[i];
        if(s.fx[Magnet]<=0 || s.blink || f.held(i)>=0)return;
        if(s.magnetWaiting){
            for(int k=0;k<f.count;++k)if(magnetCandidate(f.puck[k],i)){s.magnetWaiting=0;break;}
            if(s.magnetWaiting)return;
        }
        int j=targetDisc(f,i,Magnet);
        // Quét đường rê để một cú flick nhanh không lọt qua vùng hút.
        if(j<0 && sweep){
            float best=2;
            for(int k=0;k<f.count;++k){
                auto& p=f.puck[k];
                if(!magnetCandidate(p,i))continue;
                V rel=p.p-previous[i],path=s.p-previous[i]-p.travel()*dt;
                float t=clamp(rel.dot(path)/std::max(.0001f,path.dot(path)),0.f,1.f);
                if(t<best && (rel-path*t).len()<=catchRange){best=t;j=k;}
            }
        }
        if(j<0)return;
        auto& d=f.puck[j];
        s.p=carrying(s.p,i,f.radius(d),s.radius());
        cutBoost(d);d.p=socketPos(f,i,j);d.stored=d.v;d.v={};d.holder=i;d.owner=i;
        d.slow=d.frostBoost=-1;d.launchLimit=0;d.power=0;d.clearCurve();d.spin=0;
        holdLeft[i]=holdSteps;s.fx[Magnet]=holdSteps*dt;
        pressing[j][0]=pressing[j][1]=false;pinch[j]=0;
        f.sound(3,d.p);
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
        if(!cfg.powers() || slot<0 || slot>1)return false;
        auto& s=f.side[i];int n=gear[i].skill[slot];
        if(phase!=Live && !(phase==Serve && (n==Magnet || (n==Expansion && s.wide))))return false;
        if(s.silent)return false;
        if(n==Expansion && s.wide){s.wide=0;fitCourt();f.sound(3,s.p);return true;}
        if(n==Magnet && f.held(i)>=0){launch(i,f.held(i));return true;}
        if(n<0 || n>=skillCount || s.charge<cost[n] || s.fx[n]>0)return false;
        // Không trừ phí nếu vừa bật đã cạn nộ và tan ngay.
        if(n==Frost && (s.frostCooldown>0 || s.charge<=cost[Frost]))return false;
        V origin=s.p;
        float duration=life[n],fee=cost[n];
        auto& enemy=f.side[1-i];
        if(n==ResetSpeed){
            int pick=-1;float best=1e9f;
            for(int j=0;j<f.count;++j){
                auto& d=f.puck[j];float dist=(d.p-s.p).len();
                if(d.holder<0 && !d.ice && d.v.len()>0 && dist<best){pick=j;best=dist;}
            }
            if(pick<0)return false;
            auto& d=f.puck[pick];origin=d.p;
            d.v=d.v.unit()*serveSpeed;d.dash=d.power=0;d.momentum=cfg.tempo?serveSpeed:0;
            d.launchLimit=0;d.mineBoost=d.unlimited=false;d.frostBoost=-1;
            for(int k:{0,1})if(f.source[k]==pick)clearGhosts(k);
        }
        if(n==Mine){
            if(s.mineCount()>=3)return false;
            for(auto& m:s.mines)if(!m.ticks){m={s.p,1200};break;}
        }
        if(n==Silence){enemy.silent=360;origin=enemy.p;}
        if(n==Gravity)s.gravity=s.p;
        if(n==Donate && (s.donations>=2 || s.drainRounds))return false;
        if(n==Expansion){s.wide=5;syncWidth();}
        if(n==AllIn){fee=s.charge;duration=allInFactor(fee);}
        if(n==CurveShot){
            if(f.windingShot(i)>=0)return false;
            // Giá trị dương đánh dấu đã bật. Riêng Curve Shot đếm lên và giữ ở mức đầy.
            duration=.000001f;
        }else if(n==Illusion){
            int j=targetDisc(f,i,n);
            if(j<0)return false;
            auto& d=f.puck[j];origin=d.p;
            split(i,j);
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
        s.spend(fee);s.fx[n]=duration;++s.used;
        if(n==Donate){
            float take=enemy.charge*.2f;
            s.stolen=enemy.capacity()*.1f;s.drainRounds=2;++s.donations;
            enemy.spend(take);syncCapacity();
            float old=s.charge;s.charge=std::min(s.capacity(),old+take);
            s.bonus=s.charge-old;refreshFrost();
        }
        if(n==Gamble){
            s.wager=randN(2)?1:-1;
            if(s.wager>0)s.charge=std::min(s.capacity(),s.charge+60);
            else s.spend(15);
        }
        s.layers=0;
        if(s.passive==Capacitor){s.charge=std::min(s.capacity(),s.charge+s.reserve);s.reserve=0;}
        if(s.passive==Gambler && randN(4)==0)s.gain(fee*.5f);
        if(s.passive==Echo){
            if(!s.echo && s.link && s.prior!=n){s.gain(15);s.echo=echoRestSteps;s.link=0;}
            else s.link=echoLinkSteps;
        }
        // HUD cần biết lần kích hoạt gần nhất, kể cả khi vừa bật đã đánh trúng.
        // Echo đọc kỹ năng trước đó ở trên rồi mới ghi nhận lần này.
        s.prior=int8_t(n);
        if(n==Magnet){
            s.magnetWaiting=1;
            if(phase==Live)attract(i,false);
        }
        // Kỹ năng còn lại có thể tiêu hết nộ ngay giữa hai lần trừ phí.
        if(s.fx[Frost]>0 && s.charge<=0){endFrost(s);refreshFrost();}
        else if(n==Frost)refreshFrost();
        f.sound(3,origin);return true;
    }
    void adaptiveSkill(const Disc& d){
        if(!cfg.powers() || aiSkill>0 || f.side[1].silent)return;
        const Player& bot=f.side[1];
        float dx=bot.p.x-d.p.x;
        if(d.v.x<100 || dx<0 || dx>110+d.v.x*.26f)return;
        int q=gear[1].skill[0],e=gear[1].skill[1];
        // Chờ đĩa thật sự vào sân để tránh phí nhịp quyết định khi Flash chưa hợp lệ.
        if(cfg.bot==reaper && (q==Flash || e==Flash) && d.p.x<W/2)return;
        float level=adapt.level();
        int curve=q==CurveShot?0:e==CurveShot?1:-1;
        int other=curve>=0?1-curve:0;
        if(curve>=0 && bot.fx[CurveShot]>0 && !bot.fx[gear[1].skill[other]]){
            int skill=gear[1].skill[other];
            if(skill==Dash || skill==Illusion){
                botFollow=1<<other;followUntil=f.time+.85f;
            }else cast(1,other);
            aiSkill=.65f;
            return;
        }
        if(bot.wide && (q==Expansion || e==Expansion)){
            int slot=q==Expansion?1:0;
            if(cast(1,slot))aiSkill=1;
            return;
        }
        if(bot.fx[q]>0 || bot.fx[e]>0)return;
        aiSkill=.55f;
        // Dùng đúng luật cast của người chơi. Dash và Illusion chờ cú trả rồi mới bật.
        int required=cost[q]+cost[e]+((q==Frost || e==Frost) && bot.capacity()>100?5:0);
        if(bot.charge>=required && randN(100)<6+90*level){
            int first=(e==IceLock || e==PowerShot || e==CurveShot || q==Dash || q==Illusion)?1:0;
            for(int slot:{first,1-first}){
                int skill=gear[1].skill[slot],pair=gear[1].skill[1-slot];
                if(skill==Dash || skill==Illusion || (skill==Flash && pair==IceLock)){
                    botFollow|=1<<slot;followUntil=f.time+(pair==IceLock?3.45f:1.f);
                }else cast(1,slot);
            }
            aiSkill=4.8f-3.5f*level;
        }else if(randN(100)<18+20*level){
            int slot=randN(2);
            if(gear[1].skill[slot]==Dash || gear[1].skill[slot]==Illusion){
                botFollow|=1<<slot;followUntil=f.time+.8f;
            }else if(cast(1,slot))aiSkill=3.6f-1.9f*level;
        }
    }
    void followShot(){
        if(!botFollow)return;
        if(f.time>followUntil){botFollow=0;return;}
        for(int slot:{0,1})if((botFollow>>slot)&1)followSlot(slot);
    }
    void followSlot(int slot){
        int z=gear[1].skill[slot];
        if(z==Flash){
            for(int j=0;j<f.count;++j)if(f.puck[j].ice)return;
        }
        if(z==Dash && f.windingShot(1)<0){
            int j=targetDisc(f,1,Dash);
            if(j<0)return;
            // Dash chọn đĩa gần nhất. Tránh tăng tốc nhầm đĩa đang tới trong Multi Puck.
            for(int k=0;k<f.count;++k)
                if((f.puck[k].p-f.side[1].p).len()<(f.puck[j].p-f.side[1].p).len())return;
        }
        if(cast(1,slot))botFollow&=~(1<<slot);
    }
    // Chọn điểm chặn có thể tới kịp. Đặt tâm vợt sau đĩa theo pháp tuyến phản xạ.
    V returnAim(const Disc& d,V fallback,float level,float miss)const{
        const Player& bot=f.side[1];
        V speed=d.preview || d.slow>=0 || d.frostBoost>=0?d.v:d.travel();
        if(d.ice || d.holder>=0 || d.preview)return fallback;
        float reach=bot.radius()+f.radius(d);
        // Đĩa đã qua lưng và đang rời gôn. Né sang bên trước khi vòng về,
        // không vung vợt từ phía trước đĩa đẩy ngược vào lưới nhà.
        if(d.p.x>bot.p.x-8 && speed.x<=0 && d.p.x>510){
            float gap=reach+26;
            float side=bot.p.y<d.p.y?-1.f:1.f;
            if(d.p.y<gap+R)side=1;
            if(d.p.y>H-gap-R)side=-1;
            bool clear=std::abs(d.p.y-bot.p.y)>gap;
            return {clear?std::min(d.p.x+reach+12,f.rightX()-54):bot.p.x-12,
                    d.p.y+side*(gap+18)};
        }
        if(speed.x<0 && d.p.x<bot.p.x && d.owner==1)
            return {cfg.bot==reaper?718.f:fallback.x,M+(d.p.y-M)*.27f};
        if(speed.x<90)return fallback;
        float lo=f.edge(table().map())+f.radius(d);
        float run=(350+965*level)*(cfg.bot==reaper?1.06f:cfg.bot==0?.92f:1.f);
        float sign=f.side[0].p.y>M?-1.f:1.f;
        if(cfg.bot==maestro && std::abs(guardBias)>.22f)sign=guardBias>0?-1.f:1.f;
        float goal=f.gate()+sign*std::min(48.f,f.gap()*.59f);
        constexpr float line[]={755,849,552,704,678,792,585,734};
        float home=cfg.bot==reaper?bot.p.x-reach-32:line[cfg.bot];
        float start=clamp(std::max(d.p.x+16,home),line[cfg.bot],f.rightX()-116);
        V best={f.rightX()-56,f.gate()};
        float bestLate=1e6f;
        for(float x=start;x<f.rightX()-58;x+=17){
            float distance=x-d.p.x;
            if(distance<0)continue;
            float flight=distance/speed.x;
            if(d.dash && d.slow<0 && flight>d.dash*dt)
                flight=d.dash*dt+(flight-d.dash*dt)*dashFactor;
            float y=d.p.y+distance*speed.y/speed.x;
            V incoming=speed.unit();
            for(int k=0;k<6 && (y<lo || y>H-lo);++k){
                y=y<lo?2*lo-y:2*(H-lo)-y;
                incoming.y=-incoming.y;
            }
            float target=goal;
            if(cfg.bot==3 && std::abs(y-M)>62)target=y>M?2*(H-lo)-goal:2*lo-goal;
            V out=V{f.leftX()-x,target-y}.unit(),normal=(out-incoming).unit();
            V pos=V{x,y}-normal*(reach-4);
            pos.y+=miss;
            pos=padBound(f,pos,1,f.edge(table().map()));
            float late=(pos-bot.p).len()/run-flight;
            if(late<bestLate){bestLate=late;best=pos;}
            if(late<-.018f)break;
        }
        return best;
    }
    void ai(){
        auto& s=f.side[1];int b=cfg.bot;
        if(phase!=Live)return;
        aiSkill-=dt;
        followShot();
        if((aiWait-=dt)>0)return;
        if(s.passive==Parry && !s.parry){
            for(int j=0;j<f.count;++j){
                auto& disk=f.puck[j];auto v=disk.travel();
                if(v.x>0 && disk.p.x<s.p.x && s.p.x-disk.p.x<56+v.x*.25f && randN(100)<15+78*adapt.level()){
                    tryParry(1);break;
                }
            }
        }
        float level=adapt.level();
        float style=b==0?1.12f:b==5?.90f:b==reaper?.96f:1.f;
        aiWait=(.265f-.17f*level)*style;
        if(b==maestro && f.side[0].hits!=lastHits){
            lastHits=f.side[0].hits;
            guardBias=.68f*guardBias+.32f*clamp((f.side[0].p.y-M)/110,-1.f,1.f);
        }
        Disc d=f.puck[0];float threat=-1e6f;
        for(int j=0;j<f.count;++j){
            auto& k=f.puck[j];float v=k.p.x+k.v.x*.21f;
            if(v>threat){threat=v;d=k;}
        }
        if(f.source[0]>=0 && (f.ghost[0].owner>=0 || f.ghost[1].owner>=0)){
            // Chỉ đổi mục tiêu ở nhịp quan sát của bot. Bot giỏi vẫn có thể bị lừa.
            int chance=clamp(58-std::min(b,5)*5-int(16*adapt.form),14,78);
            if(randN(100)<chance){
                int pick=randN(2);
                d=f.ghost[f.ghost[pick].owner>=0?pick:1-pick];
            }
        }
        // Bot cũng chỉ nhìn thấy dự báo trong nhịp Tiên tri, kể cả khi đang theo đĩa ảo.
        float oracleY=-1;
        if(s.passive==Oracle && d.v.x>0){
            auto path=forecast(f,table(),d,1,true);
            for(auto v:path)if(v.x>=s.p.x-R){oracleY=v.y;break;}
        }
        if(d.preview || d.slow>=0 || d.frostBoost>=0)d.v=d.travel();
        float fast=clamp((d.v.x-540)/620,0.f,1.f);
        float form=adapt.form;
        aiWait*=1-.09f*level*fast;
        V p=d.p;
        float x=b==1?902:b==2?660:b==reaper?715:b==5?875:855; x+=f.margin();
        float y=M+(p.y-M)*.42f;
        if(b==4)y+=55*std::sin(f.time*7);
        if(p.x>464 || d.v.x>50){
            if(b!=1 && (d.v.x<85 || p.x>660))x=std::max(550.f,p.x-44);
            if(p.x>s.p.x+22)x=f.rightX()-78;
            constexpr float foresight[]={.08f,.15f,.105f,.13f,.16f,.21f,.155f,.185f};
            float horizon=std::max(0.f,foresight[b]+form*(.075f+.085f*fast));
            float t=clamp((x-p.x)/std::max(d.v.x,95.f),0.f,horizon);
            y=p.y+d.v.y*t;
            float lo=f.radius(d)+f.edge(table().map());
            for(int i=0;i<5 && (y<lo || y>H-lo);++i)y=y<lo?2*lo-y:2*(H-lo)-y;
            if(b==3)y+=p.y>M?28:-28;
            if((b==reaper || b==maestro) && d.v.x>0){
                float open=f.side[0].p.y>M?-1.f:1.f;
                if(b==maestro && std::abs(guardBias)>.22f)open=guardBias>0?-1.f:1.f;
                float goal=f.gate()+open*55;
                y+=clamp((y-goal)*.05f,-13.f,13.f)*level;
            }
            if(b==5 && p.x>680)y+=(p.y-M)*.1f;
        }
        // Vẫn có sai số khi bắt đĩa nhanh, kể cả khi đang ở mức thích nghi cao nhất.
        int error=int((72+42*(1-level)+104*std::pow(1-level,9.f))*style);
        if(fast>.8f && randN(100)<5)error+=65;
        if(oracleY>=0)y=oracleY;
        float miss=float(randN(error*2+1)-error);
        aim[1]={x,y+miss};
        if(!d.ice && f.held(1)<0 && oracleY<0){
            // Sai số phụ thuộc nhịp đọc đĩa, tăng khi đĩa lao nhanh hoặc đổi góc.
            float spread=(b==reaper?.085f:.17f)+.75f*(1-level)+.06f*fast;
            V interceptPoint=returnAim(d,aim[1],level,miss*spread);
            // Mọi cấp đều né khi đĩa đã qua lưng. Cấp 4–5 mới chủ động căn góc phản công.
            float confidence=clamp((level-.5f)*1.72f,0.f,.86f);
            if(d.p.x>s.p.x-8 && d.v.x<=0)confidence=1;
            // Lúc tăng tốc đột ngột, bot cần một nhịp để đọc lại hướng.
            if(d.travel().x>1380 && std::abs(miss)>error*.73f){
                // Lùi về chặn gôn thay vì lao ngang qua đĩa lúc chưa kịp căn góc.
                interceptPoint={f.rightX()-84,interceptPoint.y+miss*.86f};
            }
            aim[1]=aim[1]+(interceptPoint-aim[1])*confidence;
        }
        // Khi đĩa đã lọt ra sau, tránh ép sát góc rồi đánh liên tục vào tường.
        if(p.x>f.rightX()-92 && (p.y<96 || p.y>H-96)){
            aim[1]={f.rightX()-206,M+(p.y-M)*.43f};
            return;
        }
        if(f.held(1)>=0){
            float open=f.side[0].p.y>M?-1.f:1.f;
            if(b==maestro && std::abs(guardBias)>.22f)open=guardBias>0?-1.f:1.f;
            // Khi tích lâu, nhắm ra xa hơn để độ cong kéo đĩa trở lại miệng gôn.
            float offset=14+38*clamp(s.fx[CurveShot]/life[CurveShot],0.f,1.f);
            aim[1]={710,M+open*offset};
            float held=(holdSteps-holdLeft[1])*dt;
            float wait=b==maestro && std::abs(f.side[0].p.y-M)<45?.86f:.32f;
            if(b==maestro && f.side[0].fx[1]>0)wait=2.1f;
            if(!s.silent && held>wait &&
                (std::abs(s.p.y-aim[1].y)<16 || held>1.1f))launch(1,f.held(1));
        }else if(cfg.powers() && aiSkill<=0 && !botFollow){
            int q=gear[1].skill[0],e=gear[1].skill[1];
            // Tích Curve Shot từ trước, để dành nộ cho nhịp bắt hoặc trả tiếp theo.
            if((q==CurveShot || e==CurveShot) && !s.fx[CurveShot] && d.p.x<500 &&
               s.charge>=cost[q]+cost[e] && randN(100)<65*level)cast(1,q==CurveShot?0:1);
            bool wide=d.v.x<0 && std::abs(p.y-(p.x-f.leftX())*d.v.y/d.v.x-f.gate())>f.gap()-f.radius(d);
            if(b==reaper && d.owner==1 && p.x>570 && d.v.x<0 && (d.v.x>-740 || wide) &&
               (q==Flash || e==Flash) && s.charge>=cost[Flash] && !s.fx[Flash] && randN(100)<80*level){
                float saved=aim[1].y;
                aim[1].y=f.side[0].p.y>M?80.f:H-80;
                if(cast(1,q==Flash?0:1)){
                    if(q==Dash || e==Dash)cast(1,q==Dash?0:1);
                    aiSkill=1;
                }
                aim[1].y=saved;
            }else adaptiveSkill(d);
        }
    }
    static V bound(V v,int i,float edge){
        return {clamp(v.x,i?500+R:R,i?W-R:500-R),clamp(v.y,R+edge,H-R-edge)};
    }
    static V padBound(const Frame& frame,V v,int i,float edge,bool serve=false){
        auto& s=frame.side[i];
        v.x=clamp(v.x,i?500+R:frame.leftX()+R,i?frame.rightX()-R:500-R);
        float r=s.radiusAt(v.x);
        v.x=clamp(v.x,i?500+r:frame.leftX()+r,i?frame.rightX()-r:500-r);
        v.y=clamp(v.y,r+edge,H-edge-r);
        // Cả mép vợt phải ở ngoài vòng giữa. Chừa chỗ cho hai đĩa phụ khi giao.
        if(serve || frame.serveGuard>0)for(int j=0;j<frame.count;++j){
            float y=M+(j==0?0:j==1?-98:98);
            float gap=r+(j==0?centerRadius:frame.radius(frame.puck[j])+28);
            float span=std::sqrt(std::max(0.f,gap*gap-(v.y-y)*(v.y-y)));
            v.x=i?std::max(v.x,W/2+span):std::min(v.x,W/2-span);
        }
        return v;
    }
    void move(int i,int remaining){
        auto& s=f.side[i];float edge=f.edge(table().map());
        previous[i]=s.p;
        for(int k=0;k<skillCount;++k){
            float& x=s.fx[k];
            if(k==PowerShot || k==Magnet || k==Frost || k==ResetSpeed || k==Silence || k==AllIn)continue;
            if(k==CurveShot && x>0)x=x+dt>=life[k]-dt*.5f?life[k]:x+dt;
            else x=std::max(0.f,x-dt);
        }
        V target=padBound(f,aim[i],i,edge,phase==Serve);
        if(int j=f.held(i);j>=0)target=carrying(target,i,f.radius(f.puck[j]),s.radiusAt(target.x));
        if(s.pass>=0){
            auto& d=f.puck[s.pass];
            float dir=i?-1.f:1.f;
            if(s.pass>=f.count || d.owner!=i || dir*d.v.x<=0 || dir*(d.p.x-W*.5f)>f.radius(d))s.pass=-1;
        }
        if(s.landing){
            s.landing&=(1<<f.count)-1;
            for(int j=0;j<f.count;++j)
                if((f.puck[j].p-s.p).len()>s.radius()+f.radius(f.puck[j])+1)s.landing&=~(1<<j);
        }
        if(s.blink>0){
            // Về đúng vị trí chuột mới nhất mà không quét vợt qua đường về.
            if(--s.blink==0){
                s.p=target;
                // Khi trở về trùng đĩa khác, chờ tách hẳn trước khi tính va chạm với đĩa đó.
                for(int j=0;j<f.count;++j)
                    if((f.puck[j].p-target).len()<s.radius()+f.radius(f.puck[j]))s.landing|=1<<j;
            }else s.p=padBound(f,s.p,i,edge);
            previous[i]=s.p;s.v={};return;
        }
        // Nhường đúng một hành lang thoát đĩa. Vẫn cho phép rê dọc theo thành.
        auto& block=release[i];
        if((block.time-=dt)>0){
            float space=s.radius()+2*f.radius(f.puck[block.disc])+10;
            if(block.rail==1)target.y=std::max(target.y,edge+space);
            if(block.rail==2)target.y=std::min(target.y,H-edge-space);
            if(block.rail==3)target.x=std::max(target.x,f.leftX()+space);
            if(block.rail==4)target.x=std::min(target.x,f.rightX()-space);
        }
        bool bot=solo && i==1;
        if(bot){
            float speed=(350+965*adapt.level())*(cfg.bot==reaper?1.06f:cfg.bot==0?.92f:1.f);
            s.v=((target-s.p)*(1/dt)).cap(speed*(s.fx[7]>0?1.45f:1)*(s.enraged()?1.1f:1.f));
            s.p=s.p+s.v*dt;
        }else{
            // Nội suy trong chính khung hình này. Tách lực truyền cho đĩa khỏi quãng rê.
            V delta=(target-s.p)*(1.f/remaining);
            float limit=(s.fx[7]>0?1550*1.45f:1550.f)*(s.enraged()?1.1f:1.f);
            s.v=(delta*(1/dt)).cap(limit);
            s.p=remaining==1?target:s.p+delta;
        }
        s.p=padBound(f,s.p,i,edge,phase==Serve);
    }
    void point(int i,bool ownGoal=false){
        scorer=i;phase=Goal;timer=.72f;f.side[i].score++;
        for(auto& s:f.side)if(s.fx[Frost]>0)endFrost(s);
        refreshFrost();
        adapt.observe(i==0?1.f:-1.f,i==0?.29f:.37f);
        auto& loser=f.side[1-i];
        for(auto& s:f.side){
            s.reserve=0;s.layers=0;
            if(s.passive!=Payback)continue;
            if(s.pay==1){s.pay=-3;s.charge=std::min(s.charge,s.capacity());}
            else if(s.pay<0)++s.pay;
        }
        syncCapacity();
        loser.gain(23+(loser.passive==Insurance && !ownGoal?20:0));
        if(loser.passive==Payback && !loser.pay && f.side[i].score<cfg.limit())loser.pay=1;
        loser.reserve=0;
        f.sound(4,{i?f.leftX():f.rightX(),f.gate()});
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
        if(d.owner>=0 && f.side[d.owner].passive==BankMaster && d.banks<2){
            ++d.banks;
            if(d.v.len()<f.baseCeiling(d))d.v=(d.v*1.08f).cap(f.baseCeiling(d));
        }
        if(!cfg.tempo || f.time-d.lastBank<.08f)return;
        d.lastBank=f.time;
        float x=std::min(d.p.x-f.leftX(),f.rightX()-d.p.x)-f.radius(d),y=std::min(d.p.y,H-d.p.y)-edge;
        float corner=clamp(1-std::max(x,y)/112.f,0.f,1.f);
        d.momentum=std::min(f.ceiling(d),std::max(d.momentum,d.v.len())+50+115*corner);
        d.v=d.v.unit()*d.momentum;
    }
    // Tìm va chạm sớm nhất theo chuyển động tương đối, kể cả khi điểm cuối đã qua hẳn đĩa.
    struct Touch{int disc=-1;float time=1;V normal{};};
    Touch touch[2];
    // Cú đánh ở bước k khóa đúng các bước k+1 đến k+n.
    struct PadGrace{
        int now=0,until[3][2]{};
        static int ticks(float speed){
            return speed<=500?5:speed<=900?4:speed<=1300?3:2;
        }
        int left(int disc,int pad)const{return std::max(0,until[disc][pad]-now);}
        bool active(int disc,int pad)const{return now>0 && now<=until[disc][pad];}
        void arm(int disc,int pad,float speed){until[disc][pad]=now+ticks(speed);}
    } grace;
    bool useGrace=true; // Tắt khi xác minh log phiên bản cũ.
    unsigned relativePad=0; // Bit 0 cho chủ phòng, bit 1 cho khách.
    // Chỉ giảm thành phần đang đẩy vào đĩa. Không tự sinh chuyển động trên trục
    // còn lại, cũng không khuếch đại phần người chơi chủ động rê ra ngoài.
    static V limitDrag(V path,V n,float advance){
        V away{path.x*n.x<0?path.x:0,path.y*n.y<0?path.y:0};
        V inward=path-away;
        float push=inward.dot(n);
        return push>0?away+inward*clamp((advance-away.dot(n))/push,0.f,1.f):path;
    }
#ifdef PUCK_RUSH_CONTACT_LAB
    // Chụp ngay hai phía của contact vì tường có thể ghi đè sự kiện trong cùng bước.
    struct ContactSample{
        V pad,disc,incoming,outgoing;
        int serial=0;
        bool hit=false,blocked=false;
        int protectedTicks=0;
    } sample;
#endif
    static Touch firstTouch(const Frame& frame,V from,V to,float elapsed,int ignore=0,int side=-1){
        Touch hit;
        for(int j=0;j<frame.count;++j){
            if(ignore & (1<<j))continue;
            auto& d=frame.puck[j];
            if(d.holder>=0)continue;
            float radius=(side<0?R:frame.side[side].radiusAt(from.x))+frame.radius(d);
            float growth=side<0?0:frame.side[side].radiusAt(to.x)+frame.radius(d)-radius;
            V rel=d.p-from,travel=to-from-d.travel()*elapsed;
            float a=travel.dot(travel)-growth*growth,b=rel.dot(travel)+radius*growth,c=rel.dot(rel)-radius*radius;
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
            float gap=rel.len()-s.radiusAt(from.x)-f.radius(d);
            // Khi đang tì, cho vợt đi theo đĩa hoặc trượt ngang. Tách ra rồi mới đánh bồi.
            if(gap>5 || (!d.ice && d.owner!=i))pressing[j][i]=false;
            if(!pressing[j][i])continue;
            V n=rel.unit();
            float advance=std::max(0.f,gap+d.travel().dot(n)*dt-.15f);
            float push=path.dot(n);
            if(push>advance){
                if(relativePad & (1u<<i)){
                    path=limitDrag(path,n,advance);
                    continue;
                }
                // Đi thẳng theo hướng rê khi đang đẩy gần chính tâm. Chiếu lên tiếp tuyến
                // ở mọi bước sẽ khuếch đại sai số nhỏ thành cú trượt vòng qua đĩa.
                V lateral=path-n*push;
                path=lateral.dot(lateral)<.01f*push*push?path*(advance/push):lateral+n*advance;
            }
        }
        V to=padBound(f,from+path,i,f.edge(table().map()));
        touch[i]=firstTouch(f,from,to,dt,s.ignoreMask(),i);
        s.p=from+(to-from)*touch[i].time;
    }
    void contact(Disc& d,int index,int i,float r){
        if(d.preview && d.owner==i)return;
        if(f.side[i].ignoreMask() & (1<<index))return;
        Player& s=f.side[i];V delta=d.p-s.p;
        const float reach=r+s.radius();
        bool hit=touch[i].disc==index;
        if(!hit && delta.dot(delta)>=reach*reach)return;
        V n=hit?touch[i].normal:delta.unit();
        V before=d.travel();
        float strike=(before-s.v).dot(n);
        if(d.ice){
            // Băng cố định tâm đĩa. Chỉ cú đánh mới thay đổi tổng véc-tơ, không cộng lực khi tì.
            if(delta.len()<reach)s.p=padBound(f,d.p-n*reach,i,f.edge(table().map()));
            if(strike>=0 || pressing[index][i])return;
            if(grace.active(index,i)){
#ifdef PUCK_RUSH_CONTACT_LAB
                sample.blocked=true;
#endif
                return;
            }
            if(useGrace)grace.arm(index,i,0);
            pressing[index][i]=true;
            float force=clamp(-strike*.85f,200.f,1450.f);
            cutBoost(d);force*=takePower(i,d);
            d.launchLimit=0;d.frostBoost=-1;
            d.stored=d.stored+n*force;
            d.iceStriker=d.owner=i;d.banks=d.entry=0;
            f.sound(2,d.p,clamp(force/1250,.25f,1.f));
            return;
        }
        // Không phát thêm âm thanh, tiêu kỹ năng hay cộng động năng khi chỉ đang tì.
        if(strike>=0 || (pressing[index][i] && d.v.dot(n)>=0)){
            if(delta.len()<reach)d.p=s.p+n*(reach+.15f);
            return;
        }
        // Chỉ bỏ xung lực mới. Vẫn chặn vợt và tách hai vật khi chúng chồng lên nhau.
        if(grace.active(index,i)){
#ifdef PUCK_RUSH_CONTACT_LAB
            sample.blocked=true;
#endif
            if(delta.len()<reach)d.p=s.p+n*(reach+.15f);
            return;
        }
        pressing[index][i]=true;
        cutBoost(d);before=d.travel();strike=(before-s.v).dot(n);
        float incoming=d.v.len();
        bool frosted=d.slow>=0;
        d.launchLimit=0;d.frostBoost=-1;d.clearCurve();
        V tangent{-n.y,n.x};
        d.spin=clamp(s.v.dot(tangent)*.0012f,-1.4f,1.4f);
        bool save=(i?d.v.x:-d.v.x)>190 && (i?s.p.x>f.rightX()-215:s.p.x<f.leftX()+215);
        // Phản xạ vận tốc thật rồi quy về vận tốc nền để Dash không nhân lực lần nữa.
        float boost=d.dash?dashFactor:1.f;
        d.v=(before-n*(1.93f*strike)+tangent*(s.v.dot(tangent)*.14f))*(1/boost);
        if(solo && i==1){
            // Giới hạn riêng lực trả bóng của máy, giữ nguyên vật lý đánh của người chơi.
            float level=adapt.level();
            d.v=(d.v*(.64f+.36f*level)).cap((470+1030*level)*(cfg.bot==reaper?1.06f:1.f));
            d.spin*=.58f;
        }
        if(d.v.len()<1)d.v=n;
        if(frosted && !cfg.tempo)d.v=d.v.unit()*std::max(incoming,d.v.len());
        if(cfg.tempo){
            float swing=clamp(s.v.dot(n)/1550,0.f,1.f);
            float start=std::max({serveSpeed,d.momentum,incoming});
            // Power Shot nhân lực trước khi xét trần, kể cả ở chế độ Động năng.
            float next=start+115+90*swing;
            d.momentum=s.fx[PowerShot]>0?next:std::min(f.ceiling(d,i),next);
            d.lastHit=f.time;
            d.v=d.v.unit()*d.momentum;
        }
        bool returned=d.owner!=i;
        bool precise=returned && s.passive==Precision && (i?-n.x:n.x)>=.966f;
        if(precise)d.spin*=.4f;
        if(returned && s.passive==Momentum && s.layers<5)++s.layers;
        if(s.enraged())d.v=d.v*1.2f;
        if(s.layers)d.v=d.v*(1+.03f*s.layers);
        boostHit(i,d);
        if(d.v.len()<280)d.v=n*280;
        if(returned && s.parry>0 && d.v.len()<f.baseCeiling(d,i))
            d.v=(d.v*1.01f).cap(f.baseCeiling(d,i));
        if(cfg.tempo && (d.power>0 || d.unlimited))d.momentum=d.v.len();
        startCurve(i,d);
        if(d.owner!=i){
            d.owner=i;++s.hits;++f.rally;
            if(i==0)adapt.returned(f.time,incoming,d.v.len(),save,f.rally);
            if(save)++s.saves;
            f.record=std::max(f.record,f.rally);
            float reward=13+(save?13:0)+(f.rally>4?5:0);
            if(s.passive==LastStand && f.side[1-i].score==cfg.limit()-1 && s.score<cfg.limit()-1)reward*=1.5f;
            if(precise)reward+=8;
            if(s.passive==QuickDraw && (i?-d.entry:d.entry)>0)reward+=12;
            if(s.parry>0){s.parry=-parryHit;reward+=15;}
            s.gain(reward);
        }
        d.banks=d.entry=0;
        // Chỉ đi phần thời gian còn lại với vận tốc mới, không dịch đĩa đến cuối cú rê.
        if(hit)d.p=d.p+(d.travel()-before)*(dt*(1-touch[i].time));
        if((d.p-s.p).len()<reach)d.p=s.p+n*(reach+.001f);
        s.peak=std::max(s.peak,d.v.len());
        if(useGrace)grace.arm(index,i,d.travel().len());
        f.sound(2,d.p,clamp(d.v.len()/1250,.25f,1.f));
    }
    void freePuck(Disc& d,int index,float r,float edge){
        // Sau khi ép đĩa vào trong sân, kiểm tra xem tường có đẩy nó xuyên ngược vào vợt.
        int side=d.p.x>500;
        auto& s=f.side[side];
        if(s.ignoreMask() & (1<<index))return;
        bool horizontal=d.p.y<=edge+.2f || d.p.y>=H-edge-.2f;
        bool vertical=d.p.x<=f.leftX()+r+.2f || d.p.x>=f.rightX()-r-.2f;
        if(!(horizontal || vertical) || (d.p-s.p).len()>=r+s.radius()-.1f){
            pinch[index]=0;
            return;
        }
        if(++pinch[index]<3)return;
        pinch[index]=0;
        int rail=horizontal?(d.p.y<M?1:2):(side?4:3);
        release[side]={rail,.24f,index};
        float space=s.radius()+2*r+10,wall=edge-r;
        if(rail==1)s.p.y=wall+space;
        if(rail==2)s.p.y=H-wall-space;
        if(rail==3)s.p.x=f.leftX()+space;
        if(rail==4)s.p.x=f.rightX()-space;
        // Cho đĩa trượt khỏi điểm kẹp theo thành, không đổi điểm hay đưa về giữa sân.
        float dx=side?-1.f:1.f,dy=d.p.y>M?-1.f:1.f;
        d.v=horizontal?V{dx*425,dy*26}:V{dx*26,dy*425};
        d.spin=0;s.v={};
    }
    void accelerate(Disc& d){
        frostZone(d);
        if(d.preview)return;
        int map=table().map();
        d.warp=std::max(0.f,d.warp-dt);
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
        for(auto& s:f.side)if(s.fx[Gravity]>0){
            V dir=s.gravity-d.p;float r=dir.len();
            if(r<160 && r>.01f)d.v=d.v+dir.unit()*(dt*7600*(1-r/160));
        }
        d.v=d.v+V{-d.v.y,d.v.x}*(dt*d.spin);
        d.spin*=.995f;
        // Chỉ giảm tốc dịch chuyển, không bào mòn vận tốc gốc trong lúc hãm.
        d.v=d.v.cap(f.ceiling(d))*(d.slow>=0?1.f:map==2?.99995f:.99953f);
    }
    static void countdown(float& seconds){
        seconds=std::max(0,int(std::round(seconds/dt))-1)*dt;
    }
    void finishFlight(Disc& d,bool flew=true){
        // Chỉ trừ thời gian nếu đĩa đã bay với Power Shot từ đầu bước vật lý.
        if(flew && d.power>0 && !d.ice && !d.preview && d.holder<0)--d.power;
        float cap=f.ceiling(d);
        d.v=d.v.cap(cap);d.momentum=std::min(d.momentum,cap);
        frostZone(d);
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
                    if((start+delta*u).len()<=f.side[i].radius()+f.radius(g) && (i!=side || u>0))hit=true;
                }
                if(hit){g={};continue;}
                play(g,-1);
                finishFlight(g);
                if(g.dash)--g.dash;
            }
            if(f.ghost[2*side].owner<0 && f.ghost[2*side+1].owner<0)clearGhosts(side);
        }
    }
    void wallFactor(Disc& d,float factor)const{
        // Giữ nguyên phần vượt trần của cú sút nhưng không nhân lặp phần này mỗi lần nảy.
        cutBoost(d);
        if(d.power>0 && factor>1){
            d.v=d.v+d.v.cap(f.baseCeiling(d))*(factor-1);
        }else d.v=d.v*factor;
    }
    void play(Disc& d,int index){
        if(d.holder>=0)return;
        bool real=index>=0;
        int map=table().map();float r=f.radius(d),edge=f.edge(map)+r;
        float startX=d.p.x;
        d.p=d.p+d.travel()*dt;
        if(d.entry)d.entry+=d.entry<0?1:-1;
        if(startX>=500 && d.p.x<500)d.entry=60;
        if(startX<=500 && d.p.x>500)d.entry=-60;
        frostZone(d);
#ifdef PUCK_RUSH_CONTACT_LAB
        if(real){
            sample={f.side[0].p,d.p,d.travel(),{},f.serial};
            if(grace.active(index,0))sample.protectedTicks=grace.left(index,0)+1;
        }
#endif
        if(real)for(int i:{0,1})contact(d,index,i,r);
#ifdef PUCK_RUSH_CONTACT_LAB
        if(real){
            sample.hit=f.serial!=sample.serial && f.noise==2;
            sample.serial=f.serial;
            sample.outgoing=d.travel();
        }
#endif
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
                    if(d.v.dot(n)<0){cutBoost(d);d.v=d.v-n*(2.06f*d.v.dot(n));d.v=d.v+n*50;if(real)f.sound(1,d.p);}
                }
            }
        }
        if(d.p.y<edge || d.p.y>H-edge){
            bool top=d.p.y<edge;
            d.p.y=top?edge:H-edge;
            if((top?d.v.y:-d.v.y)<0){
                float factor=f.event==4?1.27f:map==1 && std::abs(d.p.x-500)<263?1.31f:.985f;
                d.v.y*=-1;wallFactor(d,factor);bank(d,edge);d.spin*=-.58f;d.turn=-d.turn;
                if(real)f.sound(1,d.p,.6f);
            }
        }
        if(d.p.x<f.leftX()+r || d.p.x>f.rightX()-r){
            int side=d.p.x>500;
            // Điểm cuối của dự báo là biên gôn, không tính bàn hay bật ngược.
            if(index==-2){d.p.x=side?f.rightX()-r:f.leftX()+r;return;}
            if(std::abs(d.p.y-f.gate())<f.gap()-r*.3f && f.side[side].fx[1]<=0){
                if(!real){d={};return;}
                auto& defender=f.side[side];
                if(d.owner!=side || !defender.fury || !defender.guard){
                    d.p.x=side?f.rightX()-r:f.leftX()+r;point(1-side,d.owner==side);return;
                }
                // Không đặt lại đĩa hoặc cộng lực nảy thành khi khiên cứu phản lưới.
                cutBoost(d);defender.guard=0;defender.brokeAt=f.time;
                d.p.x=side?f.rightX()-r:f.leftX()+r;d.v.x=std::abs(d.v.x)*(side?-1.f:1.f);
                d.spin=-d.spin;d.turn=-d.turn;f.sound(3,d.p);return;
            }
            d.p.x=side?f.rightX()-r:f.leftX()+r;
            if((side?d.v.x:-d.v.x)>0){
                cutBoost(d);
                d.v.x*=-1;d.spin*=-.6f;d.turn=-d.turn;if(real)f.sound(1,d.p,.6f);
                if(f.event==4)wallFactor(d,1.25f);
                bank(d,edge);
            }
        }
        if(real)freePuck(d,index,r,edge);
        if(d.v.len()>.01f && d.v.len()<124)d.v=d.v.unit()*124;
        d.v=d.v.cap(f.ceiling(d));
    }
    // Mô phỏng riêng trên bản sao sân. Không đoán trước thao tác của vợt hay đĩa khác.
    static std::vector<V> forecast(const Frame& scene,Config table,Disc d,int viewer,bool oracle=false){
        std::vector<V> path;
        if(oracle){
            if(viewer<0 || viewer>1 || scene.side[viewer].passive!=Oracle || std::fmod(scene.time,3.f)<2 ||
               d.ice || d.holder>=0)return path;
        }else if(!d.preview)return path;
        bool full=oracle || d.owner==viewer;
        Match sim;sim.f=scene;sim.cfg=table;sim.phase=Live;
        for(auto& s:sim.f.side)s.score=0;
        path.reserve(full?140:16);
        path.push_back(d.p);
        float distance=0;
        for(int step=0;step<(oracle?360:240*10);++step){
            V from=d.p;
            sim.f.time+=dt;
            sim.accelerate(d);
            sim.play(d,-2);
            for(auto& s:sim.f.side){
                tickFrost(s);
                if(s.fury)--s.fury;
            }
            sim.finishFlight(d);
            if(d.preview)--d.preview;
            else if(d.dash)--d.dash;
            auto delta=d.p-from;
            float length=delta.len();
            if(!full && distance+length>=shortPreview){
                if(length<80)path.push_back(from+delta.unit()*(shortPreview-distance));
                break;
            }
            distance+=length;
            bool end=d.p.x<=sim.f.leftX()+sim.f.radius(d) || d.p.x>=sim.f.rightX()-sim.f.radius(d);
            if(end || (d.p-path.back()).len()>=10)path.push_back(d.p);
            if(end || distance>=3200)break;
        }
        return path;
    }
    void step(int remaining=1){
        if(phase==Over)return;
        for(auto& p:f.side){
            for(int k:{ResetSpeed,Silence})countdown(p.fx[k]);
            if(p.silent)--p.silent;
        }
        // Khoảng nghỉ vẫn chạy trong lúc báo bàn và chờ giao đĩa.
        if(phase!=Live)for(auto& s:f.side)if(s.frostCooldown>0)--s.frostCooldown;
        if(phase==Goal || phase==Replay){
            timer-=dt;
            if(timer<=0){
                if(phase==Goal && replay && !tape.empty()){phase=Replay;timer=tape.size()/48.f;}
                else after();
            }
            return;
        }
        if(solo)ai();
        // Độ dời Raw Input cục bộ đã chia theo tick. Đích LAN vẫn nội suy theo khung.
        move(0,(relativePad&1u)?1:remaining);
        move(1,remaining);
#ifdef PUCK_RUSH_CONTACT_LAB
        // Sân thử chỉ có một đĩa. Bỏ qua va chạm với vợt bên phải, kể cả khi ép sát tường.
        f.side[1].landing=1;
#endif
        if(phase==Serve){
            for(auto& s:f.side)s.v={};
            if((timer-=dt)<=0){
                phase=Live;
                // Đợi 0,15 giây cho đĩa rời tâm trước khi thả giới hạn.
                f.serveGuard=36;
                int dir=scorer<0?(randN(2)?1:-1):scorer? -1:1;
                for(int i=0;i<f.count;++i)f.puck[i].v={dir*(i==1?-serveSpeed:serveSpeed),float(randN(278)-139)};
            }
            return;
        }
        if(f.serveGuard>1)--f.serveGuard;
        else if(f.serveGuard){
            // Nếu cả hai vẫn ghì chuột ở tâm, không tự lao vợt vào kẹp đĩa khi hết đếm.
            // Nhả ngay khi một người lùi ra hoặc đĩa đã thoát khu giao.
            bool blocked=true;
            for(int i:{0,1}){
                V v=bound(aim[i],i,f.edge(table().map()));
                float r=f.side[i].radiusAt(v.x);
                bool close=false;
                for(int j=0;j<f.count;++j){
                    V center={500,M+(j==0?0.f:j==1?-98.f:98.f)};
                    if((v-center).len()<=r+(j?f.radius(f.puck[j])+28:centerRadius)+1)close=true;
                }
                if(!close)blocked=false;
            }
            bool inServeZone=false;
            for(int j=0;j<f.count;++j)
                if(std::abs(f.puck[j].p.x-500)<centerRadius+f.radius(f.puck[j]))inServeZone=true;
            if(!blocked || !inServeZone)f.serveGuard=0;
        }
        f.time+=dt;
        ++grace.now;
        if(cfg.mode==2)chaos();
        bool previewing[3]{},carried[3]{};
        int flyingPower[3]{};
        for(int j=0;j<f.count;++j){
            const auto& d=f.puck[j];
            carried[j]=d.holder>=0;previewing[j]=d.preview>0;
            if(!d.ice && !carried[j] && !previewing[j])flyingPower[j]=d.power;
        }
        for(int i=0;i<f.count;++i)if(!f.puck[i].ice && f.puck[i].holder<0)accelerate(f.puck[i]);
        for(int i:{0,1})for(auto& m:f.side[i].mines)if(m.ticks && --m.ticks && m.ticks<=1140){
            for(int j=0;j<f.count;++j){
                auto& d=f.puck[j];V away=d.p-m.p;
                if(d.ice || d.preview || d.holder>=0 || away.len()>f.radius(d)+25)continue;
                m.ticks=0;cutBoost(d);d.mineBoost=true;d.owner=i;d.clearCurve();
                d.launchLimit=0;d.power=0;d.frostBoost=-1;
                V dir=away.len()>1?away.unit():V{i?-1.f:1.f,0};
                d.v=dir*std::min(f.ceiling(d),std::max(1250.f,d.v.len()*1.6f));
                if(cfg.tempo)d.momentum=d.v.len();
                f.sound(3,m.p);break;
            }
        }
        for(int i:{0,1})attract(i,true);
        for(int i:{0,1})resolvePad(i);
        for(int i:{0,1})if(int j=f.held(i);j>=0){
            f.side[i].p=carrying(f.side[i].p,i,f.radius(f.puck[j]),f.side[i].radius());
            f.puck[j].p=socketPos(f,i,j);
        }
        illusions();
        if(replay && (++tick%4)==0){tape.push_back(f);if(tape.size()>180)tape.pop_front();}
        for(int i=0;i<f.count;++i){
            play(f.puck[i],i);if(phase!=Live)return;
            for(int j=0;j<i;++j){
                auto& a=f.puck[i];auto& b=f.puck[j];
                V v=a.p-b.p;float overlap=f.radius(a)+f.radius(b)-v.len();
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
                if(!carried[i])continue;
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
        }
        for(int i:{0,1}){
            auto& s=f.side[i];
            if(s.fury){
                s.fx[Overdrive]=(--s.fury)*dt;
                if(!s.fury)s.guard=0;
            }
            countdown(s.fx[PowerShot]);
            s.advance();
            tickFrost(s);
            if(!s.magnetWaiting && f.held(i)<0)countdown(s.fx[Magnet]);
        }
        for(int j=0;j<f.count;++j)finishFlight(f.puck[j],flyingPower[j]==f.puck[j].power);
        // Giữ đĩa trong biên khi bán kính vừa tăng sau cú đánh hoặc nảy.
        for(int j=0;j<f.count;++j){
            auto& d=f.puck[j];
            if(!f.growth(d))continue;
            float r=f.radius(d),edge=f.edge(table().map())+r;
            d.p={clamp(d.p.x,f.leftX()+r,f.rightX()-r),clamp(d.p.y,edge,H-edge)};
        }
        for(auto& g:f.ghost)if(g.owner>=0)frostZone(g);
    }
};
}
