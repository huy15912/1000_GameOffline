#include "native.hpp"
#include "rush/lan.hpp"
#include "rush/skills.hpp"
#include "rush/sound.hpp"
namespace {
using namespace rush;
enum Screen{Home,Practice,Create,Find,Waiting,Play,Score,Locker,Help,Options,Skills};
enum Op{Back=1,Single,Duel,Custom,How,Opt,Mute,Go,NewRoom,Ready,Watch,Manual,RoomName,Pin,Nick,Ip,
    Arena,Rule,Tempo,GoalCount,Bot,Adapt,PowerQ,PowerE,Skin,Trail,Burst,Again,Skip,Pause,Resume,ExitGame,
    Sfx,Music,Motion,Fps,Cap,Full,MapToggle,MapPos,ReplayToggle,RoomPrev,RoomNext,Equip,Card=48,Pick=60};
constexpr float radarW=186,radarH=94;
constexpr Point places[]={{587,5},{12,94},{1162,94},{12,610},{1162,610}};
constexpr const wchar_t* locations[]={L"Giữa phía trên",L"Trên trái",L"Trên phải",L"Dưới trái",L"Dưới phải",L"Tùy chỉnh"};
struct Button{Rect rect;int op;};
struct Dust{V p,v;float life,size;Color color;};
constexpr int rates[]={60,90,120,144,165,240};
struct Rush final:Window{
    Art a;Sound audio;Lan lan;Match match;
    Frame guestFrame;
    Config setup;Gear kit;
    int skillFrom=Home,slot=0,previewSkill=0;
    bool shiftDown=false;
    float previewStart=0;
    Preferences prefs{L"PuckRush"};
    int page=Home,backTo=Home,focus=0,pressed=0,edit=0,offset=0,rate=3,fps=0,singleRound=0;
    int lastSerial=0,lastPhase=Serve;
    Point pointerAim{};
    bool moved=false,scaleBot=false;
    bool overview=true,dragMap=false;
    Point radar=places[0],grab{};
    int preset=0;
    unsigned lastRound=0;
    bool solo=true,paused=false,watch=false,reduced=false,showFps=false,testing=false;
    wstring nick=L"Player",title=L"Puck Club",pin,ip,msg;
    double bank=0;
    float t=0,age=0,toast=0,hit=0,flash=0,quiet=0;
    V impulse{};Color spark=white;
    std::deque<V> tracks[7];
    struct Thaw{V origin;bool frozen=false;float start=-1;};
    Thaw thaw[7];
    std::vector<Button> buttons;
    std::vector<Dust> dust;
    float logicalScale(float w,float h)const override{return std::min(w/1360,h/800);}
    void discardImages()override{a=Art{};}
    Point mouse()const{return {pointer.x-width/2+680,pointer.y-height/2+400};}
    Rect mapArea()const{return box(radar.x,radar.y,radarW,radarH);}
    void storePosition(){
        prefs.save(L"RadarX",int(radar.x));prefs.save(L"RadarY",int(radar.y));
        prefs.save(L"RadarPreset",preset);
    }
    void endDrag(){
        if(!dragMap)return;
        dragMap=false;storePosition();
        if(GetCapture()==hwnd)ReleaseCapture();
    }
    int hover()const{for(auto it=buttons.rbegin();it!=buttons.rend();++it)if(inside(it->rect,mouse()))return it->op;return 0;}
    bool clickable()const override{return hover()!=0;}
    int me()const{return !solo && lan.mode==Lan::Guest?1:0;}
    bool spectator()const{return !solo && lan.mode==Lan::Guest && lan.viewer;}
    Config cfg()const{return solo || lan.mode==Lan::Host?match.table():lan.snap.table();}
    wstring player(int i)const{
        if(solo)return i?bots[match.cfg.bot]:nick;
        return lan.snap.names[i];
    }
    Gear gear(int i)const{return solo?match.gear[i]:lan.snap.gear[i];}
    Color color(int i)const{
        Color c=hue[gear(i).skin];
        if(i && (c==hue[gear(0).skin] || (gear(0).skin==0 && gear(1).skin==4)))c=gear(0).skin==1?cyan:hot;
        return c;
    }
    void save(){
        prefs.save(L"Q",kit.skill[0]);prefs.save(L"E",kit.skill[1]);prefs.save(L"Skin",kit.skin);
        prefs.save(L"Trail",kit.trail);prefs.save(L"Burst",kit.burst);prefs.save(L"Reduced",reduced);
        prefs.save(L"Rate",rate);prefs.save(L"FPS",showFps);prefs.save(L"Music",audio.music);
        prefs.save(L"Volume",audio.volume);prefs.save(L"Mute",audio.muted);
        prefs.save(L"First",setup.first);prefs.save(L"Round",singleRound);prefs.save(L"Mode",setup.mode);
        prefs.save(L"Bot",setup.bot);prefs.save(L"Goals",setup.goals);
        prefs.save(L"Tempo",setup.tempo);
        WritePrivateProfileStringW(L"PuckRush",L"Nick",nick.c_str(),prefs.path.c_str());
    }
    void notice(wstring s){msg=s;toast=2.4f;}
    void show(int n){
        endDrag();
        page=n;age=0;focus=pressed=edit=0;buttons.clear();paused=false;
        if(page!=Play && page!=Score)audio.change(0);
    }
    void leave(){
        lan.close();lan.note.clear();solo=true;watch=false;offset=0;show(Home);
    }
    void clean(){
        for(auto& path:tracks)path.clear();
        hit=flash=bank=0;lastSerial=0;lastPhase=Serve;dust.clear();moved=false;
        lan.target={878,M};
    }
    void local(){
        solo=true;setup.round=singleRound;
        Gear bot{{(setup.bot+2)%8,(setup.bot+5)%8},1,2,1};
        match.begin(setup,kit,bot,true,scaleBot);clean();audio.change(setup.map());show(Play);
    }
    void done(){
        if(solo)save();
        else if(lan.mode==Lan::Host){lan.snap.stage=2;lan.snap.ok[0]=lan.snap.ok[1]=0;}
        show(Score);
    }
    void rotate(int& x,int n,int dir){x=(x+n+dir)%n;}
    wstring& field(int id){return id==Nick?nick:id==RoomName?title:id==Ip?ip:pin;}
    void action(int op,int d=1){
        if(!op)return;
        if(op!=Mute)audio.play(Sound::Click);
        if(op==Nick || op==Pin || op==RoomName || op==Ip){edit=op;return;}
        edit=0;
        if(page==Skills && (op==Equip || (op>=Card && op<Card+skillCount))){
            int id=op==Equip?previewSkill:op-Card;
            if(kit.skill[1-slot]==id)std::swap(kit.skill[0],kit.skill[1]);
            else kit.skill[slot]=id;
            prefs.save(L"Q",kit.skill[0]);prefs.save(L"E",kit.skill[1]);
            show(skillFrom);return;
        }
        if(op>=Pick){
            int k=op-Pick;
            if(k<int(lan.rooms.size()) && lan.mode==Lan::Browse){
                auto& r=lan.rooms[k];
                if(!watch && r.info.state.occupied){notice(L"Phòng đầy. Bật Xem trận để vào khán đài.");return;}
                if(r.info.locked && pin.empty()){edit=Pin;notice(L"Nhập mã phòng rồi chọn lại phòng.");return;}
                lan.join(r,kit,nick.empty()?L"Guest":nick,pin,watch);
            }
            return;
        }
        switch(op){
        case Single:setup.round=singleRound;show(Practice);break;
        case Duel:
            if(!lan.browse()){notice(L"Không thể mở LAN");break;}
            solo=false;show(Find);break;
        case Custom:case How:case Opt:
            backTo=page;show(op==Custom?Locker:op==How?Help:Options);break;
        case Back:
            if(page==Skills){show(skillFrom);break;}
            if(page==Home){PostMessageW(hwnd,WM_CLOSE,0,0);break;}
            if(page==Help||page==Locker||page==Options){if(nick.empty())nick=L"Player";save();show(backTo);}
            else if(page==Play){endDrag();paused=!paused;}
            else if(page==Create){setup.round=singleRound;show(Find);}
            else leave();
            break;
        case Mute:audio.muted=!audio.muted;audio.update();prefs.save(L"Mute",audio.muted);break;
        case NewRoom:setup.round=0;show(Create);break;
        case Go:
            if(nick.empty())nick=L"Player";
            save();
            if(page==Create){
                Config c=setup;c.round=0;
                if(lan.host(c,kit,nick,title.empty()?L"Puck Club":title,pin)){solo=false;show(Waiting);}
                else{notice(L"Cổng 39281 đang bận. Hãy đóng phòng khác trên máy.");lan.browse();}
            }else local();
            break;
        case Ready:case Again:
            if(solo)local();
            else if(lan.mode==Lan::Host)lan.snap.ok[0]^=1;
            else if(!lan.viewer)lan.ready=!lan.ready;
            break;
        case Watch:watch=!watch;break;
        case RoomPrev:offset=std::max(0,offset-5);break;
        case RoomNext:if(offset+5<int(lan.rooms.size()))offset+=5;break;
        case Manual:if(!lan.probe(ip))notice(L"Nhập địa chỉ IPv4, ví dụ 192.168.1.8");else notice(L"Đã gửi yêu cầu tìm phòng");break;
        case Arena:
            setup.first=setup.map();rotate(setup.first,10,d);
            if(page==Practice)singleRound=setup.round=0;
            break;
        case Rule:rotate(setup.mode,6,d);break;
        case Tempo:rotate(setup.tempo,2,d);prefs.save(L"Tempo",setup.tempo);break;
        case GoalCount:rotate(setup.goals,4,d);break;
        case Bot:rotate(setup.bot,6,d);break;
        case Adapt:scaleBot=!scaleBot;prefs.save(L"AdaptiveBot",scaleBot);break;
        case PowerQ:case PowerE:
            if(page!=Skills)skillFrom=page;
            slot=op==PowerE;previewSkill=kit.skill[slot];
            previewStart=t;show(Skills);focus=Card+previewSkill;break;
        case Skin:rotate(kit.skin,12,d);break;
        case Trail:rotate(kit.trail,6,d);break;
        case Burst:rotate(kit.burst,6,d);break;
        case Skip:if(spectator())break;
            if(!solo && lan.mode==Lan::Guest)++lan.key[2];else match.skip();break;
        case Pause:case Resume:endDrag();paused=!paused;break;
        case MapToggle:
            endDrag();overview=!overview;prefs.save(L"Radar",overview);break;
        case MapPos:
            preset=preset==5?0:(preset+5+d)%5;
            radar=places[preset];storePosition();break;
        case ReplayToggle:
            if(page==Play && !solo && lan.mode!=Lan::Host){notice(L"Chủ phòng quyết định phát lại cho cả trận.");break;}
            match.setReplay(!match.replay);prefs.save(L"GoalReplay",match.replay);
            if(page==Play)notice(match.replay?L"Đã bật phát lại":L"Đã tắt phát lại");
            break;
        case ExitGame:leave();break;
        case Sfx:audio.volume=(audio.volume/10+10+d)%10*10;if(!audio.volume)audio.volume=100;
            audio.muted=false;audio.update();break;
        case Music:audio.music=!audio.music;audio.update();break;
        case Motion:reduced=!reduced;break;
        case Fps:showFps=!showFps;break;
        case Cap:rotate(rate,6,d);break;
        case Full:toggleFullscreen();break;
        }
    }
    void cast(int k){
        if(page!=Play||paused||spectator())return;
        if(!cfg().powers()){notice(L"Luật này tắt kỹ năng");return;}
        if(moved){
            if(me())lan.target=a.unproj(pointerAim);
            else match.aim[0]=a.unproj(pointerAim);
        }
        if(!solo && lan.mode==Lan::Guest)++lan.key[k];
        else if(!match.cast(me(),k) && match.phase==Live)missedSkill(k,match.f.side[me()]);
    }
    void missedSkill(int k,const Player& p){
        int id=kit.skill[k];
        if(p.fx[id]>0)notice(L"Kỹ năng đang dùng");
        else if(p.charge<cost[id])notice(wstring(names[id])+L" cần "+to_wstring(cost[id])+L" nộ");
        else if(id==Magnet)notice(L"Đưa vợt lại gần đĩa trên sân nhà");
        else if(id==CurveShot)notice(L"Chờ cú Curve Shot hiện tại phóng đi");
        else if(id==Illusion)notice(L"Đánh đĩa về phía đối thủ trước khi phân thân");
        else if(id==Frost)notice(L"Chưa có đĩa lao về phía bạn");
        else if(id==Flash)notice(L"Flash cần đĩa đang bay ở sân nhà và đủ chỗ đặt vợt");
        else notice(L"Chưa thể dùng kỹ năng lúc này");
    }
    void net(){
        lan.poll(match);
        auto& s=lan.snap;
        if(lan.mode==Lan::Browse && (page==Waiting||page==Play||page==Score)){
            notice(lan.note);show(Find);
        }
        if(lan.mode==Lan::Host){
            if(!s.stage && (page==Play||page==Score))show(Waiting);
            if(s.stage!=1 && s.occupied && s.ok[0] && s.ok[1]){
                if(s.stage==2)s.cfg=tableAt(s.cfg,match.f,Serve);
                s.stage=1;s.ok[0]=s.ok[1]=0;
                match.begin(s.cfg,s.gear[0],s.gear[1],false);clean();audio.change(s.cfg.map());show(Play);
            }
        }else if(lan.mode==Lan::Guest){
            if(lan.failedSlot>=0){
                missedSkill(lan.failedSlot,s.f.side[1]);lan.failedSlot=-1;
            }
            int next=s.stage==1?Play:s.stage==2?Score:Waiting;
            if(page!=next || lastRound!=unsigned(s.cfg.round)){
                clean();lastRound=s.cfg.round;show(next);
                if(next==Play)audio.change(s.table().map());
            }
        }
    }
    void animate(const Frame& f,int phase){
        audio.change(cfg().map());
        if(solo){
            int completed=tableAt(match.cfg,f,Serve).round%30;
            if(completed!=singleRound){
                singleRound=completed;
                prefs.save(L"Round",singleRound);
            }
        }
        if(lastPhase!=phase){
            for(auto& path:tracks)path.clear();
            for(auto& state:thaw)state={};
            if(lastPhase==Replay)lastSerial=f.serial;
            lastPhase=phase;
        }
        if(phase==Live || phase==Replay){
            for(int i=0;i<7;++i){
                auto& tail=tracks[i];
                auto disc=f.visible(i);
                if(!disc){tail.clear();thaw[i]={};continue;}
                if(disc->ice){
                    thaw[i]={disc->p,true,-1};
                    tail.clear();
                }else if(thaw[i].frozen){
                    thaw[i].start=t;thaw[i].frozen=false;
                }
                auto p=disc->p;
                if(!tail.empty() && (p-tail.back()).len()>152)tail.clear();
                if(tail.empty() || (p-tail.back()).len()>3)tail.push_back(p);
                while(tail.size()>23)tail.pop_front();
            }
        }
        if(phase==Replay || lastSerial==f.serial)return;
        lastSerial=f.serial;
        if(!f.noise)return;
        if(quiet<=0 || f.noise>=3){audio.play(f.noise,f.force);quiet=.039f;}
        impulse=f.impact;hit=.38f;
        spark=f.noise==4?lime:f.noise==3?0xcb9cff:f.noise==1?cyan:white;
        if(f.noise==4)flash=.7f;
        if(!reduced)for(int j=0;j<(f.noise==4?56:10);++j){
            float r=float(j*2.4),speed=90+(j*37)%345;
            if(dust.size()<174)dust.push_back({impulse,{std::cos(r)*speed,std::sin(r)*speed},f.noise==4?.71f:.25f,1.f+j%4,spark});
        }
    }
    void update(float delta){
        age+=delta;t+=delta;toast-=delta;hit-=delta;flash-=delta;quiet-=delta;
        if(lan.mode!=Lan::Off)net();
        if(page==Play && !(paused && solo)){
            if(!paused && moved && !spectator()){
                auto v=a.unproj(pointerAim);
                if(me())lan.target=v;else match.aim[0]=v;
            }
            if(solo || lan.mode==Lan::Host){
                bank+=delta;
                int remaining=int(bank/dt);
                while(remaining>0){bank-=dt;match.step(remaining--);}
                animate(match.f,match.phase);
                if(match.phase==Over)done();
            }else{
                lan.transmit(match);
                guestFrame=lan.playingFrame();
                animate(guestFrame,lan.snap.phase);
            }
        }
        for(auto& v:dust){v.life-=delta;v.p=v.p+v.v*delta;v.v=v.v*(1-2*delta);}
        std::erase_if(dust,[](auto& v){return v.life<=0;});
        if(lan.mode!=Lan::Off && !(page==Play && lan.mode==Lan::Guest))lan.transmit(match);
    }
    void txt(float x,float y,float w,float h,const wstring& s,int size=18,Color c=white,int weight=600,DWRITE_TEXT_ALIGNMENT align=left){
        text(box(x,y,w,h),s,size,c,weight,align);
    }
    void speedText(float x,float y,float w,float h,const wstring& str,int sz,Color col){
        D2D1_MATRIX_3X2_F save;target->GetTransform(&save);
        target->SetTransform(Art::Mat::Skew(-12,0,{x,y+h/2})*save);
        txt(x,y,w,h,str,sz,col,950);target->SetTransform(save);
    }
    void emblem(float x,float y,float scale){
        for(int i=0;i<3;++i){
            float u=x+scale*i*11;
            a.shape({{u,y+24*scale},{u+10*scale,y},{u+18*scale,y},{u+8*scale,y+24*scale}},i==2?lime:white);
        }
    }
    void btn(int id,float x,float y,float w,float h,const wstring& s,bool main=false,int sz=19,int glyph=0){
        Rect r=box(x,y,w,h);
        bool on=inside(r,mouse())||focus==id;
        if(id)buttons.push_back({r,id});
        r.top+=pressed==id?2:on?-2.f:0;
        Color c=main?base:on?lime:white;
        fill(r,main?(on?0xe5ff84:lime):on?0x263754:0x19243a,12);
        if(!main)border(r,on?lime:0x344360,12,1.3f);
        if(glyph){icon(box(x+12,r.top,42,h),wchar_t(glyph),sz+3,c);r.left+=31;}
        text(r,s,sz,c,750);
    }
    void panel(Rect r){
        fill(r,0x101a2c,21,.97f);border(r,0x263854,21,1.4f);
    }
    void top(const wstring& header,const wstring& sub){
        btn(Back,62,47,106,46,L"‹  Quay lại",false,16);
        txt(201,32,730,65,header,37,white,850);
        txt(204,88,1000,35,sub,17,gray);
        emblem(1137,58,1);speedText(1189,40,140,60,L"RUSH",34,lime);
    }
    void choice(int id,int x,int y,int w,const wstring& title,const wstring& value,const wstring& sub=L""){
        Rect r=box(x,y,w,sub.empty()?64:84);
        bool on=inside(r,mouse()) || focus==id;
        if(id)buttons.push_back({r,id});
        fill(r,on?0x203049:0x162238,12);
        if(on && id)border(r,0x607895,12,1);
        txt(x+20,y+5,w*.36f,48,title,17,gray,650);
        txt(x+w*.35f,y+5,w*.65f-48,48,value,21,id?white:gray,750,right);
        if(id)txt(x+w-36,y+5,26,46,L"›",27,lime);
        if(!sub.empty())txt(x+20,y+45,w-35,29,sub,16,0xa9bed9,500);
    }
    void input(int id,float x,float y,float w,const wstring& title){
        auto& data=field(id);Rect r=box(x,y,w,70);
        buttons.push_back({r,id});fill(r,0x162238,12);
        if(edit==id || inside(r,mouse()))border(r,edit==id?lime:gray,12,1.5f);
        txt(x+15,y+4,w-28,25,title,15,gray);
        wstring str=id==Pin?wstring(data.size(),L'•'):data;
        if(edit==id && int(t*2)%2==0)str+=L"│";
        txt(x+14,y+26,w-25,38,str.empty()?L"—":str,19,white,650);
    }
    void home(float clock){
        auto n=int(clock/9)%10;
        a.glow({968,391},524,accent[n],.17f);
        for(int i=0;i<7;++i){
            float x=562+121.f*i;
            a.shape({{x,0},{x+55,0},{x-212,800},{x-267,800}},accent[n],.022f);
        }
        a.camera(958,413,.74f,.69f,-.29f+.028f*std::sin(clock*.9f),.00036f);
        Frame scene;scene.time=clock;a.board(n,scene,clock);
        a.striker({151+24*std::sin(clock*3),M+97*std::sin(clock*2)},cyan,1,100);
        a.striker({862+26*std::cos(clock*3),M+104*std::cos(clock*2)},hot,2,100);
        auto loc=[](float s){return V{500+291*std::sin(s*2.35f),M+139*std::sin(s*3.7f)};};
        for(int j=0;j<26;++j)a.disc(loc(clock-.25f+j*.01f),j*.75f,lime,.12f);
        a.puck(loc(clock),24,lime);
        emblem(71,57,1.05f);txt(130,45,387,47,L"PIXELDECK     /     AIR HOCKEY",16,gray,750);
        btn(How,840,42,151,51,L"Cách chơi",false,17,0xe897);
        btn(Opt,1006,42,145,51,L"Cài đặt",false,17,0xe713);
        btn(Mute,1166,42,126,51,audio.muted?L"Tắt":L"Bật",false,17,audio.muted?0xe74f:0xe767);
        speedText(81,121,480,151,L"PUCK",122,white);
        speedText(76,215,497,156,L"RUSH",125,lime);
        txt(77,379,492,39,L"10 sân đấu     /     6 luật chơi     /     8 kỹ năng",18,gray);
        btn(Single,74,459,426,78,L"Single     ·     Đấu với máy",true,23,0xe7fc);
        btn(Duel,74,552,426,78,L"Duel       ·     Phòng LAN",false,23,0xe968);
        btn(Custom,74,648,426,62,L"Vợt & kỹ năng",false,20,0xe790);
        txt(760,689,515,35,(n<9?L"0":L"")+to_wstring(n+1)+L"    /    "+arenas[n],23,accent[n],800,right);
        txt(754,727,521,32,details[n],17,gray,550,right);
    }
    void preview(Config c,float clock,int x=353,int y=346){
        a.camera(float(x),float(y),.455f,.79f,-.12f,.00027f);
        Frame scene;scene.time=clock;a.board(c.map(),scene,clock);
        a.striker({144,212},hue[kit.skin],kit.skin,85);
        a.striker({859,315},hot,1,76);
        a.puck({500+170*std::sin(2*clock),255+90*std::sin(clock*3)},20,lime);
    }
    void configuration(float clock){
        bool host=page==Create;
        top(host?L"Tạo phòng LAN":L"Đấu với máy",L"Nhấp trái để đổi lựa chọn, nhấp phải để quay lại lựa chọn trước.");
        Config c=setup;if(host)c.round=0;
        panel(box(62,160,584,577));
        txt(94,183,514,41,L"BÀN THI ĐẤU    /    "+to_wstring(c.map()+1)+L"  •  10",16,accent[c.map()],750);
        preview(c,clock,354,351);
        choice(Arena,86,491,536,L"Bàn hiện tại",arenas[c.map()],details[c.map()]);
        txt(98,589,500,40,L"Ván "+to_wstring(c.round%3+1)+L"/3     →     Bàn tiếp theo: "+arenas[c.next()],18,gray,650);
        btn(Custom,88,649,530,61,L"Vợt & kỹ năng",false,19,0xe790);
        if(host){
            input(RoomName,680,160,304,L"Tên phòng");input(Pin,996,160,298,L"Mã phòng tùy chọn");
            input(Nick,680,242,614,L"Tên của bạn");
        }else{
            choice(Bot,680,160,614,L"Đối thủ",bots[c.bot],plays[c.bot]);
            input(Nick,680,257,301,L"Tên của bạn");
            Rect toggle=box(993,257,301,70);
            buttons.push_back({toggle,Adapt});
            bool over=focus==Adapt || inside(toggle,mouse());
            fill(toggle,over?0x203049:0x162238,12);
            if(over)border(toggle,lime,12,1.3f);
            txt(1009,262,204,31,L"Bot thích nghi",18,white,750);
            txt(1009,293,222,25,L"Đổi độ khó theo cách bạn chơi",14,gray);
            fill(box(1220,278,55,28),scaleBot?lime:0x485c76,14);
            a.dot({scaleBot?1261.f:1234.f,292},10,scaleBot?base:white);
        }
        choice(Rule,680,343,614,L"Luật chơi",rules[c.mode],ruleInfo[c.mode]);
        choice(c.mode>=4?0:GoalCount,680,442,301,L"Mục tiêu",to_wstring(c.limit())+(c.mode==5?L" mạng":L" bàn"));
        choice(Tempo,993,442,301,L"Nhịp độ",tempos[c.tempo]);
        if(c.powers()){
            choice(PowerQ,680,522,301,L"Q",names[kit.skill[0]]);
            choice(PowerE,993,522,301,L"E",names[kit.skill[1]]);
        }else txt(684,522,590,63,L"Kỹ năng tắt theo luật đã chọn.",18,gray);
        txt(684,591,610,46,c.tempo?L"Đánh trả để tăng tốc. Nảy càng sát góc, đĩa càng mạnh.":L"Tốc độ gốc. Quét vợt càng nhanh, đĩa bay càng mạnh.",17,c.tempo?lime:gray,600);
        btn(Go,680,645,614,90,host?L"Tạo phòng":L"Bắt đầu trận đấu",true,24,0xe768);
    }
    void find(){
        top(L"Phòng LAN",L"Cùng Wi-Fi hoặc mạng dây. Danh sách tự làm mới mỗi giây.");
        panel(box(62,160,800,575));txt(94,183,420,45,L"Phòng đang mở",24,white,750);
        btn(RoomPrev,697,183,58,43,L"‹",false,24);btn(RoomNext,768,183,58,43,L"›",false,24);
        if(offset>=int(lan.rooms.size()))offset=0;
        if(lan.rooms.empty()){
            icon(box(365,291,180,119),0xe968,66,cyan);
            txt(82,414,760,50,L"Đang tìm phòng…",24,white,700,center);
            txt(82,468,760,42,L"Tạo phòng mới hoặc nhập IP của chủ phòng.",17,gray,550,center);
        }
        for(int k=0;k<5 && offset+k<int(lan.rooms.size());++k){
            auto& r=lan.rooms[offset+k];auto& p=r.info;int y=245+k*84;
            fill(box(84,y,753,76),0x17253c,12);
            txt(100,y+3,332,34,wstring(p.label)+(p.locked?L"   •   Có mã":L""),19,white,700);
            txt(100,y+36,380,33,wstring(p.state.names[0])+L"  /  "+ipOf(r.addr)+L"  /  "+to_wstring(r.ping)+L" ms",15,gray);
            txt(452,y+3,209,35,arenas[p.state.cfg.map()],18,cyan);
            txt(452,y+35,210,33,wstring(rules[p.state.cfg.mode])+(p.state.occupied?L"  ·  2/2":L"  ·  1/2"),16,gray);
            btn(Pick+offset+k,676,y+10,146,54,watch?L"Xem":L"Vào phòng",true,17);
        }
        txt(94,665,734,48,lan.note.empty()?L"UDP 39281    /    Tối đa 4 khán giả mỗi phòng":lan.note,17,lan.note.empty()?gray:lime);
        input(Nick,893,160,402,L"Tên của bạn");input(Pin,893,244,402,L"Mã phòng nếu có");
        btn(Watch,893,332,402,60,watch?L"Vai trò    /    Khán giả":L"Vai trò    /    Người chơi");
        input(Ip,893,414,402,L"Tìm thủ công theo IPv4");btn(Manual,893,499,402,58,L"Tìm theo IP");
        btn(Custom,893,571,402,58,L"Vợt & kỹ năng");
        btn(NewRoom,893,650,402,85,L"Tạo phòng",true,23,0xe710);
    }
    void waiting(float clock){
        auto& s=lan.snap;
        top(spectator()?L"Khán đài":L"Phòng chờ",wstring(arenas[s.cfg.map()])+L"   /   "+rules[s.cfg.mode]+L"   /   "+tempos[s.cfg.tempo]+L"   /   "+to_wstring(s.watch)+L" người đang xem");
        for(int i:{0,1}){
            float x=i?706:62;
            panel(box(x,170,590,363));Color c=color(i);
            txt(x+22,190,546,43,i?L"ĐỐI THỦ    /    PHẢI":L"CHỦ PHÒNG    /    TRÁI",16,c,800,center);
            a.camera(x+295,320,1.45f,.75f,0,0);
            a.striker({500,M},c,s.gear[i].skin,100,4*std::sin(3*clock));
            txt(x+20,379,550,51,i && !s.occupied?L"Đang chờ người chơi…":player(i),26,white,750,center);
            txt(x+20,441,550,40,s.ok[i]?L"Đã sẵn sàng":L"Chưa sẵn sàng",19,s.ok[i]?lime:gray,700,center);
        }
        if(!spectator()){
            bool ok=me()?lan.ready:s.ok[0];
            btn(Ready,411,578,538,78,ok?L"Hủy sẵn sàng":L"Sẵn sàng",!ok,23);
        }
        txt(103,673,1154,52,lan.note.empty()?L"Khi cả hai sẵn sàng, trận đấu sẽ tự bắt đầu.":lan.note,18,gray,600,center);
        if(lan.mode==Lan::Host && !lan.addresses.empty())
            txt(100,721,1160,38,L"IP máy chủ    "+lan.addresses,17,cyan,600,center);
    }
    void locker(float clock){
        top(L"Vợt & kỹ năng",L"Tất cả đã mở sẵn. Nhấp trái hoặc phải để đổi. Hai ô kỹ năng luôn khác nhau.");
        panel(box(62,166,534,563));Color c=hue[kit.skin];
        a.camera(329,425,3.1f,.76f,0,0);a.glow({329,385},215,c,.22f);
        a.striker({500,M},c,kit.skin,100,6*std::sin(clock*2));
        speedText(120,557,425,79,L"RUSH    /    "+wstring(looks[kit.skin]),39,white);
        txt(120,633,371,49,L"SKIN   "+to_wstring(kit.skin+1)+L"   /   12",16,c,750,center);
        choice(Skin,638,166,658,L"Màu vợt",looks[kit.skin]);
        choice(Trail,638,245,658,L"Vệt đĩa",trails[kit.trail]);
        choice(Burst,638,324,658,L"Ghi bàn",blasts[kit.burst]);
        for(int i:{0,1}){
            int k=kit.skill[i];
            choice(i?PowerE:PowerQ,638,408+i*101,658,i?L"Kỹ năng E":L"Kỹ năng Q",names[k],
                to_wstring(cost[k])+L" năng lượng   ·   "+effect[k]);
        }
        btn(Back,638,645,658,84,L"Xong",true,22);
    }
    void skillPanel(){
        wstring keyName=slot?L"E":L"Q";
        top(L"Chọn kỹ năng",L"Chọn một ô để gán cho phím "+keyName+L". Chọn kỹ năng của phím còn lại để đổi chỗ.");
        if(focus>=Card && focus<Card+skillCount && previewSkill!=focus-Card){
            previewSkill=focus-Card;previewStart=t;
        }
        int id=previewSkill;
        auto& info=skills[id];Color c=info.color;
        float elapsed=t-previewStart;
        for(int j=0;j<skillCount;++j){
            float x=62+148*(j%4)+(j>=8?148:0),y=154+148*(j/4);
            Rect r=box(x,y,136,136);
            buttons.push_back({r,Card+j});
            bool chosen=j==id;
            Color tint=skills[j].color;
            float mix=chosen?(reduced?1.f:clamp(elapsed/.15f,0.f,1.f)):0.f;
            fill(r,tone(0x142137,tint,pressed==Card+j?.3f:.12f*mix),15);
            border(r,chosen?tint:0x314461,15,chosen?3.f:1.f);
            if(kit.skill[0]==j || kit.skill[1]==j){
                fill(box(x+8,y+8,26,24),tint,6);
                txt(x+8,y+7,26,24,kit.skill[0]==j?L"Q":L"E",15,base,900,center);
            }
            txt(x+92,y+6,33,24,to_wstring(cost[j]),15,gray,700,right);
            skillIcon(a,j,{x+68,y+49},chosen&&!reduced?elapsed:0);
            txt(x+2,y+85,132,26,names[j],18,white,800,center);
            txt(x+2,y+108,132,22,skills[j].label,14,tint,650,center);
        }
        txt(62,601,560,34,L"PHÍM TRANG BỊ",16,gray,750);
        for(int i:{0,1}){
            float x=62+296*i;int k=kit.skill[i],op=i?PowerE:PowerQ;
            Rect r=box(x,646,284,88);
            buttons.push_back({r,op});
            bool on=inside(r,mouse()) || focus==op;
            fill(r,on?0x213450:0x142137,14);
            border(r,on?white:i==slot?lime:0x354c69,14,on||i==slot?2.5f:1);
            fill(box(x+18,667,46,46),i==slot?lime:0xb7c9de,9);
            txt(x+18,666,46,46,i?L"E":L"Q",24,base,900,center);
            txt(x+80,654,199,36,names[k],21,white,750);
            txt(x+80,690,199,30,i==slot?L"Đang chọn":L"Chuyển sang phím này",15,i==slot?lime:gray);
        }
        panel(box(676,154,620,580));
        txt(706,171,350,62,names[id],34,white,850);
        txt(1040,181,226,42,to_wstring(cost[id])+L" năng lượng",19,c,750,right);
        fill(box(698,244,576,221),base,15);
        target->PushAxisAlignedClip(box(698,244,576,221),D2D1_ANTIALIAS_MODE_ALIASED);
        float progress=demo(a,id,{986,354},elapsed,reduced);
        target->PopAxisAlignedClip();
        if(!reduced)fill(box(711,460,550*progress,3),c,1.5f);
        txt(706,478,550,33,shiftDown?L"CHI TIẾT":L"HIỆU ỨNG",16,c,800);
        if(shiftDown){
            for(int j=0;j<3;++j)txt(706,514+29*j,566,29,info.detail[j],18,white,550);
        }else{
            txt(706,514,566,38,info.summary,20,white,650);
            fill(box(706,566,58,29),0x283b55,6);
            txt(706,566,58,28,L"Shift",16,white,750,center);
            txt(774,566,490,29,L"Giữ để xem cách dùng chi tiết",17,gray,550);
        }
        bool swap=kit.skill[1-slot]==id,current=kit.skill[slot]==id;
        btn(Equip,706,632,560,71,swap?L"Đổi chỗ Q và E":current?L"Giữ "+wstring(names[id])+L" trên "+keyName:L"Gán "+wstring(names[id])+L" cho "+keyName,true,21);
        if(focus==Equip)border(box(701,627,570,81),white,15,2);
    }
    void guide(){
        top(L"Cách chơi",L"Đánh đĩa lọt vào khe sáng cuối sân đối thủ. Vợt chỉ đi trong nửa sân của mình.");
        const wchar_t* hints[]={L"Rê chuột để di chuyển vợt. Bạn ở trái khi đấu máy hoặc làm chủ phòng, ở phải khi vào đấu.",
            L"Quét nhanh để tăng lực. Đánh lệch tâm tạo xoáy. Chạm tường giúp đổi góc sút.",
            L"Đánh trả và cứu thua để tích năng lượng. Dùng Q hoặc E trong các luật cho phép.",
            L"Cứ 3 lần ghi bàn, tính cả hai bên, bàn thi đấu sẽ đổi khi giao đĩa. Tỉ số trận vẫn giữ nguyên.",
            L"Đấu LAN qua cùng mạng. Tạo hoặc chọn phòng rồi cả hai bấm Sẵn sàng. Có thể vào xem khi phòng đầy.",
            L"N bật/tắt bản đồ. Esc rồi kéo bản đồ để di chuyển. R bật/tắt phát lại. Space bỏ qua phát lại."};
        for(int i=0;i<6;++i){
            float y=164+i*90.f;
            fill(box(63,y,1232,77),0x131e33,13);
            txt(91,y,72,77,L"0"+to_wstring(i+1),23,lime,800);
            txt(160,y,1115,77,hints[i],19,white,550);
        }
    }
    void options(){
        top(L"Cài đặt",L"Nhấp trái để tăng, nhấp phải để giảm. Thiết lập được lưu khi quay lại.");
        txt(88,166,520,42,L"TRẬN ĐẤU",17,lime,800);
        txt(700,166,520,42,L"HÌNH ẢNH & ÂM THANH",17,cyan,800);
        choice(MapToggle,84,224,574,L"Minimap   [N]",overview?L"Bật":L"Tắt");
        choice(MapPos,84,305,574,L"Vị trí bản đồ",locations[preset],L"Trong trận, nhấn Esc rồi kéo bản đồ đến vị trí bất kỳ.");
        choice(ReplayToggle,84,409,574,L"Phát lại   [R]",match.replay?L"Bật":L"Tắt",L"Khi chơi LAN, chủ phòng chọn cho cả trận.");
        choice(Motion,84,512,574,L"Chuyển động",reduced?L"Giảm":L"Đầy đủ");
        choice(Sfx,701,224,574,L"Âm lượng",to_wstring(audio.volume)+L"%");
        choice(Music,701,305,574,L"Nhạc sân đấu",audio.music?L"Bật":L"Tắt");
        choice(Cap,701,386,574,L"Giới hạn FPS",to_wstring(rates[rate]));
        choice(Fps,701,467,574,L"Hiện FPS",showFps?L"Bật":L"Tắt");
        choice(Full,701,548,574,L"Toàn màn hình",fullscreen?L"Bật":L"Tắt");
        btn(Back,84,645,1191,72,L"Xong",true,22);
    }
    static constexpr Color gold=0xffd730,ink=0x060c18;
    void minimap(const Frame& f,int map){
        float x=radar.x+9,y=radar.y+6;
        constexpr float w=radarW-18,h=radarH-12;
        auto pos=[=](V p){return Point{x+clamp(p.x/W,0.f,1.f)*w,y+clamp(p.y/H,0.f,1.f)*h};};
        bool on=paused && (dragMap || inside(mapArea(),mouse()));
        fill(mapArea(),ink,13,.97f);
        border(mapArea(),on?lime:0x486381,13,on?2.5f:1.2f);
        float edge=f.edge(map)*h/H;
        Rect field=box(x,y+edge,w,h-2*edge);
        fill(field,0x14253a,6);
        border(field,0x47617c,6,1);
        a.ring(pos({W/2,M}),12,0x405873);
        a.stroke({x+w/2,y+edge},{x+w/2,y+h-edge},0x405873);
        for(int i:{0,1}){
            float goal=i?W:0.f;
            a.stroke(pos({goal,f.gate()-f.gap()}),pos({goal,f.gate()+f.gap()}),color(i),4);
            Point v=pos(f.side[i].p);
            a.dot(v,7,ink);a.ring(v,5,color(i),3);
        }
        for(int i=6;i>=0;--i)if(auto disc=f.visible(i)){
            auto& d=*disc;Point p=pos(d.p);
            if(d.v.len()>1)a.stroke(pos(d.p-d.v*.17f),p,gold,3,.63f);
            a.dot(p,7,ink);a.dot(p,5.4f,d.ice?iceBlue:gold);a.dot(p,2.4f,white);
            if(d.ice)a.ring(p,8,iceBlue,1.5f);
            if(!spectator() && f.source[me()]==i)a.ring(p,8,skills[Illusion].color,2);
        }
    }
    void effects(const Frame& f,float clock){
        for(int j=0;j<f.count;++j){
            auto& d=f.puck[j];
            if(!d.preview)continue;
            int viewer=spectator()?-1:me();
            auto path=Match::forecast(f,cfg(),d,viewer);
            curveGuide(a,path,viewer==d.owner);
        }
        for(int i=0;i<7;++i)if(auto disc=f.visible(i)){
            auto& p=*disc;auto& path=tracks[i];
            int owner=p.owner==1?1:0,style=gear(owner).trail;
            for(int j=1;!p.ice && !reduced && j<int(path.size());++j){
                float k=float(j)/path.size();
                V x=path[j-1],y=path[j];
                Color c=style==5?hue[(j/3)%12]:p.owner<0?lime:color(owner);
                if(style==1 || style==3)a.disc(x,(style==1?13:6)*k,c,k*.57f);
                else if(style==2){
                    for(int s:{-1,1})a.bar(x+V{0.f,s*8.f},y+V{0.f,s*8.f},c,5*k,k*.76f);
                }else a.bar(x,y,c,k*(style==4?19+9*std::sin(clock*13+j):17),k*.65f);
            }
        }
        for(int i:{0,1}){
            auto& p=f.side[i];Color c=color(i);
            float guardX=i?W-14:14;
            if(p.fury)flames(a,p.p,clock,reduced);
            if(p.guard || f.time-p.brokeAt<.36f)
                fireGuard(a,{guardX,f.gate()},f.gap(),p.guard?-1.f:f.time-p.brokeAt,reduced);
            if(p.fx[Flash]>0)flashEcho(a,p.flashFrom,p.flashTo,1-p.fx[Flash]/life[Flash],reduced);
            if(p.fx[CurveShot]>0)chargeArc(a,p.p,52,p.fx[CurveShot]/life[CurveShot]);
            for(int j=0;j<skillCount;++j)if(j!=Dash && j!=IceLock && j!=Flash && j!=Overdrive && j!=CurveShot && p.fx[j]>0){
                float r=52+7*std::sin(clock*9);
                a.loop(p.p,r,j>=Magnet && j<=Frost?skills[j].color:hue[(j+2)%12],3,.9f);
            }
            a.striker(p.p,c,gear(i).skin,p.charge);
        }
        if(hit>0 && !reduced)a.loop(impulse,25+(.38f-hit)*209,spark,3,hit*2.2f);
        for(auto& v:dust)a.disc(v.p,v.size,v.color,std::min(1.f,v.life*5));
        if(flash>0 && !reduced){
            int style=gear(impulse.x>500?0:1).burst;
            float u=.71f-flash;
            for(int j=0;j<40;++j){
                float r=style==3?50+(j%3)*39+u*445:48+u*(338+((j*19)%215));
                float k=j*.15708f+(style==4?u*8:0);
                V p=impulse+V{std::cos(k),std::sin(k)}*r;
                Color c=(j%2)?lime:hue[style];
                if(style==1 || style==3)a.loop(impulse,r,c,1,flash*.33f);
                else if(style==2 || style==5)a.bar(p,p+V{float(style==2?13:0),19},c,6,flash);
                else a.bar(p,p+(p-impulse)*.21f,c,3,flash);
            }
        }
        // Vẽ sau vợt và bụi sáng để đĩa thật không bị che trong lúc va chạm.
        for(int i=6;i>=0;--i)if(auto disc=f.visible(i)){
            auto& d=*disc;
            if(d.ice){
                iceDisc(a,d.p,f.radius(),float(d.ice)/iceSteps,d.stored);
                if(d.iceStriker>=0 && d.stored.x*(d.iceStriker?-1.f:1.f)>0){
                    float curve=f.side[d.iceStriker].fx[CurveShot];
                    if(curve>0)chargeArc(a,d.p,f.radius()+23,curve/life[CurveShot]);
                }
                Point p=a.proj(d.p);
                float x=p.x-28,y=p.y+(d.p.y<M?48:-84);
                if(std::abs(d.stored.y)>std::abs(d.stored.x))x+=d.stored.x>0?-54:54;
                fill(box(x,y,56,30),base,9,.94f);
                int tenths=(d.ice+23)/24;
                txt(x,y,56,29,to_wstring(tenths/10)+L","+to_wstring(tenths%10)+L"s",16,iceBlue,800,center);
            }else{
                if(!reduced)shatter(a,a.proj(thaw[i].origin),t-thaw[i].start);
                if(d.preview)chargeArc(a,d.p,f.radius()+10,float(d.preview)/previewSteps);
                if(d.dash && !d.preview && !reduced){
                    V u=d.v.unit(),normal{-u.y,u.x};
                    for(int s:{-1,0,1}){
                        V p=d.p+normal*(s*11.f);
                        a.bar(p-u*13,p-u*(s?62.f:95.f),skills[Dash].color,4,.82f);
                    }
                }
                if(d.holder>=0){
                    Color c=skills[Magnet].color;
                    skillArrow(a,a.proj(d.p),a.proj(d.p+Match::magnetDir(d.holder,d.p.y)*108),c,4);
                    a.loop(d.p,f.radius()+7,c,3);
                }
                if(d.slow>=0)a.loop(d.p,f.radius()+6,iceBlue,3);
                a.puck(d.p,f.radius(),d.slow>=0?iceBlue:d.dash?skills[Dash].color:lime);
                if(!spectator() && f.source[me()]==i)a.loop(d.p,f.radius()+9,skills[Illusion].color,3);
            }
        }
    }
    void game(float clock){
        bool guest=lan.mode==Lan::Guest;
        auto c=cfg();
        Frame f=guest?guestFrame:match.view();
        int phase=guest?lan.snap.phase:match.phase;
        float timer=guest?lan.snap.timer:match.timer;
        int scorer=guest?lan.snap.scorer:match.scorer;
        float punch=reduced?0:std::max(hit,0.f)*std::sin(91*clock)*5;
        float intro=phase==Serve && !reduced?clamp((timer-.65f)*1.1f,0.f,1.f):0;
        a.camera(680+punch,384,1.06f-.1f*intro,.92f-.18f*intro,-intro*.09f,.000185f);
        // Khách LAN thấy ngay vị trí chuột. Chủ phòng vẫn tính va chạm và điểm.
        if(guest && !spectator() && moved && !f.side[1].blink && (phase==Live || phase==Serve)){
            V from=f.side[1].p,to=Match::bound(lan.target,1,f.edge(c.map()));
            float fraction=Match::firstTouch(f,from,to,0,f.side[1].ignoreMask()).time;
            f.side[1].p=from+(to-from)*fraction;
            if(int j=f.held(1);j>=0){
                f.side[1].p=Match::carrying(f.side[1].p,1,f.radius());
                f.puck[j].p=Match::socketPos(f,1);
            }
        }
        a.board(c.map(),f,clock,intro>0?0:scale);effects(f,clock);
        bool middle=overview && radar.y<85 && radar.x<785 && radar.x+radarW>575;
        for(int i:{0,1}){
            float x=i?890:120;Color col=color(i);
            fill(box(x,18,350,62),0x151f32,15);
            fill(box(i?x+342:x,26,8,46),col,4);
            if(i==1 && solo && match.adapt.enabled){
                int level=1+int(std::round(4*match.adapt.level()));
                txt(x+20,18,150,59,L"Thích nghi  "+to_wstring(level)+L"/5",16,lime,700);
                txt(x+170,18,160,59,player(i),22,col,800,right);
            }else txt(x+20,18,310,59,player(i)+(me()==i && !spectator()?L"   •   BẠN":L""),22,col,800,i?right:left);
            int value=c.mode==5?5-f.side[1-i].score:f.side[i].score;
            txt(middle?(i?784:480):(i?712:544),3,104,85,to_wstring(value),55,col,900,center);
        }
        if(!middle)txt(650,2,60,78,c.mode==5?L"♥":L":",29,white,800,center);
        btn(Pause,1265,23,61,49,L"Ⅱ",false,18);
        txt(91,692,350,40,wstring(arenas[c.map()])+L"   ·   Ván "+to_wstring(c.round%3+1)+L"/3",21,white,750);
        txt(91,732,404,40,wstring(rules[c.mode])+L"   /   "+to_wstring(c.limit())+(c.mode==5?L" mạng":L" bàn"),17,gray);
        if(c.tempo){
            float peak=0;
            for(int i=0;i<f.count;++i)peak=std::max(peak,f.puck[i].momentum);
            float ratio=std::min(1.f,peak/maxSpeed);
            txt(941,692,143,40,L"Động năng",17,lime,700,center);
            fill(box(955,730,115,4),0x273852,2);
            if(ratio>0)fill(box(955,730,115*ratio,4),lime,2);
        }
        txt(1088,692,175,40,L"Rally    ×"+to_wstring(f.rally),21,white,750,right);
        txt(925,731,338,40,L"Tiếp theo    "+wstring(arenas[c.next()]),17,gray,550,right);
        if(c.powers() && !spectator()){
            auto& p=f.side[me()];
            for(int j:{0,1}){
                int z=gear(me()).skill[j];float x=449+j*237;
                bool active=p.fx[z]>0,ok=p.charge>=cost[z];
                bool release=z==Magnet && f.held(me())>=0;
                bool preview=z==CurveShot && f.windingShot(me())>=0;
                if(z==CurveShot)ok=ok && phase==Live && !preview;
                else if(z>=Magnet && z<=Frost)ok=release || (ok && phase==Live && Match::targetDisc(f,me(),z)>=0);
                V pad;
                int target=z==Flash && phase==Live?Match::intercept(f,me(),c.map(),pad):-1;
                if(z==Flash)ok=ok && target>=0;
                fill(box(x,704,225,47),active?0x304729:0x1b283d,11);
                if(ok || active)border(box(x,704,225,47),lime,11,1.5f);
                fill(box(x+7,710,36,35),ok||active?lime:0xb7c9de,7);
                txt(x+7,709,36,35,j?L"E":L"Q",21,ink,900,center);
                const wchar_t* label=release?L"Phóng đĩa":names[z];
                if(target>=0 && !active)label=f.puck[target].v.x*(me()?-1.f:1.f)>=0?L"Flash · Công":L"Flash · Thủ";
                txt(x+53,704,124,45,label,18,white,700);
                wstring status=to_wstring(cost[z]);
                if(active)status=z==Flash || z==CurveShot || (z==Dash && p.fx[z]<=.25f)?L"»":to_wstring(int(std::ceil(p.fx[z])))+L"s";
                if(z==CurveShot && active){
                    int tenths=std::min(40,int(p.fx[z]*10+.0001f));
                    status=to_wstring(tenths/10)+L","+to_wstring(tenths%10);
                    fill(box(x+5,747,215*p.fx[z]/life[z],3),skills[z].color,1);
                }
                if(preview)status=L"»";
                if(z==Dash && active && f.windingShot(me())>=0)status=L"»";
                if(release){
                    int tenth=clamp(int(std::ceil(p.fx[z]*10)),1,10);
                    status=to_wstring(tenth/10)+L","+to_wstring(tenth%10);
                    fill(box(x+5,747,215*p.fx[z],3),skills[Magnet].color,1);
                }
                txt(x+177,704,39,45,status,17,active||ok?lime:gray,750,center);
            }
            const Rect meter=box(449,760,462,22);
            const int rage=clamp(int(std::lround(p.charge)),0,100);
            const wstring label=to_wstring(rage)+L"/100";
            fill(meter,0x273852,7);
            text(meter,label,15,white,800,center);
            if(rage>0){
                // Đổi màu chữ đúng tại mép phần nộ đã tích để đọc rõ cả khi thanh đầy một nửa.
                Rect filled=meter;
                filled.right=meter.left+(meter.right-meter.left)*rage/100.f;
                target->PushAxisAlignedClip(filled,D2D1_ANTIALIAS_MODE_ALIASED);
                fill(meter,lime,7);
                text(meter,label,15,ink,800,center);
                target->PopAxisAlignedClip();
            }
        }else txt(470,696,420,60,spectator()?L"ĐANG XEM":L"Rê chuột để đánh trả",20,gray,700,center);
        if(c.mode==2 && (f.event>=0 || f.until<=4)){
            fill(box(434,89,492,43),base,14,.96f);
            txt(434,89,492,43,(f.event<0?wstring(L"Sắp tới   "):wstring())+events[f.event<0?f.next:f.event]+L"   /   "+to_wstring(int(std::ceil(f.event<0?f.until:f.remain)))+L"s",19,lime,700,center);
        }
        if(phase==Serve || phase==Goal){
            fill(box(488,332,384,115),base,26,.91f);
            bool changed=c.round%3==0 && (f.side[0].score+f.side[1].score)>0;
            wstring ready=changed?L"Bàn mới   ·   "+wstring(arenas[c.map()]):L"CHUẨN BỊ";
            txt(488,338,384,38,phase==Serve?ready:player(std::max(0,scorer)),18,gray,750,center);
            txt(488,371,384,65,phase==Serve?to_wstring(int(std::ceil(timer*1.9f))):L"GHI BÀN!",39,lime,900,center);
        }
        if(phase==Replay){
            if(!spectator())btn(Skip,508,119,344,43,L"Phát lại    /    Space để bỏ qua",true,16);
            else txt(568,111,224,53,L"PHÁT LẠI",21,lime,850,center);
        }
        if(paused){
            buttons.clear();fill(box(0,0,1360,800),base,0,.68f);
            float x=439;
            if(overview && radar.y<607 && radar.y+radarH>215 && radar.x<921 && radar.x+radarW>439)
                x+=radar.x+radarW/2>680?-360:360;
            panel(box(x,215,482,392));
            txt(x+16,232,450,54,solo?L"Tạm dừng":L"Trận LAN vẫn tiếp diễn",30,white,750,center);
            txt(x+16,285,450,26,overview?L"Kéo minimap để đổi vị trí":L"Nhấn N để hiện minimap",17,gray,550,center);
            btn(Resume,x+35,327,413,61,L"Tiếp tục",true);
            btn(Mute,x+35,405,413,61,audio.muted?L"Bật âm thanh":L"Tắt âm thanh");
            btn(ExitGame,x+35,483,413,61,L"Rời trận");
            wstring note=overview?L"[N]  Ẩn minimap":L"[N]  Hiện minimap";
            if(!guest)note+=match.replay?L"      [R]  Tắt phát lại":L"      [R]  Bật phát lại";
            txt(x+16,550,450,44,note,16,lime,700,center);
        }
        if(overview)minimap(f,c.map());
    }
    void result(){
        Frame f=solo?match.f:lan.snap.f;
        auto c=cfg();int win=f.side[1].score>f.side[0].score;
        auto next=c;++next.round;
        txt(120,38,1120,75,spectator()?player(win)+L" thắng":win==me()?L"Chiến thắng!":L"Đối thủ thắng",49,win==me()?lime:white,900,center);
        txt(100,122,1160,38,wstring(arenas[c.map()])+L"   /   "+rules[c.mode]+L"   /   Chuỗi dài nhất   "+to_wstring(f.record),18,gray,600,center);
        for(int i:{0,1}){
            float x=i?693:134;auto& s=f.side[i];
            panel(box(x,192,533,318));
            txt(x+23,211,487,49,player(i),25,color(i),750,center);
            txt(x+30,251,470,96,to_wstring(s.score),67,white,900,center);
            txt(x+41,354,461,37,L"Tốc độ đỉnh    "+to_wstring(int(s.peak))+L" px/s",18,gray,600,center);
            txt(x+41,395,461,37,L"Cứu thua    "+to_wstring(s.saves)+L"     /     Đánh trả    "+to_wstring(s.hits),18,gray,600,center);
            txt(x+41,438,461,37,L"Dùng kỹ năng    "+to_wstring(s.used)+L" lần",18,gray,600,center);
        }
        txt(50,537,1260,58,L"Trận tiếp theo   ·   "+wstring(arenas[next.map()])+L"   /   Ván "+to_wstring(next.round%3+1)+L"/3",23,white,750,center);
        btn(ExitGame,222,639,345,72,L"Về menu");
        if(!spectator()){
            bool r=!solo && (me()?lan.ready:lan.snap.ok[0]);
            btn(Again,591,639,545,72,solo?L"Trận tiếp theo":r?L"Đang chờ đối thủ   /   Hủy":L"Đấu lại",!r,22);
        }
    }
    void draw()override{
        target->SetTransform(Art::Mat::Translation(width/2-680,height/2-400)*Art::Mat::Scale(scale,scale));
        a.set(target);buttons.clear();float clock=reduced?0:t;
        gradient(box(680-width/2,400-height/2,width,height),0x101b30,0x070b14);
        if(page!=Play){
            for(int j=0;j<17;++j)line({float(j*101),0},{float(j*101-258),800},0x334663,1,.16f);
            for(int j=0;j<12;++j)line({0,j*76.f},{1360,j*76.f},0x334663,1,.15f);
        }
        switch(page){
        case Home:home(clock);break;
        case Practice:case Create:configuration(clock);break;
        case Find:find();break;
        case Waiting:waiting(clock);break;
        case Play:game(clock);break;
        case Score:result();break;
        case Help:guide();break;
        case Options:options();break;
        case Locker:locker(clock);break;
        case Skills:skillPanel();break;
        }
        if(toast>0){
            fill(box(358,616,644,57),0x0a1020,14,.96f);
            txt(358,616,644,57,msg,18,lime,700,center);
        }
        if(showFps)txt(10,3,106,34,to_wstring(fps)+L" FPS",15,lime,700);
    }
    void key(int k){
        if(k==VK_ESCAPE){if(edit)edit=0;else action(Back);return;}
        if(edit){
            if(k==VK_RETURN)edit=0;
            if(k==VK_BACK && !field(edit).empty())field(edit).pop_back();
            return;
        }
        if(page==Skills){
            int j=previewSkill;
            if(k==VK_LEFT || k==VK_RIGHT || k==VK_UP || k==VK_DOWN){
                int count=j>=8?2:4;
                int row=j/4,col=j%4;
                if(k==VK_LEFT || k==VK_RIGHT)col=(col+count+(k==VK_LEFT?-1:1))%count;
                else{
                    int pos=col+(row==2);
                    row=(row+3+(k==VK_DOWN?1:-1))%3;
                    col=row==2?clamp(pos-1,0,1):pos;
                }
                previewSkill=row*4+col;focus=Card+previewSkill;previewStart=t;return;
            }
            if(k=='Q' || k=='E'){action(k=='Q'?PowerQ:PowerE);return;}
            if(k==VK_RETURN || k==VK_SPACE){
                action(focus==Back || focus==PowerQ || focus==PowerE?focus:Card+j);return;
            }
        }
        if(k=='M'){action(Mute);return;}
        if(k==VK_TAB && !buttons.empty()){
            int i=-1;
            for(int j=0;j<int(buttons.size());++j)if(buttons[j].op==focus){i=j;break;}
            focus=buttons[(i+1)%buttons.size()].op;return;
        }
        if(k==VK_RETURN && focus){action(focus);return;}
        if(page==Home){
            if(k==VK_RETURN || k=='1')action(Single);
            if(k=='2')action(Duel);
            if(k==VK_F1)action(How);
            if(k==VK_F2)action(Opt);
        }else if(page==Practice || page==Create){
            if(k==VK_RETURN)action(Go);
            if(k==VK_LEFT || k==VK_RIGHT)action(Arena,k==VK_RIGHT?1:-1);
        }else if(page==Play){
            if(k=='N')action(MapToggle);
            if(k=='R')action(ReplayToggle);
            if(k=='Q' || k=='E')cast(k=='E');
            if(k==VK_SPACE && !paused)action(Skip);
        }else if(page==Waiting && k==VK_RETURN)action(Ready);
        else if(page==Score && k==VK_RETURN)action(Again);
    }
    LRESULT handle(UINT m,WPARAM w,LPARAM l)override{
        switch(m){
        case WM_CHAR:
            if(edit && w>=32 && w<0xd800 && field(edit).size()<16){
                if(edit!=Ip || (w>='0' && w<='9') || w=='.')field(edit)+=wchar_t(w);
            }
            return 0;
        case WM_KEYDOWN:
            if(w==VK_SHIFT)shiftDown=true;
            if(!(l&(1LL<<30)))key(int(w));
            return 0;
        case WM_KEYUP:if(w==VK_SHIFT)shiftDown=false;break;
        case WM_MOUSEMOVE:
            focus=0;
            if(page==Skills){
                int n=hover();
                if(n>=Card && n<Card+skillCount && n-Card!=previewSkill){
                    previewSkill=n-Card;previewStart=t;
                }
                return 0;
            }
            if(dragMap){
                radar={clamp(mouse().x-grab.x,0.f,1360-radarW),clamp(mouse().y-grab.y,0.f,800-radarH)};
                preset=5;return 0;
            }
            if(page==Play && !paused && !spectator()){
                pointerAim=mouse();moved=true;
            }
            return 0;
        case WM_LBUTTONDOWN:
            if(page==Play && paused && overview && inside(mapArea(),mouse())){
                pressed=focus=0;grab={mouse().x-radar.x,mouse().y-radar.y};
                dragMap=true;SetCapture(hwnd);return 0;
            }
            pressed=hover();focus=0;edit=0;return 0;
        case WM_LBUTTONUP:{
            if(dragMap){endDrag();return 0;}
            int n=pressed;pressed=0;if(n && n==hover())action(n);return 0;
        }
        case WM_RBUTTONUP:{int n=hover();if((n>=Arena && n<=Burst) || n==Sfx || n==Cap || n==MapPos)action(n,-1);return 0;}
        case WM_CAPTURECHANGED:endDrag();break;
        case WM_KILLFOCUS:shiftDown=false;endDrag();pressed=0;if(page==Play && solo && !testing)paused=true;break;
        case WM_SETCURSOR:
            if(page==Play && paused && overview && (dragMap || inside(mapArea(),mouse()))){SetCursor(LoadCursorW(nullptr,IDC_SIZEALL));return TRUE;}
            if(page==Play && !paused && !spectator() && !hover() && LOWORD(l)==HTCLIENT){SetCursor(nullptr);return TRUE;}
            break;
        }
        return Window::handle(m,w,l);
    }
    int run(int mode,wstring args){
        testing=args.find(L"--loopback-test")!=wstring::npos;lan.loop=testing;
        match.setReplay(prefs.read(L"GoalReplay",0)!=0);
        overview=prefs.read(L"Radar",1)!=0;preset=clamp(prefs.read(L"RadarPreset"),0,5);
        radar=preset<5?places[preset]:Point{clamp(float(prefs.read(L"RadarX",587)),0.f,1360-radarW),clamp(float(prefs.read(L"RadarY",5)),0.f,800-radarH)};
        kit.skill[0]=prefs.read(L"Q");kit.skill[1]=prefs.read(L"E",1);
        kit.skin=prefs.read(L"Skin");kit.trail=prefs.read(L"Trail");kit.burst=prefs.read(L"Burst");
        if(!safe(kit) || kit.skill[0]==kit.skill[1])kit={};
        rate=clamp(prefs.read(L"Rate",3),0,5);showFps=prefs.read(L"FPS");reduced=prefs.read(L"Reduced");
        audio.muted=prefs.read(L"Mute") || args.find(L"--mute")!=wstring::npos;
        audio.volume=clamp(prefs.read(L"Volume",60),10,100);audio.music=prefs.read(L"Music",1);
        setup.first=clamp(prefs.read(L"First"),0,9);setup.goals=clamp(prefs.read(L"Goals",1),0,3);
        setup.bot=clamp(prefs.read(L"Bot"),0,5);setup.mode=clamp(prefs.read(L"Mode",1),0,5);
        setup.tempo=clamp(prefs.read(L"Tempo"),0,1);
        scaleBot=prefs.read(L"AdaptiveBot",0)!=0;
        singleRound=clamp(prefs.read(L"Round"),0,999999)%30;
        wchar_t n[17]{};GetPrivateProfileStringW(L"PuckRush",L"Nick",L"Player",n,17,prefs.path.c_str());nick=n;
        match.rng.seed(nonce());vsync=false;
        if(!open(L"PixelDeckPuckRush",L"Puck Rush",1330,831,910,585,mode))return 1;
        audio.update();
        HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
        auto last=Clock::now(),sample=last,next=last;int frames=0;
        while(running){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)running=false;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(!running)break;
            auto now=Clock::now();
            // Giữ nhịp LAN cả khi người chơi giới hạn FPS ở 60.
            auto wake=page==Play && !solo?std::min(next,last+std::chrono::microseconds(4167)):next;
            if(now<wake){
                LARGE_INTEGER wait{};
                wait.QuadPart=-std::max(1LL,std::chrono::duration_cast<std::chrono::nanoseconds>(wake-now).count()/100);
                if(timer && SetWaitableTimer(timer,&wait,0,nullptr,nullptr,FALSE))
                    MsgWaitForMultipleObjectsEx(1,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                else MsgWaitForMultipleObjectsEx(0,nullptr,1,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                continue;
            }
            float delta=std::min(.08f,std::chrono::duration<float>(now-last).count());
            last=now;update(delta);
            if(now<next)continue;
            if(!IsIconic(hwnd)){render();++frames;}
            double span=std::chrono::duration<double>(now-sample).count();
            if(span>.85){fps=int(frames/span+.5);sample=now;frames=0;}
            int hz=page==Play && (!solo || !paused)?rates[rate]:IsIconic(hwnd)?15:60;
            next=std::max(Clock::now(),next+std::chrono::nanoseconds(1000000000/hz));
        }
        if(timer)CloseHandle(timer);
        return 0;
    }
};
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int mode){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    int code=Rush().run(mode,args);
    CoUninitialize();return code;
}
