#include "native.hpp"
#include <mmsystem.h>
#include <random>
#include <numbers>
#include <string_view>

// Gợi ý hệ thống ưu tiên GPU hiệu năng cao khi có nhiều GPU.
extern "C" {
    __declspec(dllexport) DWORD NvOptimusEnablement = 1;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

namespace {
constexpr float pi=std::numbers::pi_v<float>;
constexpr float tick=1.f/240;
constexpr float arenaW=700, arenaH=685, paddleY=635, paddleTop=paddleY-8;
constexpr float radius=9.5f, pitchX=60, pitchY=27, gridX=22.5f, gridY=55;
constexpr int columns=11, rows=9, maxBalls=8;
constexpr Color white=0xf6f7ff;
constexpr int rates[]={60,120,144,240,0};

struct Theme {
    const wchar_t* name;
    Color outer, sky, floor, panel, accent;
    std::array<Color,6> colors;
};
constexpr Theme themes[]={
    {L"iOS 26",0x101b3b,0x0d1937,0x34487f,0x223767,0xabedff,
        {0x75e3ff,0xffa5d9,0xffe69e,0x86f2cd,0xbaa4ff,0xffaf8e}},
    {L"Neon",0x090519,0x070419,0x210e40,0x191032,0x75f1fb,
        {0x05d9e8,0xff2a6d,0xffc857,0x00f5a0,0xc05bfa,0xff5e3a}},
    {L"Hổ phách",0x180d09,0x170b07,0x372012,0x392318,0xffce88,
        {0xffc76f,0xed8659,0xffe7a0,0xf0ab58,0xdda781,0xfa9654}},
    {L"San hô",0x071f2a,0x062634,0x164357,0x103943,0x91f6e9,
        {0x67e7e4,0xff998a,0xffdc92,0xaff0a9,0x96b6ff,0xffae73}}
};

struct Stage {
    const wchar_t* name;
    std::array<std::string_view,rows> pattern;
};
constexpr Stage stages[]={
    {L"SÓNG NEON", {
        "..0001000..",
        ".0122X2210.",
        "01233333210",
        "123A4+4A321",
        "2345X5X5432",
        ".345000543.",
        "..4501054..",
        "...50105..."
    }},
    {L"KIM CƯƠNG", {
        ".....2.....",
        "....2X2....",
        "...21A12...",
        "..2103012..",
        ".2103X3012.",
        "..2103012..",
        "...21A12...",
        "....2X2....",
        ".....2....."
    }},
    {L"PHÁO ĐÀI NỔ", {
        "S5555X5555S",
        "5A1111111A5",
        "51X00200X15",
        "510A2X2A015",
        "51023432015",
        "51X00200X15",
        "5A4444444A5",
        "A.3.3X3.3.A"
    }},
    {L"CHIẾN CƠ", {
        ".....0.....",
        "....0A0....",
        "...01X10...",
        "..0123210..",
        "0112X5X2110",
        "0A234S432A0",
        "0.2.444.2.0",
        "....5.5....",
        "...5...5..."
    }},
    {L"LÕI KÉP", {
        ".000...111.",
        "0A5A0.1A5A1",
        "05X50.15X51",
        "0A5A0.1A5A1",
        ".0002S2111.",
        "..332X244..",
        ".33A222A44.",
        "333..S..444"
    }},
    {L"MA TRẬN", {
        "S0S1S2S1S0S",
        "0X343X343X0",
        "S3A5A3A5A3S",
        "145X545X541",
        "S3A5A3A5A3S",
        "0X343X343X0",
        "222A2X2A222",
        ".012343210."
    }},
    {L"VÀNH ĐAI", {
        "..0011100..",
        ".0A22X22A0.",
        "0A2.....2A0",
        "32..+.+..23",
        "32..XSX..23",
        "32..+.+..23",
        "0A2.....2A0",
        ".0A22X22A0.",
        "..0011100.."
    }},
    {L"SÓNG SIÊU ÂM", {
        "0.........0",
        "11.......11",
        ".2A.....A2.",
        "..3X...X3..",
        "...4+.+4...",
        "....5X5....",
        "..55ASA55..",
        "55X.....X55"
    }},
    {L"TRẠM TIẾP TẾ", {
        "0+0.2+2.4+4",
        "ASA.ASA.ASA",
        "0X0.2X2.4X4",
        "111...333..",
        "..333...555",
        "0A0.2A2.4A4",
        "00+.+X+.+44"
    }},
    {L"KHE NỨT", {
        "SA001.A+55S",
        "A012.5X554A",
        "123.5X43543",
        "24.5X324321",
        "3.5X213210A",
        ".5X1+2210AS",
        "5X0A..10AS.",
        "X00..0AS..."
    }},
    {L"HẺM SAN HÔ", {
        "1A1...3A3..",
        "121.5.343.2",
        ".2X.5.X4..2",
        ".2325.34322",
        "..3AX.5AS2.",
        "0...A555A..",
        "00..+X+..00",
        "0A00...00A0",
        ".00X000X00."
    }},
    {L"NHẬT THỰC", {
        "...ASSSA...",
        ".SA45X54AS.",
        "SA43...34AS",
        "A42.ASA.24A",
        "X3.XS+SX.3X",
        "A42.ASA.24A",
        "SA43...34AS",
        ".SA54X45AS.",
        "...ASSSA..."
    }}
};
static_assert(std::size(stages)==12);

enum Power { Multi, Wide, Laser, Fire, Shield, Life, Magnet, Slow, PowerCount };
constexpr int slotCount=4, maxCharges=2, pickupsPerCharge=3;
struct StoredSkill {
    Power power=PowerCount;
    int charges=0;
    float glow=0;
};
struct BuffInfo {
    const wchar_t *label, *code, *description;
    Color color;
    int weight;
    float duration;
};
constexpr BuffInfo types[]={
    {L"+2 bóng",L"+2",L"Thêm 2 bóng, tối đa 8",0x82eafa,22,0},
    {L"Bệ dài",L"DÀI",L"Rộng hơn 40% trong 12 giây",0x9cf7cb,18,12},
    {L"Laser",L"LASER",L"Bắn đôi trong 7 giây",0xff9dbf,17,7},
    {L"Cầu lửa",L"LỬA",L"Xuyên gạch vỡ trong 6 giây",0xffaf8e,15,6},
    {L"Khiên",L"KHIÊN",L"Đỡ 2 lần trong 14 giây",0xceb6ff,13,14},
    {L"+1 mạng",L"+1",L"Hồi 1 mạng, tối đa 5",0xffe094,4,0},
    {L"Nam châm",L"HÚT",L"Giữ 2 bóng trong 10 giây",0xa9c8ff,6,10},
    {L"Chậm",L"CHẬM",L"Giảm tốc 18% trong 6 giây",0xaedfff,5,6}
};

enum Sound { Bounce, BrickTone, PowerTone, Zap, Boom, Lost, Clear, WallTone, SoundCount };
class Audio {
    HWAVEOUT device=nullptr;
    std::array<vector<short>,SoundCount> data;
    std::array<WAVEHDR,SoundCount> headers{};
public:
    bool muted=false;
    void open() {
        WAVEFORMATEX format{WAVE_FORMAT_PCM,1,44100,88200,2,16,0};
        if (waveOutOpen(&device,WAVE_MAPPER,&format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) return;
        constexpr float freq[]={330,680,660,980,135,300,520,220};
        constexpr float length[]={.056f,.064f,.16f,.045f,.15f,.21f,.33f,.035f};
        // Tổng hợp âm thanh một lần. Không phụ thuộc các tệp nhạc rời.
        for (int s=0;s<SoundCount;s++) {
            auto& pcm=data[s];
            pcm.resize(size_t(length[s]*44100));
            float phase=0;
            for (size_t i=0;i<pcm.size();i++) {
                float t=float(i)/pcm.size();
                float shift=1;
                if (s==Clear || s==PowerTone) shift+=int(t*4)*.25f;
                else if (s==Lost || s==Boom || s==Zap) shift-=.72f*t;
                else shift+=.32f*t;
                phase+=2*pi*freq[s]*shift/44100;
                pcm[i]=short(std::sin(phase)*std::min(1.f,t*90)*(1-t)*(s==WallTone?2600:5700));
            }
            auto& head=headers[s];
            head.lpData=reinterpret_cast<char*>(pcm.data());
            head.dwBufferLength=DWORD(pcm.size()*sizeof(short));
            waveOutPrepareHeader(device,&head,sizeof(head));
        }
    }
    void play(Sound tone) {
        if (!device || muted) return;
        auto& header=headers[tone];
        if (!(header.dwFlags&WHDR_INQUEUE)) waveOutWrite(device,&header,sizeof(header));
    }
    void stop() { if (device) waveOutReset(device); }
    ~Audio() {
        if (!device) return;
        stop();
        for (auto& h:headers) waveOutUnprepareHeader(device,&h,sizeof(h));
        waveOutClose(device);
    }
};

enum Kind { Block, Armor, TNT, Supply };
struct Brick {
    int hp=0, maxHp=0, tint=0;
    Kind kind=Block;
    float detonate=0,flash=0;
};
struct Ball {
    float x=0,y=0,vx=0,vy=0;
    float offset=0,angle=0;
    bool stuck=true;
    std::array<Point,8> trail{};
    int count=0, head=0;
};
struct Drop { float x,y; Power type; };
struct Spark { float x,y,vx,vy,life; Color color; };
struct Label { float x,y,life; Color color; wstring value; };
enum class Mode { Play, Paused, Settings, Won, Over };

Rect cell(int index) {
    return box(gridX+(index%columns)*pitchX,gridY+(index/columns)*pitchY,pitchX-5,pitchY-5);
}
wstring number(long long n) {
    auto s=to_wstring(n);
    for (int i=int(s.size())-3;i>0;i-=3) s.insert(size_t(i),1,L'.');
    return s;
}

struct Match {
    Mode mode=Mode::Play;
    std::mt19937 random{unsigned(Clock::now().time_since_epoch().count())};
    Audio sound;
    int theme=0, quality=1, level=1, lives=3, combo=0, remaining=0, untilDrop=2;
    int shieldHits=0, magnetHits=0, trailStep=0;
    bool keyLeft=false,keyRight=false,keyFire=false,mouseFire=false;
    long long score=0, best=0;
    float paddle=350, paddleW=130, cooldown=0, flash=0, impact=0, time=0;
    std::array<float,PowerCount> buffs{};
    std::array<int,PowerCount> streak{};
    std::array<StoredSkill,slotCount> reserve{};
    std::array<Brick,rows*columns> bricks{};
    vector<Drop> drops;
    vector<Ball> balls;
    vector<Point> lasers;
    vector<Spark> sparks;
    vector<Label> labels;
    unsigned revision=0;
    float roll() { return std::generate_canonical<float,24>(random); }
    float speed() const { return std::min(930.f,550.f+25*(level-1)); }
    const Theme& style() const { return themes[theme]; }
    const Stage& stage() const { return stages[(level-1)%std::size(stages)]; }
    void resetInput() { keyLeft=keyRight=keyFire=mouseFire=false; }
    void add(long long points) {
        score+=points;
        best=std::max(best,score);
    }
    void serve() {
        Ball b;
        b.x=paddle;
        b.y=paddleTop-radius-1;
        b.angle=(roll()<.5f?-1.f:1.f)*(.12f+roll()*.16f);
        balls.assign(1,b);
    }
    void begin(bool restart=false) {
        if (restart) { score=0; level=1; lives=3; reserve.fill({}); }
        mode=Mode::Play;
        combo=remaining=shieldHits=magnetHits=trailStep=0;
        untilDrop=2;
        paddle=350;
        paddleW=130;
        cooldown=flash=impact=time=0;
        resetInput();
        buffs.fill(0);
        streak.fill(0);
        for (auto& slot:reserve) slot.glow=0;
        bricks.fill({});
        lasers.clear();
        drops.clear();
        sparks.clear();
        labels.clear();
        balls.reserve(maxBalls);
        sparks.reserve(320);
        for (int row=0;row<rows;row++) {
            const auto& line=stage().pattern[row];
            for (int col=0;col<int(line.size());col++) {
                char code=line[col];
                if (code=='.') continue;
                auto& brick=bricks[row*columns+col];
                brick.hp=1;
                if (code=='A' || code=='S') {
                    brick.kind=Armor;
                    brick.hp=code=='S'||level>12 ? 3:2;
                } else if (code=='X') {
                    brick.kind=TNT;
                    brick.tint=5;
                } else if (code=='+') {
                    brick.kind=Supply;
                    brick.tint=2;
                } else brick.tint=code-'0';
                brick.maxHp=brick.hp;
                ++remaining;
            }
        }
        ++revision;
        serve();
    }
    void movePaddle(float x) {
        paddle=clamp(x,paddleW*.5f+6,arenaW-paddleW*.5f-6);
        for (auto& b:balls) if (b.stuck) {
            b.offset=clamp(b.offset,-paddleW*.5f+6,paddleW*.5f-6);
            b.x=paddle+b.offset;
            b.y=paddleTop-radius-1;
        }
    }
    void direct(Ball& ball,float angle) {
        ball.vx=std::sin(angle)*speed();
        ball.vy=-std::cos(angle)*speed();
        float minVy=speed()*.24f;
        if (std::abs(ball.vy)<minVy) {
            ball.vy=std::copysign(minVy,ball.vy);
            ball.vx=std::copysign(std::sqrt(speed()*speed()-minVy*minVy),ball.vx);
        }
        ball.stuck=false;
    }
    void launchBalls() {
        bool any=false;
        for (auto& b:balls) if (b.stuck) {
            direct(b,b.angle);
            any=true;
        }
        if (any) sound.play(Bounce);
        cooldown=std::min(cooldown,.24f);
    }
    void burst(float x,float y,Color color,int amount) {
        const size_t limit=quality==0?48:quality==1?160:320;
        if (quality==0) amount/=3;
        else if (quality==2) amount*=2;
        for (int i=0;i<amount && sparks.size()<limit;i++) {
            float angle=roll()*pi*2, v=90+roll()*190;
            sparks.push_back({x,y,std::cos(angle)*v,std::sin(angle)*v-32,.26f+roll()*.20f,color});
        }
    }
    void label(float x,float y,Color color,wstring value) {
        if (labels.size()>=14) labels.erase(labels.begin());
        labels.push_back({clamp(x,72.f,arenaW-72),y,.75f,color,std::move(value)});
    }
    void drop(float x,float y,float chance,bool guaranteed=false) {
        if (!guaranteed) {
            if (drops.size()>=6) return;
            if (--untilDrop>0 && roll()>=chance) return;
        }
        untilDrop=4;
        float total=0;
        std::array<float,PowerCount> weight{};
        for (int id=0;id<PowerCount;id++) {
            if ((id==Life && lives>=5) || (id==Multi && balls.size()>=maxBalls)) continue;
            weight[id]=(id==Life && lives==1) ? 8.f : types[id].weight*(buffs[id]>0?.45f:1.f);
            total+=weight[id];
        }
        float pick=roll()*total;
        int id=0;
        while (id<PowerCount-1 && pick>=weight[id]) pick-=weight[id++];
        x=clamp(x,28.f,arenaW-28);
        for (size_t i=0;i<drops.size();i++) {
            auto neighbor=std::find_if(drops.begin(),drops.end(),[=](Drop f){ return std::abs(x-f.x)<56 && std::abs(y-f.y)<27; });
            if (neighbor==drops.end() || neighbor->y+28>paddleY-60) break;
            y=neighbor->y+28;
        }
        drops.push_back({x,y,Power(id)});
    }
    void expire(Power power) {
        buffs[power]=0;
        streak[power]=0;
        if (power==Shield) shieldHits=0;
        if (power==Magnet) magnetHits=0;
    }
    void showPower(Color color,const wchar_t* message) {
        // Khi nhặt hoặc dùng liên tiếp, xếp các thông báo cũ lên trên bệ.
        float x=clamp(paddle,72.f,arenaW-72);
        float y=paddleTop-36;
        for (auto it=labels.rbegin();it!=labels.rend();++it) {
            if (it->y<paddleTop-120 || std::abs(it->x-x)>150) continue;
            y=it->y=std::min(it->y,y-24);
            if (y<paddleTop-116) it->life=0;
        }
        label(x,paddleTop-36,color,message);
    }
    void storeSkill(Power power) {
        // Luôn tìm loại đã có trước khi xét ô trống. Phím của các ô khác giữ nguyên.
        auto found=std::find_if(reserve.begin(),reserve.end(),[power](const auto& s){return s.power==power;});
        if (found==reserve.end())
            found=std::find_if(reserve.begin(),reserve.end(),[](const auto& s){return !s.charges;});
        if (found==reserve.end() || found->charges==maxCharges) {
            showPower(0xffd68e,found==reserve.end()?L"Hết ô dự trữ":L"Đã đủ 2 lượt");
            return;
        }
        found->power=power;
        ++found->charges;
        found->glow=1.f;
        showPower(types[power].color,L"+1 dự trữ");
    }
    void pickup(Power power) {
        add(125);
        if (types[power].duration>0) {
            if (!buffs[power]) streak[power]=0;
            if (++streak[power]==pickupsPerCharge) {
                streak[power]=0;
                storeSkill(power);
            }
        }
        applyPower(power);
    }
    bool useSkill(int index) {
        if (mode!=Mode::Play || index<0 || index>=slotCount) return false;
        auto& slot=reserve[index];
        if (!slot.charges) return false;
        // Dùng skill làm mới hiệu ứng, không tính là nhặt buff và không cộng điểm.
        applyPower(slot.power);
        if (!--slot.charges) slot={};
        else slot.glow=.35f;
        return true;
    }
    void applyPower(Power power) {
        const auto& type=types[power];
        sound.play(PowerTone);
        showPower(type.color,type.label);
        burst(paddle,paddleY,type.color,16);
        buffs[power]=type.duration;
        switch (power) {
        case Multi: {
            if (balls.empty() || balls.size()>=maxBalls) break;
            launchBalls();
            auto it=std::find_if(balls.begin(),balls.end(),[](const Ball& b){ return b.vy<0; });
            Ball original=it==balls.end()?balls.front():*it;
            float direction=std::atan2(original.vx,-original.vy);
            for (float d:{-.36f,.36f}) {
                if (balls.size()>=maxBalls) break;
                Ball b;
                b.x=original.x;
                b.y=original.y;
                direct(b,direction+d);
                balls.push_back(b);
            }
            break;
        }
        case Laser: cooldown=.05f; break;
        case Shield: shieldHits=2; break;
        case Life: if (lives<5) ++lives; else add(125); break;
        case Magnet: magnetHits=2; break;
        default: break;
        }
    }
    void damage(int index,int amount,bool chained=false) {
        auto& brick=bricks[index];
        if (!brick.hp) return;
        brick.hp=std::max(0,brick.hp-amount);
        ++revision;
        Point p=middle(cell(index));
        if (brick.hp) {
            brick.flash=.09f;
            sound.play(BrickTone);
            return;
        }
        --remaining;
        ++combo;
        constexpr int basePoints[]={100,180,220,140};
        int points=basePoints[brick.kind]*std::min(8,1+(combo-1)/3);
        add(points);
        Color color=brick.kind==Armor ? 0xe2e8f0:style().colors[brick.tint];
        if (brick.kind==TNT) {
            impact=.18f;
            burst(p.x,p.y,0xffb067,21);
            sound.play(Boom);
            drop(p.x,p.y,chained?.25f:.55f);
            // Nổ dây chuyền lần lượt ở các ô kề, tránh xếp một ô hai lần.
            int row=index/columns, col=index%columns;
            for (int y=std::max(0,row-1);y<=std::min(rows-1,row+1);y++) {
                for (int x=std::max(0,col-1);x<=std::min(columns-1,col+1);x++) {
                    auto& other=bricks[y*columns+x];
                    if (other.hp && !other.detonate) other.detonate=.05f+.02f*(std::abs(row-y)+std::abs(col-x));
                }
            }
        } else {
            burst(p.x,p.y,color,chained?4:8);
            if (!chained) {
                sound.play(BrickTone);
                if (quality) label(p.x,p.y,color,L"+"+to_wstring(points));
            }
            if (brick.kind==Supply) drop(p.x,p.y,1,true);
            else drop(p.x,p.y,chained?.15f:brick.kind==Armor?.45f:.32f);
        }
        if (combo==4 || combo==8 || combo==14 || (combo>18 && combo%8==0))
            label(350,p.y+26,0xffdc8a,L"COMBO ×"+to_wstring(combo));
    }
    void collide(Ball& b) {
        int top=std::max(0,int(std::floor((b.y-radius-gridY)/pitchY)));
        int bottom=std::min(rows-1,int(std::floor((b.y+radius-gridY)/pitchY)));
        if (top>bottom) return;
        int first=std::max(0,int(std::floor((b.x-radius-gridX)/pitchX)));
        int last=std::min(columns-1,int(std::floor((b.x+radius-gridX)/pitchX)));
        for (int row=top;row<=bottom;row++) for (int col=first;col<=last;col++) {
            int index=row*columns+col;
            if (!bricks[index].hp) continue;
            Rect r=cell(index);
            float dx=b.x-clamp(b.x,r.left,r.right), dy=b.y-clamp(b.y,r.top,r.bottom);
            if (dx*dx+dy*dy>radius*radius) continue;
            damage(index,buffs[Fire]>0?2:1);
            if (buffs[Fire]>0 && !bricks[index].hp) continue;
            float l=b.x-r.left, rt=r.right-b.x, t=b.y-r.top, bt=r.bottom-b.y;
            if (std::min(l,rt)<std::min(t,bt)) {
                b.x=l<rt?r.left-radius-.1f:r.right+radius+.1f;
                b.vx=l<rt?-std::abs(b.vx):std::abs(b.vx);
            } else {
                b.y=t<bt?r.top-radius-.1f:r.bottom+radius+.1f;
                b.vy=t<bt?-std::abs(b.vy):std::abs(b.vy);
            }
            return;
        }
    }
    void advance(Ball& b) {
        if (b.stuck) return;
        if (trailStep==0 && quality>0) {
            b.trail[b.head]={b.x,b.y};
            b.head=(b.head+1)%8;
            b.count=std::min(8,b.count+1);
        }
        const float dt=buffs[Slow]>0 ? tick*.82f:tick;
        const float previous=b.y;
        b.x+=b.vx*dt;
        b.y+=b.vy*dt;
        constexpr float edge=4+radius;
        if (b.x<=edge || b.x>=arenaW-edge) {
            b.vx=b.x<=edge?std::abs(b.vx):-std::abs(b.vx);
            b.x=clamp(b.x,edge,arenaW-edge);
            sound.play(WallTone);
        }
        if (b.y<=edge) {
            b.y=edge;
            b.vy=std::abs(b.vy);
            sound.play(WallTone);
        }
        float half=paddleW/2;
        if (b.vy>0 && previous+radius<=paddleTop+.5f && b.y+radius>=paddleTop && std::abs(b.x-paddle)<=half+radius*.7f) {
            b.y=paddleTop-radius-.1f;
            float offset=clamp((b.x-paddle)/half,-1.f,1.f);
            if (std::abs(offset)<.055f) offset=std::copysign(.055f,b.vx);
            b.angle=offset*1.12f;
            direct(b,b.angle);
            combo=0;
            flash=.13f;
            sound.play(Bounce);
            if (magnetHits) {
                b.stuck=true;
                b.count=0;
                b.offset=clamp(b.x-paddle,-half+6,half-6);
                if (!--magnetHits) expire(Magnet);
                return;
            }
        }
        constexpr float shieldY=arenaH-14;
        if (shieldHits && b.vy>0 && previous+radius<=shieldY+.5f && b.y+radius>=shieldY) {
            b.y=shieldY-radius-.1f;
            b.vy=-std::abs(b.vy);
            if (!--shieldHits) expire(Shield);
            sound.play(Bounce);
            burst(b.x,b.y,types[Shield].color,10);
        }
        collide(b);
    }
    void updateLaser(Point& beam) {
        beam.y-=980*tick;
        int row=int(std::floor((beam.y-gridY)/pitchY));
        if (row<0 || row>=rows) return;
        for (int c=0;c<columns;c++) {
            int index=row*columns+c;
            if (!bricks[index].hp) continue;
            auto r=cell(index);
            if (beam.x>=r.left-3 && beam.x<=r.right+3 && beam.y<=r.bottom) {
                damage(index,1);
                beam.y=-30;
                return;
            }
        }
    }
    void update() {
        if (mode!=Mode::Play) return;
        time+=tick;
        trailStep=(trailStep+1)%4;
        flash=std::max(0.f,flash-tick);
        impact=std::max(0.f,impact-tick);
        for (int i=0;i<PowerCount;i++)
            if (buffs[i]>0 && (buffs[i]-=tick)<=0) expire(Power(i));
        for (auto& slot:reserve) slot.glow=std::max(0.f,slot.glow-tick);
        paddleW+=((buffs[Wide]?182.f:130.f)-paddleW)*tick*14;
        movePaddle(paddle+(int(keyRight)-int(keyLeft))*arenaW*1.35f*tick);
        if (buffs[Laser] && std::any_of(balls.begin(),balls.end(),[](const Ball& b){return !b.stuck;})) {
            cooldown-=tick;
            if (cooldown<=0) {
                for (float sign:{-1.f,1.f}) lasers.push_back({paddle+sign*(paddleW/2-9),paddleTop-8});
                sound.play(Zap);
                cooldown=(mouseFire||keyFire)?.24f:.62f;
            }
        }
        for (int i=0;i<int(bricks.size());i++) {
            auto& b=bricks[i];
            if (!b.hp) continue;
            if (b.flash>0) b.flash=std::max(0.f,b.flash-tick);
            if (b.detonate>0 && (b.detonate-=tick)<=0) damage(i,3,true);
        }
        for (auto& beam:lasers) updateLaser(beam);
        std::erase_if(lasers,[](Point p){return p.y<0;});
        for (auto& item:drops) {
            item.y+=198.65f*tick;
            if (item.y>=paddleTop-15 && item.y<=paddleY+25 && std::abs(item.x-paddle)<=paddleW/2+25) {
                pickup(item.type);
                item.y=arenaH+40;
            }
        }
        std::erase_if(drops,[](Drop item){return item.y>arenaH+30;});
        for (auto& b:balls) advance(b);
        std::erase_if(balls,[](const Ball& b){return b.y>arenaH+radius+8;});
        for (auto& s:sparks) {
            s.life-=tick;
            s.x+=s.vx*tick;
            s.y+=s.vy*tick;
            s.vy+=320*tick;
        }
        std::erase_if(sparks,[](const Spark& s){return s.life<=0;});
        for (auto& s:labels) { s.life-=tick; s.y-=59*tick; }
        std::erase_if(labels,[](const Label& s){return s.life<=0;});
        if (!remaining) {
            mode=Mode::Won;
            add(1000LL*level);
            sound.play(Clear);
            resetInput();
        } else if (balls.empty()) {
            combo=0;
            sound.play(Lost);
            if (--lives==0) {
                mode=Mode::Over;
                resetInput();
            } else {
                expire(Laser);
                expire(Fire);
                lasers.clear();
                serve();
                label(350,435,0xffa4c4,L"Còn "+to_wstring(lives)+L" mạng");
            }
        }
    }
};

Color shade(Color c,float k) {
    auto channel=[=](int shift) { return unsigned(std::min(255.f,((c>>shift)&255)*k))<<shift; };
    return channel(16)|channel(8)|channel(0);
}
enum Action { Back=1, Pause, Manage, SoundButton, Full, Continue, Restart, Next, CloseSettings,
              ToggleSync, KeySettings, ResetKeys, ThemeFirst=20, RateFirst=30, QualityFirst=40,
              BindFirst=50, UseFirst=60 };
constexpr float boardTop=126, layoutH=924;
using Bindings=std::array<int,slotCount>;
constexpr Bindings defaults={'1','2','3','4'};
constexpr const wchar_t* keyFields[]={L"SkillKey1",L"SkillKey2",L"SkillKey3",L"SkillKey4"};
bool canBind(int key) {
    if (key=='A' || key=='D' || key=='P' || key=='M') return false;
    return (key>='A' && key<='Z') || (key>='0' && key<='9') ||
           (key>=VK_NUMPAD0 && key<=VK_NUMPAD9);
}
wstring keyName(int key) {
    if (key>=VK_NUMPAD0 && key<=VK_NUMPAD9) return L"N"+to_wstring(key-VK_NUMPAD0);
    return wstring(1,wchar_t(key));
}
class NeonWindow final : public Window {
    Preferences prefs{L"NeonBreaker"};
    Match game;
    Mode previous=Mode::Play;
    int rate=1, measured=0, hovered=0;
    Bindings bindings=defaults;
    bool keyPage=false;
    int captureSlot=-1;
    wstring keyNotice;
    bool fromLibrary=false, sessionMute=false;
    bool resetClock=true;
    long long savedScore=0;
    vector<std::pair<int,Rect>> controls;
    ComPtr<ID2D1BitmapRenderTarget> layer;
    ComPtr<ID2D1Bitmap> layerImage;
    unsigned cachedRevision=0;
    float originX() const { return (width-arenaW)/2; }
    float originY() const { return (height-layoutH)/2; }
    float logicalScale(float w,float h) const override { return std::min(w/746.f,h/layoutH); }
    Point local() const { return {pointer.x-originX(),pointer.y-originY()}; }
    int hit() const {
        auto p=local();
        for (const auto& [id,r]:controls) if (inside(r,p)) return id;
        return 0;
    }
    bool clickable() const override { return hit()!=0; }
    void discardImages() override {
        layerImage.Reset();
        layer.Reset();
    }
    void resized() override {
        discardImages();
        controls.clear();
        resetClock=true;
    }
    void saveScore() {
        if (game.best<=savedScore) return;
        long long high=std::max<long long>(game.best,prefs.read(L"Best"));
        if (prefs.save(L"Best",int(std::min(high,2147483647LL)))) savedScore=high;
    }
    void changeMode(Mode mode) {
        game.mode=mode;
        keyPage=false;
        captureSlot=-1;
        keyNotice.clear();
        controls.clear();
        game.resetInput();
        if (GetCapture()==hwnd) ReleaseCapture();
        resetClock=true;
        if (mode!=Mode::Play) saveScore();
        repaint();
    }
    void pause() {
        if (game.mode==Mode::Play) changeMode(Mode::Paused);
        else if (game.mode==Mode::Paused) changeMode(Mode::Play);
    }
    void settings() {
        if (keyPage) {
            keyPage=false;
            captureSlot=-1;
            keyNotice.clear();
            controls.clear();
            repaint();
        } else if (game.mode==Mode::Settings) changeMode(previous);
        else {
            previous=game.mode==Mode::Play ? Mode::Paused : game.mode;
            changeMode(Mode::Settings);
        }
    }
    void readBindings() {
        Bindings saved{};
        for (int i=0;i<slotCount;i++) {
            saved[i]=prefs.read(keyFields[i],defaults[i]);
            if (!canBind(saved[i]) || std::find(saved.begin(),saved.begin()+i,saved[i])!=saved.begin()+i) return;
        }
        bindings=saved;
    }
    void bindKey(int key) {
        if (key==VK_ESCAPE) {
            captureSlot=-1;
            keyNotice.clear();
        } else if (!canBind(key)) {
            keyNotice=L"Phím không hợp lệ hoặc đã dành cho điều khiển game.";
        } else {
            auto used=std::find(bindings.begin(),bindings.end(),key);
            if (used!=bindings.end() && used!=bindings.begin()+captureSlot) {
                keyNotice=L"Phím "+keyName(key)+L" đang gắn với ô "+to_wstring(used-bindings.begin()+1)+L". Chọn phím khác.";
            } else if (!prefs.save(keyFields[captureSlot],key)) {
                keyNotice=L"Không lưu được phím. Kiểm tra quyền ghi native.ini.";
            } else {
                bindings[captureSlot]=key;
                captureSlot=-1;
                keyNotice.clear();
            }
        }
        repaint();
    }
    void activate(int id) {
        if (id==Back) {
            if (game.mode==Mode::Play && (game.score>0 || (!game.balls.empty() && !game.balls[0].stuck))) {
                changeMode(Mode::Paused);
                if (MessageBoxW(hwnd,L"Kết thúc ván đang chơi?",L"Neon Breaker",MB_ICONQUESTION|MB_YESNO)!=IDYES) return;
            }
            PostMessageW(hwnd,WM_CLOSE,0,0);
            return;
        }
        switch (id) {
        case Full: toggleFullscreen(); break;
        case SoundButton:
            game.sound.muted=!game.sound.muted;
            if (game.sound.muted) game.sound.stop();
            else game.sound.play(PowerTone);
            if (!sessionMute) prefs.save(L"Muted",game.sound.muted);
            break;
        case Pause: case Continue: pause(); break;
        case Manage: case CloseSettings: settings(); break;
        case KeySettings:
            keyPage=true;
            controls.clear();
            break;
        case ResetKeys: {
            captureSlot=-1;
            bool saved=true;
            for (int i=0;i<slotCount;i++) saved&=prefs.save(keyFields[i],defaults[i]);
            bindings=defaults;
            keyNotice=saved?L"":L"Không lưu được phím mặc định.";
            break;
        }
        case Next: case Restart:
            saveScore();
            if (id==Next) game.level++;
            game.begin(id==Restart);
            changeMode(Mode::Play);
            break;
        case ToggleSync:
            vsync=!vsync;
            prefs.save(L"VSync",vsync);
            resetDevice();
            resetClock=true;
            break;
        default:
            if (id>=ThemeFirst && id<ThemeFirst+4) {
                game.theme=id-ThemeFirst;
                ++game.revision;
                prefs.save(L"Theme",game.theme);
            } else if (id>=RateFirst && id<RateFirst+5) {
                rate=id-RateFirst;
                prefs.save(L"Rate",rate);
            } else if (id>=QualityFirst && id<QualityFirst+3) {
                game.quality=id-QualityFirst;
                prefs.save(L"Quality",game.quality);
            } else if (id>=BindFirst && id<BindFirst+slotCount) {
                captureSlot=captureSlot==id-BindFirst?-1:id-BindFirst;
                keyNotice.clear();
            } else if (id>=UseFirst && id<UseFirst+slotCount) {
                game.useSkill(id-UseFirst);
            }
        }
        repaint();
    }
    void control(int id,Rect r,const wstring& label,bool active=false,int size=16) {
        controls.emplace_back(id,r);
        auto& t=game.style();
        bool over=inside(r,local());
        fill(r,active?t.accent:over?shade(t.panel,1.32f):t.panel,12);
        border(inset(r,.5f),over?white:t.accent,12,over?1.5f:1.f,active?.75f:.39f);
        text(r,label,size,active?0x10162b:white,650);
    }
    void iconButton(int id,float x,wchar_t glyph) {
        Rect r=box(x,9,42,42);
        controls.emplace_back(id,r);
        if (inside(r,local())) fill(r,game.style().accent,12,.16f);
        icon(r,glyph,19,game.style().accent);
    }
    void drawTop() {
        const auto& t=game.style();
        controls.clear();
        Rect back=box(0,9,120,42);
        controls.emplace_back(Back,back);
        if (inside(back,local())) fill(back,t.accent,12,.13f);
        icon(box(0,9,34,42),0xe72b,17,t.accent);
        text(box(38,9,78,42),fromLibrary?L"Thư viện":L"Thoát",16,white,600,left);
        text(box(205,7,290,44),L"NEON BREAKER",21,white,850);
        iconButton(SoundButton,520,game.sound.muted?0xe74f:0xe767);
        iconButton(Manage,566,0xe713);
        if (game.mode==Mode::Play || game.mode==Mode::Paused)
            iconButton(Pause,612,game.mode==Mode::Play?0xe769:0xe768);
        iconButton(Full,658,fullscreen?0xe73f:0xe740);
        const wchar_t* headers[]={L"ĐIỂM",L"KỶ LỤC",L"COMBO",L"MÀN",L"MẠNG"};
        const wstring values[]={number(game.score),number(game.best),L"×"+to_wstring(std::max(1,game.combo)),
                                to_wstring(game.level),to_wstring(game.lives)};
        Color valuesColor[]={t.accent,0xffdf9b,0xffaac7,0xbcffde,0xffc2e3};
        for (int i=0;i<5;i++) {
            float x=i*142.f;
            auto r=box(x,60,132,55);
            fill(r,t.panel,game.theme==2?5:15,.86f);
            border(r,t.accent,game.theme==2?5:15,1,.29f);
            text(box(x,63,132,19),headers[i],12,0xdbe6fa,650);
            text(box(x,78,132,32),values[i],values[i].size()>9?16:21,valuesColor[i],750);
        }
    }
    void drawBrick(int index) {
        auto& b=game.bricks[index];
        if (!b.hp) return;
        Rect r=cell(index);
        auto p=middle(r);
        float corner=game.theme==2?2:6;
        Color c=game.style().colors[b.tint];
        if (b.kind==Armor) c=0xadc3de;
        if (b.kind==TNT) c=0xe63a5e;
        if (game.quality>0) fill(inset(r,-2),c,corner+2,.16f);
        gradient(r,c,shade(c,.41f),corner);
        fill(inset(box(r.left,r.top,55,12),1.5f),white,corner,.15f);
        line({r.left+7,r.top+2},{r.right-7,r.top+2},white,1.5f,.65f);
        border(inset(r,.5f),b.kind==TNT?0xffdf78:white,corner,1.25f,b.kind==TNT?.95f:.58f);
        if (b.kind==TNT) text(r,L"TNT",12,white,850);
        if (b.kind==Supply) {
            fill(box(p.x-8,p.y-8,16,16),0x312036,4);
            line({p.x-5,p.y},{p.x+5,p.y},0xffef9d,2.5f);
            line({p.x,p.y-5},{p.x,p.y+5},0xffef9d,2.5f);
        }
        if (b.kind==Armor) {
            for (int i=0;i<b.hp;i++) circle({p.x+8*(i-(b.hp-1)*.5f),p.y},2.5f,0x1c2f49);
            if (b.hp<b.maxHp) {
                line({r.left+9,r.top},{r.left+14,p.y},0x15243f,2);
                line({r.left+14,p.y},{r.left+8,r.bottom},0x15243f,2);
            }
        }
    }
    void drawBricks() {
        // Lưu cả lưới ở đúng độ phân giải. Chỉ vẽ lại khi có thay đổi.
        constexpr float layerHeight=303;
        if (!layer) {
            D2D1_SIZE_F logical{arenaW,layerHeight};
            D2D1_SIZE_U pixels{UINT(std::ceil(arenaW*scale)),UINT(std::ceil(layerHeight*scale))};
            target->CreateCompatibleRenderTarget(&logical,&pixels,nullptr,D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE,&layer);
        }
        if (layer && (!layerImage || cachedRevision!=game.revision)) {
            auto* saved=target;
            target=layer.Get();
            target->BeginDraw();
            target->Clear(D2D1::ColorF(0u,0.f));
            for (int i=0;i<rows*columns;i++) drawBrick(i);
            HRESULT result=target->EndDraw();
            target=saved;
            layerImage.Reset();
            if (SUCCEEDED(result)) layer->GetBitmap(&layerImage);
            cachedRevision=game.revision;
        }
        if (layerImage) target->DrawBitmap(layerImage.Get(),box(0,0,arenaW,layerHeight));
        else for (int i=0;i<rows*columns;i++) drawBrick(i);
        for (int i=0;i<rows*columns;i++) {
            auto& b=game.bricks[i];
            if (b.hp && (b.flash>0 || b.detonate>0)) fill(cell(i),white,6,.5f);
        }
    }
    void drawField() {
        const auto& t=game.style();
        Rect area=box(0,0,arenaW,arenaH);
        gradient(area,t.sky,t.floor,20);
        if (game.quality>0) {
            if (game.theme==1 || game.theme==2) {
                int step=game.theme==2?6:35;
                for (float y=step;y<arenaH-6;y+=step) line({7,y},{693,y},t.accent,1,.055f);
                if (game.theme==1)
                    for (float x=35;x<arenaW;x+=35) line({x,0},{x,arenaH},t.accent,1,.055f);
            } else {
                for (int i=0;i<51;i++)
                    circle({float(16+(i*i*73+i*37)%668),float(32+(i*131)%620)},i%4?1:1.7f,white,.22f);
                for (int i=0;i<5;i++) {
                    auto ring=D2D1::Ellipse({362,478},142.f+i*43,79.f+i*28);
                    target->DrawEllipse(ring,ink(t.accent,.055f),1.4f);
                }
            }
        }
        border(area,t.accent,20,1.6f,.7f);
        text(box(19,8,502,32),L"MÀN "+to_wstring(game.level)+L"   /   "+game.stage().name,14,t.accent,750,left);
        text(box(532,8,148,32),measured?to_wstring(measured)+L" FPS":L"— FPS",14,0xb1ffda,700,right);
        drawBricks();
        if (game.impact>0 && game.quality) border(inset(area,3),0xff966c,18,4,game.impact*3);
        if (game.shieldHits) {
            line({10,671},{690,671},types[Shield].color,9,.28f);
            line({10,671},{690,671},0xe8d5ff,2.8f);
        }
        for (auto p:game.lasers) {
            fill(box(p.x-5,p.y-10,10,23),0xff4689,5,.35f);
            fill(box(p.x-2,p.y-9,4,20),0xffcae7,2);
        }
        for (auto& s:game.sparks) circle({s.x,s.y},3.1f,s.color,std::min(1.f,s.life*3));
        for (auto item:game.drops) {
            auto& type=types[item.type];
            auto rect=box(item.x-27,item.y-12,54,24);
            fill(inset(rect,-3),type.color,14,.2f);
            fill(rect,0x131126,11);
            border(rect,type.color,11,2);
            text(rect,type.code,12,type.color,800);
        }
        bool waiting=false;
        for (auto& b:game.balls) {
            Color ball=game.buffs[Fire]?0xff8d50:t.accent;
            if (b.stuck && game.mode==Mode::Play) {
                waiting=true;
                for (int i=1;i<=6;i++) {
                    float distance=radius+i*13;
                    float x=b.x+distance*std::sin(b.angle),y=b.y-distance*std::cos(b.angle);
                    if (x<13.5f) x=27-x;
                    else if (x>686.5f) x=1373-x;
                    circle({x,y},2.6f,white,1-.11f*i);
                }
            } else if (game.quality>0) {
                for (int i=0;i<b.count;i++) {
                    float ratio=(i+1)/9.f;
                    circle(b.trail[(b.head+8-b.count+i)%8],ratio*9,ball,ratio*.5f);
                }
            }
            if (game.quality>0) {
                circle({b.x,b.y},19,ball,.09f);
                circle({b.x,b.y},14,ball,.25f);
            }
            circle({b.x,b.y},radius,ball);
            circle({b.x-1,b.y-1},6.6f,white);
        }
        Color accent=game.buffs[Laser]?types[Laser].color:game.magnetHits?types[Magnet].color:t.accent;
        float x=game.paddle-game.paddleW*.5f;
        Rect bar=box(x,paddleTop,game.paddleW,16);
        if (game.buffs[Laser]) {
            for (float edge:{bar.left+9,bar.right-9}) fill(box(edge-3,paddleTop-10,6,15),accent,2);
        }
        fill(inset(bar,-5),accent,12,.21f);
        fill(bar,game.flash>0?white:0x0f112b,8);
        border(bar,accent,8,2.3f);
        fill(inset(bar,5),accent,4);
        fill(box(game.paddle-23,paddleTop+6,46,4),white,2);
        if (waiting && game.balls.size()==1 && game.mode==Mode::Play) {
            text(box(65,481,570,36),L"Nhấp chuột hoặc nhấn Space để phóng bóng",17,white,600);
        }
        for (auto& l:game.labels) {
            float opacity=std::min(1.f,l.life*3.5f);
            text(box(l.x-90,l.y-12,180,30),l.value,16,0x100e28,800,center,opacity);
            text(box(l.x-90,l.y-14,180,30),l.value,16,l.color,800,center,opacity);
        }
    }
    void drawReserve() {
        const auto& t=game.style();
        text(box(0,821,82,46),L"DỰ TRỮ",15,t.accent,750,left);
        for (int i=0;i<slotCount;i++) {
            const auto& slot=game.reserve[i];
            float x=84.f+156*i;
            auto r=box(x,821,148,46);
            bool full=slot.charges>0;
            bool over=full && inside(r,local());
            Color tone=full?types[slot.power].color:t.accent;
            if (full) controls.emplace_back(UseFirst+i,r);
            fill(r,t.panel,11,full?.95f:.56f);
            if (full) fill(r,tone,11,(over?.17f:.045f)+.17f*slot.glow);
            border(inset(r,.65f),tone,11,over?2.f:1.25f,full?.62f+slot.glow*.38f:.27f);
            auto key=box(x+8,830,29,28);
            fill(key,tone,7,full?1.f:.17f);
            text(key,keyName(bindings[i]),15,full?0x10162b:tone,800);
            if (full) {
                text(box(x+40,821,80,46),types[slot.power].label,14,white,650);
                text(box(x+116,821,29,46),L"×"+to_wstring(slot.charges),15,tone,800);
            } else {
                text(box(x+40,821,94,46),L"Trống",14,0xbac7de,500);
            }
        }
    }
    void drawBuffs() {
        int count=0;
        for (float time:game.buffs) if (time>0) ++count;
        if (!count) {
            text(box(0,872,700,44),L"Chuột hoặc A/D di chuyển    •    P tạm dừng    •    F2 đổi phím dự trữ",15,0xd3daf3,500);
            return;
        }
        float gap=8, w=std::min(180.f,(700-(count-1)*gap)/count);
        float x=(700-count*w-(count-1)*gap)/2;
        for (int i=0;i<PowerCount;i++) {
            if (game.buffs[i]<=0) continue;
            auto& type=types[i];
            fill(box(x,875,w,39),game.style().panel,10);
            wstring name=count>4 ? type.code:type.label;
            if (i==Magnet) name+=L"×"+to_wstring(game.magnetHits);
            if (i==Shield) name+=L"×"+to_wstring(game.shieldHits);
            text(box(x+3,875,w-6,26),name+L"  "+to_wstring(int(std::ceil(game.buffs[i])))+L"s",count>4?12:14,type.color,700);
            // Ba vạch thể hiện số lần nhặt. Thanh dài bên phải là thời gian còn lại.
            for (int j=0;j<pickupsPerCharge;j++)
                fill(box(x+9+9*j,901,7,6),type.color,2,j<game.streak[i]?1.f:.23f);
            fill(box(x+41,902,w-50,4),type.color,2,.18f);
            fill(box(x+41,902,(w-50)*game.buffs[i]/type.duration,4),type.color,2);
            x+=w+gap;
        }
    }
    void drawKeySettings() {
        const auto& t=game.style();
        text(box(76,139,548,44),L"Skill dự trữ",28,white,750,left);
        text(box(76,195,548,25),L"Nhặt cùng loại 3 lần khi buff còn hiệu lực để tích 1 lượt.",16,t.accent,650,left);
        text(box(76,224,548,24),L"Ba vạch dưới tên buff cho biết tiến độ. Mỗi loại giữ tối đa 2 lượt.",15,white,500,left);
        text(box(76,251,548,24),L"Giữ lượt qua màn. +2 bóng và +1 mạng có tác dụng tức thì.",15,white,500,left);
        text(box(76,278,548,24),L"Bấm vào ô hoặc nhấn phím để dùng và làm mới hiệu ứng.",15,white,500,left);
        text(box(76,328,548,34),L"Phím tắt",19,white,700,left);
        text(box(76,330,548,32),L"Chọn một ô rồi nhấn phím mới",14,t.accent,550,right);
        for (int i=0;i<slotCount;i++) {
            auto& skill=game.reserve[i];
            float y=374+i*64.f;
            fill(box(76,y,548,55),t.panel,12,.6f);
            text(box(94,y,62,55),L"Ô "+to_wstring(i+1),16,white,700,left);
            bool filled=skill.charges>0;
            text(box(163,y,273,55),filled?wstring(types[skill.power].label)+L"  ×"+to_wstring(skill.charges):L"Trống",
                 16,filled?types[skill.power].color:0xbac7de,600,left);
            int k=bindings[i];
            auto name=k>=VK_NUMPAD0?L"Numpad "+to_wstring(k-VK_NUMPAD0):keyName(k);
            control(BindFirst+i,box(456,y+6,160,43),captureSlot==i?L"Nhấn phím…":name,captureSlot==i);
        }
        text(box(76,643,548,26),keyNotice.empty()?L"Dùng chữ cái, hàng số hoặc bàn phím số. Esc để hủy.":keyNotice,
             15,keyNotice.empty()?t.accent:0xffc397,600);
        text(box(76,674,548,26),L"A, D, P và M đã dùng để điều khiển game.",14,white,500);
        control(ResetKeys,box(76,735,264,48),L"Khôi phục 1, 2, 3, 4");
        control(CloseSettings,box(352,735,272,48),L"Quay lại",true,17);
    }
    void drawSettings() {
        auto& t=game.style();
        fill(box(47,117,606,703),t.sky,22);
        border(box(47,117,606,703),t.accent,22,1.3f,.68f);
        if (keyPage) return drawKeySettings();
        text(box(76,136,330,42),L"Cài đặt",29,white,750,left);
        text(box(323,140,302,34),hardware?L"Direct2D   /   GPU":L"Direct2D   /   Tự động",15,t.accent,600,right);
        text(box(76,192,500,30),L"Giao diện",17,white,650,left);
        for (int i=0;i<4;i++)
            control(ThemeFirst+i,box(76+139*i,230,131,42),themes[i].name,game.theme==i);
        text(box(76,287,500,30),L"Giới hạn FPS",17,white,650,left);
        control(ToggleSync,box(486,284,138,36),vsync?L"VSync   Bật":L"VSync   Tắt",vsync,15);
        for (int i=0;i<5;i++)
            control(RateFirst+i,box(76+111*i,330,103,42),rates[i]?to_wstring(rates[i]):L"Tự do",rate==i);
        text(box(76,385,500,30),L"Hiệu ứng",17,white,650,left);
        const wchar_t* qualities[]={L"Ưu tiên FPS",L"Cân bằng",L"Rực rỡ"};
        for (int i=0;i<3;i++)
            control(QualityFirst+i,box(76+185*i,420,178,42),qualities[i],game.quality==i);
        text(box(76,477,520,32),L"Buff và gạch Tiếp tế",17,white,650,left);
        for (int i=0;i<PowerCount;i++) {
            float x=76+(i%2)*275, y=515+(i/2)*47;
            text(box(x,y,264,20),types[i].label,15,types[i].color,750,left);
            text(box(x,y+18,264,23),types[i].description,14,0xe1e8ff,450,left);
        }
        text(box(76,704,552,26),L"Gạch + luôn rơi buff. Giữ Space hoặc chuột trái để bắn nhanh.",15,t.accent,500,left);
        control(KeySettings,box(76,746,264,48),L"Skill dự trữ và phím");
        control(CloseSettings,box(352,746,272,48),L"Xong",true,17);
    }
    void overlay() {
        if (game.mode==Mode::Play) return;
        controls.clear();
        fill(box(-originX(),-originY(),width,height),0x020514,0,.63f);
        if (game.mode==Mode::Settings) return drawSettings();
        auto& t=game.style();
        bool paused=game.mode==Mode::Paused, won=game.mode==Mode::Won;
        Rect panel=box(112,251,476,384);
        gradient(panel,t.panel,t.sky,24);
        border(panel,t.accent,24,1.5f,.7f);
        wstring heading=paused?L"Tạm nghỉ":won?(game.level==12?L"Chinh phục Nhật Thực!":L"Quét sạch!"):L"Hết mạng!";
        text(box(118,276,464,52),heading,31,white,800);
        text(box(129,328,442,34),L"Màn "+to_wstring(game.level)+L"   /   "+game.stage().name,16,t.accent,650);
        wstring detail=won?L"Thưởng +"+number(game.level*1000LL):L"Kỷ lục "+number(game.best);
        text(box(130,361,440,36),L"Điểm "+number(game.score)+L"     •     "+detail,17,white,550);
        if (paused) {
            control(Continue,box(149,417,402,48),L"Tiếp tục",true,18);
            control(Restart,box(149,478,195,46),L"Chơi lại");
            control(Manage,box(356,478,195,46),L"Cài đặt");
        } else {
            control(won?Next:Restart,box(149,417,402,48),won?(game.level==12?L"Vòng thử thách":L"Màn tiếp theo"):L"Chơi lại",true,18);
            control(Manage,box(149,478,402,46),L"Cài đặt");
        }
        control(Back,box(149,540,402,46),fromLibrary?L"Về thư viện":L"Thoát game");
    }
    void draw() override {
        auto& t=game.style();
        gradient(box(0,0,width,height),t.outer,t.panel,0,true);
        if (!game.theme) {
            target->FillEllipse(D2D1::Ellipse({-width*.07f,64},width*.36f,460),ink(0x618ffb,.14f));
            target->DrawEllipse(D2D1::Ellipse({-width*.07f,64},width*.36f,460),ink(0x94f3ff,.25f),3);
            target->FillEllipse(D2D1::Ellipse({width+40,170},width*.31f,540),ink(0xb980ff,.15f));
            target->DrawEllipse(D2D1::Ellipse({width+40,170},width*.31f,540),ink(0xfbcbff,.16f),3);
        }
        auto origin=D2D1::Matrix3x2F::Translation(originX(),originY())*D2D1::Matrix3x2F::Scale(scale,scale);
        target->SetTransform(origin);
        drawTop();
        target->SetTransform(D2D1::Matrix3x2F::Translation(0,boardTop)*origin);
        drawField();
        target->SetTransform(origin);
        drawReserve();
        drawBuffs();
        overlay();
    }

    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp) override {
        switch (msg) {
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: {
            int id=hit();
            if (hovered!=id) {
                hovered=id;
                repaint();
            }
            if (msg==WM_LBUTTONDOWN && id) { activate(id); return 0; }
            Point p=local();
            if (game.mode==Mode::Play && p.y>=boardTop && p.y<=boardTop+arenaH) {
                game.movePaddle(p.x);
                if (msg==WM_LBUTTONDOWN && p.x>=0 && p.x<=arenaW) {
                    SetCapture(hwnd);
                    game.mouseFire=true;
                    game.launchBalls();
                }
            }
            return 0;
        }
        case WM_CAPTURECHANGED: game.mouseFire=false; return 0;
        case WM_LBUTTONUP:
            game.mouseFire=false;
            if (GetCapture()==hwnd) ReleaseCapture();
            return 0;
        case WM_KEYDOWN:
            if (lp&(1LL<<30)) return 0;
            if (captureSlot>=0) {
                bindKey(int(wp));
                return 0;
            }
            if (wp==VK_ESCAPE || wp=='P') {
                if (game.mode==Mode::Settings) settings();
                else pause();
            } else if (wp=='M') activate(SoundButton);
            else if (wp==VK_F2) settings();
            else if (game.mode==Mode::Play) {
                for (int i=0;i<slotCount;i++)
                    if (wp==WPARAM(bindings[i])) { game.useSkill(i); return 0; }
                if (wp=='A'||wp==VK_LEFT) game.keyLeft=true;
                if (wp=='D'||wp==VK_RIGHT) game.keyRight=true;
                if (wp==VK_SPACE || wp==VK_RETURN) {
                    game.keyFire=true;
                    game.launchBalls();
                }
            } else if (wp==VK_SPACE || wp==VK_RETURN) {
                if (game.mode==Mode::Won) activate(Next);
                else if (game.mode==Mode::Over) activate(Restart);
                else if (game.mode==Mode::Paused) pause();
                else settings();
            }
            return 0;
        case WM_KEYUP:
            if (wp=='A'||wp==VK_LEFT) game.keyLeft=false;
            if (wp=='D'||wp==VK_RIGHT) game.keyRight=false;
            if (wp==VK_SPACE||wp==VK_RETURN) game.keyFire=false;
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wp)==WA_INACTIVE && game.mode==Mode::Play) changeMode(Mode::Paused);
            if (LOWORD(wp)==WA_INACTIVE && captureSlot>=0) {
                captureSlot=-1;
                keyNotice.clear();
                repaint();
            }
            break;
        case WM_ENTERSIZEMOVE: case WM_EXITSIZEMOVE:
            resetClock=true;
            break;
        case WM_CLOSE: saveScore(); break;
        }
        return Window::handle(msg,wp,lp);
    }

    // Chờ bằng bộ hẹn giờ của Windows, thức dậy sớm nếu có phím hoặc chuột.
    void loop() {
        HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,0x00000002,TIMER_ALL_ACCESS);
        if (!timer) timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
        auto last=Clock::now(), next=last, sample=last;
        double accumulator=0;
        int frames=0;
        constexpr double step=1.0/240;
        while (running) {
            MSG msg;
            while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
                if (msg.message==WM_QUIT) running=false;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (!running) break;
            if (game.mode!=Mode::Play || IsIconic(hwnd)) {
                resetClock=true;
                WaitMessage();
                continue;
            }
            auto now=Clock::now();
            if (resetClock) {
                last=next=sample=now;
                accumulator=0;
                frames=measured=0;
                resetClock=false;
            }
            if (now<next) {
                auto nanos=std::chrono::duration_cast<std::chrono::nanoseconds>(next-now).count();
                LARGE_INTEGER delay{};
                delay.QuadPart=-std::max<long long>(1,nanos/100);
                if (timer && SetWaitableTimer(timer,&delay,0,nullptr,nullptr,FALSE))
                    MsgWaitForMultipleObjectsEx(1,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                else MsgWaitForMultipleObjectsEx(0,nullptr,1,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                continue;
            }
            accumulator+=std::min(.075,std::chrono::duration<double>(now-last).count());
            last=now;
            while (accumulator>=step && game.mode==Mode::Play) {
                game.update();
                accumulator-=step;
            }
            if (game.mode!=Mode::Play) saveScore();
            render();
            frames++;
            auto after=Clock::now();
            double period=std::chrono::duration<double>(after-sample).count();
            if (period>=.6) {
                measured=int(std::round(frames/period));
                frames=0;
                sample=after;
            }
            if (rates[rate]) {
                auto interval=std::chrono::nanoseconds(1000000000/rates[rate]);
                next+=std::chrono::duration_cast<Clock::duration>(interval);
                if (after>next+interval) next=after;
            } else next=after;
        }
        if (timer) CloseHandle(timer);
    }
public:
    int run(int mode,const wstring& args) {
        fromLibrary=args.find(L"--library")!=wstring::npos;
        sessionMute=args.find(L"--mute")!=wstring::npos;
        game.best=savedScore=std::max(0,prefs.read(L"Best"));
        game.theme=clamp(prefs.read(L"Theme"),0,3);
        game.quality=clamp(prefs.read(L"Quality",1),0,2);
        game.sound.muted=sessionMute || prefs.read(L"Muted")!=0;
        readBindings();
        rate=clamp(prefs.read(L"Rate",1),0,4);
        vsync=prefs.read(L"VSync")!=0;
        game.sound.open();
        game.begin(true);
        if (!open(L"PixelDeckNeonBreaker",L"Neon Breaker",1200,980,500,585,mode)) return 1;
        loop();
        saveScore();
        return 0;
    }
};
}

#ifndef NEON_LOGIC_TEST
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int mode) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    int result=NeonWindow().run(mode,args);
    CoUninitialize();
    return result;
}
#endif
