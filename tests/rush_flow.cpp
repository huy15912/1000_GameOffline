// Chạy cùng bộ điều khiển màn hình thật, không mở cửa sổ hay ghi vào cấu hình cá nhân.
#include "../src/puck_rush.cpp"
#include <cassert>
#include <iostream>

static void changelogFlow(){
    Rush r;
    assert(r.page==Home && r.unread);
    r.key(VK_F1);r.key(VK_ESCAPE);
    assert(r.unread && !r.prefs.read(L"ChangelogSeen"));
    r.key(VK_F3);
    assert(r.page==Changelog && !r.unread && !r.chapter);
    assert(r.prefs.read(L"ChangelogSeen")==gameVersion);
    r.key(VK_UP);assert(!r.chapter);
    for(int i=0;i<changeCount;++i){
        assert(r.chapter==i);
        for(auto& row:changes[i].items)assert(*row.title && *row.first && *row.second);
        r.key(VK_DOWN);
    }
    assert(r.chapter==changeCount-1);
    r.handle(WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0);
    assert(r.chapter==changeCount-2);
    r.action(ChangeTab+1);assert(r.chapter==1);
    r.key(VK_ESCAPE);assert(r.page==Home);
    r.action(OpenChanges);assert(!r.chapter && r.page==Changelog);
    r.key(VK_F3);assert(r.page==Home);
    assert(!Rush{}.unread);
    r.prefs.save(L"ChangelogSeen",gameVersion-1);
    assert(Rush{}.unread);
    std::cout<<"Changelog: first run, read, relaunch, upgrade and navigation PASS"<<std::endl;
}
static void controls(){
    Rush r;
    assert(r.hidden);
    r.action(Opt);r.action(MouseMode);assert(!r.hidden && !Rush{}.hidden);
    r.action(MouseMode);assert(r.hidden && Rush{}.hidden);
    r.action(Back);r.kit.skill[0]=Flash;r.setup.mode=1;r.local();
    for(int expected:{3,6,9,0}){r.key(VK_F7);assert(r.arrows.fixedTicks==expected);}
    auto& m=r.match;m.solo=false;m.phase=Live;
    m.f.puck[0]={{300,M},{-520,0}};auto& pad=m.f.side[0];
    V origin=pad.p;
    r.cast(0);
    assert(pad.blink && pad.p.x>origin.x);
    r.padMouse.motion.add(40,-20);
    for(int i=blinkSteps;i>0;--i){
        r.update(dt);
        if(i>1)assert(pad.blink);
    }
    assert(!pad.blink && (pad.p-origin-V{24,-12}).len()<.001f && pad.v.len()==0);
    assert(pad.hits==1);
    r.padMouse.motion.add(-1000,0);r.update(4*dt);assert(pad.p.x==R);
    r.padMouse.motion.add(5,0);r.update(dt);assert(pad.p.x==R+3);
    r.key(VK_ESCAPE);assert(r.paused && !r.hidePointer());
    r.key(VK_ESCAPE);r.hidden=false;r.moved=true;
    r.pointerAim=r.a.proj({200,100});r.update(dt);
    assert((pad.p-V{200,100}).len()<.001f);
    r.solo=false;r.hidden=true;r.lan.mode=Lan::Guest;r.lan.snap.phase=Live;
    r.lan.target={850,M};r.guestFrame.side[1].p={650,130};r.guestFrame.side[1].blink=10;
    r.padMouse.motion.add(40,-20);r.steerGuest();
    assert((r.lan.target-V{826,M-12}).len()<.001f);
    std::cout<<"Mouse modes, Flash return, wall, F7 and mirrored guest PASS"<<std::endl;
}
static void matchHud(){
    Frame f;
    auto& d=f.puck[0];d.v={1200,0};
    assert(hudSpeed(f,Serve)==0 && hudSpeed(f,Live)==1200);
    d.dash=30;assert(hudSpeed(f,Live)==2100);
    d.slow=1;assert(hudSpeed(f,Live)==1000);
    d.ice=1;assert(!hudSpeed(f,Live));
    d.ice=0;d.holder=0;assert(!hudSpeed(f,Live));
    f.count=3;f.puck[1].v={300,400};f.puck[2].v={0,900};
    f.ghost[0].owner=0;f.ghost[0].v={4200,0};
    assert(hudSpeed(f,Live)==900 && hudSpeed(f,Replay)==900 && !hudSpeed(f,Goal));
    auto& p=f.side[1];p.passive=Oracle;
    ParryMeter history;
    auto meter=[&](){return passiveMeter(f,1,5,history.observe(p,f.time));};
    f.time=1;assert(meter().fraction==.5f && meter().cooling);
    f.time=2.75f;assert(meter().fraction==.25f && !meter().cooling);
    p.passive=Echo;p.link=120;assert(meter().fraction==.5f && !meter().cooling);
    p.echo=720;assert(meter().fraction==.5f && meter().cooling);
    p.passive=Payback;p.pay=-2;assert(meter().fraction==1.f/3 && meter().cooling);
    p.passive=Parry;p.parry=36;assert(meter().fraction==.5f);
    p.parry=-parryMiss;assert(meter().fraction==0 && meter().cooling);
    p.parry=-12;assert(meter().fraction>.9f);
    p.parry=parrySteps;assert(meter().fraction==1);
    p.parry=-12;assert(meter().fraction==.5f);
    p.fx[CurveShot]=2;p.fx[Magnet]=4;p.magnetWaiting=1;
    assert(skillStatus(f,1,CurveShot)==L"50%" && skillStatus(f,0,CurveShot).empty());
    assert(skillStatus(f,1,Magnet)==L"Chờ");
    p.fx[CurveShot]=0;f.puck[1].owner=1;f.puck[1].preview=10;
    assert(!skillStatus(f,1,CurveShot).empty());
    Match match;match.begin({},{{PowerShot,Flash}},{},false);match.phase=Live;
    CastMeter casts;auto& s=match.f.side[0];auto& gear=match.gear[0];
    casts.observe(s,gear,0);
    s.charge=100;assert(match.cast(0,0));
    match.takePower(0,match.f.puck[0]);assert(!s.fx[PowerShot]);
    casts.observe(s,gear,.01f);
    assert(casts.litUntil[0]>.4f && casts.litUntil[1]==0);
    match.serve();casts.observe(s,gear,.02f);assert(!casts.litUntil[0]);
    std::cout<<"Match HUD: side, timing, speed and real pucks PASS"<<std::endl;
}
static void opponents(){
    Rush r;
    r.action(Single);r.action(Bot);
    assert(r.page==Opponents && r.botFrom==Practice);
    r.action(BotCard+reaper);r.key('5');r.key(VK_ESCAPE);
    assert(r.page==Practice && r.difficulty==3 && !r.setup.bot);
    r.action(Bot);r.action(BotCard+maestro);r.key('4');
    r.key(VK_RIGHT);r.action(Adapt);r.action(ApplyBot);
    assert(r.page==Practice && r.prefs.read(L"Bot")==maestro && r.prefs.read(L"BotLevel")==5);
    r.local();
    assert(r.match.cfg.bot==maestro && r.match.adapt.enabled && r.match.adapt.level()==1);
    r.action(Opt);r.action(Bot);r.action(BotShuffle);r.action(LevelShuffle);r.key('2');
    assert(r.pick.level==5);
    r.action(ApplyBot);assert(r.page==Options && r.randomLevel && r.randomBot);
    int seen=0,levels=0;
    for(int k=0;k<180;++k){
        r.action(Again);seen|=1<<r.match.cfg.bot;levels|=1<<(r.matchLevel-1);
        assert(r.match.adapt.level()==(r.matchLevel-1)/4.f);
        assert(r.setup.bot==maestro && r.difficulty==5 && r.scaleBot);
        assert(r.match.gear[1].skill[0]!=r.match.gear[1].skill[1]);
    }
    assert(seen==255 && levels==31);
    r.show(Practice);r.action(Bot);r.action(BotCard+reaper);r.action(LevelShuffle);
    r.action(Adapt);r.key('2');r.action(ApplyBot);r.local();
    assert(r.match.cfg.bot==reaper && !r.match.adapt.enabled && r.match.adapt.level()==.25f);
    r.match.point(0);assert(r.match.adapt.level()==.25f);
    std::cout<<"Single: selection, cancel, settings, random, adaptive start, locked level PASS"<<std::endl;
}
static void singleDraft(){
    Rush r;r.banPick=true;r.scaleBot=true;r.setup.bot=5;
    r.kit={{Dash,Flash},0,0,0,Spammer};r.local();
    int first=r.lan.snap.draft.first;
    for(int game=0;game<2;++game){
        auto& s=r.lan.snap;
        assert(r.page==DraftRoom && s.draft.first==(first^game));
        for(int n=0;n<8;++n){
            r.update(0);
            assert(s.draft.turn==n);
            if(!game && r.myTurn()){
                int id=n;
                while(s.draft.find(id)>=0)id=(id+1)%skillCount;
                r.action(DraftCard+id);r.action(ConfirmDraft);
                assert(s.draft.log[n]==id);
            }else{
                r.turnStart-=Draft::limit;r.update(0);
            }
            assert(s.draft.turn==n+1);
        }
        r.update(0);
        int oldQ=s.gear[0].skill[0];
        if(!game)r.action(PassiveCard+int(Juggernaut));
        r.action(SwapDraft);
        if(game)r.turnStart-=Draft::limit;
        else r.action(ConfirmDraft);
        r.update(0);
        assert(r.page==Play && r.match.gear[0].skill[1]==oldQ && r.match.adapt.enabled);
        assert(r.kit.skill[0]==Dash && r.kit.skill[1]==Flash);
        assert(r.match.f.side[0].passive==(game?Spammer:Juggernaut) && r.kit.passive==Spammer);
        for(int k:{0,1})assert(r.match.gear[1].skill[k]==s.draft.selection(1,k));
        r.match.point(0);r.match.after();assert(r.page==Play);
        if(!game)r.local();
    }
    for(int mode:{0,4}){r.setup.mode=mode;r.local();assert(r.page==Play && !r.lan.snap.banPick);}
    std::cout<<"Single: draft, timeout, adaptive bot, swap, rematch, Classic/One Shot PASS"<<std::endl;
}
static void lobbyFlow(bool draft){
    Rush a,b;
    a.lan.loop=b.lan.loop=true;a.solo=b.solo=false;
    a.banPick=draft;
    assert(a.lan.host({},a.kit,L"Host",L"Room",L"",true,draft));
    a.show(Waiting);b.show(Find);assert(b.lan.browse());
    auto pump=[&](int ms){
        auto stop=GetTickCount64()+ms;
        while(GetTickCount64()<stop){a.update(0);b.update(0);Sleep(2);}
    };
    pump(230);assert(!b.lan.rooms.empty());b.action(Pick);pump(200);
    assert(b.page==Waiting);
    b.action(Ready);pump(150);assert(a.lan.snap.ok[1]);
    a.action(LobbyMap);pump(180);assert(!b.lan.ready && !a.lan.snap.ok[1] && b.lan.snap.cfg.first==1);
    if(!draft){
        b.action(Ready);pump(150);b.key('Q');pump(170);
        assert(b.page==Skills && !a.lan.snap.ok[1]);
        b.action(Card+Frost);a.key('E');a.action(Card+Flash);pump(180);
        assert(b.page==Waiting && a.lan.snap.gear[1].skill[0]==Frost);
        b.action(ChoosePassive);pump(100);assert(b.page==Passives);
        b.action(PassiveCard+int(Oracle));pump(160);
        assert(b.page==Waiting && a.lan.snap.gear[1].passive==Oracle && !b.lan.ready);
    }
    a.action(Ready);b.action(Ready);pump(180);
    if(draft){
        assert(a.page==DraftRoom && b.page==DraftRoom);
        int first=a.lan.snap.draft.first;
        for(int j=0;j<8;++j){
            Rush& actor=a.myTurn()?a:b;
            assert(actor.myTurn() && a.myTurn()!=b.myTurn());
            actor.action(DraftCard+j);actor.action(ConfirmDraft);pump(175);
            assert(a.lan.snap.draft.turn==j+1 && b.lan.snap.draft.turn==j+1);
        }
        a.action(PassiveCard+int(Parry));b.action(PassiveCard+int(Parry));pump(160);
        assert(b.lan.snap.gear[0].passive==-1 && a.lan.snap.gear[1].passive==Parry);
        b.action(SwapDraft);a.action(ConfirmDraft);b.action(ConfirmDraft);pump(200);
        assert(a.page==Play && b.page==Play && a.match.gear[1].skill[0]==(first?7:5));
        assert(b.gear(1).skill[0]==a.match.gear[1].skill[0]);
        assert(b.gear(1).passive==Parry && b.gear(0).passive==Parry);
        a.match.phase=Live;pump(150);
        b.key(VK_SPACE);pump(150);
        assert(a.match.f.side[1].parry==parrySteps && b.lan.snap.f.side[1].parry==parrySteps);
        a.handle(WM_LBUTTONDOWN,0,0);assert(a.match.f.side[0].parry==parrySteps);
        a.match.step();a.handle(WM_LBUTTONDOWN,0,0);assert(a.match.f.side[0].parry==parrySteps-1);
        a.match.f.side[0].score=5;a.match.scorer=0;a.match.phase=Over;a.done();pump(170);
        assert(b.page==Score);
        a.action(Again);b.action(Again);pump(200);
        assert(a.page==DraftRoom && b.page==DraftRoom && a.lan.snap.draft.first!=first);
        b.leave();pump(150);assert(a.page==Waiting && !a.lan.snap.occupied);
    }else{
        assert(a.page==Play && b.page==Play && a.match.gear[1].skill[0]==Frost && b.gear(0).skill[1]==Flash);
        a.match.f.side[0].gain(200);pump(130);
        assert(b.lan.snap.f.side[0].charge==150);
    }
    std::cout<<"LAN flow: "<<(draft?"draft":"free")<<" PASS"<<std::endl;
}
int main(){
    auto temp=std::filesystem::temp_directory_path()/(L"PuckRushFlow-"+std::to_wstring(GetCurrentProcessId()));
    std::filesystem::create_directories(temp);
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",temp.c_str()));
    changelogFlow();
    {
        Rush r;assert(!r.netPanel);r.action(Opt);
        r.key(VK_RIGHT);assert(r.page==Options && r.settingsTab==MediaTab);
        r.rate=5;r.action(Cap);assert(r.rateLabel()==L"Không giới hạn" && r.renderLimit(false)==60);
        r.action(Cap);assert(rates[r.rate]==60);r.action(Cap,-1);assert(rates[r.rate]==0);
        r.key(VK_RIGHT);assert(r.page==Bindings);
        r.action(BindKey);r.key(VK_ESCAPE);assert(r.binding==-1 && r.keys==Rush::defaults);
        r.key(VK_ESCAPE);assert(r.page==Options && r.settingsTab==MediaTab);
        r.action(OpenKeys);assert(r.page==Bindings);
        r.action(BindKey);r.key('E');assert(r.keys[0]=='E' && r.keys[1]=='Q' && r.loadKeys()==r.keys);
        r.action(BindKey+int(Rush::Network));r.key(VK_F11);
        assert(r.keys[Rush::ScreenKey]==VK_F8);
        r.action(SaveOptions);assert(r.page==Home);
        r.show(Play);assert(r.renderLimit(false)==0 && r.renderLimit(true)==15);
        r.key(VK_F6);assert(r.renderLimit(false)==60 && r.prefs.read(L"Rate")==0);
        r.rate=5;r.key(VK_F6);assert(!r.renderLimit(false) && r.prefs.read(L"Rate")==rateCount-1);
        r.solo=false;r.show(Waiting);r.key(VK_F11);assert(r.netPanel);
        r.show(Play);assert(!r.netPanel);r.key(VK_F11);assert(r.netPanel);
        r.show(Score);r.show(Play);assert(!r.netPanel);r.key(VK_F11);assert(r.netPanel);
        r.action(ResetKeys);assert(r.loadKeys()==Rush::defaults);r.key(VK_F8);assert(!r.netPanel);
    }
    {
        Rush r;r.previewSkill=Expansion;r.show(Skills);
        assert(r.gridFirst==2 && r.columns()==4);
        r.handle(WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0);assert(r.gridFirst==1);
        r.key(VK_HOME);assert(r.gridFirst==0);r.key(VK_END);assert(r.gridFirst==2);
        r.key(VK_DOWN);assert(r.gridFirst==0 && r.previewSkill==1);
        r.show(DraftRoom);r.lan.snap.startDraft(0);r.solo=true;r.update(0);
        assert(r.gridFirst==0 && r.columns()==6);
        r.handle(WM_MOUSEWHEEL,MAKEWPARAM(0,-WHEEL_DELTA),0);assert(r.gridFirst==1);
        r.action(DraftCard+Expansion);r.action(ConfirmDraft);assert(r.lan.snap.draft.log[0]==Expansion);
        std::cout<<"Skill and draft scroll PASS"<<std::endl;
    }
    controls();matchHud();opponents();singleDraft();lobbyFlow(false);lobbyFlow(true);
}
