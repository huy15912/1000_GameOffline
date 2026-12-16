// Bản thử chuột tương đối và va chạm, tách khỏi bản chơi chính.
#define PUCK_RUSH_CONTACT_LAB
#include "../src/rush/lab_puck.hpp"
#include "../src/rush/sound.hpp"
#include "../src/rush/lab_mouse.hpp"
#include <fstream>
#include <charconv>
#include <sstream>
#include <cstdio>

namespace {
using namespace rush;
constexpr int rates[]={60,90,120,144,165,240};
constexpr char columns[]="tick,run,step,frame,remaining,tempo,hz,mouse_x,mouse_y,aim_x,aim_y,"
    "pad_start_x,pad_start_y,pad_at_contact_x,pad_at_contact_y,pad_x,pad_y,pad_vx,pad_vy,"
    "disc_start_x,disc_start_y,disc_at_contact_x,disc_at_contact_y,disc_x,disc_y,"
    "in_vx,in_vy,out_vx,out_vy,final_vx,final_vy,spin,momentum,press_before,press_after,"
    "sweep,toi,nx,ny,gap,pinch,rail,release_s,hit,wall,repeat_hit,reverse_hit,";
const std::string iframeColumns=std::string(columns)+"iframe_before,iframe_after,blocked,";
const std::string rawColumns=iframeColumns+"raw_dx,raw_dy,gain_pct,";
const std::string header=rawColumns+"hit_radius,visual_radius,mark\n";

void restart(Match& m,int tempo){
    m=Match{};
    m.begin({0,0,0,1,0,tempo},{},{},false);
    m.phase=Live;
    m.f.growPuck=tempo==1;
    m.f.puck[0].v={-serveSpeed,0};
}
struct Recorder{
    fs::path folder;
    wstring name;
    std::ofstream out;
    std::deque<std::string> recent;
    int tick=0,run=0,step=0,marks=0,hits=0,blocks=0;
    bool uninterrupted=false;
    bool start(fs::path dir){
        folder=dir;
        std::error_code ec;fs::create_directories(dir,ec);
        if(ec)return false;
        SYSTEMTIME now;GetLocalTime(&now);
        wchar_t id[100];
        swprintf(id,100,L"rush-%04u%02u%02u-%02u%02u%02u-%lu",now.wYear,now.wMonth,now.wDay,
                 now.wHour,now.wMinute,now.wSecond,GetCurrentProcessId());
        name=id;
        out.open(folder/(name+L".csv"),std::ios::binary);
        out<<header<<std::flush;
        return out.good();
    }
    void reset(){++run;step=0;hits=blocks=0;uninterrupted=false;out.flush();}
    bool mark(){
        if(recent.empty())return false;
        ++marks;
        // Ghi lại số mốc ở dòng cuối của đoạn trích. Tick dùng để đối chiếu với bản đầy đủ.
        std::ofstream clip(folder/(name+L"-mark-"+to_wstring(marks)+L".csv"),std::ios::binary);
        clip<<header;
        for(size_t i=0;i+1<recent.size();++i)clip<<recent[i];
        auto& last=recent.back();
        clip<<last.substr(0,last.rfind(',')+1)<<marks<<'\n';
        clip.close();out.flush();
        return clip.good()&&out.good();
    }
    void record(const Match& m,V oldDisc,bool pressing,Point mouse,int frame,int remaining,int rate,V raw,int gain){
        auto& d=m.f.puck[0];auto& p=m.f.side[0];auto& q=m.sample;auto& touch=m.touch[0];
        bool wall=m.f.serial!=q.serial && m.f.noise==1;
        bool repeat=q.hit&&uninterrupted;
        bool reverse=q.hit&&q.incoming.x>0&&q.outgoing.x<0;
        if(q.hit){uninterrupted=true;++hits;}
        if(q.blocked)++blocks;
        if(wall)uninterrupted=false;
        V delta=q.disc-q.pad;
        V n=touch.disc==0?touch.normal:delta.unit();
        char line[1600];char* cur=line;
        auto put=[&](auto v){
            auto result=std::to_chars(cur,line+sizeof(line)-1,v);
            if(result.ec!=std::errc{})throw std::runtime_error("CSV");
            cur=result.ptr;*cur++=',';
        };
        auto pair=[&](V v){put(v.x);put(v.y);};
        put(++tick);put(run);put(++step);put(frame);put(remaining);put(m.cfg.tempo);put(rate);
        put(mouse.x);put(mouse.y);pair(m.aim[0]);pair(m.previous[0]);pair(q.pad);pair(p.p);pair(p.v);
        pair(oldDisc);pair(q.disc);pair(d.p);pair(q.incoming);pair(q.outgoing);pair(d.v);
        put(d.spin);put(d.momentum);put(int(pressing));put(int(m.pressing[0][0]));
        put(int(touch.disc==0));put(touch.time);pair(n);put((d.p-p.p).len()-p.radius()-m.f.radius());
        put(m.pinch[0]);put(m.release[0].rail);put(std::max(0.f,m.release[0].time));
        put(int(q.hit));put(int(wall));put(int(repeat));put(int(reverse));
        put(q.protectedTicks);put(m.grace.left(0,0));put(int(q.blocked));
        pair(raw);put(gain);put(m.f.radius());put(m.f.visualRadius());put(marks);
        cur[-1]='\n';
        recent.emplace_back(line,cur);if(recent.size()>6*240)recent.pop_front();
        out<<recent.back();
        if(tick%120==0)out.flush();
    }
};
// Đọc lại log đầy đủ và phát lại đúng đích chuột, số bước nội suy từng khung.
// Xác nhận trùng cả vị trí lẫn hướng đĩa sau mỗi bước.
int verify(const fs::path& file){
    std::ifstream in(file);std::string row;
    if(!std::getline(in,row))return 2;
    const bool legacy=row==std::string(columns)+"mark";
    const bool sized=row+"\n"==header;
    const bool relative=sized||row==rawColumns+"mark";
    if(!legacy&&!relative&&row!=iframeColumns+"mark")return 2;
    Match m;int run=0,total=0;
    while(std::getline(in,row)){
        std::replace(row.begin(),row.end(),',',' ');
        std::istringstream input(row);float v[56]{};
        for(int k=0;k<(legacy?48:sized?56:relative?54:51);k++)if(!(input>>v[k]))return 3;
        if(v[1]!=run){
            run=int(v[1]);restart(m,int(v[5]));m.useGrace=!legacy;m.relativePad=relative;
            if(!sized)m.f.growPuck=false;
        }
        if(relative){
            m.aim[0]=LabMotion::target(m.f.side[0].p,{v[50],v[51]},int(v[52]));
            if(m.aim[0].x!=v[9]||m.aim[0].y!=v[10])return 6;
        }else m.aim[0]={v[9],v[10]};
        m.step(relative?1:int(v[4]));
        auto p=m.f.side[0].p;auto& d=m.f.puck[0];
        if(v[0]!=++total||p.x!=v[15]||p.y!=v[16]||d.p.x!=v[23]||d.p.y!=v[24]||
           d.v.x!=v[29]||d.v.y!=v[30]||int(m.sample.hit)!=v[43]||m.phase!=Live)return 4;
        if(!legacy&&(m.sample.protectedTicks!=v[47]||m.grace.left(0,0)!=v[48]||m.sample.blocked!=v[49]))return 5;
        if(sized&&(m.f.radius()!=v[53]||m.f.visualRadius()!=v[54]))return 7;
    }
    return total?0:5;
}
struct Lab:Window{
    Match m;Art a;PuckGuide guide;Sound audio;Recorder log;
    LabMouse mouse;
    bool moved=false,paused=true,reduced=false,failed=false;
    double bank=0;
    int frame=0,tempo=1,rate=3;
    float clock=0,kick=0,toast=0;
    wstring note;
    std::deque<V> trail;
    float logicalScale(float w,float h)const override{return std::min(w/1360,h/800);}
    void discardImages()override{a=Art{};}
    bool hidePointer()const override{return mouse.active;}
    void pause(bool restore=true){
        mouse.release(hwnd,restore);
        paused=true;bank=0;log.out.flush();
    }
    void resume(){
        if(failed||!paused)return;
        if(!mouse.capture(hwnd)){
            note=L"Không khóa được chuột. Nhấp lại để thử.";toast=2;
            return;
        }
        moved=true;paused=false;bank=0;
    }
    void reset(){
        restart(m,tempo);log.reset();trail.clear();bank=0;kick=0;
        clock=0;m.relativePad=true;mouse.clear();
    }
    void advance(int remaining){
        auto& d=m.f.puck[0];V start=d.p;bool pressing=m.pressing[0][0];
        V raw=mouse.motion.take(remaining);
        m.aim[0]=LabMotion::target(m.f.side[0].p,raw,mouse.motion.percent);
        // Đã chia độ dời cho từng tick, không nội suy lần thứ hai tới đích cố định.
        m.step(1);
        log.record(m,start,pressing,a.proj(m.aim[0]),frame,remaining,rates[rate],raw,mouse.motion.percent);
        if(!log.out.good()){failed=true;pause();}
        trail.push_back(d.p);if(trail.size()>9)trail.pop_front();
        if(m.sample.hit||m.sample.serial!=m.f.serial){
            kick=.38f;
            audio.play(m.sample.hit?Sound::Hit:Sound::Wall,m.f.force);
        }
    }
    void update(float delta){
        toast-=delta;
        if(paused||!moved||failed)return;
        clock+=delta;kick-=delta;++frame;
        bank+=delta;
        int remaining=int(bank/dt);
        while(remaining>0&&!failed){bank-=dt;advance(remaining--);}
    }
    void draw()override{
        target->Clear(D2D1::ColorF(0x080d17u));
        target->SetTransform(Art::Mat::Translation(width*.5f-680,height*.5f-400)*Art::Mat::Scale(scale,scale));
        gradient(box(0,0,1360,800),0x101c31,0x070b14);
        a.set(target);
        float punch=reduced?0:std::max(kick,0.f)*std::sin(91*clock)*5;
        a.camera(680+punch,384,1.06f,.92f,0,.000185f);
        a.board(0,m.f,clock,scale);
        auto& d=m.f.puck[0];
        guide.paint(a,m,trail);
        text(box(64,21,330,54),L"Chuột   −   "+to_wstring(mouse.motion.percent)+L"%   +",22,cyan,800,left);
        text(box(400,22,560,52),wstring(tempos[tempo])+L"    /    "+to_wstring(rates[rate])+L" FPS    /    "+to_wstring(log.hits)+L" cú đánh",19,gray,650);
        text(box(953,22,340,52),failed?L"Lỗi ghi log":paused?L"Đã dừng":L"●   Ghi log   /   "+to_wstring(log.marks)+L" mốc",20,failed?hot:lime,750,right);
        if(paused||failed){
            fill(box(360,312,640,145),0x080d17,20,.96f);
            text(box(360,327,640,53),failed?L"Lỗi ghi file, hãy kiểm tra ổ đĩa":moved?L"Nhấp trái hoặc Space để tiếp tục":L"Nhấp trái hoặc Space để bắt đầu",26,white,750);
            text(box(360,386,640,44),L"Space thả chuột     /     Phím − và + chỉnh độ nhạy",19,gray,600);
        }
        text(box(66,64,300,32),L"I-frame chặn   "+to_wstring(log.blocks),16,gray,600,left);
        text(box(955,64,338,32),L"F7   Mũi tên   ·   "+(guide.fixedTicks?to_wstring(guide.fixedTicks)+L" tick":wstring(L"Tự động")),16,gray,600,right);
        fill(box(82,710,265,55),0x1b2c41,13);
        text(box(82,710,265,55),L"Chuột phải   ·   Đánh dấu",18,cyan,750);
        text(box(363,710,738,55),L"R   Giao lại       T   Đổi nhịp       F6   FPS       Space   Dừng       Esc   Thoát",18,gray,600);
        text(box(1100,710,175,55),to_wstring(int(d.v.len()))+L" px/s",22,white,750,right);
        if(toast>0){
            fill(box(444,611,472,51),0x080d17,13,.95f);
            text(box(444,611,472,51),note,19,lime,700);
        }
    }
    LRESULT handle(UINT msg,WPARAM w,LPARAM l)override{
        if(msg==WM_INPUT){
            if(GET_RAWINPUT_CODE_WPARAM(w)==RIM_INPUT)mouse.read(l);
            return DefWindowProcW(hwnd,msg,w,l);
        }
        if(msg==WM_KILLFOCUS||msg==WM_CANCELMODE||msg==WM_ENTERSIZEMOVE||msg==WM_ENTERMENULOOP||
           (msg==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE)||(msg==WM_SIZE&&w==SIZE_MINIMIZED))pause(false);
        if(msg==WM_CLOSE)pause();
        if((msg==WM_MOVE||msg==WM_SIZE)&&mouse.active&&!mouse.center(hwnd))pause(false);
        if(msg==WM_LBUTTONDOWN&&paused){resume();return 0;}
        bool key=msg==WM_KEYDOWN&&!(l&(1LL<<30));
        if(msg==WM_RBUTTONDOWN||(key&&w==VK_F8)){
            if(!log.tick)return 0;
            bool ok=log.mark();
            note=ok?L"Đã lưu mốc "+to_wstring(log.marks)+L"  ·  "+to_wstring(log.recent.size())+L" bước gần nhất":L"Không thể lưu mốc";
            toast=1.6f;return 0;
        }
        if(key){
            if(w==VK_ESCAPE)PostMessageW(hwnd,WM_CLOSE,0,0);
            if(w==VK_SPACE){if(paused)resume();else pause();}
            int adjust=(w==VK_ADD||w==VK_OEM_PLUS)-(w==VK_SUBTRACT||w==VK_OEM_MINUS);
            if(adjust)mouse.motion.percent=clamp(mouse.motion.percent+5*adjust,5,300);
            if(w=='R')reset();
            if(w=='T'){tempo^=1;reset();}
            if(w==VK_F6)rate=(rate+1)%int(std::size(rates));
            if(w==VK_F7)guide.fixedTicks=(guide.fixedTicks+3)%(PuckGuide::maxTicks+3);
        }
        return Window::handle(msg,w,l);
    }
    int test(){
        if(!log.start(appFolder()/L"lab-test"))return 10;
        for(int side:{-1,1}){
            Match check;restart(check,1);
            check.f.side[0].p=check.aim[0]={120,69};
            auto& d=check.f.puck[0];d.p={side<0?20.f:980.f,M};d.v={side*500.f,0};
            check.step();if(check.phase!=Live||d.v.x*side>=0)return 11;
        }
        int contacts=0,walls=0;
        for(tempo=0;tempo<=1;++tempo){
            reset();
            for(int i=0;i<1500;++i){
                ++frame;
                if(i>=200)mouse.motion.add(47*std::sin(i*.12f),41*std::cos(i*.087f));
                for(int left=1+i%4;left;--left){
                    advance(left);
                    contacts+=m.sample.hit;walls+=m.sample.serial!=m.f.serial;
                    if(m.phase!=Live||failed||m.f.puck[0].p.x<19||m.f.puck[0].p.x>981)return 12;
                }
            }
            if(!log.mark())return 13;
        }
        if(!contacts||!walls||log.recent.size()!=1440)return 14;
        // Rê thẳng lệch tâm ở 60 FPS. Không được sinh chuyển động dọc khi vợt tì vào đĩa.
        tempo=1;rate=0;reset();log.recent.clear();
        mouse.motion.percent=100;
        a.camera(680,384,1.06f,.92f,0,.000185f);
        for(int i=0;i<320;i++){
            if(i%4==0){
                ++frame;
                if(!i)mouse.motion.add(0,1);
                if(i>=216&&i<232)mouse.motion.add(85,0);
            }
            advance(4-i%4);
            if(i>=4&&m.f.side[0].p.y!=M+1)return 15;
            if(m.sample.hit&&m.sample.incoming.x>0&&m.sample.outgoing.x<0)return 16;
        }
        if(!log.hits||!log.mark())return 17;
        log.out.close();
        return verify(log.folder/(log.name+L".csv"));
    }
    int run(int mode){
        Preferences prefs{L"PuckRush"};
        tempo=clamp(prefs.read(L"Tempo",1),0,1);rate=clamp(prefs.read(L"Rate",3),0,5);
        reduced=prefs.read(L"Reduced");audio.music=false;
        audio.volume=clamp(prefs.read(L"Volume",60),10,100);audio.muted=prefs.read(L"Mute")!=0;
        if(!log.start(appFolder()/L"Puck Rush Logs")){
            MessageBoxW(nullptr,L"Không tạo được thư mục Puck Rush Logs cạnh file EXE.",L"Puck Rush Lab",MB_ICONERROR);
            return 1;
        }
        reset();vsync=false;audio.update();
        if(!open(L"PixelDeckContactLab",L"Puck Rush  /  Contact Lab  /  Raw Input",1330,831,910,585,mode))return 2;
        if(!mouse.setup(hwnd)){
            MessageBoxW(hwnd,L"Không đăng ký được Raw Input.",L"Puck Rush Lab",MB_ICONERROR);
            return 3;
        }
        render();
        HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
        auto last=Clock::now(),next=last;
        while(running){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)running=false;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(!running)break;
            auto now=Clock::now();
            if(now<next){
                LARGE_INTEGER wait{};
                wait.QuadPart=-std::max(1LL,std::chrono::duration_cast<std::chrono::nanoseconds>(next-now).count()/100);
                if(timer&&SetWaitableTimer(timer,&wait,0,nullptr,nullptr,FALSE))
                    MsgWaitForMultipleObjectsEx(1,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                else MsgWaitForMultipleObjectsEx(0,nullptr,1,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                continue;
            }
            update(std::min(.08f,std::chrono::duration<float>(now-last).count()));last=now;
            if(!IsIconic(hwnd))render();
            int hz=IsIconic(hwnd)?15:paused?60:rates[rate];
            next=std::max(Clock::now(),next+std::chrono::nanoseconds(1000000000/hz));
        }
        if(timer)CloseHandle(timer);
        log.out.close();return log.out.fail()?3:0;
    }
};
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int mode){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    int result;
    {
        Lab lab;
        wstring cmd=args;
        if(cmd==L"--test")result=lab.test();
        else if(cmd.starts_with(L"--verify ")){
            wstring path=cmd.substr(9);
            if(path.size()>1&&path.front()=='"'&&path.back()=='"')path=path.substr(1,path.size()-2);
            result=verify(path);
        }else result=lab.run(mode);
    }
    CoUninitialize();return result;
}
