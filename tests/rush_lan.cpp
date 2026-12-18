#include "../src/rush/art.hpp"
#include "../src/rush/lan.hpp"
#include <cassert>
#include <iostream>
using namespace rush;
void localCourt(){
    Art host,guest;
    for(float intro:{0.f,.5f,1.f}){
        for(Art* camera:{&host,&guest})
            camera->camera(680,384,1.06f-.1f*intro,.92f-.18f*intro,-intro*.09f,.000185f,{camera==&guest});
        assert(guest.view.side(1)==0 && guest.view.side(0)==1 && host.view.side(0)==0);
        for(float x:{37.f,122.f,346.f,463.f,500.f})for(float y:{37.f,213.f,M,473.f}){
            V local{x,y},world{W-x,y};
            auto mouse=host.proj(local),shown=guest.proj(world);
            assert(std::abs(mouse.x-shown.x)<.001f && std::abs(mouse.y-shown.y)<.001f);
            assert((guest.unproj(mouse)-world).len()<.001f);
            assert((host.unproj(mouse)-local).len()<.001f);
        }
    }
    auto force=guest.view.direction({-900,-100});
    assert(force.x==900 && force.y==-100);
    // Rời phòng về menu hay chơi Single thì camera phải trở lại mặc định.
    guest.camera(680,384,1,.9f,0,0);
    assert(!guest.view.mirrored && guest.proj({878,M}).x>680);
    std::cout<<"Local left court and pointer round-trip PASS"<<std::endl;
}
void delayedFrames(){
    Packet p{};p.kind=Input;
    assert(p.bytes()<200);
    std::cout<<"Input "<<p.bytes()<<" bytes"<<std::endl;
    p.kind=State;p.state.stage=1;p.state.phase=Live;
    p.state.f.side[0].p={122,M};p.pointer=p.state.f.side[1].p={878,M};
    GuestMotion motion;
    float raw=0,predicted=0;
    int n=0;float jitter=0,previous=0;
    // Mô phỏng 12 ms mỗi chiều, dao động 0–4 ms và mất mỗi gói thứ 7.
    for(unsigned t=16;t<=400;t+=4){
        if(t%8==0 && (t/8)%7!=0){
            unsigned age=12+(t/8)%5;
            p.stamp=1000+t-age-12;p.state.f.time=(t-age)*.001f;
            p.state.f.puck[0]={{220.f+t-age,130},{1000,0}};
            motion.accept(p,1000+t);
        }
        auto view=motion.draw(p.state,1000+t);
        float target=220.f+t+12;
        if(n)jitter+=std::abs(view.puck[0].p.x-previous-4.f);
        previous=view.puck[0].p.x;
        raw+=std::abs(target-p.state.f.puck[0].p.x);
        predicted+=std::abs(target-view.puck[0].p.x);++n;
    }
    std::cout<<"Synthetic mean error at server input time "<<raw/n<<" -> "<<predicted/n<<std::endl;
    std::cout<<"Mean displacement error per 4 ms: "<<jitter/(n-1)<<" px"<<std::endl;
    assert(predicted<raw*.25f && jitter/(n-1)<.15f);
    motion={};p.stamp=1000;p.state.f.puck[0]={{765,M},{900,0}};
    motion.accept(p,1024);unsigned keys[3]{};
    motion.sent(1024,{650,M},keys);
    auto out=motion.draw(p.state,1024);
    assert(out.puck[0].owner==1 && out.puck[0].v.x<0 && p.state.f.puck[0].v.x>0);
    p.stamp=1024;motion.accept(p,1048);assert(motion.pending.empty());
    // Lặp lại cùng lệnh khi mất gói, không nhân đôi hiệu ứng hoặc chi phí.
    motion={};p.state.gear[1]={{Flash,Dash}};p.state.f.side[1].charge=100;
    p.state.f.puck[0]={{690,M},{-800,0}};
    motion.accept(p,1048);
    ++keys[0];motion.sent(1048,{710,145},keys);
    ++keys[1];motion.sent(1052,{710,145},keys);motion.sent(1056,{710,145},keys);
    out=motion.draw(p.state,1056);
    assert(out.side[1].charge==25 && out.side[1].blink && out.puck[0].dash>0);
    assert(out.puck[0].v.x<0 && out.puck[0].v.y<0 && p.state.f.side[1].charge==100);
    p.state.phase=Goal;motion.accept(p,1060);
    assert(motion.pending.empty() && !motion.live && !motion.draw(p.state,1064).side[1].blink);
}
static void draftRules(){
    std::mt19937 rng(17);
    for(int bot=0;bot<botCount;++bot){
        int previous=-1;
        for(int game=0;game<200;++game){
            Snapshot s;s.banPick=1;s.startDraft(game%2);
            auto& d=s.draft;
            for(int j=0;j<8;++j){
                int actor=(game%2)^(j%4==1 || j%4==2);
                int id=d.choose(rng,actor?bot:-1,previous);
                assert(d.valid() && d.actor(j)==actor && d.ban(j)==(j%2==0));
                assert(!s.select(1-actor,j,id) && !s.select(actor,j+1,id));
                assert(!s.select(actor,j,skillCount) && !s.select(actor,j,-1));
                if(j)assert(!s.select(actor,j,d.log[0]));
                assert(s.select(actor,j,id) && !s.select(actor,j,id));
            }
            assert(d.complete() && valid(s) && !s.select(0,8,0));
            Snapshot invalid=s;invalid.gear[0].skill[0]=d.log[0];assert(!valid(invalid));
            for(int i:{0,1})for(int k:{0,1})assert(d.find(s.gear[i].skill[k])==(i==d.first?3:1)+4*k);
            int picked=(1<<s.gear[1].skill[0])|(1<<s.gear[1].skill[1]);
            assert(picked!=previous);previous=picked;
            Match m;s.cfg.bot=bot;m.begin(s.cfg,s.gear[0],s.gear[1],true,true,true);
            for(int k:{0,1})assert(m.gear[1].skill[k]==s.gear[1].skill[k]);
            d.log[7]=d.log[0];assert(!valid(s));
        }
    }
    std::cout<<"Draft 1600 games: 4 bans, 4 picks, both openers, all bots PASS"<<std::endl;
}
static void fairDraftLan(){
    BuildId same=localBuild(),other=same,version=same;
    assert(same.available());other.digest[31]^=1;version.version++;
    assert(same.display()==other.display() && !same.sameBuild(other) && !same.sameBuild(version));
    Lan host,guest,viewer(other),differentVersion(version);
    Match h,g,v,b;
    host.loop=guest.loop=viewer.loop=differentVersion.loop=true;
    auto run=[&](int ms){
        auto stop=GetTickCount64()+ms;
        while(GetTickCount64()<stop){
            host.poll(h);guest.poll(g);viewer.poll(v);differentVersion.poll(b);
            host.transmit(h);guest.transmit(g);viewer.transmit(v);differentVersion.transmit(b);Sleep(3);
        }
    };
    assert(host.host({},{{Flash,Dash}},L"A",L"Room",L"123",true,true));
    assert(guest.browse() && viewer.browse() && differentVersion.browse());run(260);
    assert(!guest.rooms.empty() && !viewer.rooms.empty() && !differentVersion.rooms.empty());
    auto room=guest.rooms.front();
    assert(room.info.state.fair && room.info.state.banPick && room.info.build.sameBuild(same));
    viewer.join(room,{},L"C",L"123",false);differentVersion.join(room,{},L"D",L"123",false);run(240);
    assert(viewer.mode==Lan::Browse && differentVersion.mode==Lan::Browse && !host.snap.occupied);
    assert(viewer.note.find(L"Fair Play")!=std::wstring::npos);
    viewer.join(room,{},L"C",L"123",true);guest.join(room,{},L"B",L"123",false);run(260);
    assert(viewer.mode==Lan::Guest && viewer.mismatch() && !guest.mismatch() && host.snap.watch==1);
    auto& s=host.snap;
    s.startDraft(0);run(140);
    for(int j=0;j<8;++j){
        int side=s.draft.actor(j),id=ResetSpeed+j;
        if(side){
            guest.submitChoice(id);guest.submitChoice(0);assert(guest.choice==id);
            // Giả lập gói đầu tới sai lượt. Khách phải tự gửi lại mà không cần bấm lần hai.
            auto turn=guest.snap.draft.turn;
            guest.snap.draft.turn=turn-1;
            guest.transmit(g);
            guest.snap.draft.turn=turn;
            Sleep(5);host.poll(h);assert(s.draft.turn==j);
        }
        else assert(s.select(0,j,id));
        viewer.choice=9;
        run(225);
        assert(s.draft.turn==j+1 && guest.snap.draft.turn==j+1 && viewer.snap.draft.turn==j+1);
        assert(s.draft.log[j]==id && guest.snap.draft.log[j]==id && viewer.snap.draft.log[j]==id && guest.choice==-1);
    }
    guest.swap=true;guest.ready=true;guest.kit={{Flash,IceLock}};run(170);
    assert(s.gear[1].skill[0]==Mine && s.gear[1].skill[1]==Donate && s.ok[1]);
    assert(viewer.snap.gear[1].skill[0]==Mine && guest.snap.gear[0].skill[1]==Expansion);
    guest.close();run(140);assert(!s.occupied && !s.stage && !s.draft.turn && s.gear[0].skill[0]==Flash);
    host.close();viewer.close();differentVersion.close();
    assert(host.host({},{{Flash,Dash}},L"A",L"Room",L"",false,false) && viewer.browse());run(250);
    assert(!viewer.rooms.empty());viewer.join(viewer.rooms.front(),{},L"B",L"",false);run(250);
    assert(viewer.mode==Lan::Guest && viewer.mismatch() && host.snap.occupied && viewer.snap.gear[0].skill[0]!=Flash);
    viewer.ready=true;run(140);assert(host.snap.ok[1]);
    viewer.ready=false;viewer.kit={{Frost,Overdrive}};run(160);
    assert(!host.snap.ok[1] && host.snap.gear[1].skill[0]==Frost);
    std::cout<<"Fair Play: full hash, version, observer, warning, lobby, 8 LAN turns and swap PASS"<<std::endl;
}
int main(){
    assert(ntohl(subnetBroadcast(htonl(0xc0a801a8),htonl(0xffffff00)))==0xc0a801ff);
    assert(!subnetBroadcast(1,0) && !subnetBroadcast(1,0xffffffff));
    NetStats stats;
    stats.receive(15,1000,990);stats.receive(17,2000,1990);
    assert(stats.loss>33 && stats.loss<34 && stats.age(2800)>stallMs);
    GuestMotion motion; Frame f;
    f.puck[0]={{700,M},{-1000,0}};f.puck[0].owner=1;
    motion.smooth(f,100);motion.smooth(f,110);
    f.puck[0].p.x=682;motion.smooth(f,120);
    assert(f.puck[0].p.x>682 && f.puck[0].p.x<690);
    f.puck[0].p.x=678;f.puck[0].v.x=1000;motion.smooth(f,130);
    assert(f.puck[0].p.x==678);
    stats.latePacket(16);stats.latePacket(16);
    assert(stats.skipped==1 && stats.recovered==1 && stats.old==2);
    // Mô phỏng gián đoạn 214 ms rồi nhận dồn 25 trạng thái.
    Packet state{};state.state.stage=1;state.state.phase=Live;
    state.state.f.side[0].p={100,100};state.state.f.side[1].p={880,100};
    state.state.f.puck[0]={{300,M},{1000,0}};state.stamp=984;
    GuestMotion stream;stream.accept(state,1000);
    Frame prev=stream.draw(state.state,1000);
    float peak=0;
    for(unsigned t=1004;t<1214;t+=4){
        auto view=stream.draw(state.state,t);
        stream.smooth(view,t);
        peak=std::max(peak,(view.puck[0].p-prev.puck[0].p).len());
        prev=view;
    }
    assert(prev.puck[0].p.x>455 && stream.buffer>20 && stream.aheadMs<=201);
    for(int j=0;j<25;++j){
        state.stamp=1000+8*j;state.state.f.time=.008f*(j+1);
        state.state.f.puck[0].p.x=300+8*(j+1);
        stream.accept(state,1214);
    }
    auto view=stream.draw(state.state,1214);stream.smooth(view,1214);
    peak=std::max(peak,(view.puck[0].p-prev.puck[0].p).len());
    std::cout<<"214 ms gap, burst of 25: max jump "<<peak<<" px"<<std::endl;
    assert(peak<35 && view.puck[0].p.x>460);
    // Sửa một cú trả thiếu trong lúc mất tín hiệu, không chạy ngược qua cả sân trong một hình.
    auto returned=view;
    returned.puck[0].p.x=115;returned.puck[0].v.x=-1600;
    stream.smooth(returned,1219);
    assert((view.puck[0].p-returned.puck[0].p).len()<30);
    for(unsigned t=1224;t<=1419;t+=5){
        returned.puck[0].p.x=115;stream.smooth(returned,t);
    }
    assert(std::abs(returned.puck[0].p.x-115)<40);
    state.state.phase=Goal;stream.accept(state,1220);assert(!stream.live && !stream.buffer);
    draftRules();
    fairDraftLan();
    localCourt();
    delayedFrames();
    Lan a,b,c;Match h,p,q;a.loop=b.loop=c.loop=true;
    assert(a.host({1,0,2,1,0,1}, {},L"One",L"Room",L"4567") && b.browse() && c.browse());
    auto run=[&](int ms){
        auto stop=GetTickCount64()+ms;
        while(GetTickCount64()<stop){
            a.poll(h);b.poll(p);c.poll(q);a.transmit(h);b.transmit(p);c.transmit(q);Sleep(3);
        }
    };
    run(260);assert(!b.rooms.empty() && !c.rooms.empty());
    b.join(b.rooms[0],{},L"Two",L"123",false);run(270);
    assert(b.mode==Lan::Browse && !a.snap.occupied);
    b.join(b.rooms[0],{{0,IceLock}},L"Two",L"4567",false);
    c.join(c.rooms[0],{},L"Viewer",L"4567",true);run(300);
    assert(b.mode==Lan::Guest && c.mode==Lan::Guest && a.snap.occupied && a.snap.watch==1);
    assert(b.snap.cfg.tempo==1 && c.snap.cfg.tempo==1);
    Snapshot invalid=b.snap;invalid.cfg.tempo=2;assert(!valid(invalid));
    invalid=b.snap;invalid.gear[1].passive=passiveCount;assert(!valid(invalid));
    invalid=b.snap;invalid.f.side[1].passive=Payback;invalid.f.side[1].pay=1;
    invalid.f.side[1].charge=200;invalid.f.puck[0].frostLimit=2000;assert(valid(invalid));
    invalid.f.side[1].pay=0;assert(!valid(invalid));
    invalid=b.snap;invalid.f.side[1].parry=72;assert(!valid(invalid));
    invalid.f.side[1].passive=Parry;assert(valid(invalid));
    b.relativeMouse=true;b.ready=true;run(170);assert(a.snap.ok[1]);
    assert(a.snap.gear[1].skill[1]==IceLock && b.snap.gear[1].skill[1]==IceLock && c.snap.gear[1].skill[1]!=IceLock);
    a.snap.stage=1;h.begin(a.snap.cfg,{{Dash,1}},a.snap.gear[1],false);h.phase=Live;
    // Cùng rê bên trái, vợt của khách trong tọa độ chủ phòng phải ở bên phải.
    Art host,guest;
    host.camera(680,384,1.06f,.92f,0,.000185f);
    guest.camera(680,384,1.06f,.92f,0,.000185f,{true});
    b.target=guest.unproj(host.proj({346,213}));++b.key[0];run(210);
    assert((h.relativePad&2) && (b.motion.relative&2));
    h.grace.arm(0,1,800);run(70);
    assert((b.motion.lockTicks[0]>>4)==4);
    h.grace={};
    assert((h.aim[1]-V{654,213}).len()<.001f && h.f.side[1].used==1 && c.snap.f.side[1].used==1);
    // Vợt khách quét qua đĩa đang đi về trái. Dự đoán hiển thị lẫn máy chủ đều phải dừng ở mặt phải.
    h.f.puck[0]={{749,225},{-155,0}};
    auto p0=h.f.side[1].p;
    auto hit=Match::firstTouch(h.f,p0,h.aim[1],0);
    assert(hit.disc==0 && hit.time<1);
    h.step();run(105);
    assert(b.snap.f.side[1].p.x>b.snap.f.puck[0].p.x && b.snap.f.puck[0].v.x<0);
    assert(c.snap.f.puck[0].owner==1);
    assert(guest.proj(b.snap.f.side[1].p).x<guest.proj(b.snap.f.puck[0].p).x);
    assert(guest.view.direction(b.snap.f.puck[0].v).x>0 && c.snap.f.puck[0].v.x<0);
    h.f.side[1].charge=100;
    ++b.key[1];run(140);
    assert(h.f.puck[0].ice==iceSteps && b.snap.f.puck[0].ice==iceSteps);
    assert(h.cast(0,0));run(140);
    assert(c.snap.f.puck[0].dash==dashSteps && b.snap.f.puck[0].stored.x<0);
    invalid=b.snap;invalid.f.puck[0].ice=iceSteps+1;assert(!valid(invalid));
    for(int k=0;k<iceSteps;++k)h.step();
    run(140);assert(!c.snap.f.puck[0].ice && c.snap.f.puck[0].dash==dashSteps);
    h.point(0);run(110);
    assert(b.snap.table().map()==0 && c.snap.table().map()==0);
    h.after();run(130);
    assert(b.snap.table().map()==1 && c.snap.table().map()==1);
    assert(b.snap.f.side[0].score==1 && b.snap.cfg.round==2);
    b.target={789,321};run(130);assert(h.aim[1].x==789);
    a.snap.gear[0]={{Overdrive,Dash}};a.snap.gear[1]={{Flash,IceLock}};
    h.begin(a.snap.cfg,a.snap.gear[0],a.snap.gear[1],false);h.phase=Live;
    h.f.side[0].charge=100;
    assert(h.cast(0,0));
    h.f.puck[0]={{683,250},{950,0}};++b.key[0];run(170);
    assert(b.snap.f.side[1].blink==blinkSteps && c.snap.f.side[0].guard);
    assert(c.snap.f.puck[0].v.x<0);
    b.target={602,340};run(120);
    for(int j=0;j<blinkSteps;++j)h.step();
    run(120);
    assert(b.snap.f.side[1].p.y==340 && !c.snap.f.side[1].blink);
    h.f.puck[0]={{20,M},{-2020,0}};h.f.puck[0].owner=0;
    h.step();run(140);
    assert(!c.snap.f.side[0].guard && b.snap.f.puck[0].v.x>2000);
    // Đĩa đã bay vẫn đi thẳng. Curve Shot tích lực cho cú đánh tiếp theo.
    h.begin({},{{Frost,Magnet}},{{Illusion,CurveShot}},false);h.phase=Live;
    auto& d=h.f.puck[0];d={{520,M},{-850,0}};d.owner=1;
    h.f.side[1].charge=h.f.side[0].charge=100;
    b.target={800,470};++b.key[0];++b.key[1];run(150);
    assert(h.aim[1].y==470 && b.snap.f.source[1]==0 && c.snap.f.ghost[2].owner==1);
    assert(!d.preview && h.f.side[1].fx[CurveShot]>0);
    h.step();assert(d.v.y==0 && h.cast(0,0));run(130);
    assert(b.snap.f.puck[0].slow<0 && c.snap.f.puck[0].travel().len()>840);
    d.p={360,M};d.v={-1560,0};h.step();run(100);
    assert(b.snap.f.puck[0].slow==0 && std::abs(c.snap.f.puck[0].travel().len()-1000)<.1f);
    invalid=b.snap;invalid.f.source[1]=3;assert(!valid(invalid));
    invalid=b.snap;invalid.f.puck[0].holder=2;assert(!valid(invalid));
    d.p={235,M};assert(h.cast(0,1));run(130);
    assert(b.snap.f.held(0)==0 && c.snap.f.puck[0].travel().len()==0);
    assert(h.cast(0,1));run(130);
    assert(b.snap.f.held(0)<0 && b.snap.f.puck[0].v.x>2400 && b.snap.f.puck[0].travel().len()<=1000.1f);
    h.begin({}, {},{{CurveShot,Dash}},false);h.phase=Live;
    h.f.side[1].charge=100;
    b.target={800,350};++b.key[0];run(150);
    for(int i=0;i<480;i++)h.step();
    run(120);assert(std::abs(b.snap.f.side[1].fx[CurveShot]-2)<.001f);
    d={{743,350},{1050,0}};h.step();
    assert(d.preview==previewSteps);
    ++b.key[1];run(150);
    assert(b.snap.f.puck[0].dash==dashSteps && c.snap.f.puck[0].preview==previewSteps);
    auto full=Match::forecast(b.snap.f,b.snap.table(),b.snap.f.puck[0],1);
    auto shortPath=Match::forecast(c.snap.f,c.snap.table(),c.snap.f.puck[0],-1);
    assert(full.size()>shortPath.size());
    invalid=c.snap;invalid.f.puck[0].preview=previewSteps+1;assert(!valid(invalid));
    for(int i=0;i<previewSteps;i++)h.step();
    run(120);assert(!b.snap.f.puck[0].preview && b.snap.f.puck[0].dash==dashSteps);
    a.snap.gear[1]={{IceLock,CurveShot}};
    h.begin(a.snap.cfg,{},a.snap.gear[1],false);h.phase=Live;h.f.side[1].charge=100;
    h.f.side[1].p={878,305};d={{720,305},{300,0}};
    b.target={600,305};++b.key[0];++b.key[1];run(100);h.step();run(100);
    assert(b.snap.f.puck[0].iceStriker==1);
    b.target={890,305};run(100);
    for(int k=1;k<iceSteps;++k)h.step();
    run(100);assert(b.snap.f.puck[0].preview==previewSteps && c.snap.f.puck[0].turn>0);
    a.snap.gear[1]={{Flash,Dash}};
    h.begin(a.snap.cfg,{},a.snap.gear[1],false);h.phase=Live;
    d={{499,M},{-850,0}};b.failedSlot=-1;++b.key[0];run(110);
    assert(b.failedSlot==0 && h.f.side[1].charge==50);
    d={{501,M},{-850,0}};b.failedSlot=-1;++b.key[0];run(110);
    assert(b.failedSlot==-1 && b.snap.f.side[1].blink && c.snap.f.puck[0].v.x<0);
    // Khách bật vòng trước khi đĩa tới, giữ đúng 2,5 giây rồi phóng cùng Power Shot.
    a.snap.gear[1]={{Magnet,0}};
    h.begin(a.snap.cfg,{},a.snap.gear[1],false);
    h.f.side[1].charge=100;b.target={878,M};
    ++b.key[0];run(120);
    assert(b.snap.phase==Serve && c.snap.f.side[1].magnetWaiting);
    h.phase=Live;
    for(int k=0;k<1200;++k){d={{250,88},{350,0}};h.step();}
    run(120);assert(b.snap.f.side[1].magnetWaiting);
    d={{540,M},{1600,0}};
    assert(b.snap.f.side[1].fx[Magnet]==4 && c.snap.f.held(1)<0);
    for(int k=0;k<45 && h.f.held(1)<0;++k)h.step();
    assert(h.f.held(1)==0);
    float initial=d.stored.len();
    for(int k=0;k<600;++k)h.step();
    run(120);
    assert(b.snap.f.held(1)==0 && std::abs(c.snap.f.side[1].fx[Magnet]-2.5f)<.01f);
    ++b.key[1];++b.key[0];run(100);
    assert(b.snap.f.puck[0].power==powerSteps && c.snap.f.puck[0].v.x<0);
    assert(std::abs(b.snap.f.puck[0].v.len()-initial*1.2f*1.8f)<.1f);
    invalid=b.snap;invalid.f.puck[0].power=powerSteps+1;assert(!valid(invalid));
    invalid=b.snap;invalid.f.puck[0].frostBoost=2;assert(!valid(invalid));
    invalid=b.snap;invalid.f.puck[0].frostLimit=9999;assert(!valid(invalid));
    invalid=b.snap;invalid.f.side[1].fx[Frost]=10.5f;assert(!valid(invalid));
    invalid=b.snap;invalid.f.side[1].frostCooldown=481;assert(!valid(invalid));
    invalid=b.snap;invalid.f.side[1].frostCooldown=-1;assert(!valid(invalid));
    invalid=b.snap;invalid.f.side[1].magnetWaiting=2;assert(!valid(invalid));
    invalid=b.snap;invalid.f.puck[0].launchLimit=-1;assert(!valid(invalid));
    // Đĩa phóng từ Magnet vượt trần đúng 240 bước, cả hai máy cùng về trần.
    d.p.y=80;
    for(int k=0;k<powerSteps-1;++k)h.step();
    run(110);
    assert(b.snap.f.puck[0].power==1 && c.snap.f.puck[0].v.len()>maxSpeed);
    h.step();run(110);
    for(auto scene:{&h.f,&b.snap.f,&c.snap.f}){
        assert(!scene->puck[0].power && std::abs(scene->puck[0].v.len()-maxSpeed)<.1f);
        assert(scene->puck[0].momentum<=maxSpeed);
    }
    // Ba đĩa, cùng kiểm tra thông tin máy chủ, khách chơi và khán giả.
    a.snap.cfg.mode=3;a.snap.gear[1]={{Magnet,Frost}};
    h.begin(a.snap.cfg,{},a.snap.gear[1],false);h.phase=Live;
    h.f.side[1].charge=100;
    auto& pack=h.f.puck;
    pack[0]={{502,90},{-1700,0}};pack[1]={{498,M},{1550,0}};pack[2]={{502,390},{-1500,0}};
    ++b.key[1];run(100);h.step();run(100);
    for(auto scene:{&h.f,&b.snap.f,&c.snap.f}){
        assert(scene->count==3 && scene->side[1].fx[Frost]>9.9f);
        assert(std::abs(scene->puck[0].travel().len()-1740)<.1f);
        assert(std::abs(scene->puck[1].travel().len()-1000)<.1f);
        assert(std::abs(scene->puck[2].travel().len()-1650)<.1f);
    }
    ++b.key[0];run(100);
    pack[0]={{769,M-82},{650,0}};pack[1]={{766,M+80},{720,0}};pack[2]={{786,M},{1450,0}};
    h.step();run(100);
    for(auto scene:{&h.f,&b.snap.f,&c.snap.f}){
        assert(scene->held(1)==2 && scene->side[1].charge==5);
        assert(scene->puck[0].travel().x>0 && scene->puck[1].travel().x>0);
    }
    ++b.key[0];run(110);
    for(auto scene:{&h.f,&b.snap.f,&c.snap.f}){
        assert(scene->held(1)<0 && scene->puck[2].v.x< -2200);
        assert(std::abs(scene->puck[2].travel().len()-1000)<.1f);
        assert(scene->puck[0].v.x>0 && scene->puck[1].v.x>0);
    }
    // Ba đĩa không làm tăng phí duy trì. Máy khách không được bỏ qua hồi chiêu.
    for(int k=0;k<3;++k)pack[k]={{650,110.f+145*k},{}};
    for(int k=2;k<240;++k)h.step();
    run(110);
    for(auto scene:{&h.f,&b.snap.f,&c.snap.f}){
        assert(scene->side[1].charge==0 && !scene->side[1].fx[Frost] && scene->side[1].frostCooldown==480);
        for(auto& disk:scene->puck)assert(disk.slow<0);
    }
    h.f.side[1].charge=100;
    ++b.key[1];run(110);assert(h.f.side[1].charge==100 && b.snap.f.side[1].frostCooldown==480);
    for(int k=0;k<480;++k)h.step();
    ++b.key[1];run(110);
    for(auto scene:{&h.f,&b.snap.f,&c.snap.f})assert(scene->side[1].charge==50 && scene->side[1].fx[Frost]==10);
    std::cout<<"LAN: 3 pucks, Frost + Magnet host/guest/viewer PASS"<<std::endl;
    h.begin({},{{Expansion,Donate}},{{Expansion,Mine}},false);h.phase=Live;
    a.snap.cfg=h.cfg;a.snap.gear[0]=h.gear[0];a.snap.gear[1]=h.gear[1];
    h.f.side[0].charge=h.f.side[1].charge=100;
    assert(h.cast(0,0));run(120);++b.key[0];run(120);
    assert(h.f.width()==2000 && b.snap.f.width()==2000 && c.snap.f.width()==2000);
    b.target={1400,M};run(120);assert(h.aim[1].x==1400);
    h.f.side[1].charge=90;h.f.side[0].charge=50;
    ++b.key[1];run(120);assert(b.snap.f.side[1].mineCount()==1);
    assert(h.cast(0,1));run(120);assert(b.snap.f.side[0].capacity()==110);
    ++b.key[0];run(120);assert(h.f.width()==1500 && b.snap.f.width()==1500);
    a.poll(h);b.poll(p);c.poll(q);
    assert(a.stats.measured && b.stats.measured && b.stats.loss==0);
    Sleep(5500);
    a.poll(h);b.poll(p);c.poll(q);
    assert(a.stalled() && b.stalled() && a.snap.occupied);
    run(250);
    assert(!a.stalled() && !b.stalled() && a.snap.occupied && b.mode==Lan::Guest);
    std::cout<<"5.5s interruption and recovery PASS"<<std::endl;
    c.close();b.close();run(210);
    assert(!a.snap.occupied && !a.snap.watch);
    std::cout<<"PASS room discovery, password, ready, input, spectator, rotation, leave; "<<sizeof(Packet)<<" bytes\n";
}
