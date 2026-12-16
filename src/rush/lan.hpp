#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <bcrypt.h>
#include <iphlpapi.h>
#include "draft.hpp"
#include "identity.hpp"
#include <cstring>
#include <chrono>
#include <vector>
namespace rush {
using std::wstring;
constexpr unsigned port=39281;
constexpr unsigned signature=0x50523710;
constexpr int drafting=3;
enum PacketKind{Discover=1,Info,Join,Input,State,Leave,Denied};
struct Snapshot{
    Config cfg;Gear gear[2];Frame f;
    int8_t phase=Serve,scorer=-1,stage=0,ok[2]{},occupied=0,watch=0,fair=0,banPick=0;
    Draft draft;
    unsigned revision=0;
    float timer=0;
    wchar_t names[2][18]{};
    Config table()const{return stage==1 || stage==2?tableAt(cfg,f,phase):cfg;}
    void startDraft(int first){
        stage=drafting;ok[0]=ok[1]=0;phase=Serve;scorer=-1;f={};
        draft={};draft.first=int8_t(first);++revision;
    }
    bool select(int side,int turn,int id){
        if(stage!=drafting || !draft.place(side,turn,id))return false;
        if(draft.complete())for(int i:{0,1})draft.equip(gear[i],i);
        return true;
    }
    bool legalPicks()const{
        if(!banPick || stage==0)return true;
        if(!draft.complete())return stage==drafting;
        for(int i:{0,1}){
            int q=gear[i].skill[0],e=gear[i].skill[1];
            int a=draft.selection(i,0),b=draft.selection(i,1);
            if(!((q==a && e==b) || (q==b && e==a)))return false;
        }
        return true;
    }
};
struct Packet{
    unsigned char auth[32]{};
    unsigned magic=signature,kind=0,room=0,user=0,num=0,stamp=0;
    int8_t viewer=0,locked=0,ready=0,stage=0,turn=-1,choice=-1,swap=0,wrongBuild=0;
    int round=0;
    unsigned revision=0,echo=0;
    // Nhãn tối đa 17 ký tự và dấu kết thúc. Giữ nguyên kích thước gói UDP.
    wchar_t label[18]{};
    uint8_t lockTicks[3]{},relative=0;
    V pointer;
    unsigned key[4]{},rejected=0;
    Gear gear;
    Snapshot state;
    BuildId build;
    int bytes()const{return kind==Input?int(offsetof(Packet,state)):int(sizeof(Packet));}
};
static_assert(sizeof(Packet)<1200 && std::is_trivially_copyable_v<Packet>);
inline bool safe(Gear g){
    return g.passive>=-1 && g.passive<passiveCount && g.skill[0]>=0 && g.skill[0]<skillCount && g.skill[1]>=0 && g.skill[1]<skillCount &&
        g.skin>=0 && g.skin<12 && g.trail>=0 && g.trail<6 && g.burst>=0 && g.burst<6;
}
inline bool valid(const Snapshot& s){
    auto c=s.cfg;
    if(c.tempo<0 || c.tempo>1 || c.round<0 || c.round>1000000 || c.first<0 || c.first>=10 || c.mode<0 || c.mode>=6 ||
        c.goals<0 || c.goals>=4 || c.bot<0 || c.bot>=6 || s.stage<0 || s.stage>drafting ||
        s.fair<0 || s.fair>1 || s.banPick<0 || s.banPick>1 || !s.draft.valid() ||
        (s.banPick && !c.powers()) || (s.stage==drafting && !s.banPick) || !s.legalPicks() ||
        s.phase<Serve || s.phase>Over || s.scorer< -1 || s.scorer>1 || (s.stage==2 && s.scorer<0) ||
        s.f.serveGuard<0 || s.f.serveGuard>36 || s.f.count<1 || s.f.count>3 || s.f.event< -1 || s.f.event>=7 || s.f.next<0 || s.f.next>=7 ||
        s.f.noise<0 || s.f.noise>4 || !safe(s.gear[0]) || !safe(s.gear[1]))return false;
    auto finite=[](float x){return std::abs(x)<1e7f;};
    auto vec=[&](V v){return finite(v.x) && finite(v.y);};
    if(!finite(s.timer)||!finite(s.f.time)||!finite(s.f.force)||!finite(s.f.until)||!vec(s.f.impact))return false;
    for(int k:s.f.source)if(k< -1 || k>=s.f.count)return false;
    for(int j=0;j<7;++j){
        auto& p=j<3?s.f.puck[j]:s.f.ghost[j-3];
        if(p.banks<0 || p.banks>2 || std::abs(int(p.entry))>60 || p.power<0 || p.power>powerSteps || p.frostBoost< -1 || p.frostBoost>1 ||
           (p.frostLimit!=maxSpeed && p.frostLimit!=rageSpeed && p.frostLimit!=revengeSpeed) ||
           !finite(p.launchLimit) || p.launchLimit<0 ||
           p.iceStriker< -1 || p.iceStriker>1 || (p.iceStriker>=0 && !p.ice) ||
           p.holder< -1 || p.holder>1 || p.slow< -1 || p.slow>1 || p.preview<0 ||
           p.preview>previewSteps || !finite(p.turn) || !(p.arcLeft>=0 && p.arcLeft<=bendDistance) ||
           (p.preview && (p.owner<0 || p.ice || p.holder>=0)) ||
           (j>=3 && (p.ice || p.preview || p.holder>=0)))return false;
        if(!vec(p.p)||!vec(p.v)||!finite(p.spin)||!finite(p.momentum)||
        p.owner< -1 || p.owner>1 || p.momentum<0 || (!p.power && p.momentum>std::max(rageSpeed,p.launchLimit)+.01f) || !finite(p.lastHit) || !finite(p.lastBank) ||
        !vec(p.stored) || p.ice<0 || p.ice>iceSteps || p.dash<0 || p.dash>dashSteps)return false;
    }
    for(auto& a:s.f.side){
        if(a.score<0 || a.score>c.limit())return false;
        if(a.fury<0 || a.fury>furySteps || a.guard<0 || a.guard>1 || a.blink<0 || a.blink>blinkSteps ||
            a.landing<0 || a.landing>7 || a.pass< -1 || a.pass>=3 || !finite(a.brokeAt) || !vec(a.flashTo) || !vec(a.flashFrom))return false;
        if(!vec(a.p)||!vec(a.v)||!finite(a.charge)||!finite(a.peak))return false;
        for(float x:a.fx)if(!finite(x))return false;
        if(a.magnetWaiting<0 || a.magnetWaiting>1 || (a.magnetWaiting && a.fx[Magnet]!=life[Magnet]))return false;
        if(a.fx[Magnet]<0 || a.fx[Magnet]>5.001f || a.fx[Frost]<0 || a.fx[Frost]>life[Frost]+.001f)return false;
        if(a.passive< -1 || a.passive>=passiveCount || a.pay< -3 || a.pay>1 || (a.pay && a.passive!=Payback) ||
           a.layers<0 || a.layers>5 || a.parry< -parryMiss || a.parry>parrySteps ||
           (a.parry && a.passive!=Parry) || a.echo<0 || a.echo>echoRestSteps || a.link<0 || a.link>echoLinkSteps ||
           !finite(a.reserve) || a.reserve<0 || a.reserve>30)return false;
        if(a.charge<0 || a.charge>a.capacity() || a.frostCooldown<0 || a.frostCooldown>frostRestSteps ||
           (a.fx[Frost]>0 && (a.frostCooldown || a.charge<=0)))return false;
    }
    return true;
}
inline void label(wchar_t* dest,const wstring& text){
    size_t n=std::min<size_t>(17,text.size());std::copy_n(text.data(),n,dest);dest[n]=0;
}
inline unsigned nonce(){
    unsigned n=0;BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&n),4,BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    return n?n:unsigned(GetTickCount64()+GetCurrentProcessId()+1);
}
inline wstring ipOf(sockaddr_in a){
    wchar_t out[64]{};InetNtopW(AF_INET,&a.sin_addr,out,64);return out;
}
// Chỉ liệt kê IPv4 nội bộ của máy chủ để bạn bè nhập khi mạng chặn tìm phòng.
inline wstring localAddresses(){
    ULONG bytes=0;
    if(GetIpAddrTable(nullptr,&bytes,FALSE)!=ERROR_INSUFFICIENT_BUFFER)return {};
    std::vector<unsigned char> data(bytes);
    auto table=reinterpret_cast<PMIB_IPADDRTABLE>(data.data());
    if(GetIpAddrTable(table,&bytes,FALSE)!=NO_ERROR)return {};
    wstring list;
    for(DWORD i=0;i<table->dwNumEntries;++i){
        sockaddr_in a{};a.sin_addr.s_addr=table->table[i].dwAddr;
        auto v=ntohl(a.sin_addr.s_addr);
        if((v>>24)!=10 && (v>>20)!=0xac1 && (v>>16)!=0xc0a8)continue;
        if(!list.empty())list+=L"   /   ";
        list+=ipOf(a);
    }
    return list;
}
inline bool same(sockaddr_in a,sockaddr_in b){return a.sin_addr.s_addr==b.sin_addr.s_addr && a.sin_port==b.sin_port;}
struct Peer{
    sockaddr_in addr{};unsigned user=0,num=0,last=0,keys[4]{},stamp=0,rejected=0;
};
// Khi hai phím đến cùng gói trong lúc giữ đĩa, áp dụng Power Shot trước lệnh nhả.
inline int firstSlot(const Match& m){
    return m.gear[1].skill[0]==Magnet && m.gear[1].skill[1]==0 && m.f.held(1)>=0?1:0;
}
// Chỉ dự đoán hình ảnh phía khách. Gói xác nhận của chủ phòng luôn là mốc vật lý mới.
struct GuestMotion{
    struct InputSample{unsigned stamp;V aim;unsigned keys[3];};
    std::deque<InputSample> pending;
    InputSample confirmed{};
    unsigned arrived=0,lastDraw=0;
    float viewTime=0;
    uint8_t lockTicks[3]{},relative=0;
    bool live=false;
    void sent(unsigned t,V aim,const unsigned* key,unsigned parry=0){
        pending.push_back({t,aim,{key[0],key[1],parry}});
        if(pending.size()>32)pending.pop_front();
    }
    void accept(const Packet& p,unsigned t){
        confirmed={p.stamp,p.pointer,{p.key[0],p.key[1],p.key[3]}};
        if(p.state.stage!=1 || p.state.phase!=Live){
            live=false;pending.clear();return;
        }
        std::copy_n(p.lockTicks,3,lockTicks);
        relative=p.relative&3;
        if(!live){
            unsigned lag=t-p.stamp;
            viewTime=p.state.f.time+(lag<250?std::min(lag,64u):0u)*.001f;lastDraw=t;
        }
        live=true;arrived=t;
        while(!pending.empty() && int(p.stamp-pending.front().stamp)>=0)pending.pop_front();
    }
    Frame draw(const Snapshot& state,unsigned t){
        if(!live || state.phase!=Live || state.stage!=1)return state.f;
        // Đưa đĩa tới nhịp mà thao tác hiện tại sẽ đến máy chủ, giới hạn khi mất gói.
        unsigned lag=arrived-confirmed.stamp;
        float ahead=std::min(.064f,(std::min(64u,t-arrived)+(lag<250?lag:0u))*.001f);
        float elapsed=std::min(.064f,(t-lastDraw)*.001f);lastDraw=t;
        float desired=state.f.time+ahead;
        viewTime+=elapsed;
        float error=desired-viewTime;
        // Chỉnh dần sai lệch đồng hồ khi gói đến dồn. Không lùi hình vì một mẫu ping thấp.
        viewTime=std::abs(error)>.024f?desired:viewTime+clamp(error*.09f,-elapsed*.12f,elapsed*.12f);
        float tickPosition=clamp((viewTime-state.f.time)/dt,0.f,15.f);
        int steps=int(std::ceil(tickPosition));
        if(!pending.empty())steps=std::max(1,steps);
        if(!steps)return state.f;
        Match sim;
        sim.solo=false;sim.phase=Live;sim.cfg=state.cfg;sim.f=state.f;
        sim.relativePad=relative;
        for(int i:{0,1}){
            sim.gear[i]=state.gear[i];
            auto& player=state.f.side[i];
            sim.aim[i]=player.blink?player.flashFrom:player.p;
            if(state.f.held(i)>=0)sim.holdLeft[i]=int(std::round(state.f.side[i].fx[Magnet]/dt));
            for(int j=0;j<state.f.count;++j){
                sim.grace.until[j][i]=std::min(5,(lockTicks[j]>>(4*i))&15);
                auto& d=state.f.puck[j];
                sim.pressing[j][i]=d.owner==i && (d.p-player.p).len()<=state.f.side[i].radius()+state.f.radius(d)+1;
            }
        }
        // Phát lại các lần rê và bấm phím chưa được xác nhận, đúng thứ tự gửi.
        sim.aim[1]=confirmed.aim;
        InputSample last=confirmed;
        auto it=pending.begin();
        Frame before;
        for(int step=steps;step>0 && sim.phase==Live;--step){
            while(it!=pending.end() && (step==1 || (t-it->stamp)*.001f>=(step-1)*dt)){
                sim.aim[1]=it->aim;
                int first=firstSlot(sim);
                for(int k:{first,1-first})if(it->keys[k]!=last.keys[k] && sim.gear[1].skill[k]!=Illusion)sim.cast(1,k);
                if(it->keys[2]!=last.keys[2])sim.tryParry(1);
                last=*it++;
            }
            if(step==1)before=sim.f;
            sim.step();
        }
        // Bàn thắng, âm thanh và biến cố phải được chủ phòng xác nhận.
        if(sim.phase!=Live || sim.f.event!=state.f.event)return state.f;
        // Nội suy phần lẻ của tick cuối. Cú đánh, nảy tường và dịch chuyển phải hiện ngay.
        if(before.serial==sim.f.serial && tickPosition>0){
            float u=clamp(tickPosition-(steps-1),0.f,1.f);
            for(int j=0;j<7;++j){
                if(!before.visible(j) || !sim.f.visible(j))continue;
                const Disc& from=*before.visible(j);
                Disc& to=j<3?sim.f.puck[j]:sim.f.ghost[j-3];
                if(to.holder<0 && !to.ice && to.owner==from.owner && (to.p-from.p).len()<48)
                    to.p=from.p+(to.p-from.p)*u;
            }
        }
        sim.f.serial=state.f.serial;sim.f.noise=state.f.noise;
        sim.f.impact=state.f.impact;sim.f.force=state.f.force;
        return sim.f;
    }
};
struct Room{sockaddr_in addr{};Packet info;unsigned last=0,ping=0;};
class Lan{
    SOCKET fd=INVALID_SOCKET;
    BCRYPT_ALG_HANDLE hash=nullptr;
    bool init=false;
    unsigned room=0,user=0,seq=0,received=0,heard=0,lastTx=0,query=0;
    sockaddr_in dest{};
    wstring secret,name,title;
    Peer peers[5]{};
    unsigned sentKeys[4]{},lastWatch=0;
    static unsigned now(){
        using namespace std::chrono;
        return unsigned(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }
    // Ký gói có mã phòng. Mã chỉ nằm ở hai đầu, không gửi trong danh sách phòng.
    bool sign(Packet& p,bool verify){
        if(secret.empty())return true;
        UCHAR mac[32]{};
        BCRYPT_HASH_HANDLE h=nullptr;
        if(!hash || BCryptCreateHash(hash,&h,nullptr,0,(PUCHAR)secret.data(),ULONG(secret.size()*sizeof(wchar_t)),0)!=0)return false;
        bool ok=BCryptHashData(h,reinterpret_cast<PUCHAR>(&p)+sizeof(p.auth),p.bytes()-sizeof(p.auth),0)==0 &&
                BCryptFinishHash(h,mac,32,0)==0;
        BCryptDestroyHash(h);
        if(!ok)return false;
        if(verify)return std::memcmp(mac,p.auth,32)==0;
        std::memcpy(p.auth,mac,32);return true;
    }
    bool open(bool host,bool local){
        close();note.clear();
        if(!init)return false;
        fd=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
        if(fd==INVALID_SOCKET)return false;
        BOOL yes=TRUE;u_long mode=1;
        setsockopt(fd,SOL_SOCKET,SO_BROADCAST,(const char*)&yes,sizeof(yes));
        if(host)setsockopt(fd,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(const char*)&yes,sizeof(yes));
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(host?port:0);
        a.sin_addr.s_addr=htonl(local?INADDR_LOOPBACK:INADDR_ANY);
        if(ioctlsocket(fd,FIONBIO,&mode) || bind(fd,(sockaddr*)&a,sizeof(a))){
            close();note=L"Không mở được cổng UDP 39281";return false;
        }
        seq=received=query=lastTx=0;room=user=nonce();return true;
    }
    void send(Packet& p,sockaddr_in a,bool secure=false){
        p.num=++seq;
        if(secure && !sign(p,false))return;
        sendto(fd,(char*)&p,p.bytes(),0,(sockaddr*)&a,sizeof(a));
    }
    void request(unsigned ip){
        sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(port);address.sin_addr.s_addr=ip;
        Packet p{};p.kind=Discover;p.stamp=now();send(p,address);
    }
    void drop(int i){
        peers[i]={};
        if(i==0){
            if(snap.stage==1 || snap.stage==2)snap.cfg=tableAt(snap.cfg,snap.f,Serve);
            snap.draft={};snap.gear[0]=kit;snap.gear[1]={};++snap.revision;ping=0;
            snap.f={};snap.phase=Serve;snap.scorer=-1;
            snap.occupied=snap.ok[0]=snap.ok[1]=0;snap.stage=0;snap.names[1][0]=0;note=L"Đối thủ đã rời phòng";
        }
    }
    void hostIn(Packet& p,sockaddr_in a,Match& game){
        if(p.kind==Discover){
            Packet out{};out.kind=Info;out.room=room;out.stamp=p.stamp;out.locked=!secret.empty();
            out.state.cfg=snap.table();out.state.occupied=snap.occupied;
            out.state.fair=snap.fair;out.state.banPick=snap.banPick;out.build=identity;
            label(out.label,title);label(out.state.names[0],name);
            send(out,a);return;
        }
        if(p.room!=room || !p.user || !safe(p.gear) || p.gear.skill[0]==p.gear.skill[1] ||
           p.viewer<0 || p.viewer>1 || !std::isfinite(p.pointer.x) || !std::isfinite(p.pointer.y))return;
        int i=-1;
        for(int j=0;j<5;++j)if(p.user==peers[j].user && same(peers[j].addr,a))i=j;
        if(p.kind==Join && i<0){
            int slot=-1;
            for(int j=p.viewer?1:0;j<(p.viewer?5:1);++j)if(!peers[j].user){slot=j;break;}
            if(!sign(p,true) || slot<0){
                Packet err{};err.kind=Denied;err.user=p.user;err.room=room;err.locked=slot>=0;send(err,a);return;
            }
            if(!p.viewer && snap.fair && !identity.sameBuild(p.build)){
                Packet err{};err.kind=Denied;err.user=p.user;err.room=room;err.wrongBuild=1;send(err,a);return;
            }
            i=slot;peers[i]={a,p.user,p.num,now()};
            if(!i){
                snap.gear[1]=p.gear;label(snap.names[1],p.label);snap.occupied=1;snap.ok[1]=0;note.clear();
            }
            lastTx=0;return;
        }
        if(i<0 || !sign(p,true))return;
        auto& peer=peers[i];
        if(p.num<=peer.num)return;
        if(p.kind==Leave){drop(i);return;}
        if(p.kind!=Input && p.kind!=Join)return;
        peer.num=p.num;peer.last=now();
        if(i || p.round!=snap.cfg.round || p.kind==Join)return;
        peer.stamp=p.stamp;
        if(p.echo && now()-p.echo<10000)ping=now()-p.echo;
        if(snap.stage!=1){
            if(p.stage!=snap.stage || p.revision!=snap.revision)return;
            if(snap.stage==drafting){
                if(!snap.draft.complete())snap.select(1,p.turn,p.choice);
                else if(p.turn==8){
                    snap.draft.equip(snap.gear[1],1,p.swap==1);
                    snap.gear[1].passive=p.gear.passive;
                    snap.ok[1]=p.ready==1;
                }
            }else{
                if(!snap.stage)snap.gear[1]=p.gear;
                snap.ok[1]=p.ready==1;
            }
        }else{
            if(p.stage!=1)return;
            game.relativePad=(game.relativePad&1u)|(p.relative&2u);
            game.aim[1]={clamp(p.pointer.x,500.f,W),clamp(p.pointer.y,0.f,H)};
            int first=firstSlot(game);
            for(int k:{first,1-first,2,3})if(p.key[k]!=peer.keys[k]){
                if(k==2)game.skip();
                else if(k==3)game.tryParry(1);
                else{
                    peer.rejected&=~(1u<<k);
                    if(!game.cast(1,k))peer.rejected|=1u<<k;
                }
            }
        }
        std::copy_n(p.key,4,peer.keys);
    }
    void guestIn(Packet& p,sockaddr_in a){
        if(p.kind==Info && mode==Browse && ntohs(a.sin_port)==port && valid(p.state)){
            auto it=std::find_if(rooms.begin(),rooms.end(),[&](auto& r){return same(r.addr,a);});
            Room roomInfo{a,p,now(),std::min(9999u,now()-p.stamp)};
            if(it!=rooms.end())*it=roomInfo;
            else if(rooms.size()<32)rooms.push_back(roomInfo);
            return;
        }
        if((mode!=Connecting && mode!=Guest) || !same(a,dest) || p.room!=room || p.user!=user || p.num<=received)return;
        if(p.kind==Denied && mode==Connecting){
            note=p.wrongBuild?L"Fair Play yêu cầu cùng ID game. Bạn vẫn có thể vào xem.":
                p.locked?L"Sai mã phòng":L"Phòng đã đủ người";mode=Browse;return;
        }
        if(!sign(p,true))return;
        if(p.kind==Leave){note=L"Chủ phòng đã đóng phòng";mode=Browse;return;}
        if(p.kind!=State || !valid(p.state) || !std::isfinite(p.pointer.x) || !std::isfinite(p.pointer.y))return;
        if(!viewer && ((requiredFair && !p.state.fair) || (p.state.fair && !identity.sameBuild(p.build)))){
            Packet bye{};bye.kind=Leave;bye.user=user;bye.room=room;send(bye,dest,true);
            note=L"Fair Play không xác nhận được ID chủ phòng.";mode=Browse;return;
        }
        serverBuild=p.build;echo=p.echo;
        if(p.stamp && now()-p.stamp<10000)ping=now()-p.stamp;
        if(!viewer && p.state.stage==1 && (p.state.phase==Live || p.state.phase==Serve))
            for(int k:{0,1})if(p.key[k]!=motion.confirmed.keys[k] && (p.rejected&(1u<<k)))failedSlot=k;
        if(!viewer)motion.accept(p,now());
        if(mode==Connecting || p.state.stage!=snap.stage || p.state.cfg.round!=snap.cfg.round ||
           p.state.revision!=snap.revision || p.state.draft.turn!=snap.draft.turn){
            ready=swap=false;choice=-1;passiveChoice=kit.passive;
        }
        heard=now();received=p.num;snap=p.state;mode=Guest;note.clear();
    }
public:
    enum {Off,Browse,Host,Connecting,Guest};
    int mode=Off;
    bool viewer=false,ready=false,loop=false;
    bool requiredFair=false,swap=false;
    int choice=-1,passiveChoice=-1;
    unsigned echo=0,ping=0;
    const BuildId identity;
    BuildId serverBuild;
    bool mismatch()const{return mode==Guest && !identity.sameBuild(serverBuild);}
    Snapshot snap;
    GuestMotion motion;
    int failedSlot=-1;
    Frame playingFrame(){return viewer?snap.f:motion.draw(snap,now());}
    Gear kit;
    wstring note,addresses;
    bool relativeMouse=false;
    V target{878,M};unsigned key[4]{};
    std::vector<Room> rooms;
    explicit Lan(BuildId build=localBuild()):identity(build){
        WSADATA info{};init=WSAStartup(MAKEWORD(2,2),&info)==0;
        BCryptOpenAlgorithmProvider(&hash,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG);
    }
    ~Lan(){close();if(hash)BCryptCloseAlgorithmProvider(hash,0);if(init)WSACleanup();}
    void close(){
        if(fd!=INVALID_SOCKET){
            Packet p{};p.kind=Leave;p.room=room;
            if(mode==Host){
                for(auto& a:peers)if(a.user){p.user=a.user;send(p,a.addr,true);}
            }else if(mode==Guest || mode==Connecting){p.user=user;send(p,dest,true);}
            closesocket(fd);fd=INVALID_SOCKET;
        }
        mode=Off;viewer=ready=false;snap={};secret.clear();rooms.clear();motion={};failedSlot=-1;
        requiredFair=swap=false;choice=-1;ping=echo=0;serverBuild={};
        lastWatch=0;for(auto& k:sentKeys)k=0;
        for(auto& peer:peers)peer={};
        for(auto& k:key)k=0;
    }
    bool host(Config c,Gear g,wstring who,wstring roomName,wstring pin,bool fair=false,bool draft=false){
        if(fair && !identity.available()){note=L"Không đọc được ID game để bật Fair Play.";return false;}
        if(!open(true,loop))return false;
        mode=Host;name=who;title=roomName;secret=pin;snap.cfg=c;snap.gear[0]=g;
        kit=g;snap.fair=fair;snap.banPick=draft && c.powers();
        addresses=loop?L"127.0.0.1":localAddresses();
        label(snap.names[0],who);return true;
    }
    bool browse(){if(!open(false,loop))return false;mode=Browse;return true;}
    bool probe(const wstring& ip){
        in_addr a{};
        if(InetPtonW(AF_INET,ip.c_str(),&a)!=1)return false;
        request(a.s_addr);return true;
    }
    void join(Room r,Gear g,wstring who,wstring pin,bool watch){
        motion={};
        requiredFair=r.info.state.fair;choice=-1;swap=false;ping=echo=0;
        dest=r.addr;room=r.info.room;user=nonce();heard=now();name=who;
        secret=r.info.locked?pin:L"";kit=g;viewer=watch;ready=false;received=lastTx=0;
        for(auto& k:key)k=0;
        mode=Connecting;note=L"Đang kết nối…";
    }
    void poll(Match& game){
        if(mode==Off)return;
        for(int i=0;i<80;++i){
            sockaddr_in a{};int len=sizeof(a);Packet p{};
            int n=recvfrom(fd,(char*)&p,sizeof(p),0,(sockaddr*)&a,&len);
            if(n<0)break;
            if(n!=p.bytes() || p.magic!=signature)continue;
            p.label[17]=p.state.names[0][17]=p.state.names[1][17]=0;
            if(mode==Host)hostIn(p,a,game);else guestIn(p,a);
        }
        unsigned t=now();
        if(mode==Host){
            snap.watch=0;
            for(int i=0;i<5;++i)if(peers[i].user){
                if(t-peers[i].last>5200)drop(i);else if(i)++snap.watch;
            }
        }else if(mode==Browse){
            if(!query || t-query>950){
                query=t;
                if(!loop)request(INADDR_BROADCAST);
                request(htonl(INADDR_LOOPBACK));
            }
            std::erase_if(rooms,[t](auto& r){return t-r.last>4300;});
        }else if(t-heard>5300){note=L"Mất kết nối phòng";mode=Browse;}
    }
    void transmit(const Match& game){
        unsigned t=now();
        bool playing=snap.stage==1;
        bool urgent=playing && (mode==Host?game.f.serial!=snap.f.serial:
                    mode==Guest && !viewer && !std::equal(key,key+4,sentKeys));
        unsigned period=mode==Connecting?250u:!playing?55u:mode==Host?8u:viewer?200u:4u;
        if(!urgent && t-lastTx<period)return;
        // Giữ nhịp gửi đều khi một khung hình đến muộn, không gửi bù hàng loạt.
        lastTx=playing && !urgent && t-lastTx<2*period?lastTx+period:t;
        Packet p{};p.room=room;
        if(mode==Host){
            if(snap.stage==1 || snap.stage==2){
                snap.phase=game.phase;snap.scorer=game.scorer;snap.timer=game.timer;
                snap.f=game.view();
            }
            p.kind=State;p.state=snap;p.build=identity;p.echo=t;
            p.relative=uint8_t(game.relativePad);
            for(int j=0;j<3;++j)p.lockTicks[j]=uint8_t(game.grace.left(j,0)|(game.grace.left(j,1)<<4));
            // Không truyền bộ kỹ năng tự chọn cho đối thủ và khán giả trước trận.
            bool hide=!snap.stage || (snap.stage==drafting && !snap.draft.complete());
            bool watchDue=!playing || urgent || t-lastWatch>=33;
            if(watchDue)lastWatch=t;
            for(auto& a:peers)if(a.user && (&a==peers || watchDue)){
                if(snap.stage==drafting || !snap.stage)for(auto& g:p.state.gear)g.passive=-1;
                if(hide)for(int i:{0,1}){
                    auto& g=p.state.gear[i];
                    if(i && &a==peers && !snap.stage)g=snap.gear[i];
                    else{g.skill[0]=0;g.skill[1]=1;}
                }
                p.user=a.user;p.stamp=a.stamp;p.pointer=game.aim[1];p.rejected=a.rejected;
                std::copy_n(a.keys,4,p.key);
                send(p,a.addr,true);
            }
        }else if(mode==Guest || mode==Connecting){
            p.user=user;p.kind=mode==Guest?Input:Join;p.gear=kit;p.ready=ready;
            if(snap.stage==drafting && snap.draft.complete())p.gear.passive=passiveChoice;
            p.build=identity;p.stage=snap.stage;p.revision=snap.revision;p.echo=echo;
            p.turn=snap.draft.turn;p.choice=int8_t(choice);p.swap=swap;
            p.viewer=viewer;p.pointer=target;p.round=snap.cfg.round;
            p.relative=relativeMouse?2:0;
            p.stamp=t;std::copy_n(key,4,sentKeys);
            if(mode==Guest && playing && !viewer && snap.phase==Live)motion.sent(t,target,key,key[3]);
            label(p.label,name);std::copy_n(key,4,p.key);
            send(p,dest,true);
        }
    }
};
}
