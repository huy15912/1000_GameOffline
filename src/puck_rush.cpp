#include "native.hpp"
#include "rush/lan.hpp"
#include "rush/skills.hpp"
#include "rush/sound.hpp"
#include "rush/passives.hpp"
#include "rush/bot_art.hpp"
#include "rush/changelog.hpp"
#include "rush/lab_mouse.hpp"
#include "rush/lab_puck.hpp"
namespace {
using namespace rush;
enum Screen{Home,Practice,Create,Find,Waiting,Play,Score,Locker,Help,Options,Skills,DraftRoom,Passives,Opponents,Changelog,Bindings};
enum Op{Back=1,Single,Duel,Custom,How,Opt,Mute,Go,NewRoom,Ready,Watch,Manual,RoomName,Pin,Nick,Ip,
    Arena,Rule,Tempo,GoalCount,Bot,Adapt,PowerQ,PowerE,Skin,Trail,Burst,Again,Skip,Pause,Resume,ExitGame,
    Sfx,Music,Motion,Fps,Cap,Full,MapToggle,MapPos,ReplayToggle,RoomPrev,RoomNext,Equip,Card=48,Pick=67,
    FairToggle=100,DraftToggle,ConfirmDraft,SwapDraft,LobbyMap,LobbyRule,LobbyTempo,DraftCard=120,ChoosePassive=140,PassiveCard=150,
    PrevArena=170,BotShuffle,LevelShuffle,Strength,ApplyBot,MouseMode,GuideLength,BotCard=180,OpenChanges=200,ChangeTab,OpenKeys=230,ResetKeys,GameTab,MediaTab,SaveOptions,BindKey=240};
constexpr float radarW=186,radarH=94;
constexpr Point places[]={{587,5},{12,94},{1162,94},{12,610},{1162,610}};
constexpr const wchar_t* locations[]={L"Giữa phía trên",L"Trên trái",L"Trên phải",L"Dưới trái",L"Dưới phải",L"Tùy chỉnh"};
struct Button{Rect rect;int op;};
struct Dust{V p,v;float life,size;Color color;};
// Mức 0 bỏ giới hạn vẽ trong trận. Giữ nguyên chỉ số các mức cũ trong cấu hình.
constexpr int rates[]={60,90,120,144,165,240,0};
constexpr int rateCount=int(std::size(rates));
struct Rush:Window{
    Art a;Sound audio;Lan lan;Match match;
    Frame guestFrame,visualFrame;
    Config setup;Gear kit{{0,1},0,0,0,Spammer};
    int passiveFrom=Home;
    bool fairPlay=true,banPick=false;
    int chosen=-1,seenTurn=-1,previousBot=-1,nextFirst=-1;
    ULONGLONG turnStart=0;
    int skillFrom=Home,slot=0,previewSkill=0;
    bool shiftDown=false;
    float previewStart=0;
    Preferences prefs{L"PuckRush"};
    enum Shortcut{SlotA,SlotB,Deflect,Radar,Playback,Guide,Network,FrameCap,SoundKey,ScreenKey,Less,More,KeyCount};
    static constexpr std::array<int,KeyCount> defaults={'Q','E',VK_SPACE,'N','R',VK_F7,VK_F8,VK_F6,'M',VK_F11,VK_OEM_MINUS,VK_OEM_PLUS};
    static constexpr const wchar_t* titles[]={L"Kỹ năng 1",L"Kỹ năng 2",L"Parry / Bỏ qua phát lại",L"Minimap",L"Bật / tắt phát lại",L"Mũi tên dự báo",
        L"Thông số mạng",L"Giới hạn FPS",L"Bật / tắt tiếng",L"Toàn màn hình",L"Giảm độ nhạy",L"Tăng độ nhạy"};
    int binding=-1,settingsTab=GameTab;
    bool netPanel=false;
    static int normalized(int k){return k==VK_ADD?VK_OEM_PLUS:k==VK_SUBTRACT?VK_OEM_MINUS:k;}
    static bool allowed(int k){
        return (k>='A' && k<='Z') || (k>='0' && k<='9') || (k>=VK_F1 && k<=VK_F12) ||
            k==VK_SPACE || k==VK_OEM_MINUS || k==VK_OEM_PLUS || (k>=VK_NUMPAD0 && k<=VK_NUMPAD9);
    }
    std::array<int,KeyCount> loadKeys()const{
        auto keys=defaults;
        for(int i=0;i<KeyCount;++i){
            keys[i]=prefs.read((L"Hotkey"+to_wstring(i)).c_str(),defaults[i]);
            if(!allowed(keys[i]) || std::find(keys.begin(),keys.begin()+i,keys[i])!=keys.begin()+i)return defaults;
        }
        return keys;
    }
    std::array<int,KeyCount> keys=loadKeys();
    wstring keyText(int i)const{
        int k=keys[i];
        if(k==VK_SPACE)return L"Space";
        if(k==VK_OEM_MINUS)return L"−";
        if(k==VK_OEM_PLUS)return L"+";
        if(k>=VK_F1)return L"F"+to_wstring(k-VK_F1+1);
        if(k>=VK_NUMPAD0)return L"N"+to_wstring(k-VK_NUMPAD0);
        return wstring(1,wchar_t(k));
    }
    wstring keyCap(int i)const{return keys[i]==VK_SPACE?L"Sp":keyText(i);}
    void saveKeys(){
        for(int i=0;i<KeyCount;++i)if(!prefs.save((L"Hotkey"+to_wstring(i)).c_str(),keys[i])){
            notice(L"Không lưu được phím tắt.");break;
        }
    }
    LabMouse padMouse;
    PuckGuide arrows;
    bool hidden=prefs.read(L"HiddenMouse",1)!=0,rawReady=false,inSystemMenu=false;
    bool unread=prefs.read(L"ChangelogSeen")<gameVersion;
    int chapter=0,wheelDelta=0;
    int gridFirst=0,gridWheel=0,grabRow=0;
    float grabGridY=0;
    bool gridDrag=false,gridTrack=false;
    bool gridOpen()const{return page==Skills || (page==DraftRoom && !lan.snap.draft.complete());}
    int columns()const{return page==Skills?4:6;}
    int visibleRows()const{return page==Skills?3:2;}
    int lastGridRow()const{return (skillCount+columns()-1)/columns()-visibleRows();}
    Rect gridArea()const{return page==Skills?box(62,154,565,432):box(325,223,689,311);}
    Rect gridBar()const{auto r=gridArea();return box(r.right+2,r.top,28,r.bottom-r.top);}
    void scrollGrid(int row){
        row=clamp(row,0,lastGridRow());
        if(row==gridFirst)return;
        gridFirst=row;focus=pressed=0;buttons.clear();
    }
    void reveal(int id){
        int row=id/columns();
        gridFirst=clamp(clamp(gridFirst,row-visibleRows()+1,row),0,lastGridRow());
    }
    void dragGrid(){
        auto r=gridArea();
        float step=(r.bottom-r.top)/(gridTrack?lastGridRow()+visibleRows():visibleRows());
        float dy=(mouse().y-grabGridY)*(gridTrack?1:-1);
        scrollGrid(grabRow+int(std::round(dy/step)));
    }
    void scrollBar(){
        auto r=gridBar();
        float step=(r.bottom-r.top)/(lastGridRow()+visibleRows());
        bool hot=inside(r,mouse()) || gridDrag;
        fill(box(r.left+10,r.top,8,r.bottom-r.top),0x24344b,4);
        fill(box(r.left+9,r.top+gridFirst*step,10,step*visibleRows()),hot?lime:cyan,5);
    }
    int page=Home,backTo=Home,focus=0,pressed=0,edit=0,offset=0,rate=3,fps=0,singleRound=0;
    int lastSerial=0,lastPhase=Serve;
    Point pointerAim{};
    bool moved=false,scaleBot=false;
    bool randomBot=false,randomLevel=false,dragLevel=false;
    int difficulty=3,matchLevel=3,botFrom=Home,lastPair=-1,previewBot=-1;
    float botSince=0,flare=-2;
    struct Selection{int bot,level;bool adapt,shuffle,roll;} pick{};
    void setLevel(int level){
        if(pick.roll)return;
        level=clamp(level,1,5);
        if(level==pick.level)return;
        if(level==5){flare=t;audio.play(Sound::Skill,.52f);}
        else audio.play(Sound::Click,.6f);
        pick.level=level;
    }
    void dragStrength(){setLevel(1+int(std::lround((mouse().x-124)/125.f)));}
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
    bool customF11()const override{return true;}
    bool hidePointer()const override{return padMouse.active;}
    bool clickable()const override{return hover()!=0;}
    int me()const{return !solo && lan.mode==Lan::Guest?1:0;}
    bool spectator()const{return !solo && lan.mode==Lan::Guest && lan.viewer;}
    CourtView court()const{return {me()==1 && !spectator()};}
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
    void togglePause(){
        endDrag();paused=!paused;
        if(paused)padMouse.release(hwnd,true);
    }
    void syncPointer(){
        bool need=hidden && page==Play && !paused && !spectator() && !inSystemMenu &&
                  hwnd && GetForegroundWindow()==hwnd && !IsIconic(hwnd);
        if(!need){
            if(padMouse.active)padMouse.release(hwnd,true);
        }
        else if(!padMouse.active && (!rawReady || !padMouse.capture(hwnd))){
            hidden=false;moved=false;
            notice(L"Không khóa được chuột. Đã chuyển sang hiện con trỏ.");
        }
        lan.relativeMouse=hidden;
        match.relativePad=(match.relativePad&2u)|unsigned(hidden);
    }
    // Khi Flash đang chặn đĩa, chỉ dịch điểm trở về theo tay. Không lấy vị trí
    // dịch chuyển tạm thời làm gốc rê và không cộng quãng đường Flash vào lực.
    void steerLocal(int remaining){
        auto& s=match.f.side[0];
        V origin=s.blink?match.aim[0]:s.p;
        V v=LabMotion::target(origin,padMouse.motion.take(remaining),padMouse.motion.percent);
        match.aim[0]=Match::padBound(match.f,v,0,match.f.edge(match.table().map()),match.phase==Serve);
    }
    void steerGuest(){
        bool serve=lan.snap.phase==Serve;
        const Frame& f=serve?lan.snap.f:guestFrame;
        const auto& s=f.side[1];
        if(serve && lastPhase!=Serve){lan.target=s.p;padMouse.clear();}
        V raw=court().direction(padMouse.motion.take(1));
        V next=LabMotion::target(lan.target,raw,padMouse.motion.percent);
        next=Match::padBound(f,next,1,f.edge(cfg().map()),serve);
        if(int j=f.held(1);j>=0)
            next=Match::carrying(next,1,f.radius(f.puck[j]),s.radiusAt(next.x));
        // Giữ đích ảo trong nửa sân. Khi Flash bay ra, không quét đường về qua đĩa.
        if(!serve && !s.blink){
            auto hit=Match::firstTouch(f,s.p,next,0,s.ignoreMask(),1);
            next=s.p+(next-s.p)*hit.time;
        }
        lan.target=next;moved=true;
    }
    void show(int n){
        if(gridDrag){gridDrag=false;if(hwnd && GetCapture()==hwnd)ReleaseCapture();}
        gridFirst=gridWheel=0;
        if(n!=Play)padMouse.release(hwnd,true);
        endDrag();
        if(dragLevel){dragLevel=false;if(GetCapture()==hwnd)ReleaseCapture();}
        // Chỉ mở bảng mạng khi người chơi yêu cầu trong phòng hoặc trận hiện tại.
        if(n==Play || (n==Waiting && page!=Skills && page!=Passives))netPanel=false;
        page=n;if(n==Skills)reveal(previewSkill);age=0;focus=pressed=edit=0;buttons.clear();paused=false;
        if(page!=Play && page!=Score)audio.change(0);
    }
    void leave(){
        lan.close();lan.note.clear();solo=true;watch=false;offset=0;nextFirst=-1;show(Home);
    }
    void clean(){
        for(int i:{0,1}){casts[i]={};parryHud[i]={};}
        for(auto& path:tracks)path.clear();
        hit=flash=bank=0;lastSerial=0;lastPhase=Serve;dust.clear();moved=false;
        lan.target={878,M};padMouse.clear();
        visualFrame=guestFrame=lan.snap.f;
        if(me() && !spectator())lan.target=guestFrame.side[1].p;
    }
    void enterDraft(){
        if(nextFirst<0)nextFirst=match.randN(2);
        lan.snap.startDraft(nextFirst);nextFirst^=1;
        seenTurn=chosen=-1;show(DraftRoom);
    }
    void startRound(){
        auto& s=lan.snap;
        bool drafted=s.stage==drafting;
        if(solo && drafted)previousBot=(1<<s.gear[1].skill[0])|(1<<s.gear[1].skill[1]);
        s.stage=1;s.ok[0]=s.ok[1]=0;
        match.begin(s.cfg,s.gear[0],s.gear[1],solo,scaleBot,drafted,matchLevel);
        clean();audio.change(s.cfg.map());show(Play);
    }
    bool myTurn()const{
        auto& d=lan.snap.draft;
        return !spectator() && !d.complete() && d.actor(d.turn)==me() && (!me() || lan.choice<0);
    }
    void updateDraft(){
        auto& s=lan.snap;auto& d=s.draft;
        auto now=GetTickCount64();
        if(seenTurn!=d.turn){
            seenTurn=d.turn;turnStart=now;chosen=-1;pressed=focus=0;
            if(d.complete()){
                if(gridDrag){gridDrag=false;if(hwnd && GetCapture()==hwnd)ReleaseCapture();}
                if(solo)s.ok[1]=1;
                if(!me())s.gear[0].passive=kit.passive;
            }
            if(d.turn)audio.play(Sound::Click);
        }
        if(lan.mode==Lan::Guest)return;
        int elapsed=int(std::min<ULONGLONG>(Draft::limit,now-turnStart));
        d.ms=uint16_t(Draft::limit-elapsed);
        if(d.complete()){
            if(!d.ms || (s.ok[0] && s.ok[1]))startRound();
            return;
        }
        int who=d.actor(d.turn);
        bool bot=solo && who==1;
        if(!d.ms || (bot && elapsed>=850))
            s.select(who,d.turn,d.choose(match.rng,bot?s.cfg.bot:-1,previousBot));
    }
    void draftAction(int op){
        auto& s=lan.snap;auto& d=s.draft;
        if(spectator() || seenTurn!=d.turn)return;
        if(d.complete()){
            if(op>=PassiveCard && op<PassiveCard+int(passiveCount)){
                if(me()){lan.passiveChoice=op-PassiveCard;lan.ready=false;}
                else{s.gear[0].passive=op-PassiveCard;s.ok[0]=0;}
            }else if(op==SwapDraft){
                if(me()){lan.swap=!lan.swap;lan.ready=false;}
                else{std::swap(s.gear[0].skill[0],s.gear[0].skill[1]);s.ok[0]=0;}
            }else if(op==ConfirmDraft){
                if(me())lan.ready=!lan.ready;else s.ok[0]^=1;
            }
        }else if(myTurn() && (!me() || lan.choice<0)){
            int id=op-DraftCard;
            if(id>=0 && id<skillCount && d.find(id)<0)chosen=id;
            if(op==ConfirmDraft && chosen>=0 && d.find(chosen)<0){
                if(me()){lan.submitChoice(chosen);lan.ready=false;}
                else s.select(0,d.turn,chosen);
            }
        }
    }
    void local(){
        solo=true;setup.round=singleRound;
        auto& s=lan.snap;s={};s.cfg=setup;s.gear[0]=kit;
        int b=s.cfg.bot=randomBot?match.randN(botCount):setup.bot;
        matchLevel=randomLevel?1+match.randN(5):difficulty;
        int variant=match.randN(4);
        if(lastPair==4*b+variant)variant=(variant+1+match.randN(3))%4;
        lastPair=4*b+variant;
        Gear bot=botGear(b,variant);
        if(!banPick && setup.powers() && variant==3){
            constexpr int specials[]={Gamble,ResetSpeed,AllIn,Gravity,Mine,Expansion,Silence,Donate};
            bot.skill[1]=specials[b];
        }
        constexpr int finish[]={Berserker,Momentum,QuickDraw},control[]={Oracle,Capacitor,Spammer};
        bot.passive=b==reaper?finish[match.randN(3)]:b==maestro?control[match.randN(3)]:match.randN(passiveCount);
        if(cost[bot.skill[0]]+cost[bot.skill[1]]>=100 && !banPick)bot.passive=Spammer;
        s.gear[1]=bot;
        label(s.names[0],nick);label(s.names[1],bots[b]);s.occupied=1;
        s.banPick=banPick && setup.powers();
        if(s.banPick)enterDraft();else startRound();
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
        if(page==Bindings && op>=BindKey && op<BindKey+int(KeyCount)){
            binding=op-BindKey;focus=op;toast=0;return;
        }
        if(op==OpenKeys || op==GameTab || op==MediaTab){
            binding=-1;toast=0;
            if(op!=OpenKeys)settingsTab=op;
            show(op==OpenKeys?Bindings:Options);focus=op;return;
        }
        if(op==SaveOptions){binding=-1;toast=0;save();show(backTo);return;}
        if(op==ResetKeys){keys=defaults;binding=-1;notice(L"Đã khôi phục 12 phím mặc định.");saveKeys();return;}
        if(op==Nick || op==Pin || op==RoomName || op==Ip){edit=op;return;}
        edit=0;
        if(page==DraftRoom && op!=Back && op!=Mute){draftAction(op);return;}
        if(page==Changelog && op>=ChangeTab && op<ChangeTab+changeCount){
            chapter=op-ChangeTab;return;
        }
        if(page==Opponents && op>=BotCard && op<BotCard+botCount){
            pick.bot=op-BotCard;pick.shuffle=false;return;
        }
        if(op==ChoosePassive){
            if(page==Waiting){
                if(spectator() || !lan.snap.cfg.powers() || lan.snap.banPick)return;
                if(me())lan.ready=false;else lan.snap.ok[0]=0;
            }
            passiveFrom=page;show(Passives);focus=PassiveCard+kit.passive;return;
        }
        if(page==Passives && op>=PassiveCard && op<PassiveCard+int(passiveCount)){
            kit.passive=op-PassiveCard;prefs.save(L"Passive",kit.passive);
            if(passiveFrom==Waiting){
                lan.kit=kit;lan.ready=false;
                if(!me()){lan.snap.gear[0]=kit;lan.snap.ok[0]=0;}
            }
            show(passiveFrom);return;
        }
        if(page==Skills && (op==Equip || (op>=Card && op<Card+skillCount))){
            int id=op==Equip?previewSkill:op-Card;
            if(kit.skill[1-slot]==id)std::swap(kit.skill[0],kit.skill[1]);
            else kit.skill[slot]=id;
            prefs.save(L"Q",kit.skill[0]);prefs.save(L"E",kit.skill[1]);
            if(skillFrom==Waiting){
                lan.kit=kit;lan.ready=false;
                if(!me()){lan.snap.gear[0]=kit;lan.snap.ok[0]=0;}
            }
            show(skillFrom);return;
        }
        if(op>=Pick && op<Pick+32){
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
        case OpenChanges:
            chapter=wheelDelta=0;
            show(Changelog);
            if(unread && prefs.save(L"ChangelogSeen",gameVersion))unread=false;
            break;
        case Duel:
            if(!lan.browse()){notice(L"Không thể mở LAN");break;}
            solo=false;show(Find);break;
        case Custom:case How:case Opt:
            if(op==Opt)settingsTab=GameTab;
            backTo=page;show(op==Custom?Locker:op==How?Help:Options);break;
        case Back:
            if(page==Bindings){binding=-1;toast=0;show(Options);focus=OpenKeys;break;}
            if(page==Changelog){show(Home);break;}
            if(page==Opponents){show(botFrom);break;}
            if(page==Skills){show(skillFrom);break;}
            if(page==Passives){show(passiveFrom);break;}
            if(page==Home){PostMessageW(hwnd,WM_CLOSE,0,0);break;}
            if(page==Help||page==Locker||page==Options){if(nick.empty())nick=L"Player";save();show(backTo);}
            else if(page==Play){togglePause();}
            else if(page==Create){setup.round=singleRound;show(Find);}
            else leave();
            break;
        case Mute:audio.muted=!audio.muted;audio.update();prefs.save(L"Mute",audio.muted);break;
        case NewRoom:setup.round=0;show(Create);break;
        case Go:
            if(nick.empty())nick=L"Player";
            save();
            if(page==Create){
                Config c=setup;c.round=0;c.bot=0;
                if(lan.host(c,kit,nick,title.empty()?L"Puck Club":title,pin,fairPlay,banPick)){solo=false;show(Waiting);}
                else{notice(lan.note.empty()?L"Không mở được phòng LAN":lan.note);lan.browse();}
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
        case PrevArena:d=-1;[[fallthrough]];
        case Arena:
            setup.first=setup.map();rotate(setup.first,10,d);
            if(page==Practice)singleRound=setup.round=0;
            break;
        case Rule:rotate(setup.mode,6,d);break;
        case Tempo:rotate(setup.tempo,2,d);prefs.save(L"Tempo",setup.tempo);break;
        case GoalCount:rotate(setup.goals,4,d);break;
        case Bot:
            botFrom=page;pick={setup.bot,difficulty,scaleBot,randomBot,randomLevel};
            show(Opponents);botSince=t;previewBot=-1;flare=-2;
            focus=pick.shuffle?BotShuffle:BotCard+pick.bot;break;
        case BotShuffle:pick.shuffle=!pick.shuffle;break;
        case LevelShuffle:pick.roll=!pick.roll;break;
        case Adapt:pick.adapt=!pick.adapt;break;
        case ApplyBot:
            setup.bot=pick.bot;difficulty=pick.level;scaleBot=pick.adapt;
            randomBot=pick.shuffle;randomLevel=pick.roll;
            prefs.save(L"AdaptiveBot",scaleBot);prefs.save(L"Bot",setup.bot);
            prefs.save(L"BotLevel",difficulty);prefs.save(L"RandomBot",randomBot);
            prefs.save(L"RandomLevel",randomLevel);show(botFrom);break;
        case FairToggle:fairPlay=!fairPlay;prefs.save(L"FairPlay",fairPlay);break;
        case DraftToggle:
            if(setup.powers()){banPick=!banPick;prefs.save(L"BanPick",banPick);}
            break;
        case LobbyMap:case LobbyRule:case LobbyTempo:{
            auto& s=lan.snap;
            if(lan.mode!=Lan::Host || s.stage)break;
            if(op==LobbyMap)rotate(s.cfg.first,10,d);
            if(op==LobbyTempo)rotate(s.cfg.tempo,2,d);
            if(op==LobbyRule)rotate(s.cfg.mode,6,d);
            s.banPick=banPick && s.cfg.powers();
            ++s.revision;s.ok[0]=s.ok[1]=0;break;
        }
        case PowerQ:case PowerE:
            if(page==Waiting){
                if(spectator() || lan.snap.banPick || !lan.snap.cfg.powers())break;
                if(me())lan.ready=false;else lan.snap.ok[0]=0;
            }
            if(page!=Skills)skillFrom=page;
            slot=op==PowerE;previewSkill=kit.skill[slot];
            previewStart=t;show(Skills);focus=Card+previewSkill;break;
        case Skin:rotate(kit.skin,12,d);break;
        case Trail:rotate(kit.trail,6,d);break;
        case Burst:rotate(kit.burst,6,d);break;
        case Skip:if(spectator())break;
            if(!solo && lan.mode==Lan::Guest)++lan.key[2];else match.skip();break;
        case Pause:case Resume:togglePause();break;
        case MouseMode:
            hidden=!hidden;prefs.save(L"HiddenMouse",hidden);break;
        case GuideLength:
            arrows.fixedTicks=(arrows.fixedTicks+12+3*d)%12;
            prefs.save(L"GuideTicks",arrows.fixedTicks);
            if(page==Play)notice(L"Mũi tên   ·   "+guideLabel());
            break;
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
        case Cap:rotate(rate,rateCount,d);break;
        case Full:toggleFullscreen();break;
        }
    }
    void parryInput(){
        if(page!=Play || paused || spectator() || lan.stalled() || gear(me()).passive!=Parry || !cfg().powers())return;
        if(me()){
            if(lan.snap.phase==Live && !guestFrame.side[1].parry)++lan.key[3];
        }else match.tryParry(0);
    }
    void cast(int k){
        if(page!=Play||paused||spectator()||lan.stalled())return;
        if(!cfg().powers()){notice(L"Luật này tắt kỹ năng");return;}
        if(!hidden && moved){
            if(me())lan.target=a.unproj(pointerAim);
            else match.aim[0]=a.unproj(pointerAim);
        }
        if(hidden && !me() && gear(0).skill[k]==Flash && !match.f.side[0].blink)
            match.aim[0]=match.f.side[0].p;
        if(!solo && lan.mode==Lan::Guest)++lan.key[k];
        else if(!match.cast(me(),k) && (match.phase==Live || (match.phase==Serve && gear(me()).skill[k]==Magnet)))
            missedSkill(k,match.f.side[me()]);
    }
    void missedSkill(int k,const Player& p){
        int id=gear(me()).skill[k];
        if(p.silent)notice(L"Silence đang khóa kỹ năng");
        else if(id==Donate && p.drainRounds)notice(L"Donate vẫn còn hiệu lực");
        else if(id==Donate && p.donations>=2)notice(L"Đã dùng Donate 2 lần trong trận");
        else if(id==Mine && p.mineCount()>=3)notice(L"Đã đặt đủ 3 quả mìn");
        else if((id==ResetSpeed || id==Silence) && p.fx[id]>0)notice(L"Kỹ năng đang hồi");
        else if(p.fx[id]>0)notice(L"Kỹ năng đang dùng");
        else if(id==Frost && p.frostCooldown>0)notice(L"Frost đang hồi");
        else if(id==Frost && p.charge==cost[Frost])notice(L"Đánh trả thêm để còn nộ duy trì Frost sau khi bật.");
        else if(p.charge<cost[id])notice(wstring(names[id])+L" cần "+to_wstring(cost[id])+L" nộ");
        else if(id==CurveShot)notice(L"Chờ cú Curve Shot hiện tại phóng đi");
        else if(id==Illusion)notice(L"Đánh đĩa về phía đối thủ trước khi phân thân");
        else if(id==Flash)notice(L"Flash cần đĩa đang bay ở sân nhà và đủ chỗ đặt vợt");
        else notice(L"Chưa thể dùng kỹ năng lúc này");
    }
    void net(){
        lan.poll(match);
        auto& s=lan.snap;
        bool changing=(page==Skills && skillFrom==Waiting) || (page==Passives && passiveFrom==Waiting);
        if(lan.mode==Lan::Browse && (page==Waiting||page==Play||page==Score||page==DraftRoom||changing)){
            notice(lan.note);show(Find);
        }
        if(lan.mode==Lan::Host){
            if(!s.stage && (page==Play||page==Score||page==DraftRoom))show(Waiting);
            if((s.stage==0 || s.stage==2) && s.occupied && s.ok[0] && s.ok[1]){
                if(s.stage==2)s.cfg=tableAt(s.cfg,match.f,Serve);
                if(s.banPick)enterDraft();else startRound();
            }
        }else if(lan.mode==Lan::Guest){
            if(lan.failedSlot>=0){
                missedSkill(lan.failedSlot,s.f.side[1]);lan.failedSlot=-1;
            }
            int next=s.stage==1?Play:s.stage==2?Score:s.stage==drafting?DraftRoom:Waiting;
            if(changing && next==Waiting && s.cfg.powers() && !s.banPick)return;
            if(page!=next || lastRound!=unsigned(s.cfg.round)){
                clean();lastRound=s.cfg.round;show(next);
                if(next==DraftRoom)seenTurn=chosen=-1;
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
                // Giới hạn cả độ dài và số mẫu để vệt ở 60 FPS không dài hơn lúc 240 FPS.
                while(tail.size()>1 && (tail.size()>9 || (tail.front()-p).len()>disc->travel().len()*(8*dt)+3))
                    tail.pop_front();
            }
        }
        if(phase==Replay || lastSerial==f.serial)return;
        playEffect(f);
    }
    void playEffect(const Frame& f){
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
        if(page==DraftRoom)updateDraft();
        syncPointer();
        if(page==Play && !solo)lan.sampleTicks(match);
        if(page==Play && !solo && lan.stalled()){
            // Giữ trận, tiếp tục gửi xác nhận hai chiều và bỏ phần rê khi mất tín hiệu.
            bank=0;padMouse.clear();
            if(me())lan.transmit(match);
        }else if(page==Play && !(paused && solo)){
            if(!hidden && !paused && moved && !spectator()){
                auto v=a.unproj(pointerAim);
                if(me())lan.target=v;else match.aim[0]=v;
            }
            if(solo || lan.mode==Lan::Host){
                bank+=delta;
                int remaining=int(bank/dt);
                while(remaining>0){
                    bank-=dt;
                    if(hidden){
                        if(match.phase==Serve || match.phase==Live)steerLocal(remaining);
                        else padMouse.clear();
                    }
                    match.step(remaining);
                    --remaining;
                }
                animate(match.f,match.phase);
                if(match.phase==Over)done();
            }else{
                if(hidden && !spectator()){
                    if(lan.snap.phase==Live || lan.snap.phase==Serve)steerGuest();
                    else padMouse.clear();
                }
                lan.transmit(match);
                guestFrame=lan.playingFrame();
                // Chỉ làm mượt bản sao để tránh dùng đĩa trễ khi chặn đường vợt.
                visualFrame=guestFrame;lan.smoothView(visualFrame);
                if(lan.snap.phase==Live)for(auto& fx:lan.effects){
                    if(fx.serial==guestFrame.serial || fx.serial==lastSerial)continue;
                    Frame cue{};cue.serial=fx.serial;cue.noise=fx.noise;cue.force=fx.force;cue.impact=fx.impact;
                    playEffect(cue);
                }
                animate(visualFrame,lan.snap.phase);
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
        bool on=id && (inside(r,mouse()) || focus==id);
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
        auto news=box(594,42,231,51);
        fill(news,unread?0x25362c:0x19243a,12);
        border(news,unread?0x799743:0x344360,12,1.3f);
        bool over=zone(OpenChanges,news);
        if(unread)a.glow({623,68},34,lime,reduced?.32f:.29f+.1f*std::sin(clock*3));
        Color paper=unread||over?lime:white;
        border(box(614,57,18,21),paper,3,1.8f);
        for(int j=0;j<3;++j)fill(box(618,62+4*j,j==2?6:10,1.8f),paper,.9f);
        txt(651,42,108,51,L"Changelog",17,over?lime:white,750);
        if(unread)fill(box(761,55,51,25),lime,7);
        txt(761,55,51,25,unread?L"MỚI":L"F3",14,unread?base:gray,800,center);
        btn(How,840,42,151,51,L"Cách chơi",false,17,0xe897);
        btn(Opt,1006,42,145,51,L"Cài đặt",false,17,0xe713);
        btn(Mute,1166,42,126,51,audio.muted?L"Tắt":L"Bật",false,17,audio.muted?0xe74f:0xe767);
        speedText(81,121,480,151,L"PUCK",122,white);
        speedText(76,215,497,156,L"RUSH",125,lime);
        txt(77,379,492,39,L"10 sân đấu     /     6 luật chơi     /     10 kỹ năng",18,gray);
        btn(Single,74,459,426,78,L"Single     ·     Đấu với máy",true,23,0xe7fc);
        btn(Duel,74,552,426,78,L"Duel       ·     Phòng LAN",false,23,0xe968);
        btn(Custom,74,648,426,62,L"Vợt & kỹ năng",false,20,0xe790);
        txt(760,689,515,35,(n<9?L"0":L"")+to_wstring(n+1)+L"    /    "+arenas[n],23,accent[n],800,right);
        txt(754,727,521,32,details[n],17,gray,550,right);
    }
    void changelog(){
        top(L"Nhật ký cập nhật",L"Puck Rush  "+versionText(gameVersion)+L"     /     Chọn một mục hoặc dùng phím ↑ ↓ để chuyển trang.");
        const auto& entry=changes[chapter];
        panel(box(62,148,340,601));
        txt(88,160,285,46,L"MỤC LỤC",15,gray,800);
        // Giữ hàng đủ lớn để nhấp, cuộn mục lục theo trang nếu thêm bản mới.
        constexpr int visible=std::min(changeCount,10);
        constexpr float stride=520.f/visible,h=stride-7;
        int first=clamp(chapter-visible+2,0,changeCount-visible);
        for(int i=first;i<first+visible;++i){
            float y=209+stride*(i-first);
            auto r=box(77,y,310,h);
            bool selected=i==chapter;
            if(selected){
                fill(r,0x293b38,10);
                fill(box(77,y+9,4,h-18),lime,2);
            }
            bool on=zone(ChangeTab+i,r);
            txt(95,y,42,h,to_wstring(i+1),16,selected?lime:gray,700);
            txt(132,y,215,h,changes[i].tab,18,selected?lime:white,selected?780:600);
            if(selected || on)txt(350,y-2,24,h,L"›",26,lime,700,center);
        }
        panel(box(426,148,872,601));
        const Color tint=chapter==0?lime:cyan;
        wstring edition=entry.version<=20101?L"PIXELDECK  ":entry.version==gameVersion?L"PUCK RUSH  ":L"ĐẾN BẢN PUCK RUSH  ";
        txt(461,162,580,34,edition+versionText(entry.version),15,tint,800);
        txt(460,193,736,50,entry.title,30,white,800);
        if(entry.botIcon>=0)helmet(a,entry.botIcon,{1228,204},.79f);
        else emblem(1209,190,1.05f);
        for(int j=0;j<4;++j){
            auto& row=entry.items[j];
            float y=256+j*120;
            line({460,y},{1263,y},0x2a3b52,1);
            txt(461,y+9,800,34,row.title,20,white,750);
            txt(461,y+43,800,28,row.first,18,0xc2d1e4,500);
            txt(461,y+70,800,28,row.second,18,0xc2d1e4,500);
        }
    }
    void preview(Config c,float clock,int x=353,int y=346){
        a.camera(float(x),float(y),.455f,.79f,-.12f,.00027f);
        Frame scene;scene.time=clock;a.board(c.map(),scene,clock);
        a.striker({144,212},hue[kit.skin],kit.skin,85);
        a.striker({859,315},hot,1,76);
        a.puck({500+170*std::sin(2*clock),255+90*std::sin(clock*3)},20,lime);
    }
    wstring botSummary()const{
        return wstring(randomBot?L"Ngẫu nhiên":bots[setup.bot])+L"  ·  "+(randomLevel?L"?":to_wstring(difficulty))+L"/5";
    }
    bool zone(int op,Rect r){
        if(!op)return false;
        buttons.push_back({r,op});
        bool over=focus==op || inside(r,mouse());
        if(over){
            fill(r,white,10,pressed==op?.12f:.055f);
            border(r,focus==op?lime:0x5f7897,10,1.3f);
        }
        return over;
    }
    void practice(float clock){
        auto c=setup;int map=c.map();
        top(L"Đấu với máy",L"Chọn sân, đối thủ và luật cho trận đấu.");
        panel(box(62,144,588,424));
        txt(90,161,405,43,arenas[map],29,white,850);
        txt(91,207,438,29,details[map],17,gray);
        txt(500,169,119,30,to_wstring(map+1)+L"  /  10",16,accent[map],800,right);
        a.camera(356,350,.413f,.75f,-.096f,.00024f);
        Frame sample;sample.time=clock;a.board(map,sample,clock);
        a.striker({144,212},hue[kit.skin],kit.skin,85);
        a.striker({859,315},randomBot?hot:portraits[c.bot].color,1,76);
        a.puck({500+170*std::sin(2*clock),255+90*std::sin(clock*3)},20,lime);
        btn(PrevArena,86,497,52,48,L"‹",false,29);
        btn(Arena,574,497,52,48,L"›",false,29);
        txt(146,497,420,48,L"Ván "+to_wstring(c.round%3+1)+L"/3    ·    Tiếp theo   "+arenas[c.next()],17,gray,650,center);
        panel(box(62,586,588,152));
        txt(89,601,240,41,L"Trang bị",21,white,800);
        zone(Custom,box(412,595,216,48));
        txt(420,595,190,48,L"Vợt & kỹ năng   ›",17,lime,700,right);
        if(c.powers() && !banPick){
            for(int j=0;j<3;++j){
                float x=84+j*182;
                auto r=box(x,654,174,60);
                fill(r,0x1b2940,10);
                bool passive=j==2;
                int z=passive?kit.passive:kit.skill[j];
                Color tint=passive?passives[z].tint:skills[z].color;
                if(passive)icon(box(x+7,664,36,40),wchar_t(passives[z].glyph),21,tint);
                else{
                    fill(box(x+11,669,30,30),tint,7);
                    txt(x+11,668,30,31,keyCap(j),keyCap(j).size()>2?12:16,ink,900,center);
                }
                txt(x+49,654,122,60,passive?passives[z].name:names[z],17,white,700);
                zone(passive?ChoosePassive:j?PowerE:PowerQ,r);
            }
        }else{
            txt(90,652,536,56,c.powers()?L"Mỗi bên cấm 2, chọn 2 rồi chốt nội tại.":L"Luật này tắt kỹ năng và nội tại.",18,gray);
        }
        Color col=randomBot?cyan:portraits[c.bot].color;
        auto opp=box(678,144,618,116);
        fill(opp,tone(0x101a2c,col,.065f),19);border(opp,tone(0x243552,col,.34f),19);
        if(randomBot)txt(696,157,88,85,L"?",43,col,900,center);
        else helmet(a,c.bot,{740,204},1.06f);
        txt(805,158,396,44,randomBot?L"Đối thủ ngẫu nhiên":bots[c.bot],26,white,850);
        wstring lv=randomLevel?L"Cấp ngẫu nhiên":wstring(ranks[difficulty-1])+L"   "+to_wstring(difficulty)+L"/5";
        txt(806,202,418,38,lv+(scaleBot?L"    ·    Thích nghi":L"    ·    Cố định"),17,col,700);
        txt(1150,159,119,84,L"Đổi   ›",18,lime,750,right);
        zone(Bot,opp);
        panel(box(678,278,618,368));
        auto row=[&](int id,int y,const wstring& label,const wstring& value){
            if(y!=290)line({704.f,float(y-4)},{1270.f,float(y-4)},0x273850,1);
            zone(id,box(691,y,592,60));
            txt(706,y,210,59,label,18,gray,600);
            txt(914,y,321,59,value,20,id?white:gray,750,right);
            if(id)txt(1245,y,28,58,L"›",23,gray,600,center);
        };
        row(Nick,290,L"Tên của bạn",nick+(edit==Nick && int(t*2)%2==0?L"│":L""));
        if(edit==Nick)border(box(691,290,592,60),lime,10,1.6f);
        row(Rule,358,L"Luật chơi",rules[c.mode]);
        txt(706,405,536,29,ruleInfo[c.mode],16,gray,500);
        row(c.mode>=4?0:GoalCount,443,L"Mục tiêu",to_wstring(c.limit())+(c.mode==5?L" mạng":L" bàn"));
        row(Tempo,511,L"Nhịp độ",tempos[c.tempo]);
        row(c.powers()?DraftToggle:0,579,L"Kỹ năng",!c.powers()?L"Tắt theo luật":banPick?L"Cấm / Chọn":L"Tự chọn");
        btn(Go,678,666,618,72,banPick && c.powers()?L"Bắt đầu cấm / chọn":L"Bắt đầu trận đấu",true,22,0xe768);
    }
    void opponents(float clock){
        top(L"Chọn đối thủ",L"Chọn lối chơi của bot. Bạn có thể chỉnh độ khó riêng cho từng trận.");
        int shown=pick.shuffle?-1:pick.bot;
        for(int j=0;j<botCount;++j){
            float x=62+158*(j%4),y=144+128*(j/4);
            auto r=box(x,y,146,116);
            auto tint=portraits[j].color;
            bool active=!pick.shuffle && j==pick.bot;
            fill(r,tone(0x101a2c,tint,active?.18f:.045f),13);
            bool over=zone(BotCard+j,r);
            if(over)shown=j;
            border(r,active?lime:over?tint:0x2a3c58,13,active?2.6f:1);
            if(active)icon(box(x+114,y+4,27,27),0xe73e,16,lime);
            helmet(a,j,{x+73,y+46},.94f);
            txt(x+3,y+78,140,31,bots[j],18,active?lime:white,750,center);
        }
        auto toggle=[&](int op,float x,float y,float w,const wstring& name,bool on){
            Rect r=box(x,y,w,54);
            fill(r,on?0x223551:0x162238,11);
            zone(op,r);
            txt(x+16,y,w-89,54,name,17,white,700);
            fill(box(x+w-63,y+14,48,26),on?lime:0x4a607c,13);
            a.dot({x+w-(on?28:50),y+27},9,on?ink:white);
        };
        toggle(BotShuffle,62,403,620,L"Đối thủ ngẫu nhiên mỗi trận",pick.shuffle);
        panel(box(62,473,620,265));
        txt(87,488,265,36,pick.adapt?L"Độ khó khởi đầu":L"Độ khó",20,white,800);
        int lv=pick.level;
        Color tint=pick.roll?gray:heat[lv-1];
        txt(360,486,297,40,pick.roll?L"Ngẫu nhiên   ?/5":wstring(ranks[lv-1])+L"   "+to_wstring(lv)+L"/5",21,tint,850,right);
        if(!pick.roll){
            zone(Strength,box(88,531,572,68));
            fill(box(124,562,500,8),0x34445b,4);
            float length=(lv-1)*125;
            if(length>0)fill(box(124,562,length,8),tint,4);
            heatTrail(a,124,566,length,lv,clock,t-flare,reduced);
            for(int j=1;j<=5;++j){
                Point p{124.f+125*(j-1),566};
                if(j==lv)a.glow(p,37,tint,.7f);
                a.dot(p,j==lv?21:16,j<=lv?tint:0x304560);
                if(j==lv)a.ring(p,25,tint,2);
                txt(p.x-19,544,38,43,to_wstring(j),j==lv?20:16,j<=lv?ink:white,850,center);
            }
        }else txt(87,530,570,62,L"Mỗi trận bốc một cấp từ 1 đến 5.",18,gray,600,center);
        toggle(LevelShuffle,84,609,280,L"Độ khó ngẫu nhiên",pick.roll);
        toggle(Adapt,378,609,282,L"Thích nghi",pick.adapt);
        txt(89,673,565,46,pick.adapt?L"Bot đổi độ khó theo cách bạn đỡ đĩa và ghi bàn.":L"Độ khó giữ nguyên đến hết trận.",16,gray);
        panel(box(708,144,588,594));
        int b=shown<0?int(clock/4)%botCount:shown;
        if(previewBot!=b){botSince=t;previewBot=b;}
        auto& info=portraits[b];
        float anim=reduced?0:shown<0?std::fmod(clock,4.f):clock-botSince;
        Color c=info.color;
        txt(738,164,338,46,bots[b],31,white,850);
        txt(1012,168,254,41,info.role,18,c,750,right);
        txt(739,213,526,36,shown<0?L"Xem thử một trong 8 lối chơi.":plays[b],18,gray);
        auto boxDemo=box(724,266,556,198);
        fill(boxDemo,0x090f1e,13);
        target->PushAxisAlignedClip(boxDemo,D2D1_ANTIALIAS_MODE_ALIASED);
        tacticDemo(a,b,{1002,365},anim,reduced);
        target->PopAxisAlignedClip();
        const wchar_t* labels[]={L"Tấn công",L"Phòng thủ",L"Phản xạ",L"Combo"};
        for(int j=0;j<4;++j){
            float x=738+274*(j%2),y=481+39*(j/2);
            txt(x,y,108,35,labels[j],16,gray);
            for(int k=0;k<5;++k)fill(box(x+110+27*k,y+14,22,7),k<info.stats[j]?c:0x2c405d,3);
        }
        line({738,570},{1266,570},0x2a3953);
        auto pair=botGear(b,0);
        txt(738,579,525,59,L"Combo ưa thích",17,gray);
        txt(878,579,386,59,wstring(names[pair.skill[0]])+L"   +   "+names[pair.skill[1]],19,c,750,right);
        btn(ApplyBot,732,650,540,64,pick.shuffle?L"Áp dụng ngẫu nhiên":L"Chọn "+wstring(bots[pick.bot]),true,21);
    }
    void configuration(float clock){
        top(L"Tạo phòng LAN",L"Nhấp trái để đổi lựa chọn, nhấp phải để quay lại lựa chọn trước.");
        Config c=setup;c.round=0;
        panel(box(62,160,584,577));
        txt(94,183,514,41,L"BÀN THI ĐẤU    /    "+to_wstring(c.map()+1)+L"  •  10",16,accent[c.map()],750);
        preview(c,clock,354,351);
        choice(Arena,86,491,536,L"Bàn hiện tại",arenas[c.map()],details[c.map()]);
        txt(98,589,500,40,L"Ván "+to_wstring(c.round%3+1)+L"/3     →     Bàn tiếp theo: "+arenas[c.next()],18,gray,650);
        if(c.powers() && !banPick){
            btn(Custom,88,649,204,61,L"Vợt & kỹ năng",false,17,0xe790);
            btn(ChoosePassive,303,649,315,61,L"Nội tại  /  "+wstring(passives[kit.passive].name),false,17);
        }else btn(Custom,88,649,530,61,L"Vợt & kỹ năng",false,19,0xe790);
        {
            input(RoomName,680,160,304,L"Tên phòng");input(Pin,996,160,298,L"Mã phòng tùy chọn");
            input(Nick,680,242,301,L"Tên của bạn");
            choice(FairToggle,993,242,301,L"Fair Play",fairPlay?L"Bật":L"Tắt");
        }
        choice(Rule,680,343,614,L"Luật chơi",rules[c.mode],ruleInfo[c.mode]);
        choice(c.mode>=4?0:GoalCount,680,442,301,L"Mục tiêu",to_wstring(c.limit())+(c.mode==5?L" mạng":L" bàn"));
        choice(Tempo,993,442,301,L"Nhịp độ",tempos[c.tempo]);
        choice(c.powers()?DraftToggle:0,680,518,614,L"Kỹ năng",!c.powers()?L"Tắt theo luật":banPick?L"Cấm / Chọn":L"Tự chọn");
        if(c.powers() && !banPick){
            choice(PowerQ,680,592,301,keyText(0),names[kit.skill[0]]);
            choice(PowerE,993,592,301,keyText(1),names[kit.skill[1]]);
        }else txt(684,592,610,63,c.powers()?L"Mỗi bên cấm 2, chọn 2. Mỗi lượt có 15 giây.":L"Chọn Arcade, Chaos, Multi Puck hoặc Survival để dùng kỹ năng.",17,gray);
        txt(680,306,614,35,L"ID  "+lan.identity.display()+(fairPlay?L"    /    Chỉ đấu cùng bản, khán giả được miễn":L"    /    Cho phép ID khác"),15,fairPlay?lime:gray);
        btn(Go,680,670,614,66,L"Tạo phòng",true,22,0xe768);
    }
    void find(){
        top(L"Phòng LAN",L"ID của bạn    "+lan.identity.display()+L"     /     Cùng Wi-Fi hoặc mạng dây");
        panel(box(62,160,800,575));txt(94,183,420,45,L"Phòng đang mở",24,white,750);
        btn(RoomPrev,697,183,58,43,L"‹",false,24);btn(RoomNext,768,183,58,43,L"›",false,24);
        if(offset>=int(lan.rooms.size()))offset=0;
        if(lan.rooms.empty()){
            icon(box(365,291,180,119),0xe968,66,cyan);
            txt(82,414,760,50,L"Đang tìm phòng…",24,white,700,center);
            txt(82,468,760,42,L"Tạo phòng mới hoặc nhập IP của chủ phòng.",17,gray,550,center);
        }
        wstring detail;
        for(int k=0;k<5 && offset+k<int(lan.rooms.size());++k){
            auto& r=lan.rooms[offset+k];auto& p=r.info;int y=245+k*84;
            if(inside(box(84,y,753,76),mouse()) || focus==Pick+offset+k)
                detail=wstring(arenas[p.state.cfg.map()])+L"    /    "+ipOf(r.addr)+L"    /    ID "+p.build.display();
            fill(box(84,y,753,76),0x17253c,12);
            bool same=lan.identity.sameBuild(p.build);
            txt(100,y+3,310,34,wstring(p.label)+(p.locked?L"   •   Có mã":L""),18,white,700);
            txt(100,y+36,310,33,wstring(p.state.names[0])+L"  /  "+to_wstring(r.ping)+L" ms",15,gray);
            txt(417,y+3,250,35,wstring(rules[p.state.cfg.mode])+(p.state.banPick?L" · Cấm/chọn":L"")+(p.state.occupied?L" · 2/2":L" · 1/2"),16,cyan);
            txt(417,y+35,250,33,wstring(p.state.fair?L"Fair Play":L"Tự do")+(same?L"   /   Cùng ID":L"   /   Khác ID"),16,!same?0xffc66a:p.state.fair?lime:gray);
            btn(Pick+offset+k,676,y+10,146,54,watch?L"Xem":!same && p.state.fair?L"Khác ID":L"Vào phòng",watch || same || !p.state.fair,17);
        }
        txt(94,665,734,48,!lan.note.empty()?lan.note:!detail.empty()?detail:L"UDP 39281    /    Tối đa 4 khán giả mỗi phòng",17,lan.note.empty()?gray:lime);
        input(Nick,893,160,402,L"Tên của bạn");input(Pin,893,244,402,L"Mã phòng nếu có");
        btn(Watch,893,332,402,60,watch?L"Vai trò    /    Khán giả":L"Vai trò    /    Người chơi");
        input(Ip,893,414,402,L"Tìm thủ công theo IPv4");btn(Manual,893,499,402,58,L"Tìm theo IP");
        btn(Custom,893,571,402,58,L"Vợt & kỹ năng");
        btn(NewRoom,893,650,402,85,L"Tạo phòng",true,23,0xe710);
    }
    void waiting(float clock){
        auto& s=lan.snap;
        bool host=lan.mode==Lan::Host;
        bool free=s.cfg.powers() && !s.banPick;
        wstring rule=!s.cfg.powers()?L"Tắt kỹ năng":s.banPick?L"Cấm / Chọn":L"Tự chọn";
        top(spectator()?L"Khán đài":L"Phòng chờ",rule+L"    /    "+to_wstring(s.cfg.limit())+(s.cfg.mode==5?L" mạng":L" bàn")+L"    /    "+to_wstring(s.watch)+L" khán giả");
        const auto& build=host?lan.identity:lan.serverBuild;
        txt(700,50,391,36,wstring(s.fair?L"Fair Play":L"Tự do")+L"    /    "+build.display(),17,s.fair?lime:gray,700,right);
        for(int i:{0,1}){
            bool onRight=court().side(i)==1,own=!spectator() && i==me();
            bool present=!i || s.occupied;
            float x=onRight?706:62;
            Color c=color(i);
            panel(box(x,150,590,341));
            fill(box(x+195,150,200,4),c,2);
            wstring role=i?L"KHÁCH":L"CHỦ PHÒNG";
            if(own)role+=L"    /    BẠN";
            if(present && !own && !spectator() && lan.ping)role+=L"    /    "+to_wstring(lan.ping)+L" ms";
            txt(x+22,166,546,35,role,16,c,800,center);
            a.camera(x+295,267,1.22f,.75f,0,0);
            a.striker({500,M},present?c:gray,s.gear[i].skin,100,4*std::sin(3*clock));
            txt(x+20,313,550,45,present?player(i):L"Đang chờ người chơi…",25,white,750,center);
            bool ready=own && me()?lan.ready:s.ok[i];
            if(present)txt(x+20,359,550,33,ready?L"Đã sẵn sàng":L"Chưa sẵn sàng",18,ready?lime:gray,700,center);
            if(own && free){
                for(int j:{0,1})btn(j?PowerE:PowerQ,x+22+279*j,408,267,58,
                    keyText(j)+L"   /   "+names[kit.skill[j]]+L"   ›",false,17);
            }else if(present)txt(x+10,407,570,58,!s.cfg.powers()?L"Không dùng kỹ năng":s.banPick?
                L"Cấm 2  ·  Chọn 2 sau khi sẵn sàng":L"Ẩn kỹ năng đến khi vào trận",17,gray,600,center);
        }
        txt(639,286,80,48,L"VS",22,white,900,center);
        choice(host?LobbyMap:0,62,511,421,L"Bàn đấu",arenas[s.cfg.map()]);
        choice(host?LobbyRule:0,498,511,397,L"Luật chơi",rules[s.cfg.mode]);
        choice(host?LobbyTempo:0,910,511,386,L"Nhịp độ",tempos[s.cfg.tempo]);
        if(!spectator()){
            bool ok=me()?lan.ready:s.ok[0];
            if(free)btn(ChoosePassive,225,608,408,73,L"Nội tại   /   "+wstring(passives[kit.passive].name),false,19);
            btn(Ready,free?650:411,608,free?487:538,73,ok?L"Hủy sẵn sàng":s.banPick?L"Sẵn sàng cấm / chọn":L"Sẵn sàng",!ok,22);
        }else txt(100,607,1160,74,L"Đợi cả hai người chơi sẵn sàng",21,white,650,center);
        txt(103,691,1154,38,!lan.note.empty()?lan.note:host?L"Đổi bàn, luật hoặc nhịp độ sẽ hủy sẵn sàng của cả hai.":
            free && !spectator()?L"Bấm "+keyText(0)+L" hoặc "+keyText(1)+L" để đổi kỹ năng. Bạn cần xác nhận sẵn sàng lại sau khi đổi.":L"Khi cả hai sẵn sàng, trận đấu tự bắt đầu.",17,gray,600,center);
        if(host && !lan.addresses.empty())txt(100,731,1160,38,L"IP máy chủ    "+lan.addresses,17,cyan,600,center);
    }
    void passivePanel(bool draft){
        auto& s=lan.snap;
        int pick=draft?(me()?lan.passiveChoice:s.gear[0].passive):kit.passive;
        if(pick<0 || pick>=passiveCount)pick=Spammer;
        int inspect=pick;
        top(L"Chọn nội tại",draft?L"Chọn bí mật một nội tại. Hai bên được chọn trùng. Hết giờ sẽ dùng ô đang chọn.":
            L"Trang bị một nội tại. Classic và One Shot tắt mọi kỹ năng.");
        if(draft){
            float ms=s.draft.ms;
            txt(892,44,193,53,L"CÒN   "+to_wstring(int(std::ceil(ms/1000)))+L"s",21,ms<=4000?hot:lime,850,right);
            if(ms>0)fill(box(957,95,128*ms/Draft::limit,3),lime,2);
        }
        for(int id=0;id<passiveCount;++id){
            auto& info=passives[id];
            float x=62+249*(id%5),y=146+107*(id/5);
            auto r=box(x,y,237,94);
            buttons.push_back({r,PassiveCard+id});
            bool over=inside(r,mouse()) || focus==PassiveCard+id,selected=pick==id;
            if(over)inspect=id;
            fill(r,selected?0x253650:over?0x21324c:0x131f34,14);
            border(r,selected?lime:over?white:0x30405d,14,selected?2.5f:1.2f);
            a.dot({x+34,y+45},22,info.tint,.12f);
            icon(box(x+11,y+22,46,46),wchar_t(info.glyph),23,info.tint);
            txt(x+66,y+11,166,36,info.name,19,white,800);
            txt(x+66,y+47,166,32,info.vn,15,info.tint,650);
            if(selected)fill(box(x+71,y+90,95,4),lime,2);
        }
        auto& info=passives[inspect];
        panel(box(62,477,1233,141));
        txt(89,489,1160,42,wstring(info.name)+L"   /   "+info.vn,22,info.tint,800);
        txt(89,535,1170,32,info.first,18,white,650);
        txt(89,570,1170,32,info.second,17,gray);
        if(draft){
            Gear g=s.gear[me()];
            if(me())s.draft.equip(g,1,lan.swap);
            bool ok=me()?lan.ready:s.ok[0];
            txt(70,637,545,40,keyText(0)+L"   "+wstring(names[g.skill[0]])+L"      /      "+keyText(1)+L"   "+names[g.skill[1]],19,white,750);
            txt(70,679,545,40,L"Nội tại   /   "+wstring(passives[pick].name),18,lime,700);
            btn(SwapDraft,626,648,241,66,L"Đổi "+keyText(0)+L" ↔ "+keyText(1),false,19);
            btn(ConfirmDraft,886,648,409,66,ok?L"Hủy sẵn sàng":L"Sẵn sàng",!ok,21);
        }else{
            txt(70,658,650,46,L"Đang trang bị    /    "+wstring(passives[pick].name),20,lime,700);
            btn(Back,887,648,408,66,L"Xong",true,21);
        }
    }
    void draftRoom(float clock){
        auto& s=lan.snap;auto& d=s.draft;
        bool done=d.complete(),mine=myTurn(),ban=!done && d.ban(d.turn);
        int who=done?-1:d.actor(d.turn);
        Color tone=ban?0xff9082:lime;
        wstring title=done?L"Chốt bộ kỹ năng":mine?L"Lượt của bạn":wstring(s.names[who]);
        top(title,done?L"Đổi vị trí hai kỹ năng trước khi vào trận.":L"Lượt "+to_wstring(d.turn+1)+L" / 8     •     Mỗi bên cấm 2, chọn 2     •     Hết giờ sẽ tự chọn");
        fill(box(862,47,225,52),0x182944,12);
        txt(879,48,125,49,done?L"CHUẨN BỊ":ban?L"CẤM":L"CHỌN",17,tone,850);
        txt(993,48,76,49,to_wstring((d.ms+999)/1000)+L"s",23,d.ms<4000?0xff9082:white,900,right);
        if(d.ms)fill(box(865,95,219.f*d.ms/Draft::limit,3),tone,1);
        for(int j=0;j<8;++j){
            float x=62+155*j;bool past=j<d.turn,on=j==d.turn;
            bool own=d.actor(j)==me();
            Color c=d.ban(j)?0xff9082:lime;
            auto r=box(x,145,149,54);
            fill(r,on?0x2a3d57:0x132037,10);
            if(on)border(r,c,10,2);
            wstring side=spectator()?(d.actor(j)?L"Khách":L"Chủ"):(own?L"Bạn":solo?L"Máy":L"Địch");
            txt(x,145,149,54,past?names[d.log[j]]:side+(d.ban(j)?L" cấm":L" chọn"),16,past || on?c:gray,750,center);
            if(past)fill(box(x+28,195,93,3),c,1);
        }
        for(int i:{0,1}){
            float x=court().side(i)?1050:62;
            Color c=solo?(i?hot:cyan):color(i);
            panel(box(x,223,246,311));
            if(i==who)border(box(x,223,246,311),tone,21,1.6f);
            txt(x+12,237,222,34,s.names[i],18,c,800,center);
            txt(x+15,281,216,25,L"ĐÃ CHỌN",14,gray,750);
            Gear g=s.gear[i];
            if(done && me() && i==1 && !spectator())d.equip(g,1,lan.swap);
            for(int k:{0,1}){
                int id=done?g.skill[k]:d.selection(i,k);
                float y=309+k*43;
                fill(box(x+15,y,216,38),0x1c2d45,7);
                txt(x+27,y,26,38,keyCap(k),keyCap(k).size()>2?11:16,c,800);
                txt(x+55,y,164,38,id<0?L"—":names[id],17,id<0?gray:white,700);
            }
            txt(x+15,405,216,25,L"ĐÃ CẤM",14,gray,750);
            for(int k:{0,1}){
                int n=(i==d.first?0:2)+4*k;
                txt(x+16,432+39*k,211,36,n<d.turn?names[d.log[n]]:L"—",17,n<d.turn?0xff9082:gray,700);
            }
        }
        int inspect=chosen;
        mine=mine && (!me() || lan.choice<0);
        for(int j=0;j<skillCount;++j){
            int row=j/6-gridFirst;
            if(row<0 || row>=2)continue;
            float x=325+(j%6)*116,y=223+row*161;
            auto r=box(x,y,108,150);
            int step=d.find(j);
            bool used=step>=0,on=focus?focus==DraftCard+j:inside(r,mouse());
            if(on)inspect=j;
            bool marked=j==chosen && !used;
            Color c=skills[j].color;
            fill(r,marked?0x263b53:on?0x203149:0x142137,14);
            if(!used && mine)buttons.push_back({r,DraftCard+j});
            compactSkill(j,{x+54,y+48},.88f,(on || marked)?clock:0);
            txt(x+1,y+86,106,28,names[j],15,white,800,center);
            if(used)fill(r,base,14,.59f);
            bool banned=used && d.ban(step);
            txt(x+2,y+115,104,27,used?(banned?L"Đã cấm":L"Đã chọn"):to_wstring(cost[j])+L" nộ",
                15,used?(banned?0xff9082:lime):c,750,center);
            border(r,marked?tone:on?white:0x30415d,14,marked?3:on?2:1);
        }
        if(!done)scrollBar();
        panel(box(62,560,1234,173));
        if(done){
            bool ok=me()?lan.ready:s.ok[0];
            txt(89,581,585,58,L"4 lượt cấm  ·  4 lượt chọn",26,white,800);
            txt(90,641,591,49,L"Trận đấu tự bắt đầu khi hết giờ hoặc khi cả hai sẵn sàng.",17,gray);
            if(!spectator()){
                btn(SwapDraft,706,611,221,68,L"Đổi "+keyText(0)+L" ↔ "+keyText(1),false,19);
                btn(ConfirmDraft,944,611,322,68,ok?L"Hủy sẵn sàng":L"Sẵn sàng",!ok,21);
            }
        }else{
            txt(90,578,755,46,inspect>=0?names[inspect]:mine?L"Chọn một kỹ năng":L"Đang chờ đối thủ",24,inspect>=0?skills[inspect].color:white,800);
            if(inspect>=0 && shiftDown){
                for(int j=0;j<3;++j)txt(90,624+j*28,750,28,skills[inspect].detail[j],16,white);
            }else{
                txt(90,628,750,38,inspect>=0?skills[inspect].summary:L"Di chuột lên một ô để xem hiệu ứng.",18,white);
                txt(90,668,750,32,L"Cuộn để xem thêm   ·   Giữ Shift để xem chi tiết.",16,gray);
            }
            if(mine && chosen>=0)btn(ConfirmDraft,862,605,405,78,wstring(ban?L"Cấm   /   ":L"Chọn   /   ")+names[chosen],true,20);
            else txt(850,610,417,68,mine?L"Chọn ô để xác nhận":spectator()?L"Đang xem":me() && lan.choice>=0?L"Đang gửi…":L"Chưa đến lượt bạn",18,gray,650,center);
        }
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
            choice(i?PowerE:PowerQ,638,408+i*101,658,L"Kỹ năng "+keyText(i),names[k],
                to_wstring(cost[k])+L" năng lượng   ·   "+effect[k]);
        }
        btn(ChoosePassive,638,616,658,55,L"Nội tại    /    "+wstring(passives[kit.passive].name),false,19);
        btn(Back,638,684,658,54,L"Xong",true,20);
    }
    void skillPanel(){
        wstring keyName=keyText(slot);
        top(L"Chọn kỹ năng",L"Chọn một ô để gán cho phím "+keyName+L". Chọn kỹ năng của phím còn lại để đổi chỗ.");
        if(focus>=Card && focus<Card+skillCount && previewSkill!=focus-Card){
            previewSkill=focus-Card;previewStart=t;
        }
        int id=previewSkill;
        auto& info=skills[id];Color c=info.color;
        float elapsed=t-previewStart;
        for(int j=0;j<skillCount;++j){
            int row=j/4-gridFirst;
            if(row<0 || row>=3)continue;
            float x=62+144*(j%4),y=154+148*row;
            Rect r=box(x,y,134,136);
            buttons.push_back({r,Card+j});
            bool chosen=j==id;
            Color tint=skills[j].color;
            float mix=chosen?(reduced?1.f:clamp(elapsed/.15f,0.f,1.f)):0.f;
            fill(r,tone(0x142137,tint,pressed==Card+j?.3f:.12f*mix),15);
            border(r,chosen?tint:0x314461,15,chosen?3.f:1.f);
            if(kit.skill[0]==j || kit.skill[1]==j){
                fill(box(x+8,y+8,26,24),tint,6);
                txt(x+8,y+7,26,24,keyCap(kit.skill[0]!=j),keyCap(kit.skill[0]!=j).size()>2?11:15,base,900,center);
            }
            txt(x+92,y+6,35,24,to_wstring(cost[j]),15,gray,700,right);
            compactSkill(j,{x+67,y+50},.94f,chosen&&!reduced?elapsed:0);
            txt(x+1,y+85,132,26,names[j],18,white,800,center);
            txt(x+1,y+108,132,22,skills[j].label,14,tint,650,center);
        }
        scrollBar();
        txt(326,601,310,34,L"Cuộn để xem thêm  ·  "+to_wstring(gridFirst*4+1)+L"–"+to_wstring(std::min(skillCount,(gridFirst+3)*4))+L" / 18",16,gray,600,right);
        txt(62,601,260,34,L"PHÍM TRANG BỊ",16,gray,750);
        for(int i:{0,1}){
            float x=62+296*i;int k=kit.skill[i],op=i?PowerE:PowerQ;
            Rect r=box(x,646,284,88);
            buttons.push_back({r,op});
            bool on=inside(r,mouse()) || focus==op;
            fill(r,on?0x213450:0x142137,14);
            border(r,on?white:i==slot?lime:0x354c69,14,on||i==slot?2.5f:1);
            fill(box(x+18,667,46,46),i==slot?lime:0xb7c9de,9);
            txt(x+18,666,46,46,keyCap(i),keyCap(i).size()>2?17:24,base,900,center);
            txt(x+80,654,199,36,names[k],21,white,750);
            txt(x+80,690,199,30,i==slot?L"Đang chọn":L"Chuyển sang phím này",15,i==slot?lime:gray);
        }
        panel(box(676,154,620,580));
        txt(706,171,350,62,names[id],34,white,850);
        txt(1040,181,226,42,id==AllIn?L"Từ 20 nộ":id==Expansion?L"100 + 10 nộ/ván":to_wstring(cost[id])+(id==Frost?L" nộ + 5 nộ/giây":L" năng lượng"),19,c,750,right);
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
        btn(Equip,706,632,560,71,swap?L"Đổi chỗ "+keyText(0)+L" và "+keyText(1):current?L"Giữ "+wstring(names[id])+L" trên "+keyName:L"Gán "+wstring(names[id])+L" cho "+keyName,true,21);
        if(focus==Equip)border(box(701,627,570,81),white,15,2);
    }
    void guide(){
        top(L"Cách chơi",L"Đánh đĩa lọt vào khe sáng cuối sân đối thủ. Vợt chỉ đi trong nửa sân của mình.");
        const wstring hints[]={L"Rê chuột để di chuyển vợt. Sân của bạn luôn ở bên trái, kể cả khi vào phòng LAN.",
            L"Quét nhanh để tăng lực. Đánh lệch tâm tạo xoáy. Chạm tường giúp đổi góc sút.",
            L"Đánh trả và cứu thua để tích năng lượng. Dùng "+keyText(0)+L" hoặc "+keyText(1)+L" để bật kỹ năng.",
            L"Cứ 3 lần ghi bàn, tính cả hai bên, bàn thi đấu sẽ đổi khi giao đĩa. Tỉ số trận vẫn giữ nguyên.",
            L"Đấu LAN qua cùng mạng. Tạo hoặc chọn phòng rồi cả hai bấm Sẵn sàng. Có thể vào xem khi phòng đầy.",
            keyText(Radar)+L" bật/tắt bản đồ. "+keyText(Playback)+L" bật/tắt phát lại. "+keyText(Deflect)+L" bỏ qua phát lại. "+keyText(Network)+L" xem thông số LAN."};
        for(int i=0;i<6;++i){
            float y=164+i*90.f;
            fill(box(63,y,1232,77),0x131e33,13);
            txt(91,y,72,77,L"0"+to_wstring(i+1),23,lime,800);
            txt(160,y,1115,77,hints[i],19,white,550);
        }
    }
    wstring guideLabel()const{return arrows.fixedTicks?to_wstring(arrows.fixedTicks)+L" tick":wstring(L"Tự động");}
    wstring rateLabel()const{return rates[rate]?to_wstring(rates[rate])+L" FPS":L"Không giới hạn";}
    int renderLimit(bool minimized)const{
        if(minimized)return 15;
        return page==Play && (!solo || !paused)?rates[rate]:60;
    }
    void settingsHeader(){
        top(L"Cài đặt",page==Bindings?L"Chọn thao tác rồi nhấn phím mới. Phím trùng sẽ đổi chỗ. Nhấn Esc để hủy gán.":
            L"Nhấp để đổi lựa chọn. Nhấp phải để lùi một mức.");
        constexpr int ids[]={GameTab,MediaTab,OpenKeys};
        constexpr wchar_t glyphs[]={0xe7fc,0xe7f4,0xe765};
        const wchar_t* labels[]={L"Trận đấu",L"Hình ảnh & âm thanh",L"Gán phím tắt"};
        for(int i=0;i<3;++i){
            float x=62+i*416;
            bool selected=ids[i]==(page==Bindings?OpenKeys:settingsTab);
            auto r=box(x,142,404,64);
            fill(r,selected?0x283a39:0x152137,13);
            bool over=zone(ids[i],r);
            Color c=selected?lime:over?white:gray;
            icon(box(x+22,142,44,64),glyphs[i],24,c);
            txt(x+76,142,313,64,labels[i],21,c,750);
            if(selected)fill(box(x+22,201,360,4),lime,2);
        }
    }
    void bindings(){
        settingsHeader();
        txt(66,218,600,40,L"THAO TÁC TRONG TRẬN",16,cyan,800);
        txt(696,218,600,40,L"HỆ THỐNG & ĐỘ NHẠY",16,cyan,800);
        for(int i=0;i<KeyCount;++i){
            float x=i<6?62:692,y=262+(i%6)*66;
            auto r=box(x,y,606,58);
            bool active=binding==i;
            fill(r,active?0x253737:0x162238,11);
            zone(BindKey+i,r);
            if(active)border(r,lime,11,2);
            txt(x+20,y,390,58,titles[i],19,active?lime:white,650);
            fill(box(x+429,y+8,158,42),active?lime:ink,9);
            txt(x+429,y+8,158,42,active?L"Nhấn phím…":keyText(i),18,active?base:cyan,750,center);
        }
        txt(64,655,1230,38,toast>0?msg:L"Dùng A–Z, 0–9, F1–F12, Space, phím số phụ hoặc − / +. Chuột trái vẫn dùng Parry.",17,toast>0?lime:gray,600);
        btn(ResetKeys,62,704,316,60,L"Khôi phục mặc định",false,18,0xe777);
        btn(SaveOptions,994,704,304,60,L"Xong",true,21);
    }
    void options(){
        settingsHeader();
        bool media=settingsTab==MediaTab;
        for(int i=0;i<2;++i){
            float x=62+i*630;
            panel(box(x,232,606,431));
            txt(x+24,244,554,48,media?(i?L"ÂM THANH & HIỆU ỨNG":L"MÀN HÌNH"):
                (i?L"BẢN ĐỒ & PHÁT LẠI":L"ĐIỀU KHIỂN & ĐỐI THỦ"),16,cyan,800);
        }
        auto row=[&](int i,int op,const wstring& title,const wstring& value,const wstring& hint,int state=-1){
            float x=i<3?78:708,y=300+i%3*116;
            auto r=box(x,y,574,104);
            fill(r,0x162238,12);zone(op,r);
            txt(x+18,y+9,255,43,title,20,white,700);
            if(state<0){
                txt(x+260,y+9,267,43,value,20,white,750,right);
                txt(x+532,y+7,32,43,L"›",27,lime,800,center);
            }else{
                txt(x+286,y+9,197,43,state?L"Bật":L"Tắt",18,state?lime:gray,700,right);
                fill(box(x+497,y+17,57,28),state?lime:0x54647a,14);
                fill(box(x+(state?529:500),y+20,22,22),state?ink:white,11);
            }
            txt(x+18,y+53,540,37,hint,17,gray,550);
        };
        if(!media){
            row(0,MouseMode,L"Chế độ chuột",hidden?L"Ẩn chuột":L"Hiện chuột",
                hidden?L"Rê chuột để lái vợt. Nhấn "+keyText(Less)+L" / "+keyText(More)+L" để chỉnh độ nhạy.":L"Vợt đi theo con trỏ trên sân.");
            row(1,GuideLength,L"Mũi tên dự báo",guideLabel(),L"Nhấn "+keyText(Guide)+L" để đổi độ dài mũi tên khi chơi.");
            row(2,Bot,L"Đối thủ Single",botSummary(),L"Chọn bot, độ khó và chế độ thích nghi.");
            row(3,MapToggle,L"Minimap",L"",L"Nhấn "+keyText(Radar)+L" để ẩn hoặc hiện bản đồ trong trận.",overview);
            row(4,MapPos,L"Vị trí minimap",locations[preset],L"Cũng có thể kéo bản đồ khi tạm dừng.");
            row(5,ReplayToggle,L"Phát lại bàn thắng",L"",L"Trong Duel, chủ phòng quyết định cho cả hai bên.",match.replay);
        }else{
            row(0,Full,L"Toàn màn hình",L"",L"Nhấn "+keyText(ScreenKey)+L" để chuyển chế độ trong trận.",fullscreen);
            row(1,Cap,L"Giới hạn FPS",rateLabel(),L"Nhấn "+keyText(FrameCap)+L" trong trận để đổi mức giới hạn.");
            row(2,Fps,L"Hiện FPS",L"",L"Hiện số khung hình mỗi giây ở góc trên trái.",showFps);
            row(3,Sfx,L"Âm lượng",audio.muted?L"Đã tắt tiếng":to_wstring(audio.volume)+L"%",L"Nhấn "+keyText(SoundKey)+L" trong trận để bật hoặc tắt tiếng.");
            row(4,Music,L"Nhạc sân đấu",L"",L"Tắt nhạc nền vẫn giữ âm thanh va chạm.",audio.music);
            row(5,Motion,L"Giảm chuyển động",L"",L"Giảm rung màn hình và hiệu ứng hạt.",reduced);
        }
        txt(65,704,920,60,L"Bảng mạng mặc định ẩn. Nhấn "+keyText(Network)+L" trong Duel để xem.",18,gray);
        btn(SaveOptions,994,704,304,60,L"Lưu và đóng",true,21);
    }
    static constexpr Color gold=0xffd730,ink=0x060c18;
    void compactSkill(int id,Point pos,float scaleIcon,float anim){
        D2D1_MATRIX_3X2_F old;target->GetTransform(&old);
        target->SetTransform(Art::Mat::Scale(scaleIcon,scaleIcon,pos)*old);
        skillIcon(a,id,pos,anim);
        target->SetTransform(old);
    }
    void minimap(const Frame& f,int map){
        float x=radar.x+9,y=radar.y+6;
        constexpr float w=radarW-18,h=radarH-12;
        auto pos=[&](V p){return Point{x+clamp((a.view.x(p.x)-f.leftX())/f.width(),0.f,1.f)*w,y+clamp(p.y/H,0.f,1.f)*h};};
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
            float goal=i?f.rightX():f.leftX();
            for(auto& m:f.side[i].mines)if(m.ticks)a.dot(pos(m.p),3,skills[Mine].color);
            if(f.side[i].fx[Gravity]>0)a.ring(pos(f.side[i].gravity),9,skills[Gravity].color,2);
            a.stroke(pos({goal,f.gate()-f.gap()}),pos({goal,f.gate()+f.gap()}),color(i),4);
            Point v=pos(f.side[i].p);
            a.dot(v,7*f.side[i].radius()/R,ink);a.ring(v,5*f.side[i].radius()/R,color(i),3);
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
        float edge=f.edge(cfg().map());
        for(int i:{0,1}){
            const auto& s=f.side[i];
            float home=i?f.rightX():f.leftX(),dir=i?-1.f:1.f;
            if(s.fx[Gravity]>0){
                Color tint=skills[Gravity].color;
                a.disc(s.gravity,160,tint,.09f);a.loop(s.gravity,160,tint,2,.5f);
                for(int k=0;k<42;++k){
                    float r=12+std::fmod(k*31.f+140-std::fmod(clock*75,140.f),140.f);
                    float u=clock*3+k*2.4f+r*.02f;
                    a.disc(s.gravity+V{std::cos(u),std::sin(u)}*r,3,tint,.8f);
                }
                a.loop(s.gravity,14,color(i),4);
            }
            for(auto& m:s.mines)if(m.ticks){
                Color tint=m.ticks>1140?gray:skills[Mine].color;
                a.disc(m.p,24,ink,.84f);a.loop(m.p,24,color(i),3);
                a.loop(m.p,13+3*std::sin(clock*9),tint,4);a.disc(m.p,5,white);
                a.loop(m.p,28,tint,1,m.ticks/1200.f);
            }
            if(s.silent)a.loop(s.p,s.radius()+8,skills[Silence].color,4);
            if(s.fx[AllIn]>0)a.loop(s.p,s.radius()+14,skills[AllIn].color,4);
            if(s.fx[Frost]>0)frostField(a,home,W/2-dir*1.5f,edge,H-edge,s.fx[Frost],clock,reduced);
            if(s.fx[Magnet]>0 && f.held(i)<0){
                // Chỉ tô phần vòng hút nằm trên sân nhà, kể cả khi bàn thu hẹp.
                auto rim=[&](int k){
                    float angle=k*2*pi/80;
                    V p=s.p+V{std::cos(angle),std::sin(angle)}*catchRange;
                    return V{clamp(p.x,i?W/2:f.leftX(),i?f.rightX():W/2),clamp(p.y,edge,H-edge)};
                };
                Point polygon[80];
                for(int k=0;k<80;++k)polygon[k]=a.proj(rim(k));
                Color pink=skills[Magnet].color;
                a.path(polygon,80,pink,.12f);
                for(int k=0;k<80;++k){
                    float pulse=.65f+.3f*std::cos(k*pi/10-clock*5);
                    a.stroke(polygon[k],polygon[(k+1)%80],pink,3,pulse);
                }
            }
        }
        for(int j=0;j<f.count;++j){
            auto& d=f.puck[j];
            if(!d.preview)continue;
            int viewer=spectator()?-1:me();
            auto path=Match::forecast(f,cfg(),d,viewer);
            curveGuide(a,path,viewer==d.owner);
        }
        if(!spectator() && f.side[me()].passive==Oracle && std::fmod(f.time,3.f)>=2){
            // Chỉ vẽ trên máy có nội tại, giữ cùng kiểu dự báo cho đĩa thật và bóng ảo.
            for(int i=0;i<7;++i)if(auto disc=f.visible(i)){
                auto path=Match::forecast(f,cfg(),*disc,me(),true);
                for(size_t j=1;j<path.size();j+=2){
                    if((path[j]-path[j-1]).len()<60)
                        a.bar(path[j-1],path[j],0xc8c4ff,3,.48f*(1-.75f*j/path.size()));
                }
            }
        }
        for(int i=0;i<7;++i)if(auto disc=f.visible(i)){
            auto& p=*disc;auto& path=tracks[i];
            if(lastPhase==Live || lastPhase==Replay)arrows.draw(a,f,cfg(),p);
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
            float guardX=i?f.rightX()-14:f.leftX()+14;
            if(p.fury)flames(a,p.p,clock,reduced);
            if(p.guard || f.time-p.brokeAt<.36f)
                fireGuard(a,{guardX,f.gate()},f.gap(),p.guard?-1.f:f.time-p.brokeAt,reduced);
            if(p.fx[Flash]>0)flashEcho(a,p.flashFrom,p.flashTo,1-p.fx[Flash]/life[Flash],reduced);
            if(p.fx[CurveShot]>0)chargeArc(a,p.p,52,p.fx[CurveShot]/life[CurveShot]);
            if(p.fx[PowerShot]>0)chargeArc(a,p.p,p.fx[CurveShot]>0?65:52,p.fx[PowerShot]/life[PowerShot],skills[PowerShot].color);
            for(int j:{1,Illusion})if(p.fx[j]>0){
                float r=52+7*std::sin(clock*9);
                a.loop(p.p,r,j>=Magnet && j<=Frost?skills[j].color:hue[(j+2)%12],3,.9f);
            }
            if(p.parry>0){
                a.loop(p.p,49,0x8cfff2,4,.9f);
                chargeArc(a,p.p,55,float(p.parry)/parrySteps,0x8cfff2);
            }
            a.striker(p.p,c,gear(i).skin,p.charge*100/p.capacity(),0,p.radius()/R);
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
                iceDisc(a,d.p,f.visualRadius(d),float(d.ice)/iceSteps,d.stored);
                if(d.iceStriker>=0 && d.stored.x*(d.iceStriker?-1.f:1.f)>0){
                    float curve=f.side[d.iceStriker].fx[CurveShot];
                    if(curve>0)chargeArc(a,d.p,f.visualRadius(d)+23,curve/life[CurveShot]);
                }
                Point p=a.proj(d.p);
                float x=p.x-28,y=p.y+(d.p.y<M?48:-84);
                if(std::abs(d.stored.y)>std::abs(d.stored.x))x+=d.stored.x>0?-54:54;
                fill(box(x,y,56,30),base,9,.94f);
                int tenths=(d.ice+23)/24;
                txt(x,y,56,29,to_wstring(tenths/10)+L","+to_wstring(tenths%10)+L"s",16,iceBlue,800,center);
            }else{
                if(!reduced)shatter(a,a.proj(thaw[i].origin),t-thaw[i].start);
                if(d.preview)chargeArc(a,d.p,f.visualRadius(d)+10,float(d.preview)/previewSteps);
                if(d.dash && !d.preview && !reduced){
                    V u=d.v.unit(),normal{-u.y,u.x};
                    for(int s:{-1,0,1}){
                        V p=d.p+normal*(s*11.f);
                        a.bar(p-u*13,p-u*(s?62.f:95.f),skills[Dash].color,4,.82f);
                    }
                }
                if(d.holder>=0){
                    Color c=skills[Magnet].color;
                    float force=launchFactor(f.side[d.holder].fx[Magnet]);
                    skillArrow(a,a.proj(d.p),a.proj(d.p+Match::magnetDir(d.holder,d.p.y)*(90*force)),c,4);
                    a.loop(d.p,f.visualRadius(d)+7,c,3);
                }
                if(d.power>0){
                    float fraction=float(d.power)/powerSteps;
                    Color orange=skills[PowerShot].color;
                    if(!reduced && !d.preview){
                        V back=d.v.unit()*-1.f,normal{-back.y,back.x};
                        for(int side:{-1,1}){
                            V v=d.p+normal*(side*f.visualRadius(d)*.74f);
                            a.bar(v,v+back*(28+45*fraction),orange,4,.8f);
                        }
                    }
                    chargeArc(a,d.p,f.visualRadius(d)+(d.preview?21:13),fraction,orange);
                }
                if(d.slow>=0)a.loop(d.p,f.visualRadius(d)+6,iceBlue,3);
                else if(d.frostBoost>=0)a.loop(d.p,f.visualRadius(d)+6,iceBlue,2,.7f);
                PuckGuide::puck(a,f,d,d.slow>=0?iceBlue:d.dash?skills[Dash].color:lime);
                if(!spectator() && f.source[me()]==i)a.loop(d.p,f.visualRadius(d)+9,skills[Illusion].color,3);
            }
        }
    }
    ParryMeter parryHud[2];
    CastMeter casts[2];
    void playerHud(const Frame& f,const Config& c,int i,float x,Color col){
        const auto& p=f.side[i];
        bool ai=i==1 && solo;
        wstring name=player(i);
        if(ai)name+=L" · "+to_wstring(1+int(std::round(4*match.adapt.level())))+L"/5";
        if(!c.powers()){
            if(me()==i && !spectator())name+=L"   •   BẠN";
            fill(box(x,18,400,56),tone(0x101a2c,col,.06f),13);
            txt(x+14,18,372,56,name,21,col,800,center);
            return;
        }
        bool mirrored=a.view.side(i)==1;
        float start=mirrored?x+138:x+18;
        fill(box(x,11,400,74),tone(0x101a2c,col,.035f),17);
        fill(box(mirrored?x+396:x,27,4,42),col,2);
        txt(start,13,244,34,name,21,col,850,mirrored?right:left);
        if(p.passive>=0){
            const auto& info=passives[p.passive];
            auto m=passiveMeter(f,i,c.limit(),parryHud[i].observe(p,f.time));
            Color tint=m.cooling?0xabc2dd:info.tint;
            float u=mirrored?start+222:start;
            icon(box(u,45,22,24),wchar_t(info.glyph),16,info.tint);
            txt(start+(mirrored?106:28),44,110,25,info.name,15,info.tint,750,mirrored?right:left);
            if(p.passive==Berserker && !p.enraged())m.label=L"";
            txt(start+(mirrored?0:141),44,103,25,m.label,14,tint,650,mirrored?left:right);
            if(m.fraction>=0){
                float w=244*m.fraction;
                fill(box(start,72,244,3),0x32425a,1.5f);
                if(w>0)fill(box(mirrored?start+244-w:start,72,w,3),tint,1.5f);
                if(p.passive==Payback && m.cooling)
                    for(int n:{1,2})fill(box(start+244*n/3.f-1,72,2,3),base);
            }
        }
        auto kit=gear(i);
        // Đếm theo đồng hồ giao diện, cả lúc chờ giao đĩa và báo bàn.
        casts[i].observe(p,kit,t);
        // Chỉ bắt sự kiện dùng chiêu. Không giữ đèn sáng theo thời lượng hiệu ứng.
        for(int j:{0,1}){
            int id=kit.skill[j];
            float left=clamp((casts[i].litUntil[j]-t)/.4f,0.f,1.f);
            float pulse=reduced?(left>0?1.f:0.f):std::min(left*1.55f,(1-left)*8);
            float lift=reduced?0:std::sin(pi*left)*5;
            Point pos{x+(mirrored?39.f:307.f)+54*j,48-lift};
            Color tint=skills[id].color;
            a.dot(pos,22,tone(0x0a1120,tint,.065f+.075f*pulse));
            if(pulse>0){
                a.glow(pos,38,tint,.35f*pulse);
                a.ring(pos,22,tone(tint,white,.34f),2.6f,pulse);
            }
            D2D1_MATRIX_3X2_F save;target->GetTransform(&save);
            float k=.425f+(reduced?0:.083f*pulse);
            target->SetTransform(Art::Mat::Scale(k,k,pos)*save);
            skillIcon(a,id,pos,0);
            target->SetTransform(save);
            a.dot(pos,22,base,.22f*(1-pulse));
        }
    }
    void lowerHud(const Frame& f,const Config& c,int phase){
        // Giữ nguyên cụm Q/E và thanh nộ gốc, chuyển thông tin phụ vào menu tạm dừng.
        constexpr float y=747;
        Color mapColor=accent[c.map()];
        for(int j=0;j<3;++j)fill(box(90+8*j,y-9,5,18),mapColor,2,j<=c.round%3?1:.25f);
        txt(126,y-21,260,42,arenas[c.map()],21,white,750);
        int speed=hudSpeed(f,phase);
        txt(1100,y-24,128,48,to_wstring(speed),28,white,850,right);
        txt(1237,y-17,54,40,L"px/s",17,cyan,650);
        for(int j=0;j<5;++j){
            float h=9+4*j;
            fill(box(1087+j*9,y+12-h,5,h),speed>(j*maxSpeed/5)?cyan:0x2a3d57,2);
        }
        if(f.count>1)txt(932,y-19,143,38,L"Nhanh nhất",16,gray,600,right);
        if(c.powers() && !spectator()){
            auto& p=f.side[me()];
            for(int j:{0,1}){
                int z=gear(me()).skill[j];float x=449+j*237;
                bool active=p.fx[z]>0,ok=p.charge>=cost[z];
                bool cooling=z==Frost && p.frostCooldown>0;
                bool release=z==Magnet && f.held(me())>=0;
                bool preview=z==CurveShot && f.windingShot(me())>=0;
                if(z==CurveShot)ok=ok && phase==Live && !preview;
                else if(z==Illusion)ok=ok && phase==Live && Match::targetDisc(f,me(),z)>=0;
                else if(z==Magnet)ok=(phase==Live || phase==Serve) && (release || (ok && !active));
                else if(z==Frost)ok=phase==Live && p.charge>cost[Frost] && !active && !cooling;
                V pad;
                int target=z==Flash && phase==Live?Match::intercept(f,me(),c.map(),pad):-1;
                if(z==Flash)ok=ok && target>=0;
                if(z==Mine && p.mineCount()==3)ok=false;
                if(z==Donate && (p.drainRounds || p.donations>=2))ok=false;
                if(z==Expansion && p.wide)active=ok=true;
                if(p.silent)active=ok=false;
                fill(box(x,704,225,47),active?0x304729:0x1b283d,11);
                if(ok || active)border(box(x,704,225,47),lime,11,1.5f);
                fill(box(x+7,710,36,35),ok||active?lime:0xb7c9de,7);
                txt(x+7,709,36,35,keyCap(j),keyCap(j).size()>2?14:21,ink,900,center);
                wstring label=names[z];
                if(z==Frost && active)label=L"Frost · −5/s";
                if(cooling)label=L"Frost · Hồi";
                if(release)label=L"Phóng "+to_wstring(int(std::lround(100*launchFactor(p.fx[z]))))+L"%";
                if(target>=0 && !active)label=f.puck[target].v.x*(me()?-1.f:1.f)>=0?L"Flash · Công":L"Flash · Thủ";
                if(z==AllIn && (ok || active)){
                    float factor=active?p.fx[z]:allInFactor(p.charge);
                    label=L"All In +"+to_wstring(int(std::round(100*(factor-1))))+L"%";
                }
                if(z==Mine)label=L"Mine  "+to_wstring(p.mineCount())+L"/3";
                if(z==Donate)label=L"Donate  "+to_wstring(2-p.donations)+L"/2";
                if(z==Expansion && p.wide)label=L"Hủy · "+to_wstring(p.wide)+L" ván";
                txt(x+53,704,124,45,label,z>=ResetSpeed?16:18,white,700);
                wstring status=to_wstring(cost[z]);
                if(active)status=z==Flash || z==CurveShot || (z==Dash && p.fx[z]<=.25f)?L"»":to_wstring(int(std::ceil(p.fx[z])))+L"s";
                if(z==Magnet && p.magnetWaiting)status=L"Chờ";
                if(cooling){
                    int tenth=(p.frostCooldown+23)/24;
                    status=to_wstring(tenth/10)+L","+to_wstring(tenth%10);
                    fill(box(x+5,747,215.f*p.frostCooldown/frostRestSteps,3),gray,1);
                }
                if(z==CurveShot && active){
                    int tenths=std::min(40,int(p.fx[z]*10+.0001f));
                    status=to_wstring(tenths/10)+L","+to_wstring(tenths%10);
                    fill(box(x+5,747,215*p.fx[z]/life[z],3),skills[z].color,1);
                }
                if(preview)status=L"»";
                if(z==Dash && active && f.windingShot(me())>=0)status=L"»";
                if(release){
                    int tenth=clamp(int(std::ceil(p.fx[z]*10-.0001f)),1,50);
                    status=to_wstring(tenth/10)+L","+to_wstring(tenth%10);
                    fill(box(x+5,747,215*p.fx[z]/5,3),skills[Magnet].color,1);
                }else if(active && (z==Frost || z==Magnet || z==PowerShot)){
                    fill(box(x+5,747,215*p.fx[z]/life[z],3),skills[z].color,1);
                }
                if(z==Gamble && p.wager && active)status=p.wager>0?L"+60":L"−15";
                if(z==Donate && p.drainRounds)status=to_wstring(p.drainRounds)+L"v";
                if(z==AllIn && (ok || active))status=active?L"»":to_wstring(int(p.charge));
                if(z==Expansion && p.wide)status=L"×";
                if(p.silent)status=to_wstring((p.silent+239)/240)+L"s";
                txt(x+177,704,39,45,status,17,active||ok?lime:gray,750,center);
            }
            if(p.silent)txt(449,673,462,29,L"SILENCE   ·   Khóa kỹ năng",17,skills[Silence].color,850,center);
            const Rect meter=box(449,760,462,22);
            const int rage=clamp(int(p.charge),0,int(p.capacity()));
            const wstring label=to_wstring(rage)+L"/"+to_wstring(int(p.capacity()));
            fill(meter,0x273852,7);
            text(meter,label,15,white,800,center);
            if(rage>0){
                // Đổi màu chữ đúng tại mép phần nộ đã tích để đọc rõ cả khi thanh đầy một nửa.
                Rect filled=meter;
                filled.right=meter.left+(meter.right-meter.left)*rage/p.capacity();
                target->PushAxisAlignedClip(filled,D2D1_ANTIALIAS_MODE_ALIASED);
                fill(meter,lime,7);
                if(p.bonus>0){
                    Rect pink=filled;
                    pink.left=std::max(meter.left,filled.right-462*p.bonus/p.capacity());
                    fill(pink,skills[Donate].color,0);
                }
                text(meter,label,15,ink,800,center);
                target->PopAxisAlignedClip();
            }
        }else txt(470,696,420,60,spectator()?L"ĐANG XEM":L"Rê chuột để đánh trả",20,gray,700,center);
    }
    void game(float clock){
        bool guest=lan.mode==Lan::Guest;
        auto c=cfg();
        Frame f=guest?visualFrame:match.view();
        int phase=guest?lan.snap.phase:match.phase;
        float timer=guest?lan.snap.timer:match.timer;
        int scorer=guest?lan.snap.scorer:match.scorer;
        float punch=reduced?0:std::max(hit,0.f)*std::sin(91*clock)*5;
        float intro=phase==Serve && !reduced?clamp((timer-.65f)*1.1f,0.f,1.f):0;
        a.camera(680+punch,384,(1.06f-.1f*intro)*W/f.width(),.92f-.18f*intro,-intro*.09f,.000185f,court());
        // Khách LAN thấy ngay vị trí chuột. Chủ phòng vẫn tính va chạm và điểm.

        if(guest && !spectator() && moved && !f.side[1].blink && (phase==Live || phase==Serve)){
            V from=f.side[1].p,to=Match::padBound(f,lan.target,1,f.edge(c.map()),phase==Serve);
            float fraction=phase==Serve?1.f:Match::firstTouch(f,from,to,0,f.side[1].ignoreMask(),1).time;
            f.side[1].p=from+(to-from)*fraction;
            if(int j=f.held(1);j>=0){
                f.side[1].p=Match::carrying(f.side[1].p,1,f.radius(f.puck[j]),f.side[1].radius());
                f.puck[j].p=Match::socketPos(f,1,j);
            }
        }
        a.board(c.map(),f,clock,intro>0?0:scale);
        if(phase==Serve || f.serveGuard){
            a.disc({500,M},centerRadius,cyan,.06f);
            a.loop({500,M},centerRadius,cyan,3,.78f);
            for(int j=1;j<f.count;++j)a.loop({500,M+(j==1?-98.f:98.f)},f.radius(f.puck[j])+28,cyan,2,.55f);
        }
        effects(f,clock);
        bool middle=overview && radar.y<85 && radar.x<785 && radar.x+radarW>575;
        for(int i:{0,1}){
            bool onRight=a.view.side(i)==1;
            Color col=color(i);
            playerHud(f,c,i,onRight?880:80,col);
            int value=c.mode==5?5-f.side[1-i].score:f.side[i].score;
            txt(middle?(onRight?784:480):(onRight?712:544),3,104,85,to_wstring(value),55,col,900,center);
        }
        if(!middle)txt(650,2,60,78,c.mode==5?L"♥":L":",29,white,800,center);
        btn(Pause,1292,23,54,49,L"Ⅱ",false,18);
        lowerHud(f,c,phase);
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
            if(!spectator())btn(Skip,508,119,344,43,L"Phát lại    /    "+keyText(Deflect)+L" để bỏ qua",true,16);
            else txt(568,111,224,53,L"PHÁT LẠI",21,lime,850,center);
        }
        if(paused){
            buttons.clear();fill(box(0,0,1360,800),base,0,.68f);
            float x=439;
            if(overview && radar.y<607 && radar.y+radarH>215 && radar.x<921 && radar.x+radarW>439)
                x+=radar.x+radarW/2>680?-360:360;
            panel(box(x,169,482,512));
            txt(x+12,174,458,37,wstring(rules[c.mode])+L"   ·   "+to_wstring(c.limit())+
                (c.mode==5?L" mạng":L" bàn")+L"   ·   "+tempos[c.tempo],16,gray,650,center);
            txt(x+16,232,450,54,solo?L"Tạm dừng":L"Trận LAN vẫn tiếp diễn",30,white,750,center);
            txt(x+16,285,450,26,overview?L"Kéo minimap để đổi vị trí":L"Nhấn "+keyText(Radar)+L" để hiện minimap",17,gray,550,center);
            btn(Resume,x+35,327,413,61,L"Tiếp tục",true);
            btn(Mute,x+35,405,413,61,audio.muted?L"Bật âm thanh":L"Tắt âm thanh");
            btn(ExitGame,x+35,483,413,61,L"Rời trận");
            wstring note=L"["+keyText(Radar)+(overview?L"]  Ẩn minimap":L"]  Hiện minimap");
            if(!guest)note+=L"      ["+keyText(Playback)+(match.replay?L"]  Tắt phát lại":L"]  Bật phát lại");
            txt(x+16,550,450,44,note,16,lime,700,center);
            txt(x+12,600,458,36,L"Rally ×"+to_wstring(f.rally)+L"    ·    Sân kế   "+arenas[c.next()],17,white,650,center);
            if(c.powers() && !spectator()){
                auto g=gear(me());
                txt(x+12,634,458,34,keyText(0)+L"    "+wstring(names[g.skill[0]])+L"         "+keyText(1)+L"    "+names[g.skill[1]],16,gray,700,center);
            }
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
            float x=court().side(i)?693:134;auto& s=f.side[i];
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
    void networkHud(){
        if(lan.stalled()){
            fill(box(403,301,554,112),base,16,.96f);
            txt(410,312,540,45,L"Đang nối lại trận LAN",24,gold,800,center);
            int leftSec=std::max(0,int(roomGraceMs)-int(lan.silence())+999)/1000;
            txt(410,357,540,38,L"Giữ phòng thêm "+to_wstring(leftSec)+L" giây",18,white,650,center);
        }
        if(!netPanel)return;
        const auto& n=lan.stats;
        float y=page==Play?97.f:132.f;
        fill(box(222,y,916,38),base,10,.96f);
        auto ms=[](unsigned v){return to_wstring(v)+L" ms";};
        wstring data[]={
            lan.mode==Lan::Host?L"HOST":spectator()?L"XEM":L"KHÁCH",
            L"Ping "+(n.measured?ms(n.rtt):L"—"),
            L"Jitter "+ms(unsigned(std::round(n.jitter))),
            L"Hụt ~"+to_wstring(int(std::round(n.loss)))+L"%",
            to_wstring(n.rate)+L" gói/s",
            to_wstring(n.tps)+L" TPS",
            L"Chờ "+ms(lan.silence()),
            L"Loại "+to_wstring(n.invalid)};
        for(int i=0;i<8;++i)
            txt(224+114*i,y,114,38,data[i],15,!i?cyan:(i==3 && n.loss>1)||(i==6 && lan.stalled())?gold:white,650,center);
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
        case Changelog:changelog();break;
        case Practice:practice(clock);break;
        case Opponents:opponents(clock);break;
        case Create:configuration(clock);break;
        case Find:find();break;
        case Waiting:waiting(clock);break;
        case Passives:passivePanel(false);break;
        case DraftRoom:
            if(lan.snap.draft.complete() && !spectator())passivePanel(true);
            else draftRoom(clock);
            break;
        case Play:game(clock);break;
        case Score:result();break;
        case Help:guide();break;
        case Options:options();break;
        case Bindings:bindings();break;
        case Locker:locker(clock);break;
        case Skills:skillPanel();break;
        }
        if(!solo && (page==Play || page==Waiting))networkHud();
        if(lan.mismatch()){
            float y=page==Play?92.f:4.f;
            fill(box(938,y,359,35),0x382710,9,.97f);
            txt(938,y,359,35,L"Chủ phòng dùng bản game khác bạn",16,0xffd184,750,center);
        }
        if(toast>0 && page!=Bindings){
            fill(box(358,616,644,57),0x0a1020,14,.96f);
            txt(358,616,644,57,msg,18,lime,700,center);
        }
        if(showFps)txt(6,3,72,34,to_wstring(fps)+L" FPS",14,lime,700);
    }
    void key(int k){
        k=normalized(k);
        if(page==Bindings && binding>=0){
            if(k==VK_ESCAPE){binding=-1;toast=0;return;}
            if(!allowed(k)){notice(L"Phím này chưa hỗ trợ. Nhấn Esc để hủy.");return;}
            auto found=std::find(keys.begin(),keys.end(),k);
            int slot=binding,other=int(found-keys.begin());
            if(found!=keys.end())*found=keys[slot];
            keys[slot]=k;binding=-1;focus=BindKey+slot;
            wstring result=wstring(titles[slot])+L"  →  "+keyText(slot);
            if(other<KeyCount && other!=slot)result+=L"     ·     "+wstring(titles[other])+L"  →  "+keyText(other);
            notice(result);saveKeys();return;
        }
        if(k==VK_ESCAPE){if(edit)edit=0;else action(Back);return;}
        if(page==Options || page==Bindings){
            if(k==VK_TAB && !buttons.empty()){
                int n=int(buttons.size()),i=0;
                while(i<n && buttons[i].op!=focus)++i;
                focus=buttons[(i==n?(shiftDown?n-1:0):(i+n+(shiftDown?-1:1))%n)].op;return;
            }
            if(k==VK_LEFT || k==VK_RIGHT){
                int d=k==VK_RIGHT?1:-1;
                if(focus==GameTab || focus==MediaTab || focus==OpenKeys || !focus){
                    int tab=page==Bindings?2:settingsTab==MediaTab?1:0;
                    constexpr int ids[]={GameTab,MediaTab,OpenKeys};
                    action(ids[(tab+d+3)%3]);
                }else if(page==Options && (focus==GuideLength || focus==Cap || focus==MapPos || focus==Sfx))action(focus,d);
                else if(page==Bindings && focus>=BindKey && focus<BindKey+int(KeyCount))
                    focus=BindKey+(focus-BindKey+6)%12;
                return;
            }
            if((k==VK_RETURN || k==VK_SPACE) && focus){action(focus);return;}
        }
        if(!edit && (page==Play || page==Waiting) && k==keys[Network]){
            if(solo)notice(L"Đấu với máy · Không có kết nối LAN");
            else netPanel=!netPanel;
            return;
        }
        if(page==Play && k==keys[ScreenKey] && hwnd){toggleFullscreen();return;}
        if(edit){
            if(k==VK_RETURN)edit=0;
            if(k==VK_BACK && !field(edit).empty())field(edit).pop_back();
            return;
        }
        if(page==Changelog && k!=VK_TAB && k!=VK_RETURN && k!='M'){
            if(k==VK_UP || k==VK_LEFT || k==VK_PRIOR){chapter=std::max(0,chapter-1);}
            else if(k==VK_DOWN || k==VK_RIGHT || k==VK_NEXT){chapter=std::min(changeCount-1,chapter+1);}
            else if(k==VK_HOME)chapter=0;
            else if(k==VK_END)chapter=changeCount-1;
            else if(k==VK_SPACE && focus){action(focus);return;}
            else if(k==VK_F3){action(Back);return;}
            else return;
            focus=ChangeTab+chapter;return;
        }
        if(page==Opponents){
            if(k>='1' && k<='5' && !pick.roll){setLevel(k-'0');focus=Strength;return;}
            if(focus==Strength && (k==VK_LEFT || k==VK_RIGHT)){
                setLevel(pick.level+(k==VK_LEFT?-1:1));return;
            }
            if(k==VK_LEFT || k==VK_RIGHT || k==VK_UP || k==VK_DOWN){
                int j=focus>=BotCard?focus-BotCard:pick.bot;
                int step=k==VK_LEFT?-1:k==VK_RIGHT?1:4;
                focus=BotCard+(j+step+botCount)%botCount;return;
            }
            if(k==VK_RETURN || k==VK_SPACE){
                action(focus && focus!=Strength?focus:ApplyBot);return;
            }
        }
        if(gridOpen() && (k==VK_PRIOR || k==VK_NEXT || k==VK_HOME || k==VK_END)){
            scrollGrid(k==VK_HOME?0:k==VK_END?lastGridRow():gridFirst+(k==VK_NEXT?1:-1));return;
        }
        if(page==Skills){
            int j=previewSkill;
            if(k==VK_LEFT || k==VK_RIGHT || k==VK_UP || k==VK_DOWN){
                int dir=k==VK_LEFT?-1:k==VK_RIGHT?1:k==VK_UP?-4:4;
                if(k==VK_UP && j<4)previewSkill=j+4*((skillCount-1-j)/4);
                else if(k==VK_DOWN && j+4>=skillCount)previewSkill=j%4;
                else previewSkill=(j+skillCount+dir)%skillCount;
                reveal(previewSkill);focus=Card+previewSkill;previewStart=t;return;
            }
            if(k==keys[0] || k==keys[1]){action(k==keys[0]?PowerQ:PowerE);return;}
            if(k==VK_RETURN || k==VK_SPACE){
                action(focus==Back || focus==PowerQ || focus==PowerE?focus:Card+j);return;
            }
        }
        if((page==Passives || (page==DraftRoom && lan.snap.draft.complete() && !spectator()))){
            if(k==VK_LEFT || k==VK_RIGHT || k==VK_UP || k==VK_DOWN){
                int cur=focus>=PassiveCard?focus-PassiveCard:kit.passive;
                focus=PassiveCard+(cur+passiveCount+(k==VK_LEFT?-1:k==VK_RIGHT?1:k==VK_UP?-5:5))%passiveCount;
                return;
            }
            if((k==VK_RETURN || k==VK_SPACE) && focus>=PassiveCard){
                action(focus);if(page==DraftRoom)focus=ConfirmDraft;return;
            }
        }
        if(page==DraftRoom){
            if(lan.snap.draft.complete() && (k==keys[0] || k==keys[1])){draftAction(SwapDraft);return;}
            if(myTurn() && (k==VK_LEFT || k==VK_RIGHT || k==VK_UP || k==VK_DOWN)){
                int j=focus>=DraftCard?focus-DraftCard:0;
                int dir=k==VK_LEFT?-1:k==VK_RIGHT?1:k==VK_UP?-6:6;
                j=(j+dir+skillCount)%skillCount;
                while(lan.snap.draft.find(j)>=0)j=(j+(dir<0?-1:1)+skillCount)%skillCount;
                reveal(j);focus=DraftCard+j;return;
            }
            if((k==VK_RETURN || k==VK_SPACE) && focus!=Back){
                if(focus>=DraftCard && chosen!=focus-DraftCard)draftAction(focus);
                else draftAction(focus==SwapDraft?SwapDraft:ConfirmDraft);
                return;
            }
        }
        if(page==Waiting && (k==keys[0] || k==keys[1])){action(k==keys[0]?PowerQ:PowerE);return;}
        if(page!=Play && k==VK_F11 && hwnd){toggleFullscreen();return;}
        if(k==keys[SoundKey] && (page==Play || page==Waiting)){action(Mute);return;}
        if(k=='M' && page!=Play && page!=Waiting){action(Mute);return;}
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
            if(k==VK_F3)action(OpenChanges);
        }else if(page==Practice || page==Create){
            if(k==VK_RETURN)action(Go);
            if(k==VK_LEFT || k==VK_RIGHT)action(Arena,k==VK_RIGHT?1:-1);
        }else if(page==Play){
            if(k==keys[Guide])action(GuideLength);
            if(k==keys[FrameCap]){action(Cap);prefs.save(L"Rate",rate);notice(L"FPS   ·   "+rateLabel());}
            int adjust=(k==keys[More])-(k==keys[Less]);
            if(adjust && hidden && !spectator()){
                int& gain=padMouse.motion.percent;
                gain=clamp(gain+5*adjust,5,300);prefs.save(L"MouseGain",gain);
                notice(L"Độ nhạy vợt   ·   "+to_wstring(gain)+L"%");
            }
            if(k==keys[Radar])action(MapToggle);
            if(k==keys[Playback])action(ReplayToggle);
            if(k==keys[0] || k==keys[1])cast(k==keys[1]);
            if(k==keys[Deflect] && !paused && !lan.stalled()){
                if((me()?lan.snap.phase:match.phase)==Live)parryInput();else action(Skip);
            }
        }else if(page==Waiting && k==VK_RETURN)action(Ready);
        else if(page==Score && k==VK_RETURN)action(Again);
    }
    LRESULT handle(UINT m,WPARAM w,LPARAM l)override{
        switch(m){
        case WM_INPUT:
            if(GET_RAWINPUT_CODE_WPARAM(w)==RIM_INPUT)padMouse.read(l);
            return DefWindowProcW(hwnd,m,w,l);
        case WM_ENTERSIZEMOVE:case WM_ENTERMENULOOP:
            inSystemMenu=true;padMouse.release(hwnd,false);break;
        case WM_EXITSIZEMOVE:case WM_EXITMENULOOP:
            inSystemMenu=false;break;
        case WM_MOVE:case WM_SIZE:
            if(padMouse.active && !padMouse.center(hwnd))padMouse.release(hwnd,false);
            break;
        case WM_ACTIVATE:
            if(LOWORD(w)==WA_INACTIVE)padMouse.release(hwnd,false);
            break;
        case WM_CANCELMODE:case WM_CLOSE:padMouse.release(hwnd,false);break;
        case WM_CHAR:
            if(edit && w>=32 && w<0xd800 && field(edit).size()<16){
                if(edit!=Ip || (w>='0' && w<='9') || w=='.')field(edit)+=wchar_t(w);
            }
            return 0;
        case WM_SYSKEYDOWN:
            if(w!=VK_F10 || (l&(1LL<<29)))break;
            [[fallthrough]];
        case WM_KEYDOWN:
            if(w==VK_SHIFT)shiftDown=true;
            if(!(l&(1LL<<30)))key(int(w));
            return 0;
        case WM_KEYUP:if(w==VK_SHIFT)shiftDown=false;break;
        case WM_MOUSEWHEEL:
            if(gridOpen()){
                gridWheel+=GET_WHEEL_DELTA_WPARAM(w);
                scrollGrid(gridFirst-gridWheel/WHEEL_DELTA);
                gridWheel%=WHEEL_DELTA;return 0;
            }
            if(page==Changelog){
                wheelDelta+=GET_WHEEL_DELTA_WPARAM(w);
                chapter=clamp(chapter-wheelDelta/WHEEL_DELTA,0,changeCount-1);
                wheelDelta%=WHEEL_DELTA;focus=0;return 0;
            }
            break;
        case WM_MOUSEMOVE:
            focus=0;
            if(gridDrag){dragGrid();return 0;}
            if(dragLevel){dragStrength();return 0;}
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
            if(page==Play && !hidden && !paused && !spectator()){
                pointerAim=mouse();moved=true;
            }
            return 0;
        case WM_LBUTTONDOWN:
            if(gridOpen() && (inside(gridArea(),mouse()) || inside(gridBar(),mouse()))){
                gridDrag=true;gridTrack=inside(gridBar(),mouse());
                grabGridY=mouse().y;grabRow=gridFirst;focus=0;pressed=gridTrack?0:hover();
                if(gridTrack){
                    auto r=gridBar();
                    float pos=(grabGridY-r.top)*(lastGridRow()+visibleRows())/(r.bottom-r.top);
                    if(pos<gridFirst || pos>gridFirst+visibleRows()){
                        scrollGrid(gridFirst+(pos<gridFirst?-1:1));grabRow=gridFirst;
                    }
                }
                SetCapture(hwnd);return 0;
            }
            if(page==Opponents && hover()==Strength && !pick.roll){
                focus=Strength;dragLevel=true;SetCapture(hwnd);dragStrength();return 0;
            }
            if(page==Play && !paused && !hover() && !spectator()){parryInput();return 0;}
            if(page==Play && paused && overview && inside(mapArea(),mouse())){
                pressed=focus=0;grab={mouse().x-radar.x,mouse().y-radar.y};
                dragMap=true;SetCapture(hwnd);return 0;
            }
            pressed=hover();focus=0;edit=0;return 0;
        case WM_LBUTTONUP:{
            if(gridDrag){
                int op=pressed;pressed=0;gridDrag=false;
                if(GetCapture()==hwnd)ReleaseCapture();
                if(op && op==hover() && std::abs(mouse().y-grabGridY)<9)action(op);
                return 0;
            }
            if(dragLevel){dragStrength();dragLevel=false;ReleaseCapture();return 0;}
            if(dragMap){endDrag();return 0;}
            int n=pressed;pressed=0;if(n && n==hover())action(n);return 0;
        }
        case WM_RBUTTONUP:{int n=hover();if((n>=Arena && n<=Burst) || (n>=LobbyMap && n<=LobbyTempo) || n==Sfx || n==Cap || n==MapPos || n==GuideLength)action(n,-1);return 0;}
        case WM_CAPTURECHANGED:gridDrag=false;dragLevel=false;endDrag();break;
        case WM_KILLFOCUS:if(gridDrag){gridDrag=false;ReleaseCapture();}padMouse.release(hwnd,false);if(dragLevel){dragLevel=false;ReleaseCapture();}shiftDown=false;endDrag();pressed=0;if(page==Play && solo && !testing)paused=true;break;
        case WM_SETCURSOR:
            if(page==Play && paused && overview && (dragMap || inside(mapArea(),mouse()))){SetCursor(LoadCursorW(nullptr,IDC_SIZEALL));return TRUE;}
            break;
        }
        return Window::handle(m,w,l);
    }
    int run(int mode,wstring args){
        testing=args.find(L"--loopback-test")!=wstring::npos;lan.loop=testing;
        padMouse.motion.percent=clamp(prefs.read(L"MouseGain",60),5,300);
        int ticks=prefs.read(L"GuideTicks");
        arrows.fixedTicks=ticks==3 || ticks==6 || ticks==9?ticks:0;
        match.setReplay(prefs.read(L"GoalReplay",0)!=0);
        overview=prefs.read(L"Radar",1)!=0;preset=clamp(prefs.read(L"RadarPreset"),0,5);
        radar=preset<5?places[preset]:Point{clamp(float(prefs.read(L"RadarX",587)),0.f,1360-radarW),clamp(float(prefs.read(L"RadarY",5)),0.f,800-radarH)};
        kit.skill[0]=prefs.read(L"Q");kit.skill[1]=prefs.read(L"E",1);
        kit.passive=clamp(prefs.read(L"Passive",Spammer),0,int(passiveCount)-1);
        kit.skin=prefs.read(L"Skin");kit.trail=prefs.read(L"Trail");kit.burst=prefs.read(L"Burst");
        if(!safe(kit) || kit.skill[0]==kit.skill[1]){kit={};kit.passive=Spammer;}
        rate=clamp(prefs.read(L"Rate",3),0,rateCount-1);showFps=prefs.read(L"FPS");reduced=prefs.read(L"Reduced");
        audio.muted=prefs.read(L"Mute") || args.find(L"--mute")!=wstring::npos;
        audio.volume=clamp(prefs.read(L"Volume",60),10,100);audio.music=prefs.read(L"Music",1);
        setup.first=clamp(prefs.read(L"First"),0,9);setup.goals=clamp(prefs.read(L"Goals",1),0,3);
        difficulty=clamp(prefs.read(L"BotLevel",3),1,5);
        randomBot=prefs.read(L"RandomBot")!=0;randomLevel=prefs.read(L"RandomLevel")!=0;
        setup.bot=clamp(prefs.read(L"Bot"),0,botCount-1);setup.mode=clamp(prefs.read(L"Mode",1),0,5);
        setup.tempo=clamp(prefs.read(L"Tempo"),0,1);
        scaleBot=prefs.read(L"AdaptiveBot",0)!=0;
        fairPlay=prefs.read(L"FairPlay",1)!=0;banPick=prefs.read(L"BanPick",0)!=0;
        singleRound=clamp(prefs.read(L"Round"),0,999999)%30;
        wchar_t n[17]{};GetPrivateProfileStringW(L"PuckRush",L"Nick",L"Player",n,17,prefs.path.c_str());nick=n;
        match.rng.seed(nonce());vsync=false;
        if(!open(L"PixelDeckPuckRush",L"Puck Rush",1330,831,910,585,mode))return 1;
        rawReady=padMouse.setup(hwnd);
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
            int hz=renderLimit(IsIconic(hwnd));
            next=hz?std::max(Clock::now(),next+std::chrono::nanoseconds(1000000000/hz)):Clock::now();
        }
        padMouse.release(hwnd,true);
        if(timer)CloseHandle(timer);
        return 0;
    }
};
}
#ifndef PUCK_RUSH_TRAILER
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int mode){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    int code=Rush().run(mode,args);
    CoUninitialize();return code;
}
#endif
