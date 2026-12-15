#include "../src/rush/engine.hpp"
#include <cassert>
#include <iostream>
using namespace rush;
int main(){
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
    // Nhả vợt rồi đuổi kịp vẫn đánh bồi được, không cần nảy tường.
    m.begin({1,0,0,1,0,1},{},{},false);m.phase=Live;
    m.f.puck[0]={{205,M},{150,0}};
    for(int hit=1;hit<=3;++hit){
        m.aim[0].x=430;m.step();
        assert(m.f.serial==hit && m.f.puck[0].v.x>0);
        m.aim[0].x=100;m.step();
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
    aim({130,M});aim({130,100});aim({400,100});aim({400,M});aim({230,M});
    assert(force>0 && frozen.stored.len()<.01f);
    aim({400,M});aim({400,100});aim({265,100});aim({265,330});
    aim({265,100});aim({120,100});aim({120,M});aim({310,M});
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
        assert(!m.cast(side,0) && s.charge==100);
        d.p.x-=sign*10;
        assert(m.cast(side,0) && d.holder==side);
        m.aim[side]={500,145};m.step();
        assert((d.p-s.p).len()>R+m.f.radius() && (d.p.x-500)*sign<0);
        assert(m.cast(side,0) && d.holder<0 && s.used==1 && s.charge==55);
        assert(d.v.y<0 && d.v.x*sign>0 && std::abs(d.v.len()-990)<.1f);
        setup(Magnet);d={s.p+V{sign*110,0},{-sign*925,0}};
        assert(m.cast(side,0));for(int n=1;n<holdSteps;n++)m.step();
        assert(d.holder==side);m.step();assert(d.holder<0 && d.v.x*sign==925);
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
        assert(m.cast(side,0) && d.travel().len()==300);
        for(int n=0;n<60 && d.owner!=side;n++)m.step();
        assert(d.slow<0 && d.owner==side && d.v.x*sign>=1199);
        setup(Frost);
        d={{500,M},{-sign*275,0}};assert(m.cast(side,0));
        for(int n=0;n<481;n++)m.step();
        assert(d.slow<0 && d.travel().len()>270);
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
    m.f.puck[0]={{490,85},{-760,0}};
    m.f.puck[1]={{510,320},{-380,0}};
    m.f.puck[2]={{465,210},{815,0}};
    m.f.puck[0].dash=dashSteps;
    assert(m.cast(0,0));
    assert(m.f.puck[0].travel().x==-760*dashFactor*.25f);
    assert(m.f.puck[1].travel().x==-95 && m.f.puck[2].travel().x==815);
    for(int n=0;n<dashSteps;n++)m.step();
    assert(m.f.puck[0].travel().x==-190 && m.f.puck[0].dash==0);
    std::cout<<"Magnet, Curve Shot, Illusion, Frost PASS"<<std::endl;
    for(int i=0;i<skillCount;++i){
        Gear g;g.skill[0]=i;m.begin({},g,{},false);
        m.phase=Live;m.f.side[0].charge=100;
        if(i==Flash || i==Frost || i==Magnet)m.f.puck[0]={{240,M},{-700,0}};
        if(i==Illusion){m.f.puck[0]={{330,150},{640,0}};m.f.puck[0].owner=0;}
        assert(m.cast(0,0) && (i==Magnet || !m.cast(0,0)));
        assert(m.f.side[0].charge==100-cost[i]);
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
        puck.p=m.f.side[side].p+V{dir*56,0};
        puck.v={-dir*std::max(395.f,previous),0};
        m.step();
        float speed=puck.v.len();
        assert(speed>=std::min(maxSpeed,previous+110) && speed<=maxSpeed+.1f);
        assert(m.f.puck[1].momentum==0);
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
                    assert(m.f.puck[j].v.len()<=rageSpeed+.1f);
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
            if(m.botFollow>=0){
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
