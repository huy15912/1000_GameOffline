#include "../src/rush/lan.hpp"
#include <cassert>
#include <iostream>
using namespace rush;
void delayedFrames(){
    Packet p{};p.kind=Input;
    assert(p.bytes()<200);
    std::cout<<"Input "<<p.bytes()<<" bytes"<<std::endl;
    p.kind=State;p.state.stage=1;p.state.phase=Live;
    p.state.f.side[0].p={122,M};p.pointer=p.state.f.side[1].p={878,M};
    GuestMotion motion;
    float raw=0,predicted=0;
    int n=0;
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
        raw+=std::abs(target-p.state.f.puck[0].p.x);
        predicted+=std::abs(target-view.puck[0].p.x);++n;
    }
    std::cout<<"Synthetic mean error at server input time "<<raw/n<<" -> "<<predicted/n<<std::endl;
    assert(predicted<raw*.25f);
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
int main(){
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
    b.ready=true;run(170);assert(a.snap.ok[1]);
    assert(a.snap.gear[1].skill[1]==IceLock && c.snap.gear[1].skill[1]==IceLock);
    a.snap.stage=1;h.begin(a.snap.cfg,{{Dash,1}},a.snap.gear[1],false);h.phase=Live;
    b.target={654,213};++b.key[0];run(210);
    assert(h.aim[1].x==654 && h.f.side[1].used==1 && c.snap.f.side[1].used==1);
    // Vợt khách quét qua đĩa đang đi về trái. Dự đoán hiển thị lẫn máy chủ đều phải dừng ở mặt phải.
    h.f.puck[0]={{749,225},{-155,0}};
    auto p0=h.f.side[1].p;
    auto hit=Match::firstTouch(h.f,p0,h.aim[1],0);
    assert(hit.disc==0 && hit.time<1);
    h.step();run(105);
    assert(b.snap.f.side[1].p.x>b.snap.f.puck[0].p.x && b.snap.f.puck[0].v.x<0);
    assert(c.snap.f.puck[0].owner==1);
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
    assert(b.snap.f.puck[0].slow==0 && c.snap.f.puck[0].travel().len()<220);
    invalid=b.snap;invalid.f.source[1]=3;assert(!valid(invalid));
    invalid=b.snap;invalid.f.puck[0].holder=2;assert(!valid(invalid));
    d.p={235,M};assert(h.cast(0,1));run(130);
    assert(b.snap.f.held(0)==0 && c.snap.f.puck[0].travel().len()==0);
    assert(h.cast(0,1));run(130);
    assert(b.snap.f.held(0)<0 && b.snap.f.puck[0].v.x>840);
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
    c.close();b.close();run(210);
    assert(!a.snap.occupied && !a.snap.watch);
    std::cout<<"PASS room discovery, password, ready, input, spectator, rotation, leave; "<<sizeof(Packet)<<" bytes\n";
}
