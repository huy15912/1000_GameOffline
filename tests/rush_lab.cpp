#define PUCK_RUSH_CONTACT_LAB
#ifndef UNICODE
#define UNICODE
#endif
#include "../src/rush/lab_mouse.hpp"
#include "../src/rush/lab_puck.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace rush;

void begin(Match& m,int tempo=1){
    m=Match{};m.begin({0,0,0,1,0,tempo},{},{},false);
    m.phase=Live;m.f.puck[0].v={-serveSpeed,0};
}
void unitTests(){
    using G=Match::PadGrace;
    assert(G::ticks(500)==5&&G::ticks(500.1f)==4&&G::ticks(900)==4);
    assert(G::ticks(900.1f)==3&&G::ticks(1300)==3&&G::ticks(1300.1f)==2);
    for(float speed:{400.f,700.f,1100.f,1700.f}){
        Match m;begin(m);
        auto& d=m.f.puck[0];auto& s=m.f.side[0];
        int ticks=G::ticks(speed);
        m.grace.arm(0,0,speed);
        s.fx[PowerShot]=1;
        for(int i=1;i<=ticks+1;++i){
            // Ép một lần tiếp cận mới mỗi tick để kiểm tra chính xác thời điểm mở khóa.
            d={s.p+V{57,0},{-600,0}};m.pressing[0][0]=false;
            m.step();
            assert((d.p-s.p).len()>=55.99f);
            if(i<=ticks){
                assert(m.sample.blocked&&!m.sample.hit&&m.sample.protectedTicks==ticks-i+1);
                assert(d.v.x<0&&d.momentum==0&&s.charge==50&&s.fx[PowerShot]>0&&m.f.serial==0);
            }else assert(!m.sample.blocked&&m.sample.hit&&d.v.x>0&&s.fx[PowerShot]==0);
        }
        m.serve();assert(!m.grace.left(0,0));
    }
    Match m;begin(m);
    m.grace.arm(0,0,720);
    m.f.puck[0]={{980,M},{600,0}};m.step();
    assert(m.f.puck[0].v.x<0&&m.grace.left(0,0)==3&&m.grace.left(0,1)==0);
    m.f.count=3;
    m.f.puck[1]={{179,M},{-600,0}};m.f.puck[2]={{530,M},{600,0}};
    m.step();assert(m.f.puck[1].v.x>0&&m.grace.left(1,0)>0&&m.grace.left(2,0)==0);
    assert(m.grace.left(0,0)==2);
    std::cout<<"i-frame boundaries, expiry, power, wall, serve, multi-puck OK\n";
}

void puckTests(){
    Match m;begin(m);
    auto& d=m.f.puck[0];
    d.momentum=2400;
    assert(m.f.radius()==19&&m.f.visualRadius()==19);
    m.f.growPuck=true;
    for(float speed:{395.f,700.f,1220.f,1740.f,2400.f}){
        d.momentum=speed;
        float k=speed<=700?0.f:speed>=1740?1.f:.5f;
        assert(std::abs(m.f.radius()-(19+1.9f*k))<.0001f);
        assert(std::abs(m.f.visualRadius()-(19+3.8f*k))<.0001f);
    }
    // Cùng đường lướt cách tâm vợt 57 px, chỉ đĩa đã lớn mới chạm.
    for(bool grow:{false,true}){
        begin(m);m.f.growPuck=grow;
        d={{150,M+57},{-1740,0}};d.momentum=maxSpeed;
        int hits=0;
        for(int i=0;i<8;++i){m.step();hits+=m.sample.hit;}
        assert(hits==int(grow));
    }
    PuckGuide guide;
    assert(PuckGuide::autoTicks(395)==3&&PuckGuide::autoTicks(699)==3);
    assert(PuckGuide::autoTicks(700)==6&&PuckGuide::autoTicks(1299)==6);
    assert(PuckGuide::autoTicks(1300)==9&&PuckGuide::autoTicks(1740)==9);
    for(int fixed:{0,3,6,9})for(int tempo:{0,1})for(V pos:{V{410,M},V{975,24},V{975,486},V{25,24}}){
        begin(m,tempo);m.f.growPuck=tempo;
        d={pos,{pos.x<100?-1200.f:1200.f,pos.y<100?-950.f:950.f}};
        d.momentum=tempo?d.v.len():0;d.spin=1.2f;
        guide.fixedTicks=fixed;
        int ticks=guide.predict(m.f,m.table(),d);
        assert(ticks==(fixed?fixed:9));
        assert(m.f.time==0&&d.p.x==pos.x&&d.p.y==pos.y);
        for(int i=1;i<=ticks;++i){
            m.step();
            assert(d.p.x==guide.path[i].x&&d.p.y==guide.path[i].y);
            assert(d.p.x>=m.f.radius()&&d.p.x<=W-m.f.radius());
            assert(d.p.y>=m.f.radius()&&d.p.y<=H-m.f.radius());
        }
    }
    std::cout<<"Puck scaling, grazing contact and 3/6/9-tick guide with spin and banks OK\n";
}

