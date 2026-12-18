#include "../src/rush/engine.hpp"
#include <cassert>
#include <iostream>
using namespace rush;
static void multiPuckSkills(){
    for(int side:{0,1})for(int tempo:{0,1}){
        Match m;
        Gear pair{{Magnet,Frost}};
        auto begin=[&]{
            m.begin({3,0,0,1,0,tempo},pair,pair,false);
            m.phase=Live;m.f.side[side].charge=100;
            assert(m.f.count==3);
        };
        auto& p=m.f.puck;auto& s=m.f.side[side];
        float sign=side?-1.f:1.f;
        begin();
        // Hai đĩa ra cùng lúc, một đĩa đi ngược vào vùng băng ở làn giữa.
        p[0]={{500-sign*2,95},{sign*1500,0}};
        p[1]={{500+sign*2,M},{-sign*1410,0}};
        p[2]={{500-sign*2,415},{sign*1700,0}};
        assert(m.cast(side,1));
        assert(p[0].slow==side && p[1].slow==-1 && p[2].slow==side);
        m.step();
        assert(p[0].slow==-1 && p[1].slow==side && p[2].slow==-1);
        assert(std::abs(p[0].travel().len()-1650)<.1f);
        assert(std::abs(p[1].travel().len()-1000)<.1f);
        assert(std::abs(p[2].travel().len()-maxSpeed)<.1f);
        // Trường hợp cả ba đĩa ở trên sân nhà, kể cả Dash và đĩa chậm.
        for(int j=0;j<3;++j)p[j].p.x=500-sign*110;
        p[0].dash=dashSteps;p[1].v={-sign*540,0};m.step();
        assert(std::abs(p[1].travel().len()-540)<.1f);
        for(auto& d:p)assert(d.slow==side && d.travel().len()<=1000.1f);
        // Thay đổi thứ tự đĩa trong mảng để kiểm tra ưu tiên khoảng cách.
        for(int nearest:{0,1,2}){
            begin();
            for(int j=0;j<3;++j)p[j]={{500+sign*85,110.f+j*145},{-sign*400,0}};
            assert(m.cast(side,0) && s.magnetWaiting);
            int upper=(nearest+1)%3,lower=(nearest+2)%3;
            p[upper]={s.p+V{sign*107,-80},{-sign*320,0}};
            p[lower]={s.p+V{sign*110,81},{-sign*400,0}};
            p[nearest]={s.p+V{sign*95,0},{-sign*1000,0}};
            m.step();
            assert(!s.magnetWaiting && m.f.held(side)==nearest && m.holdLeft[side]==holdSteps);
            assert(p[upper].holder<0 && p[lower].holder<0);
            V first=p[upper].p,last=p[lower].p;
            for(int k=0;k<12;++k)m.step();
            assert((p[upper].p-first).len()>10 && (p[lower].p-last).len()>10);
            assert(m.f.held(side)==nearest && m.cast(side,0));
            assert(m.f.held(side)<0 && !s.fx[Magnet] && s.charge==55);
            assert(p[nearest].v.x*sign>1500 && p[upper].v.x*sign<0 && p[lower].v.x*sign<0);
            m.step();assert(m.f.held(side)<0);
        }
    }
    std::cout<<"3 pucks: Frost crossings and Magnet nearest of 3, both sides and tempos PASS"<<std::endl;
}
static void powerShotTiming(){
    Match m;
    for(int i:{0,1})for(int tempo:{0,1}){
        float sign=i?-1.f:1.f;
        auto& d=m.f.puck[0];auto& pad=m.f.side[i];
        for(int fury:{0,100,241,242,500}){
            Gear kit{{PowerShot,Overdrive}};
            m.begin({1,0,0,1,0,tempo},kit,kit,false);m.phase=Live;
            pad.charge=100;pad.fury=fury;
            d={pad.p+V{sign*57,0},{-sign*1700,0}};
            assert(m.cast(i,0));m.step();
            // Va chạm thật. Nhịp Động năng cộng 115 trước khi nhân Power Shot.
            float base=tempo?1700*.99953f+115:1700*.99953f*.93f;
            float expected=base*1.8f*(fury?1.35f:1.f);
            assert(std::abs(d.v.x*sign-expected)<.1f && d.power==powerSteps && !pad.fx[PowerShot]);
            if(tempo)assert(std::abs(d.momentum-expected)<.1f);
            // Cho đĩa nảy ngoài miệng gôn, không chạm thêm vợt trong 1 giây.
            d.p.y=75;
            for(int step=1;step<powerSteps;++step)m.step();
            assert(d.power==1 && d.v.len()>rageSpeed && m.phase==Live);
            m.step();
            float limit=fury>powerSteps+1?rageSpeed:maxSpeed;
            assert(!d.power && std::abs(d.v.len()-limit)<.1f && d.momentum<=limit);
            if(fury==242){m.step();assert(!pad.fury && d.v.len()<=maxSpeed+.1f);}
        }
        for(int skill:{IceLock,CurveShot}){
            Gear kit{{PowerShot,skill}};
            m.begin({1,0,0,1,0,tempo},kit,kit,false);m.phase=Live;
            pad.charge=100;d={{500-sign*200,M},{-sign*160,0}};
            assert(m.cast(i,0) && m.cast(i,1));
            m.aim[i]={500-sign*60,M};m.step();
            assert(!pad.fx[PowerShot] && d.power==powerSteps && (d.ice || d.preview));
            m.aim[i]={i?878.f:122.f,M};
            for(int k=0;k<iceSteps && (d.ice || d.preview);++k)m.step();
            assert(!d.ice && !d.preview && d.power==powerSteps);
            m.step();assert(d.power==powerSteps-1);
        }
        Gear kit{{PowerShot,Dash}};
        m.begin({3,0,0,1,0,tempo},kit,kit,false);m.phase=Live;
        assert(m.cast(i,0));
        for(int k=0;k<1440;++k){
            if(k==1439){
                assert(pad.fx[PowerShot]>0);
                m.f.puck[2]={pad.p+V{sign*57,0},{-sign*1400,0}};
            }
            m.step();
        }
        assert(!d.power && !m.f.puck[1].power && m.f.puck[2].power==powerSteps);
    }
    // Đánh thẳng giữa hai dải tăng tốc Neon Circuit suốt một giây.
    for(int tempo:{0,1})for(int spring:{0,1}){
        m.begin({1,1,0,1,0,tempo},{{PowerShot,Dash}},{},false);m.phase=Live;
        if(spring)m.f.event=4;
        auto& puck=m.f.puck[0];
        puck={{500,20},{0,-3700}};puck.owner=0;
        assert(m.cast(0,0));m.boostHit(0,puck);
        float speed=puck.v.len();m.step();
        assert(puck.v.len()>speed && puck.v.len()<speed+maxSpeed*.31f+166);
        for(int tick=1;tick<powerSteps;++tick){
            float before=puck.v.len();m.step();
            assert(puck.v.len()<=before+maxSpeed*.31f+166 && m.phase==Live);
        }
        assert(!puck.power && puck.v.len()<=maxSpeed+.1f);
    }
    std::cout<<"Power Shot: real hits, cap expiry, Overdrive, Ice, Curve, Multi Puck and rails PASS"<<std::endl;
}
static void frostTiming(){
    static_assert(cost[Frost]==50 && frostDrain==5 && frostRestSteps==480);
    for(int side:{0,1})for(int mode:{1,3}){
        Match m;
        auto& s=m.f.side[side];
        auto start=[&](int rage){
            Gear g{{Frost,Overdrive}};
            m.begin({mode},g,g,false);m.phase=Live;s.charge=float(rage);
            for(int k=0;k<m.f.count;++k)m.f.puck[k]={{side?675.f:325.f,110.f+145*k},{}};
        };
        auto steps=[&](int n){while(n--)m.step();};
        start(49);assert(!m.cast(side,0) && s.charge==49 && !s.frostCooldown);
        start(50);assert(!m.cast(side,0) && s.charge==50 && !s.fx[Frost] && !s.frostCooldown);
        start(100);assert(m.cast(side,0) && s.charge==50);
        for(int second=1;second<=10;++second){
            steps(239);
            assert(s.charge==55-5*second && s.fx[Frost]>0);
            for(int k=0;k<m.f.count;++k)assert(m.f.puck[k].slow==side);
            m.step();
            assert(s.charge==50-5*second);
        }
        assert(!s.fx[Frost] && s.frostCooldown==480);
        s.charge=100;
        steps(479);assert(!m.cast(side,0) && s.charge==100 && s.frostCooldown==1);
        m.step();assert(m.cast(side,0) && s.charge==50 && !m.cast(side,1));
        s.charge+=20;
        // Overdrive giữ nguyên hiệu lực khi Frost hết nộ sớm.
        assert(m.cast(side,1) && s.charge==5);
        steps(239);assert(s.fx[Frost]>0 && s.charge==5);
        m.step();assert(!s.fx[Frost] && s.frostCooldown==480 && s.charge==0 && s.fury==720);
        for(int k=0;k<m.f.count;++k)assert(m.f.puck[k].slow<0);
        start(100);assert(m.cast(side,0));s.charge+=15;assert(m.cast(side,1));
        assert(!s.fx[Frost] && s.frostCooldown==480 && s.charge==0 && s.fury==960);
        for(int k=0;k<m.f.count;++k)assert(m.f.puck[k].slow<0);
        start(53);assert(m.cast(side,0));steps(240);
        assert(s.charge==0 && !s.fx[Frost] && s.frostCooldown==480);
        start(70);assert(m.cast(side,0));steps(960);
        assert(s.charge==0 && !s.fx[Frost] && s.frostCooldown==480);
        start(100);assert(m.cast(side,0));steps(241);m.point(side);
        assert(!s.fx[Frost] && s.charge==45 && s.frostCooldown==480);
        while(m.phase!=Live)m.step();
        assert(!s.frostCooldown && s.charge==45);
    }
    std::cout<<"Frost cost, depletion, 2 s cooldown, Overdrive and serve PASS"<<std::endl;
}
static void passiveRules(){
    Match m;auto& s=m.f.side[0];auto& d=m.f.puck[0];
    auto begin=[&](int id){
        Gear g{{PowerShot,CurveShot},0,0,0,id};
        m.begin({1,0,0,3},g,{},false);m.phase=Live;
        s.p=m.aim[0]={300,M};
        d={{355,M},{-600,0}};d.owner=1;
        m.touch[0]={};m.touch[1]={};
    };
    auto hit=[&]{
        d.owner=1;d.v={-600,0};d.p={355,M};
        m.pressing[0][0]=false;
        m.contact(d,0,0,19);
    };
    begin(Spammer);s.gain(250);assert(s.charge==150 && s.capacity()==150);
    begin(Parry);assert(m.tryParry(0) && !m.tryParry(0));hit();
    assert(s.charge==78 && s.parry==-24 && std::abs(d.v.len()-563.58f)<.1f);
    hit();assert(s.charge==91);
    for(int k=0;k<24;++k)s.advance();
    assert(m.tryParry(0));
    for(int k=0;k<72;++k)s.advance();
    assert(s.parry==-168 && !m.tryParry(0));
    for(int k=0;k<168;++k)s.advance();
    assert(m.tryParry(0));
    begin(Gambler);
    int refunds=0;
    for(int k=0;k<200;++k){
        s.charge=100;s.fx[PowerShot]=0;assert(m.cast(0,0));
        assert(s.charge==55 || s.charge==77.5f);refunds+=s.charge==77.5f;
    }
    assert(refunds>20 && refunds<80);
    begin(Momentum);for(int k=0;k<6;++k)hit();
    assert(s.layers==5 && std::abs(d.v.len()-558*1.15f)<.1f);
    assert(m.cast(0,0) && !s.layers);
    begin(LastStand);m.f.side[1].score=8;hit();assert(s.charge==69.5f);
    s.score=8;hit();assert(s.charge==82.5f);
    begin(BankMaster);d.owner=0;d.v={1000,0};
    for(int j=0;j<3;++j)m.bank(d,19);
    assert(d.banks==2 && std::abs(d.v.len()-1166.4f)<.1f);
    begin(Capacitor);s.gain(99);assert(s.reserve==30 && s.charge==100);
    assert(m.cast(0,0) && s.charge==85 && !s.reserve);
    s.gain(45);m.point(0);assert(!s.reserve);
    begin(Precision);s.v={0,500};hit();
    assert(s.charge==71 && std::abs(d.spin-.24f)<.001f);
    begin(Berserker);s.charge=20;hit();assert(std::abs(d.v.len()-669.6f)<.1f && !s.enraged());
    begin(QuickDraw);d.entry=1;hit();assert(s.charge==75 && !d.entry);
    begin(QuickDraw);d={{501,M},{-550,0}};m.step();assert(d.entry==60);
    for(int k=0;k<60;++k)m.step();
    assert(d.entry==0);
    begin(Insurance);m.point(1);assert(s.charge==93);
    begin(Insurance);m.point(1,true);assert(s.charge==73);
    begin(Echo);s.charge=100;assert(m.cast(0,0) && m.cast(0,1) && s.charge==35 && s.echo==1440);
    begin(Payback);m.point(1);m.after();
    assert(s.pay==1 && s.capacity()==200 && s.charge==73);
    s.gain(30);assert(s.charge==133);s.gain(99);assert(s.charge==200);
    assert(m.f.baseCeiling(d,0)==2000);s.fury=4;assert(m.f.baseCeiling(d,0)==2400);
    m.point(1);m.after();assert(s.charge==100 && s.pay==-3 && s.capacity()==100);
    for(int left=2;left>=0;--left){
        assert(s.pay==-left-1);m.point(1);m.after();
    }
    assert(s.pay==1);
    begin(Oracle);m.f.time=1;assert(Match::forecast(m.f,m.cfg,d,0,true).empty());
    m.f.time=2;auto path=Match::forecast(m.f,m.cfg,d,0,true);
    assert(path.size()>10 && Match::forecast(m.f,m.cfg,d,1,true).empty());
    assert(Match::forecast(m.f,m.cfg,d,-1,true).empty());
    m.split(1,0);for(int j:{2,3})assert(Match::forecast(m.f,m.cfg,m.f.ghost[j],0,true).size()>5);
    m.f.time=3;assert(Match::forecast(m.f,m.cfg,d,0,true).empty());
    begin(Juggernaut);
    assert(s.radiusAt(55)==R && s.radiusAt(880)==R && s.radiusAt(300)==R*1.1f && s.radiusAt(700)==R*1.1f);
    d.p.x=358;m.contact(d,0,0,19);assert(d.owner==0);
    for(int mode:{0,4}){
        Gear g;g.passive=Juggernaut;m.begin({mode},g,g,false);
        assert(m.f.side[0].radius()==R && m.f.side[1].passive==-1);
    }
    std::cout<<"All 15 passives, timers, caps and Oracle visibility PASS"<<std::endl;
}
static void protectedServe(){
    int worst=0;
    for(int mode:{1,3})for(int passive:{Spammer,Juggernaut})for(int seed=0;seed<100;seed++){
        Gear g;g.passive=passive;Match m;
        m.rng.seed(seed);m.begin({mode,0,0,1,0,1},g,g,false);
        m.aim[0]=m.aim[1]={500,M};
        while(m.phase==Serve){
            m.step();
            for(auto& s:m.f.side){
                assert((s.p-V{500,M}).len()>=centerRadius+s.radius()-.01f && !s.v.len());
                for(int j=0;j<m.f.count;++j)assert((s.p-m.f.puck[j].p).len()>s.radius()+m.f.radius());
            }
        }
        for(int n=0;n<120;++n)m.step();
        worst=std::max(worst,m.f.rally);
        assert(m.f.rally<=4 && m.f.puck[0].momentum<1000);
        m.aim[0]={120,M};m.step();assert(!m.f.serveGuard);
    }
    std::cout<<"400 contested serves, 0.5 s max rally "<<worst<<" PASS"<<std::endl;
}
static void newActives(){
    Match m;
    auto setup=[&](int a,int b){
        m.begin({},{{a,b}},{{a,b}},false);m.phase=Live;
        for(auto& s:m.f.side)s.charge=100;
        m.f.puck[0]={{500,M},{900,0}};
    };
    auto& p=m.f.side[0];auto& q=m.f.side[1];auto& d=m.f.puck[0];
    setup(ResetSpeed,Silence);
    d.dash=50;d.momentum=1600;assert(m.cast(0,0) && !d.dash && d.v.len()==serveSpeed);
    assert(m.cast(0,1) && !m.cast(1,0));
    for(int j=0;j<720;++j){
        d={{500,M},{200,0}};m.step();
        if(j==358)assert(q.silent==1);
        if(j==359)assert(!q.silent && p.fx[Silence]>0);
        if(j==718)assert(p.fx[ResetSpeed]>0 && p.fx[Silence]>0);
    }
    assert(!q.silent && !p.fx[ResetSpeed] && !p.fx[Silence]);
    setup(Donate,Gravity);p.charge=40;q.charge=80;
    assert(m.cast(0,0) && p.charge==26 && q.charge==64 && p.capacity()==110 && q.capacity()==90 && p.bonus==16);
    m.serve();assert(p.drainRounds==1);m.serve();assert(p.capacity()==100 && q.capacity()==100);
    m.phase=Live;p.charge=100;assert(m.cast(0,0));m.serve();m.serve();m.phase=Live;
    assert(!m.cast(0,0) && p.donations==2);
    assert(m.cast(0,1));d={{200,200},{100,0}};m.accelerate(d);assert(d.v.y>0 && d.v.x<100);
    setup(Mine,Expansion);p.passive=Spammer;p.charge=150;
    for(int j=0;j<3;++j){
        p.p={120.f+j*105,120};assert(m.cast(0,0));p.fx[Mine]=0;
    }
    assert(!m.cast(0,0) && p.mineCount()==3);
    p.mines[0].ticks=1000;d={{145,120},{1450,0}};m.aim[0]=p.p;m.step();
    assert(p.mineCount()==2 && d.mineBoost && m.f.ceiling(d)==2*maxSpeed);
    p.charge=100;assert(m.cast(0,1) && m.f.width()==1500);
    assert(m.cast(1,1) && m.f.width()==2000);
    assert(Match::padBound(m.f,{-400,M},0,0).x==-400);
    assert(Match::padBound(m.f,{1400,M},1,0).x==1400);
    d={{1450,90},{800,0}};assert(m.cast(1,1) && m.f.width()==1500 && d.p.x<1250);
    p.charge=40;for(int j=0;j<4;++j)m.serve();
    assert(p.wide==1 && p.charge==0);m.serve();assert(!p.wide && m.f.width()==1000);
    setup(Expansion,Donate);assert(m.cast(0,0));m.serve();assert(!p.wide);
    for(int rage:{19,20,60,100,150}){
        setup(AllIn,1);p.passive=Spammer;p.charge=float(rage);
        if(rage<20){assert(!m.cast(0,0));continue;}
        assert(m.cast(0,0) && p.charge==0);
        d.v={1200,0};m.boostHit(0,d);
        assert(d.unlimited && d.v.x==(rage==20?2400:rage==60?3000:3600));
        d.p={980,80};m.step();assert(!d.unlimited && d.v.len()<=maxSpeed+.1f);
        p.charge=100;assert(m.cast(0,0));d={{820,M},{1200,0}};m.boostHit(0,d);
        m.step();assert(!d.unlimited && d.v.x<0);
    }
    int wins=0;
    for(int j=0;j<1000;++j){
        setup(Gamble,1);p.charge=50;assert(m.cast(0,0));
        assert(p.charge==10 || p.charge==85);wins+=p.charge==85;
    }
    assert(wins>420 && wins<580);
    std::cout<<"8 actives: timers, caps, stacking, cancellation, wall and return PASS"<<std::endl;
}
int main(){
    newActives();
    passiveRules();protectedServe();
    frostTiming();
    powerShotTiming();
    multiPuckSkills();
    Match m;
    // Quét xuyên cả nửa sân: vợt chỉ bám ngay chuột khi đường trống.
    for(int side:{0,1})for(int tempo:{0,1})for(int steps:{1,2,4,8})for(float vx:{-130.f,180.f}){
        m.begin({1,0,0,1,5,tempo},{},{},false);m.phase=Live;
        auto& pad=m.f.side[side];
        auto& puck=m.f.puck[0];
        float sign=side?-1.f:1.f;
        m.aim[side]={side?560.f:440.f,M};
        m.aim[1-side].y=90;
        puck={{side?715.f:285.f,M},{vx*sign,0}};
        for(int k=0;k<120 && m.phase==Live;++k){
            V old=puck.p;
            m.step(std::max(1,steps-k));
            assert((puck.p-old).len()<=maxSpeed*dt+.01f);
            assert((puck.p.x-pad.p.x)*sign>=R+m.f.radius()-.01f);
            if(k>=steps-1){
                assert(pad.hits==1 && puck.v.x*sign>0);
                if(!tempo && k==steps-1)assert(puck.v.len()>1500);
            }
        }
        assert(m.f.side[1-side].score==0 && pad.p.x==m.aim[side].x);
        m.begin({},{},{},false);m.phase=Live;
        m.aim[side]={side?560.f:440.f,80};
        for(int k=steps;k>0;--k)m.step(k);
        assert((m.f.side[side].p-m.aim[side]).len()<.01f);
    }
    // Đuổi liên tục với tốc độ chuột khác nhau, thử cả hướng chéo qua tâm đĩa.
    for(int tempo:{0,1})for(float speed:{650.f,800.f,1200.f,1550.f,2500.f,6400.f})
    for(float slope:{-.4f,0.f,.4f}){
        m.begin({1,0,0,1,0,tempo},{},{},false);m.phase=Live;
        V start=m.f.side[0].p,dir=V{1,slope}.unit();
        auto& puck=m.f.puck[0];puck={start+dir*114,dir*180};
        for(int k=1;k<=120;++k){
            m.aim[0]=start+dir*std::min(305.f,k*dt*speed);
            m.step();
            assert((puck.p-m.f.side[0].p).dot(dir)>55.97f);
            assert(puck.v.dot(dir)>0);
            if(puck.p.x>670)break;
        }
        assert(m.f.side[0].hits==1);
    }
    m.begin({},{},{},false);m.aim[0]={490,M};m.step();
    assert(m.f.side[0].p.x<=444.01f && m.f.serial==0);
    // Tì một đĩa đang chạy thẳng chỉ tính một cú, kể cả khi máy đuổi kịp.
    for(bool ai:{false,true}){
        m.begin({1,0,0,1,5,1},{},{},ai);m.phase=Live;m.aiWait=1;
        m.f.puck[0]={{735,M},{-200,0}};
        m.aim[1]={550,M};
        for(int k=0;k<100;++k)m.step();
        assert(m.f.serial==1 && m.f.rally==1 && m.f.puck[0].v.x<0);
    }
    // Nhả vợt rồi đuổi kịp sau i-frame vẫn đánh bồi được, không cần nảy tường.
    m.begin({1,0,0,1,0,1},{},{},false);m.phase=Live;
    m.f.puck[0]={{205,M},{150,0}};
    for(int hit=1;hit<=3;++hit){
        m.aim[0].x=430;m.step();
        assert(m.f.serial==hit && m.f.puck[0].v.x>0);
        m.aim[0].x=100;m.step();
        if(hit==1){
            m.aim[0].x=430;m.step();
            assert(m.f.serial==1 && m.grace.active(0,0));
            m.aim[0].x=100;m.step();
        }
        while(m.grace.left(0,0)>0)m.step();
    }
    assert(m.f.rally==1 && m.f.side[0].charge==63);
    // Đĩa gần phải chặn vợt trước đĩa nằm xa hơn bất kể thứ tự mảng.
    m.begin({3},{},{},false);m.phase=Live;
    m.f.puck[0]={{398,M},{0,0}};
    m.f.puck[2]={{231,M},{0,0}};
    m.aim[0].x=440;
    m.step();
    assert(m.f.puck[2].owner==0 && m.f.puck[0].owner==-1 && m.f.side[0].p.x<180);
    m.begin({},{},{},true);m.phase=Live;
    m.f.puck[0]={{970,M},{400,0}};
    for(int i=0;i<220;++i)m.step();
    assert(m.tape.empty() && m.phase==Serve && m.f.side[0].score==1);
    m.setReplay(true);
    m.begin({},{},{},false);m.phase=Live;
    m.f.puck[0]={{950,M},{450,0}};
    for(int i=0;i<240 && m.phase!=Replay;++i)m.step();
    assert(m.phase==Replay && !m.tape.empty());
    m.setReplay(false);
    assert(m.phase==Serve && m.tape.empty() && m.f.side[0].score==1);
    m.setReplay(true);
    // Đĩa trượt gần thẳng đứng chỉ đổi hướng từ từ và giữ chiều ngang ban đầu.
    for(float sign:{1.f,-1.f}){
        m.begin({0},{},{},false);m.phase=Live;
        m.f.puck[0]={{500,M},{sign*9,260}};
        for(int i=0;i<240*3;++i){
            float vx=m.f.puck[0].v.x;
            m.step();
            assert(std::abs(m.f.puck[0].v.x-vx)<1 && sign*m.f.puck[0].v.x>0);
        }
        assert(std::abs(m.f.puck[0].v.x)>50);
    }
    for(int a=0;a<10;++a)for(int j=0;j<90;++j){
        Config c{1,a,j};
        assert(c.map()==(a+j/3)%10);
        auto before=c.map();++c.round;
        assert(c.map()==(before+int(j%3==2))%10);
    }
    // Băng giữ nguyên vị trí suốt 720 bước kể cả trên bàn có lực hút, nhiệt, gió.
    Gear iceKit{{IceLock,Dash}};
    for(int map=0;map<10;++map){
        m.begin({1,map},iceKit,iceKit,false);m.phase=Live;
        auto& d=m.f.puck[0];d={{310,M},{-440,0}};m.f.side[0].charge=100;
        assert(m.cast(0,0) && !m.cast(1,0) && m.f.side[1].charge==50);
        assert(m.cast(0,1) && m.f.side[0].charge==20);
        m.aim[0]={430,M};m.step();
        float launched=d.stored.x;
        assert(launched>0);
        for(int t=1;t<720;++t){
            assert(d.p.x==310 && d.p.y==M && d.v.len()==0 && d.ice==720-t);
            assert(d.stored.x==launched);
            m.step();
        }
        assert(d.ice==0 && d.v.x==launched && d.p.x==310 && d.dash==60);
        assert(d.travel().x==launched*dashFactor);
    }
    // Hai cú ngược chiều bằng nhau triệt tiêu. Đánh ngang rồi đánh dọc cho hướng chéo.
    m.begin({},iceKit,{},false);m.phase=Live;
    auto& frozen=m.f.puck[0];frozen={{265,M},{0,0}};
    assert(m.cast(0,0));
    auto aim=[&](V v){m.aim[0]=v;m.step();};
    aim({320,M});float force=frozen.stored.x;
    aim({130,M});aim({130,100});aim({400,100});aim({400,M});m.step();aim({230,M});
    assert(force>0 && frozen.stored.len()<.01f);
    aim({400,M});aim({400,100});aim({265,100});m.step();m.step();aim({265,330});
    aim({265,100});aim({120,100});aim({120,M});m.step();m.step();aim({310,M});
    assert(frozen.stored.x>0 && frozen.stored.y>0);
    // Dash chỉ tác động vận tốc di chuyển trong 60 bước. Không tăng tốc vợt.
    m.begin({},iceKit,{},false);m.phase=Live;
    frozen={{300,M},{320,0}};
    assert(m.cast(0,1));
    for(int k=0;k<60;++k){
        float x=frozen.p.x;m.step();
        assert(std::abs(frozen.p.x-x-frozen.v.x*dt*dashFactor)<.001f);
    }
    assert(frozen.dash==0 && frozen.travel().x==frozen.v.x);
    m.begin({3},iceKit,{},false);m.phase=Live;
    m.f.puck[2]={{210,M},{-30,0}};
    m.f.puck[1]={{250,M},{-420,0}};
    assert(m.cast(0,0));m.step();m.step();
    assert(m.f.puck[2].ice==718 && m.f.puck[2].p.x==210 && m.f.puck[1].v.x>0);
    std::cout<<"Ice Lock + Dash PASS"<<std::endl;
    // Một lần cứu phản lưới, không biến thành Shield, không reset đà hoặc rally.
    Gear duo{{Overdrive,Flash}};
    for(int i:{0,1})for(int tempo:{0,1}){
        float sign=i?-1.f:1.f;
        auto& s=m.f.side[i];auto& d=m.f.puck[0];
        auto start=[&](){
            m.begin({1,0,0,1,0,tempo},duo,duo,false);m.phase=Live;
            s.charge=100;m.aim[i].y=80;
            assert(m.cast(i,0) && s.guard && s.fury==960 && s.charge==35);
            d={{i?980.f:20.f,M},{-sign*2010,180}};d.owner=i;d.momentum=1520;d.dash=30;m.f.rally=8;
        };
        start();
        float speed=d.v.len();m.step();
        assert(!s.guard && s.fury==959 && m.phase==Live && m.f.rally==8 && m.f.side[1-i].score==0);
        assert(d.v.x*sign>0 && std::abs(d.v.len()-speed*.99953f)<.1f && d.momentum==1520 && d.dash==29);
        d.v.x*=-1;m.step();assert(m.phase==Goal && m.scorer==1-i);
        start();d.owner=1-i;m.step();assert(m.phase==Goal && s.guard);
        start();s.fx[1]=1;m.step();assert(m.phase==Live && s.guard);
        start();d={{500,M},{0,0}};
        for(int k=0;k<960;++k)m.step();
        assert(!s.fury && !s.guard && s.fx[Overdrive]==0);
        d={{i?980.f:20.f,M},{-sign*620,0}};d.owner=i;
        m.step();assert(m.phase==Goal);
        start();m.aim[i]={i?563.f:437.f,M};d={{i?720.f:280.f,M},{-sign*1650,0}};
        m.step();assert(d.v.len()>maxSpeed && d.v.len()<=rageSpeed+.1f);
        // Tốc biến khi đang rê rồi đưa chuột lên trước đường đĩa.
        for(float y:{21.f,M,486.f}){
            m.begin({1,0,0,1,0,tempo},duo,duo,false);m.phase=Live;
            d={{i?775.f:225.f,y},{-sign*700,0}};d.owner=1-i;
            assert(m.cast(i,1) && s.blink && s.charge==5 && d.v.x*sign>0);
            m.aim[i]={i?560.f:440.f,y};
            for(int k=0;k<blinkSteps-1;++k)m.step();
            assert((s.p-s.flashTo).len()<.01f);
            m.aim[i].x+=sign*-20;
            m.step();assert(!s.blink && (s.p-Match::bound(m.aim[i],i,0)).len()<.01f);
            for(int k=0;k<94;++k){m.step();assert(d.v.x*sign>0 && m.phase==Live);}
            assert(s.hits==1 && !m.f.side[1-i].score);
        }
        m.begin({},duo,duo,false);m.phase=Live;
        d={{i?690.f:310.f,M},{sign*320,0}};
        assert(m.cast(i,1) && s.charge==5 && d.v.x*sign>0);
        m.begin({},duo,duo,false);m.phase=Live;
        d={{i?690.f:310.f,M},{sign*320,0}};
        d.v.x*=-1;d.ice=500;
        assert(!m.cast(i,1) && s.charge==50);
        d.ice=0;d.p.x=i?940.f:60.f;
        assert(!m.cast(i,1) && s.charge==50);
    }
    for(int i:{0,1}){
        float sign=i?-1.f:1.f;
        auto& d=m.f.puck[0];auto& s=m.f.side[i];
        m.begin({},duo,duo,false);m.phase=Live;
        d={{W*.5f,M},{sign*810,0}};m.aim[i]={i?760.f:240.f,110};
        assert(m.cast(i,1) && s.saves==0 && d.v.x*sign>0 && d.v.y<0);
        assert(std::abs(d.v.len()-972)<.1f && sign*(s.flashTo.x-W*.5f)<=-R);
        for(int k=0;k<blinkSteps;++k)m.step();
        assert(!s.blink && (s.p-m.aim[i]).len()<.01f && s.hits==1);
        m.begin({},duo,duo,false);m.phase=Live;
        d={{i?110.f:890.f,M},{sign*810,0}};
        assert(!m.cast(i,1) && s.charge==50);
        // Qua vạch dù chỉ một chút thì cả công và thủ đều ngoài tầm.
        for(float vx:{sign*810,-sign*810}){
            d={{W*.5f+sign*.01f,M},{vx,0}};
            assert(!m.cast(i,1) && s.charge==50 && !s.blink && d.v.x==vx);
        }
        m.begin({3},duo,duo,false);m.phase=Live;
        d={{W*.5f+sign*10,M},{sign*810,0}};
        m.f.puck[1]={{W*.5f-sign*90,140},{sign*660,0}};
        m.f.puck[2]={{W*.5f+sign*120,370},{-sign*500,0}};
        assert(m.cast(i,1) && s.pass==1 && d.owner==-1);
        for(int first:{0,1}){
            Gear combo{{IceLock,CurveShot}};
            m.begin({},combo,combo,false);m.phase=Live;
            s.charge=100;s.p=m.aim[i]={i?878.f:122.f,305};
            d={{i?720.f:280.f,305},{-sign*300,0}};
            assert(m.cast(i,first) && m.cast(i,1-first));
            m.aim[i]={i?600.f:400.f,305};m.step();
            assert(d.iceStriker==i && d.stored.x*sign>0);
            m.aim[i]={i?890.f:110.f,305};
            for(int k=1;k<iceSteps;++k)m.step();
            assert(!d.ice && d.iceStriker==-1 && d.preview==previewSteps && d.v.x*sign>0);
            assert(d.turn*sign<0 && s.fx[CurveShot]==0 && s.charge==15);
            for(int k=0;k<previewSteps+10;++k)m.step();
            assert(d.v.y<0);
            m.begin({},combo,combo,false);m.phase=Live;
            s.charge=100;d={{i?720.f:280.f,305},{sign*300,0}};d.owner=i;
            assert(m.cast(i,0) && m.cast(i,1));
            for(int k=0;k<iceSteps;++k)m.step();
            assert(!d.preview && s.fx[CurveShot]>0);
        }
    }
    std::cout<<"Flash attack + Ice Lock / Curve Shot PASS"<<std::endl;
    m.begin({3},duo,duo,false);m.phase=Live;
    m.f.puck[0]={{300,M},{-310,0}};
    m.f.puck[1]={{205,136},{-850,0}};
    assert(m.cast(0,1) && m.f.puck[1].v.x>0 && m.f.puck[0].v.x<0);
    // Trở về khi chuột trùng với một đĩa khác đang bay ra không được gây phản lưới.
    m.begin({3},duo,duo,false);m.phase=Live;
    m.f.puck[0]={{335,130},{-700,0}};
    m.f.puck[1]={{240,M},{400,0}};
    m.f.puck[2]={{780,400},{240,0}};
    assert(m.cast(0,1));m.aim[0]={310,M};
    for(int k=0;k<blinkSteps+72;++k)m.step();
    assert(m.f.puck[1].v.x>0 && m.f.puck[1].owner==-1 && !m.f.side[0].landing);
    std::cout<<"Overdrive + Flash PASS"<<std::endl;
    for(int side:{0,1}){
        float sign=side?-1.f:1.f;
        auto setup=[&](int skill){
            Gear kit{{skill,Dash}};
            m.begin({},kit,kit,false);m.phase=Live;
            m.f.side[side].charge=100;
        };
        auto& d=m.f.puck[0];auto& s=m.f.side[side];
        setup(Magnet);
        d={s.p+V{sign*150,0},{-sign*990,0}};
        assert(m.cast(side,0) && s.charge==55 && d.holder<0 && !m.cast(side,0));
        for(int n=0;n<5 && d.holder<0;++n)m.step();
        assert(d.holder==side && m.holdLeft[side]==holdSteps);
        float caught=d.stored.len();
        m.aim[side]={500,145};m.step();
        assert((d.p-s.p).len()>R+m.f.radius() && (d.p.x-500)*sign<0);
        assert(m.cast(side,0) && d.holder<0 && s.used==1 && s.charge==55);
        assert(d.v.y<0 && d.v.x*sign>0 && std::abs(d.v.len()-caught*launchFactor((holdSteps-1)*dt))<.1f);
        setup(Magnet);d={s.p+V{sign*110,0},{-sign*925,0}};
        assert(m.cast(side,0));for(int n=1;n<holdSteps;n++)m.step();
        assert(d.holder==side);m.step();assert(d.holder<0 && std::abs(d.v.x*sign-740)<.1f);
        for(int delay:{0,600}){
            setup(Magnet);d={s.p+V{sign*110,0},{-sign*1600,0}};
            assert(m.cast(side,0) && d.holder==side);
            for(int k=0;k<delay;++k)m.step();
            assert(m.cast(side,0) && std::abs(d.v.len()-(delay?1920:2560))<.1f);
            m.step();assert(d.v.len()>maxSpeed);
        }
        setup(Magnet);d={{500-sign*55,80},{sign*2,0}};
        assert(m.cast(side,0));
        for(int k=0;k<959;++k)m.step();
        assert(s.fx[Magnet]>0);m.step();assert(!s.fx[Magnet]);
        d={s.p+V{sign*115,0},{-sign*500,0}};m.step();assert(d.holder<0);
        // Bật ngay lúc đếm ngược. Vòng không mất giờ khi đĩa còn ở sân đối thủ.
        for(int slot:{0,1}){
            Gear pair{{Magnet,0}};
            if(slot)std::swap(pair.skill[0],pair.skill[1]);
            m.begin({},pair,pair,false);s.charge=100;
            assert(!m.cast(side,1-slot) && m.cast(side,slot) && s.magnetWaiting);
            assert(!m.cast(side,slot) && s.charge==55);
            for(int k=0;k<400 && m.phase==Serve;++k)m.step();
            assert(m.phase==Live && s.magnetWaiting);
            // Cho đĩa nảy dọc ở sân đối diện suốt 5 giây.
            d={{500+sign*260,90},{-sign*25,265}};
            for(int k=0;k<1200;++k)m.step();
            assert(s.magnetWaiting && s.fx[Magnet]==4 && d.holder<0);
            d={{500-sign*20,M},{-sign*950,0}};
            m.step();assert(!s.magnetWaiting && s.fx[Magnet]<4);
            assert(m.cast(side,1-slot));
            for(int k=0;k<100 && d.holder<0;++k)m.step();
            assert(d.holder==side && m.holdLeft[side]==holdSteps);
            float base=d.stored.len();
            assert(m.cast(side,slot) && std::abs(d.v.len()-base*2.88f)<.1f && s.charge==10);
        }
        for(int fury:{0,100,400}){
            setup(0);s.fury=fury;d={{500,M},{sign*1650,0}};d.owner=side;
            assert(m.cast(side,0));m.boostHit(side,d);
            assert(std::abs(d.v.len()-1650*1.8f*(fury?1.35f:1.f))<.1f);
            for(int k=0;k<powerSteps-1;++k){d.p={500,M};m.step();}
            assert(d.power==1 && d.v.len()>rageSpeed);
            m.step();assert(!d.power && std::abs(d.v.len()-(fury==400?rageSpeed:maxSpeed))<.1f);
        }
        for(int ticks:{0,480,960,1170})for(int dir:{-1,1})for(bool dash:{false,true}){
            setup(CurveShot);
            s.p.y=m.aim[side].y=M-dir*80.f;
            assert(m.cast(side,0) && !m.cast(side,0) && s.charge==65);
            for(int n=0;n<ticks;n++)m.step();
            float level=std::min(1.f,(ticks+1)/960.f);
            d={s.p+V{sign*57,0},{-sign*1200,0}};m.step();
            assert(d.owner==side && !s.fx[CurveShot] && d.preview==previewSteps);
            assert(std::abs(d.turn*bendDistance-sign*dir*level*turnLimit)<.0001f);
            float speed=d.v.len();
            assert(std::abs(d.travel().len()-.06f*speed)<.01f);
            for(int n=0;n<24;n++)m.step();
            if(dash)assert(m.cast(side,1));
            auto own=Match::forecast(m.f,m.table(),d,side);
            auto opp=Match::forecast(m.f,m.table(),d,1-side);
            assert(own.size()>opp.size() && opp.size()>5);
            assert((opp.back()-d.p).len()<=shortPreview+.1f);
            assert(std::abs(own.back().x-(side?19.f:981.f))<.1f);
            assert(d.preview==previewSteps-24 && !m.cast(side,0));
            for(int n=24;n<previewSteps;++n)m.step();
            assert(!d.preview && d.dash==(dash?dashSteps:0));
            assert(std::abs(d.travel().len()-speed*(dash?dashFactor:1.f))<.05f);
            int flight=0;
            while(flight<240 && d.arcLeft>0){m.step();++flight;}
            assert(!d.arcLeft && d.dash==(dash?std::max(0,dashSteps-flight):0));
            assert(std::abs(std::atan2(d.v.y,sign*d.v.x)-dir*level*turnLimit)<.001f);
            // So điểm cuối của đường dự báo với cú sút thật, kể cả sau khi nảy tường.
            for(int n=0;n<960 && m.phase==Live && d.v.x*sign>0;n++){
                m.aim[1-side]=m.f.side[1-side].p={side?50.f:950.f,d.p.y<M?425.f:85.f};
                m.step();
            }
            assert(!d.dash && std::abs(d.p.y-own.back().y)<.2f);
        }
        setup(Frost);
        d={s.p+V{sign*115,0},{-sign*1200,0}};
        assert(m.cast(side,0) && std::abs(d.travel().len()-1000)<.1f);
        for(int n=0;n<60 && d.owner!=side;n++)m.step();
        assert(d.slow==side && d.owner==side && d.v.x*sign>=1199 && d.travel().len()<=1000.1f);
        for(int n=0;n<100 && d.slow==side;n++)m.step();
        assert(d.slow<0 && d.frostBoost==side && std::abs(d.travel().len()-1320)<.1f);
        setup(Frost);
        d={{500+sign*95,120},{-sign*275,0}};assert(m.cast(side,0));
        assert(d.slow<0 && d.travel().len()==275);
        d={{500-sign*60,120},{0,0}};
        for(int n=0;n<2399;n++)m.step();
        assert(s.fx[Frost]>0 && d.slow==side);
        d.v={-sign*1550,0};m.step();
        assert(s.fx[Frost]==0 && d.slow<0 && d.travel().len()==1550 && d.frostBoost<0);
        for(bool fury:{false,true}){
            setup(Frost);s.fury=fury?240:0;
            float cap=fury?rageSpeed:maxSpeed;
            d={{500-sign*2,90},{sign*(cap-20),0}};d.owner=side;
            assert(m.cast(side,0) && s.fx[Frost]==10 && d.travel().len()<=1000.1f);
            m.step();assert(d.slow==-1 && std::abs(d.travel().len()-cap)<.1f);
        }
        // Đổi sân nhiều lần không nhân lũy tiến. Khi cả hai bật thì cả bàn cùng có trần.
        setup(Frost);d={{500-sign*2,100},{sign*1500,0}};
        assert(m.cast(side,0));m.step();
        assert(std::abs(d.travel().len()-1650)<.1f);
        for(int k=0;k<5;++k){
            d.p.x=500-sign*2;m.step();assert(std::abs(d.travel().len()-1650)<.1f);
        }
        m.f.side[1-side].charge=100;
        assert(m.cast(1-side,0) && d.slow==1-side);
        assert(std::abs(d.travel().len()-1000)<.1f);
        d.v.x=-sign*1500;m.step();assert(d.slow==side && std::abs(d.travel().len()-1000)<.1f);
        setup(Illusion);
        d={{500,M},{sign*500,0}};d.owner=side;
        assert(m.cast(side,0));m.step();
        auto& a=m.f.ghost[side*2];auto& b=m.f.ghost[side*2+1];
        assert(a.v.y*b.v.y<0 && a.p.y!=b.p.y && m.f.count==1);
        a.p={500,20};a.v={sign*200,-500};
        b.p={side?20.f:980.f,M};b.v={sign*700,0};m.step();
        assert(a.v.y>0 && b.owner<0 && m.phase==Live && s.score==0);
        a.p=m.f.side[1-side].p;a.v={sign*200,0};m.step();
        assert(a.owner<0 && m.f.source[side]<0 && m.f.rally==0);
    }
    // Đĩa thật ở trên, cả hai bóng ảo ở dưới. Sai số của vợt không vượt qua đường giữa.
    int tricked[2]{};
    for(int level:{0,1})for(int n=0;n<400;++n){
        m.rng.seed(n);m.begin({1,0,0,1,level*5},{{Illusion,Frost}},{},true);
        m.phase=Live;auto& d=m.f.puck[0];d={{575,90},{500,0}};d.owner=0;
        assert(m.cast(0,0));
        for(int k:{0,1}){auto& g=m.f.ghost[k];g.p.y=410;g.v={500,0};}
        m.ai();tricked[level]+=m.aim[1].y>M;
    }
    assert(tricked[0]>tricked[1] && tricked[1]>0 && tricked[0]<400);
    std::cout<<"Illusion /400: Rookie "<<tricked[0]<<", Nightmare "<<tricked[1]<<std::endl;
    m.begin({3},{{Frost,Magnet}},{},false);m.phase=Live;
    m.f.side[0].charge=100;
    m.f.puck[0]={{490,85},{-760,0}};
    m.f.puck[1]={{510,320},{-380,0}};
    m.f.puck[2]={{465,210},{815,0}};
    m.f.puck[0].dash=dashSteps;
    assert(m.cast(0,0));
    assert(std::abs(m.f.puck[0].travel().x+1000)<.1f);
    assert(m.f.puck[1].travel().x==-380 && m.f.puck[2].travel().x==815);
    for(int n=0;n<dashSteps;n++)m.step();
    assert(m.f.puck[0].travel().x==-760 && m.f.puck[0].dash==0);
    std::cout<<"Magnet, Curve Shot, Illusion, Frost PASS"<<std::endl;
    for(int i=0;i<skillCount;++i){
        Gear g;g.skill[0]=i;m.begin({},g,{},false);
        m.phase=Live;m.f.side[0].charge=100;
        if(i==Flash || i==Frost || i==Magnet || i==ResetSpeed)m.f.puck[0]={{240,M},{-700,0}};
        if(i==Illusion){m.f.puck[0]={{330,150},{640,0}};m.f.puck[0].owner=0;}
        assert(m.cast(0,0) && (i==Magnet || i==Expansion || !m.cast(0,0)));
        float left=m.f.side[0].charge;
        if(i==Gamble)assert(left==60 || left==100);
        else assert(left==(i==Donate?80:i==AllIn?0:100-cost[i]));
    }
    m.begin({0},{},{},false);m.phase=Live;assert(!m.cast(0,0));
    m.f.puck[0]={{20,255},{-700,0}};
    m.step();assert(m.phase==Goal && m.f.side[1].score==1);
    m.tape.push_back(Frame{});
    for(int j=0;j<200 && m.phase==Goal;++j)m.step();
    assert(m.phase==Replay && m.view().side[1].score==1);
    m.skip();assert(m.phase==Serve && m.f.side[1].score==1);
    m.begin({},{},{},false);m.phase=Live;m.f.side[0].fx[1]=1;
    m.f.puck[0]={{20,255},{-700,0}};
    m.step();assert(m.phase==Live && m.f.puck[0].v.x>0);
    // Lỗi Survival 4–4: vợt Striker giữ đĩa ở góc dưới phải.
    m.begin({5,0,0,1,2},{{5,1}},{{4,7},1},true);
    m.phase=Live;m.f.side[0].score=m.f.side[1].score=1;
    m.f.side[1].p=m.aim[1]={953,467};
    m.f.puck[0]={{981,491},{-330,-190}};
    for(int i=0;i<120;++i)m.step();
    assert(m.f.puck[0].p.x<885 && m.phase==Live && m.f.serial<16);
    assert(m.f.side[0].score==1 && m.f.side[1].score==1);
    // Ép vợt liên tục từ cả hai phía, 4 góc, đĩa thường/lớn và ba đĩa.
    for(int map:{0,9})for(int mode:{2,3,5})for(int side:{0,1})for(int bottom:{0,1}){
        for(int j=0;j<(mode==3?3:1);++j){
            m.begin({mode,map},{},{},false);m.phase=Live;
            if(mode==2){m.f.event=0;m.f.remain=8;}
            m.f.time=2;
            float r=m.f.radius(),wall=m.f.edge(map);
            V corner{side?W-r:r,bottom?H-wall-r:wall+r};
            V inset{side?-1.f:1.f,bottom?-1.f:1.f};
            m.f.side[side].p=m.aim[side]=corner+inset*(R-r+4);
            m.f.puck[j]={corner,{inset.x*330,inset.y*190}};
            for(int i=0;i<120;++i)m.step();
            assert((m.f.puck[j].p-corner).len()>85 && m.phase==Live && m.f.serial<28);
        }
    }
    // Đĩa lao qua cửa gôn đang mở vẫn phải ghi bàn.
    for(int side:{0,1}){
        m.begin({},{},{},false);m.phase=Live;
        m.f.puck[0]={{side?980.f:20.f,M},{side?560.f:-560.f,0}};
        m.step();assert(m.phase==Goal && m.scorer==1-side);
    }
    // Kiểm tra tốc độ giao đĩa, tích lực riêng từng đĩa và cộng lực ở góc.
    m.begin({},{},{},false);
    while(m.phase==Serve)m.step();
    assert(std::abs(m.f.puck[0].v.x)==395 && m.cfg.tempo==0);
    m.begin({3,0,0,1,0,1},{},{},false);m.phase=Live;
    auto& puck=m.f.puck[0];
    float previous=0;
    for(int i=0;i<16;++i){
        int side=i%2;
        float dir=side?-1.f:1.f;
        // Mô phỏng vài tick bay tự do giữa các lần đặt đĩa trước vợt.
        while(m.grace.left(0,side)>0)m.step();
        puck.p=m.f.side[side].p+V{dir*(R+m.f.radius(puck)),0};
        puck.v={-dir*std::max(395.f,previous),0};
        m.step();
        float speed=puck.v.len();
        assert(speed>=std::min(maxSpeed,previous+110) && speed<=maxSpeed+.1f);
        assert(m.f.puck[1].momentum==0 && m.f.radius(m.f.puck[1])==19);
        if(speed>=maxSpeed-1){
            assert(std::abs(m.f.radius(puck)-20.9f)<.001f);
            assert(std::abs(m.f.visualRadius(puck)-22.8f)<.001f);
        }
        previous=speed;
    }
    assert(previous>=maxSpeed-1);
    m.serve();
    assert(puck.momentum==0);
    auto bounce=[&](float x,int tempo){
        Config c;c.tempo=tempo;
        m.begin(c,{},{},false);m.phase=Live;
        m.f.puck[0]={{x,20},{0,-500}};
        m.step();
        return m.f.puck[0].v.y;
    };
    float wall=bounce(500,1),corner=bounce(30,1);
    assert(bounce(500,0)<500 && wall>500 && corner>wall+80);
    std::cout<<"wall="<<wall<<" corner="<<corner<<" cap="<<previous<<std::endl;
    for(int tempo:{0,1}){
        int wins=0,goals=0;
        for(int r=0;r<6;++r)for(int a=0;a<10;++a)for(int b=0;b<6;++b){
            m.begin({r,a,0,0,b,tempo},{},{},true);
            int ticks=240*100;
            for(int i=0;i<ticks && m.phase!=Over;++i){
                m.aim[0]={float(180+120*std::sin(i*.015)),float(255+195*std::sin(i*.018))};
                if(i%401==0)m.cast(0,i%2);
                if(m.phase==Replay)m.skip();
                m.step();
                assert(m.f.count>=1 && m.f.count<=3 && m.tape.size()<=180);
                for(int j=0;j<m.f.count;++j){
                    auto& disk=m.f.puck[j];
                    assert(std::isfinite(disk.v.len()) && disk.v.len()<=m.f.ceiling(disk)+.1f);
                    V p=m.f.puck[j].p;
                    assert(p.x>=-155 && p.x<=1155 && p.y>=-155 && p.y<=665);
                }
            }
            goals+=m.f.side[0].score+m.f.side[1].score;wins+=m.phase==Over;
            if(m.phase==Over)assert(m.f.side[m.scorer].score==m.cfg.limit());
        }
        std::cout<<"360 cases: "<<goals<<" goals, "<<wins<<" complete matches within 100s\n";
        assert(wins>180);
    }
    // Bàn đổi ở tỉ số 2–1 kể cả khi mục tiêu là 5, phát lại vẫn trên sân cũ.
    m.begin({1,9,0,1},{},{},true,true);
    for(int n=0;n<7;++n){
        assert(m.table().map()==(9+n/3)%10);
        m.phase=Live;m.point(n%2);
        m.tape.push_back(m.f);
        for(int k=0;k<200 && m.phase==Goal;++k)m.step();
        assert(m.phase==Replay && m.table().map()==(9+n/3)%10);
        m.skip();
        assert(m.phase==Serve && m.table().round==n+1);
        assert(m.f.side[0].score+m.f.side[1].score==n+1);
    }
    m.point(0);m.after();
    assert(m.phase==Over && m.table().round==7);
    auto next=tableAt(m.cfg,m.f,Serve);
    m.begin(next,{},{},true);
    assert(m.table().round==8 && m.table().map()==1);
    m.point(1);m.after();
    assert(m.table().round==9 && m.table().map()==2);
    // Đánh giá theo diễn biến thật, giữ qua giao đĩa và đặt lại khi bắt đầu trận mới.
    m.begin({},{},{},true,true);m.phase=Live;
    m.f.puck[0]={{181,M},{-1250,0}};
    m.step();
    assert(m.adapt.form>0 && m.f.side[0].hits==1);
    float improved=m.adapt.form;
    m.point(0);m.serve();
    assert(m.adapt.form>improved);
    m.point(1);m.serve();
    assert(m.adapt.form<improved);
    m.begin({},{},{},true,true);
    assert(m.adapt.form==0);
    for(bool single:{true,false}){
        m.begin({},{},{},single,!single);m.point(0);
        assert(!m.adapt.enabled && m.adapt.form==0);
    }
    // Cùng đường sút tốc độ cao và vị trí vợt, so hai chuỗi phong độ của người chơi.
    int low=0,high=0,pairsLow=0,pairsHigh=0;
    for(int b=0;b<6;++b){
        int returns[2]{},pairs[2]{};
        for(int good:{0,1})for(int j=0;j<300;++j){
            m.rng.seed(730+j);m.begin({0,0,0,3,b},{},{},true,true);
            for(int k=0;k<4;++k){m.point(good?0:1);m.serve();}
            m.phase=Live;
            float y=60+j*37%390,dest=195+j*79%120,vx=900+j*193%730;
            m.f.puck[0]={{495,y},{vx,(dest-y)*vx/486}};
            m.f.side[1].p=m.aim[1]={float(b==2?660:870),float(127+j*89%256)};
            m.aim[0]={70,90};
            for(int k=0;k<178 && m.phase==Live;++k)m.step();
            auto& bot=m.f.side[1];
            returns[good]+=bot.hits>0;
            assert(bot.used==0);
            // Chỉ so combo khi đĩa sắp tới và cả hai kỹ năng đều có thể dùng.
            m.cfg.mode=1;m.phase=Live;
            m.aiSkill=0;bot.charge=100;
            Disc shot{bot.p-V{110,0},{1200,0}};
            m.f.puck[0]=shot;
            m.adaptiveSkill(shot);
            // Illusion và Dash theo sau cú trả của bot.
            if(m.botFollow){
                m.f.puck[0].owner=1;m.f.puck[0].v={-900,0};
                m.startCurve(1,m.f.puck[0]);
                m.followShot();
            }
            if(bot.used==2){
                ++pairs[good];
                assert(bot.charge==100-cost[m.gear[1].skill[0]]-cost[m.gear[1].skill[1]]);
            }
            assert(bot.charge>=0);
        }
        std::cout<<"bot="<<b<<" returns "<<returns[0]<<" -> "<<returns[1]<<" pairs "<<pairs[0]<<" -> "<<pairs[1]<<std::endl;
        assert(returns[1]>returns[0] && returns[1]<300 && pairs[1]>pairs[0]);
        low+=returns[0];high+=returns[1];pairsLow+=pairs[0];pairsHigh+=pairs[1];
    }
    std::cout<<"Adaptive /1800: returns "<<low<<" -> "<<high<<" pairs "<<pairsLow<<" -> "<<pairsHigh<<std::endl;
    // Dùng đường xử lý kỹ năng thật. Cả hai phải trả đủ nộ và chờ đúng nhịp.
    for(int b:{reaper,maestro}){
        int combos=0;
        for(int j=0;j<60;++j){
            m.rng.seed(j);m.begin({1,0,0,1,b},{},botGear(b,0),true,false,false,5);
            m.phase=Live;m.aiSkill=0;
            auto& bot=m.f.side[1];auto& d=m.f.puck[0];
            bot.charge=100;d={{775,M},{880,0}};
            m.adaptiveSkill(d);m.followShot();
            if(bot.used!=2)continue;
            if(b==reaper){
                assert(bot.charge==25 && d.owner==1 && d.v.x<0 && d.dash);
            }else{
                assert(bot.charge==20 && d.holder==1 && bot.fx[CurveShot]>0);
                m.f.side[0].fx[1]=1.5f;
                for(int k=0;k<245;++k)m.step();
                assert(d.holder==1);
                for(int k=0;k<230 && d.holder==1;++k)m.step();
                assert(d.holder<0 && d.preview && d.owner==1 && d.v.x<0);
            }
            ++combos;
        }
        assert(combos>40 && combos<=60);
        std::cout<<"Bot "<<b<<" signature combos: "<<combos<<"/60 PASS"<<std::endl;
    }
    // Cả 40 tổ hợp cùng nhận một tập cú sút, không bật kỹ năng hay thích nghi.
    int totals[5]{};
    for(int b=0;b<botCount;++b){
        int stops[5]{};
        for(int lv=1;lv<=5;++lv)for(int j=0;j<300;++j){
            m.rng.seed(121+j);
            m.begin({0,0,0,3,b},{},botGear(b,0),true,false,false,lv);m.phase=Live;
            float y=60+j*37%390,dest=195+j*79%120,vx=900+j*193%730;
            m.f.puck[0]={{495,y},{vx,(dest-y)*vx/486}};
            m.f.side[1].p=m.aim[1]={870,float(127+j*89%256)};
            m.aim[0]={70,90};
            for(int k=0;k<178 && m.phase==Live;++k)m.step();
            assert(m.adapt.level()==(lv-1)*.25f && !m.f.side[1].used);
            stops[lv-1]+=m.f.side[1].hits>0;
        }
        std::cout<<"Fixed bot "<<b<<":";
        for(int k=0;k<5;++k){totals[k]+=stops[k];std::cout<<" "<<stops[k];}
        std::cout<<std::endl;
        for(int lv=1;lv<5;++lv)assert(stops[lv]>stops[lv-1]);
    }
    for(int j=1;j<5;++j)assert(totals[j]>totals[j-1]);
    // Cùng các đường sút vào cầu môn, cố định hạt giống. Đo phản công trong 1,6 giây.
    for(int b=0;b<6;++b){
        int goals=0,returns=0,shots=0,skills=0,fast=0;
        float speed=0;
        for(int j=0;j<500;++j){
            m.rng.seed(212+j);
            m.begin({5,0,0,1,b},{},{{(b+2)%8,(b+5)%8},1},true);m.phase=Live;
            float y=65+j*47%380;
            float dest=190+j*179%131;
            float vx=460+j*131%650;
            m.f.puck[0]={{495,y},{vx,(dest-y)*vx/486}};
            m.f.side[1].p=m.aim[1]={float(b==2?611:868),float(149+j*121%215)};
            m.aim[0]={70,90};
            for(int k=0;k<384 && m.phase==Live;++k)m.step();
            auto& bot=m.f.side[1];
            goals+=m.f.side[0].score;returns+=bot.hits>0;skills+=bot.used;shots+=bot.score;
            if(bot.hits)speed+=bot.peak;
            fast+=bot.peak>maxSpeed+.1f;
        }
        assert(goals>=40 && returns>=220 && fast==0);
        std::cout<<b<<" /500 goals="<<goals<<" returned="<<returns<<" mean peak="<<int(speed/std::max(1,returns))<<" fast="<<fast<<" skills="<<skills<<" conceded="<<shots<<"\n";
    }
}