void mouseTests(){
    LabMouse mouse;
    RAWMOUSE packet{};packet.lLastX=20;packet.lLastY=-10;
    mouse.packet(packet);assert(mouse.motion.pending.len()==0);
    mouse.active=true;
    mouse.packet(packet);mouse.packet(packet);
    mouse.active=false;
    for(int i=4;i>0;--i){
        V part=mouse.motion.take(i);
        assert(part.x==10&&part.y==-5);
    }
    assert(mouse.motion.pending.len()==0);
    mouse.motion.add(600,40);mouse.clear();assert(mouse.motion.pending.len()==0);
    Match m;begin(m);m.relativePad=true;
    auto drag=[&](float dx,float dy){
        m.aim[0]=LabMotion::target(m.f.side[0].p,{dx,dy},100);m.step(1);
        return m.f.side[0].p;
    };
    assert(drag(-900,0).x==R);
    assert(drag(0,0).x==R);
    assert(drag(3,0).x==R+3);
    assert(drag(0,-900).y==R);
    assert(drag(0,1).y==R+1);
    for(float dy:{-12.f,12.f}){
        begin(m);m.relativePad=true;
        m.f.side[0].p={245,M+dy};m.f.puck[0].p={302,M};
        for(int i=0;i<18;++i){
            auto p=drag(14,0);
            assert(p.y==M+dy&&p.x<m.f.puck[0].p.x);
        }
        auto p=m.f.side[0].p;
        assert((drag(0,0)-p).len()==0);
        assert(drag(-4,dy).y==M+dy*2);
    }
    std::cout<<"Raw motion, wall reversal and straight pushes OK\n";
}

// So sánh từ cú chạm đầu tiên. Log cũ chỉ có đích chuột, nên dùng chênh lệch
// giữa các đích làm đầu vào tương đối và giữ nguyên vị trí lúc chạm.
void compareDrag(const char* file){
    std::ifstream input(file);std::string row;
    assert(std::getline(input,row));
    Match old,relative;LabMotion motion;
    int run=0,frame=-1,oldReverse=0,newReverse=0,hits=0;
    V prev{};
    bool comparing=false;
    while(std::getline(input,row)){
        std::replace(row.begin(),row.end(),',',' ');
        std::istringstream in(row);float v[51];
        for(auto& x:v)assert(in>>x);
        if(v[1]!=run){
            run=int(v[1]);begin(old,int(v[5]));comparing=false;motion.pending={};
        }
        V aim{v[9],v[10]};
        old.aim[0]=aim;old.step(int(v[4]));
        assert(old.f.side[0].p.x==v[15]&&old.f.side[0].p.y==v[16]&&old.f.puck[0].p.x==v[23]&&old.f.puck[0].p.y==v[24]);
        if(comparing){
            if(frame!=v[3])motion.add(aim.x-prev.x,aim.y-prev.y);
            relative.aim[0]=LabMotion::target(relative.f.side[0].p,motion.take(int(v[4])),100);
            relative.step(1);
            if(v[5]){
                oldReverse+=int(v[46]);
                newReverse+=relative.sample.hit&&relative.sample.incoming.x>0&&relative.sample.outgoing.x<0;
            }
            if(run==72 && v[0]>=26498 && v[0]<=26512){
                auto p=relative.f.side[0].p;
                if(v[0]==26509||v[0]==26512)
                    std::cout<<"tick "<<v[0]<<" old Y "<<v[16]<<" new Y "<<p.y<<" old vx "<<v[29]
                        <<" new vx "<<relative.f.puck[0].v.x<<"\n";
                assert(p.x<relative.f.puck[0].p.x&&relative.f.puck[0].v.x>0);
                if(v[0]<=26510)assert(p.y==244.68239f);
            }
        }else if(old.sample.hit){
            relative=old;relative.relativePad=true;comparing=true;++hits;
        }
        frame=int(v[3]);prev=aim;
    }
    std::cout<<hits<<" runs compared, momentum reversals "<<oldReverse<<" -> "<<newReverse<<"\n";
}

// So sánh cùng luồng đích chuột ở độ phân giải 240 bước/giây, không sửa log gốc.
void replay(const char* file){
    std::ifstream input(file);std::string row;
    assert(std::getline(input,row));
    Match legacy,current;
    int run=0,ticks=0,oldHits=0,newHits=0,blocks=0,oldReverse=0,newReverse=0;
    while(std::getline(input,row)){
        std::replace(row.begin(),row.end(),',',' ');
        std::istringstream in(row);float v[48];
        for(auto& x:v)assert(in>>x);
        if(run!=int(v[1])){
            run=int(v[1]);begin(legacy,int(v[5]));begin(current,int(v[5]));legacy.useGrace=false;
        }
        for(auto m:{&legacy,&current}){m->aim[0]={v[9],v[10]};m->step(int(v[4]));}
        auto& d=legacy.f.puck[0];auto& p=legacy.f.side[0];
        assert(v[0]==++ticks&&v[15]==p.p.x&&v[16]==p.p.y&&v[23]==d.p.x&&v[24]==d.p.y&&
            v[29]==d.v.x&&v[30]==d.v.y&&v[43]==legacy.sample.hit);
        auto& a=legacy.sample;auto& b=current.sample;
        oldHits+=a.hit;newHits+=b.hit;blocks+=b.blocked;
        oldReverse+=a.hit&&a.incoming.x>0&&a.outgoing.x<0;
        newReverse+=b.hit&&b.incoming.x>0&&b.outgoing.x<0;
        if(b.blocked||a.hit!=b.hit||(run==54&&ticks>=21199&&ticks<21212))
            std::cout<<"tick "<<ticks<<" run "<<run<<" old "<<a.hit<<" new "<<b.hit
                <<" blocked "<<b.blocked<<" remaining "<<b.protectedTicks<<" vx "<<b.outgoing.x
                <<" gap "<<(current.f.puck[0].p-current.f.side[0].p).len()-56<<"\n";
    }
    std::cout<<ticks<<" ticks. hits "<<oldHits<<" -> "<<newHits<<", reverse "<<oldReverse<<" -> "<<newReverse<<", blocked "<<blocks<<"\n";
}
int main(int argc,char** argv){
    unitTests();mouseTests();puckTests();
    if(argc>2&&std::string(argv[1])=="--relative")compareDrag(argv[2]);
    else if(argc>1)replay(argv[1]);
}
