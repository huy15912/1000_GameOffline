#include "skybound/art.hpp"
#include "skybound/sound.hpp"
#include <deque>

namespace {
using namespace sky;
constexpr Color navy=0x102f43,deep=0x092338,paper=0xfff8e9,muted=0x445e68,teal=0x12666b,
                accent=0xb63524,skyblue=0xa6ece2,amber=0xffcf69;
enum Button {Launch=1,Fire,Prev,Next,Help,Settings,Audio,PauseGame,Continue,Restart,Home,Close,
             Volume,Melody,Motion,Full,Rate,Fps,Rage};
enum Page {Menu,Aiming,Flying,Summary};
enum Overlay {None,Paused,Guide,Options};
struct Key {Rect rect;int action;};
struct Dust {float x,y,vx,vy,r,life,total;Color color;};
struct Ripple {float x,y,t;Color color;};
struct Message {float x,y,t;wstring label;};
Rect moveBy(Rect r,float dx,float dy){return {r.left+dx,r.top+dy,r.right+dx,r.bottom+dy};}
Rect sq(float x,float y,float size){return box(x-size/2,y-size/2,size,size);}
wstring metres(double distance){return to_wstring(int(distance/10))+L" m";}
constexpr int limits[]={60,90,120,144,165,240};
class Skybound final: public Window {
    Preferences prefs{L"Skybound"};
    Illustration art;
    Sound sound;
    Flight f;
    Page page=Menu;
    Overlay overlay=None,under=None;
    int record=0;
    std::array<float,32> hover{};
    int id=0,focus=-1,pressed=-1,rate=2,measured=0;
    bool modal=false,reduced=false,displayFps=false,recordUp=false;
    bool up=false,down=false,mouseDown=false,keyUp=false,keyDown=false;
    float aimY=360,windX=0,windY=0,aimStart=0,dragStart=0,lastAngle=32;
    double bank=0;
    float age=0,anim=0,fade=0;
    vector<Key> keys;
    std::deque<Point> tail;
    vector<Dust> dust;
    vector<Ripple> rings;
    vector<Message> messages;
    std::mt19937 random{123};
    ComPtr<IDWriteFactory> dw;
    ComPtr<IDWriteTextFormat> logoFont;
    float logicalScale(float w,float h)const override{return std::min(w/1280,h/720);}
    void discardImages()override{art.reset();}
    Point cursor()const{return {pointer.x-width/2+640,pointer.y-height/2+360};}
    Rect view()const{return box(640-width/2,360-height/2,width,height);}
    int hit()const{
        for(auto& k:keys)if(inside(k.rect,cursor()))return k.action;
        return -1;
    }
    bool clickable()const override{return hit()>0;}
    float control(Rect r,int n){
        if(n<=0 || (overlay!=None && !modal))return 0;
        keys.push_back({r,n});
        if(focus==n){
            border(inset(r,-6),deep,16,5);
            border(inset(r,-6),amber,16,3);
        }
        return hover[n];
    }
    Rect key(Rect r,int n,Color background=paper,float radius=16){
        float a=control(r,n);
        float dy=pressed==n?2:-a*2;
        auto b=moveBy(r,0,dy);
        fill(moveBy(b,0,5),deep,radius,.19f);
        fill(b,mix(background,background==paper?0xbceadc:0x197678,a*.83f),radius);
        border(inset(b,.7f),0xffffff,radius,1.2f,.47f);
        return b;
    }
    void small(float x,float y,int action,int glyph,float size=50){
        auto b=key(sq(x,y,size),action,paper,size/2);
        icon(b,wchar_t(glyph),int(size*.422f),navy);
    }
    void button(Rect r,int action,const wstring& s,bool primary=false,int glyph=0,int sz=21){
        auto b=key(r,action,primary?navy:paper);
        Color col=primary?paper:navy;
        if(glyph){
            icon(box(b.left+12,b.top,48,b.bottom-b.top),glyph,21,col);
            b.left+=36;
        }
        text(b,s,sz,col,700);
    }
    void sheet(Rect b){
        fill(moveBy(b,0,13),deep,25,.16f);
        fill(moveBy(b,0,6),deep,24,.13f);
        fill(b,paper,23);
        border(inset(b,6),0xcabfa7,18,1);
    }
    void stripe(float x,float y,int count){
        for(int i=0;i<count;++i){
            float u=x+i*19;
            art.line({u,y+3},{u+7,y-3},i%2?teal:0xd85839,5,.79f);
        }
    }
    void wordmark(){
        Color color=id==2?paper:navy;
        Rect b=box(70,135,620,179);
        if(logoFont){
            target->DrawText(L"Skybound",8,logoFont.Get(),moveBy(b,0,4),ink(id==2?deep:paper,.64f));
            target->DrawText(L"Skybound",8,logoFont.Get(),b,ink(color));
        }else text(b,L"Skybound",112,color,900,left);
    }
    void menu(){
        art.postcard(anim);
        art.texture(view());
        auto c=id==2?paper:navy;
        auto b=box(81,118,425,36);
        art.sparkle(95,136,9,c);
        line({113,136},{158,136},c,1.7f);
        b.left=174;
        text(b,L"M Á Y   B A Y   G I Ấ Y",18,c,750,left);
        wordmark();
        small(1155,55,Audio,sound.muted?0xe74f:0xe767);
        small(1220,55,Settings,0xe713);
        // Vé lên máy bay, hai đầu là nút đổi phong cảnh.
        sheet(box(82,334,466,142));
        stripe(158,355,17);
        small(122,408,Prev,0xe76b,46);
        small(508,408,Next,0xe76c,46);
        text(box(160,364,310,27),L"BAY VÔ TẬN",15,teal,800);
        text(box(160,387,310,42),names[id],28,navy,750);
        text(box(152,429,326,32),record?L"Kỷ lục   "+to_wstring(record)+L" m":L"Bay xa nhất có thể",16,muted,600);
        button(box(82,500,260,70),Launch,L"Ra bệ phóng",true,0xe768,23);
        button(box(358,500,190,70),Help,L"Cách bay",false,0xe897,21);
    }
    void compass(){
        float vx=f.wind.x,vy=f.wind.y,len=std::hypot(vx,vy);
        float x=556,y=51;
        fill(box(516,19,254,65),deep,24,.92f);
        art.ring(x,y,21,21,skyblue,1.6f,.65f);
        if(len>3){
            vx/=len;vy/=len;
            Color c=vy>.16f?0xff9775:skyblue;
            Point a{x+vx*15,y+vy*15};
            line({x-vx*14,y-vy*14},a,c,3);
            for(int s:{1,-1})line(a,{x+vx*5+s*vy*7,y+vy*5-s*vx*7},c,3);
        }else circle({x,y},4,skyblue);
        wstring name=len<=3?L"Lặng gió":vx>0?L"Gió xuôi":L"Gió ngược";
        if(len>3 && std::abs(vy)>.04f)name+=vy>0?L"  ·  ép xuống":L"  ·  nâng lên";
        text(box(592,23,176,28),name,16,paper,700,left);
        text(box(592,48,151,28),to_wstring(int(std::round(len/10)))+L" m/s",17,skyblue,700,left);
        for(int j=0;j<4;++j)
            fill(box(680+j*14,64-j*4,9,6+j*4),len>j*24+3?amber:0x496675,2);
    }
    void flightHud(){
        bool danger=f.altitude()<10;
        fill(box(26,19,453,65),deep,24,.92f);
        auto stat=[&](float x,const wstring& label,const wstring& value,Color c){
            text(box(x,23,111,22),label,14,skyblue,650,left);
            text(box(x,43,119,35),value,22,c,750,left);
        };
        stat(47,L"Quãng đường",metres(f.distance),paper);
        stat(172,L"Độ cao",to_wstring(int(std::ceil(f.altitude())))+L" m",danger?0xff8866:paper);
        stat(281,L"Tốc độ",to_wstring(int(std::round(f.speed/10)))+L" m/s",paper);
        text(box(387,23,72,22),L"Đà",14,skyblue,650,left);
        for(int i=0;i<6;++i){
            float h=7+i*3.f;
            fill(box(387+i*11,70-h,8,h),f.reserve>i*65+4?(f.tired()?0xff9972:skyblue):0x496675,2);
        }
        compass();
        bool on=f.boost>0,full=f.ready();
        auto r=key(box(846,19,259,65),full?Rage:0,full?teal:deep,24);
        art.gem(872,r.top+32,13,.7f);
        text(box(895,r.top+5,151,30),on?L"Đang tăng tốc":full?L"Bật nộ":L"Nộ    "+to_wstring(f.charge)+L" / "+to_wstring(capacity),
            18,full||on?amber:paper,750,left);
        for(int i=0;i<capacity;++i){
            float x=896+i*18;
            fill(box(x,r.top+40,15,9),0x496675,3);
            float k=on?sat(f.boost/furyTime*capacity-i):float(i<f.charge);
            if(k>.01f)fill(box(x,r.top+40,15*k,9),amber,3);
        }
        fill(box(1052,r.top+13,37,38),full?amber:0x365566,10);
        text(box(1052,r.top+11,37,38),L"Q",20,full?deep:paper,800);
        small(1151,51,Audio,sound.muted?0xe74f:0xe767);
        small(1217,51,PauseGame,0xe769);
        if(!f.done && (danger || f.tired() || age<4.4f)){
            wstring hint=danger?(full?L"Sắp chạm nước!   Nhấn Q để lấy độ cao":f.tired()?L"Hụt đà!   Nhặt thêm vàng để bật nộ":L"Bay thấp!   Kéo ↑ để ngóc mũi"):
                f.tired()?L"Hụt đà   ·   Chúi nhẹ ↓ hoặc bật nộ Q":L"↑  Ngóc mũi     ·     ↓  Lấy đà     ·     Q  Bật nộ";
            fill(box(421,667,438,41),danger?0x8d3124:deep,19,.94f);
            text(box(421,666,438,41),hint,18,paper,700);
        }
    }
    void pad(){
        // Không làm thay đổi trạng thái thật khi xem trước cú ném.
        Flight ghost;ghost.aim(f.angle);ghost.fire();
        for(int i=1;i<=313;++i){
            ghost.glide({});
            if(i%9 || i<20)continue;
            Point a{planeX+float(ghost.distance),ghost.y};
            circle(a,5,deep,.68f);
            circle(a,3.4f,paper);
        }
        art.launcher(planeX,f.angle,anim);
        art.plane(planeX,launchY,119,21-f.angle);
        art.texture(view(),.12f);
        fill(box(31,25,258,61),deep,23,.92f);
        text(box(31,24,258,61),names[id],23,paper,750);
        small(1090,55,Help,0xe897);
        small(1155,55,Audio,sound.muted?0xe74f:0xe767);
        small(1220,55,Settings,0xe713);
        float a=-f.angle*pi/180;
        for(int j=12;j<=65;++j){
            float r=-j*pi/180;
            if(j%5==0){
                float dist=j%10==0?146:141;
                line({planeX+133*std::cos(r),launchY+133*std::sin(r)},
                     {planeX+dist*std::cos(r),launchY+dist*std::sin(r)},deep,2.3f);
            }
        }
        line({planeX+117*std::cos(a),launchY+117*std::sin(a)},
             {planeX+154*std::cos(a),launchY+154*std::sin(a)},0xf7552c,5);
        fill(box(456,553,641,98),deep,24,.94f);
        text(box(472,564,123,30),L"Góc phóng",16,skyblue,700);
        text(box(472,586,123,52),to_wstring(int(std::round(f.angle)))+L"°",32,paper,800);
        line({606,575},{606,626},0x597280,1);
        text(box(632,565,272,35),L"↑ ↓  Chỉnh góc phóng",20,paper,700,left);
        text(box(632,599,279,34),L"Hoặc kéo chuột rồi thả",17,skyblue,550,left);
        button(box(883,575,189,55),Fire,L"Phóng  [Space]",false,0,19);
    }
    void current(){
        if(reduced)return;
        float vx=f.wind.x,vy=f.wind.y,m=std::hypot(vx,vy);
        if(m<4)return;
        float opacity=.15f+.35f*sat(m/100);
        vx/=m;vy/=m;
        for(int i=0;i<24;++i){
            float x=wrap(i*583.f+windX,1450)-80,y=wrap(i*167.f+windY,581)+86;
            float l=19+m*.45f+i%19;
            Point a{x+vx*l,y+vy*l};
            line({x,y},a,paper,2,opacity);
            if(i%3==1)for(int s:{1,-1})
                line(a,{a.x-vx*9+s*vy*5,a.y-vy*9-s*vx*5},paper,2,opacity);
        }
    }
    void course(){
        float t=reduced?0:float(f.elapsed);
        bool aiming=page==Aiming;
        art.water(view(),float(f.distance),anim,f.altitude()<10);
        if(!aiming){
            current();
            if(f.distance<520)art.launcher(planeX-float(f.distance),f.angle,anim);
        }
        if(f.boost>0 && !reduced){
            for(int i=0;i<34;++i){
                float x=wrap(103.f*i-f.distance*2.1f,1590)-166;
                float y=27+float(i*139%673);
                line({x,y},{x+34+i%48,y},paper,i%4==0?2:1,.42f);
            }
        }
        for(auto& o:f.objects){
            float x=planeX+float(o.x-f.distance),y=Flight::objectY(o,f.elapsed);
            if(x<-160 || x>view().right+150)continue;
            if(o.kind==Shard && !o.used){
                float phase=float(o.x*.009);
                art.gem(x,y,16+1.2f*std::sin(t*3+phase),.6f+.4f*std::sin(phase+t*4));
            }else if(o.kind==Bird){
                art.seagull(x,y,t+o.phase,o.used?.38f:1);
            }else if(o.kind==Island || o.kind==Balloon){
                art.obstacle(o.kind,x,y,o.used?.53f:1);
                if(o.kind==Island){
                    for(int i=0;i<4;++i){
                        float u=wrap(t*.51f+i*.25f,1);
                        art.oval(x-12+i*9-u*4,y+76+32*u,2,4,0x95edf3,.8f*(1-u));
                    }
                }
            }
        }
        if(aiming){pad();return;}
        if(!reduced){
            for(size_t i=1;i<tail.size();++i){
                Point a=tail[i-1],b=tail[i];
                float v=float(i)/tail.size();
                line(a,b,f.boost>0?amber:paper,1+v*6,v*.54f);
                if(f.boost>0){
                    a.y-=11;b.y-=11;line(a,b,paper,v*2,v*.9f);
                    a.y+=23;b.y+=23;line(a,b,amber,v*2,v*.8f);
                }
            }
            for(auto s:rings){
                art.ring(s.x,s.y,16+95*s.t,16+95*s.t,s.color,3,1-2*s.t);
            }
            for(auto s:dust){
                float k=s.life/s.total;
                if(s.r>4)art.sparkle(s.x,s.y,s.r*k,s.color,k);
                else circle({s.x,s.y},s.r*k,s.color,k);
            }
        }
        float pitch=21+std::atan2(f.vy*.85f,std::max(135.f,f.speed))*57.2958f;
        if(f.bump>.43f && !reduced)pitch+=std::sin((.85f-f.bump)*16)*14;
        if(f.boost>0)art.oval(planeX-7,f.y,56,22,0xffdf70,.28f);
        if(f.done){
            float u=sat(age/.62f);
            art.plane(planeX+60*u,f.y+56*u,109,pitch+u*46,1-sat(2*u));
            for(int i=0;i<36;++i){
                float x=planeX+float((i*73)%280-120)*u;
                float y=ground+8-u*(1-u)*(178+i*21%280);
                art.oval(x,y,3+i%4,6+i%4,i%3?paper:skyblue,1-u);
            }
            art.ring(planeX,ground+13,15+145*u,6+15*u,paper,4,1-u);
        }else art.plane(planeX,f.y,109,pitch);
        art.texture(view(),.15f);
        for(auto& m:messages){
            float x=clamp(m.x,120.f,1100.f),y=clamp(m.y+(reduced?0:m.t*38),100.f,612.f);
            float a=sat(m.t*4);
            fill(box(x-82,y-18,164,36),deep,18,.85f*a);
            text(box(x-82,y-18,164,36),m.label,17,paper,700,center,a);
        }
        flightHud();
    }
    void results(){
        if(age<.62f && !reduced){
            course();keys.clear();
            return;
        }
        fill(view(),deep,0,.44f);
        sheet(box(376,91,528,538));
        stripe(482,126,17);
        text(box(409,152,462,42),L"ĐÃ CHẠM NƯỚC",20,teal,800);
        text(box(403,197,474,82),metres(f.distance),50,navy,800);
        text(box(398,281,484,34),recordUp?L"Kỷ lục mới!":L"Kỷ lục   "+to_wstring(record)+L" m",21,accent,700);
        art.gem(536,357,16,.7f);
        text(box(570,330,260,54),to_wstring(f.crystals)+L" viên vàng",24,navy,750,left);
        text(box(389,394,502,44),to_wstring(int(f.elapsed))+L" giây   ·   "+to_wstring(f.bursts)+L" lần bật nộ   ·   "+to_wstring(f.hits)+L" va chạm",18,muted,600);
        button(box(429,463,422,64),Restart,L"Phóng lại",true,0xe72c);
        button(box(429,542,422,55),Home,L"Về menu",false,0xe80f,19);
    }
    void popup(){
        modal=true;
        fill(view(),deep,0,.55f);
        if(overlay==Paused){
            sheet(box(398,128,484,464));
            text(box(415,160,450,69),L"Tạm dừng",36,navy,750);
            text(box(415,227,450,40),wstring(names[id])+L"   ·   "+metres(f.distance),19,muted,600);
            button(box(449,291,382,62),Continue,L"Bay tiếp",true,0xe768);
            button(box(449,367,382,59),Restart,L"Bay lại",false,0xe72c);
            button(box(449,440,382,59),Home,L"Về menu",false,0xe80f,19);
            small(601,544,Help,0xe897);small(679,544,Settings,0xe713);
        }else if(overlay==Guide){
            sheet(box(289,74,702,572));
            text(box(348,100,584,66),L"Học bay",35,navy,750);
            small(934,131,Close,0xe711,46);
            auto row=[&](int n,int glyph,const wchar_t* head,const wchar_t* note){
                float y=180+n*80.f;
                fill(sq(364,y+30,50),navy,25);
                if(n==1)art.gem(364,y+30,14,.4f);
                else if(n==2)text(sq(364,y+30,46),L"Q",24,amber,750);
                else icon(sq(364,y+30,46),glyph,21,paper);
                text(box(408,y-1,548,30),head,20,teal,700,left);
                text(box(408,y+28,548,32),note,17,navy,500,left);
            };
            row(0,0xe7c9,L"Căn góc rồi phóng",L"Dùng ↑ ↓ hoặc W S để ngắm, Space để thả. Có thể kéo chuột.");
            row(1,0,L"Đổi đà lấy độ cao",L"↑ ngóc mũi, ↓ lấy đà. Kéo lên quá lâu sẽ hụt tốc và rơi.");
            row(2,0,L"Nhặt 8 viên vàng để bật nộ",L"Nhấn Q để vọt lên, tăng tốc và lấy lại đà. Vẫn phải né vật cản.");
            row(3,0xe72a,L"Nhìn mũi tên gió",L"Gió xuôi đẩy tới, gió ngược hãm lại. Lái ngược chiều gió ép.");
            row(4,0xe81d,L"Bay càng xa càng tốt",L"Đâm chim, đảo hay khinh khí cầu sẽ tụt cao. Chạm nước là hết.");
            text(box(316,585,648,33),L"F1   Hướng dẫn      ·      F2   Cài đặt      ·      M   Âm thanh      ·      F11   Toàn màn hình",15,muted,650);
        }else{
            sheet(box(344,62,592,596));
            text(box(380,88,520,68),L"Cài đặt",34,navy,750);
            small(879,119,Close,0xe711,46);
            auto row=[&](int n,int action,const wchar_t* label,const wstring& choice){
                float y=161+n*65.f;
                text(box(398,y,240,54),label,20,navy,650,left);
                button(box(655,y,223,51),action,choice,true,0,18);
            };
            row(0,Audio,L"Âm thanh   [M]",sound.muted?L"Tắt":sound.ready()?L"Bật":L"Không có thiết bị");
            row(1,Volume,L"Âm lượng",to_wstring(sound.volume)+L"%");
            row(2,Melody,L"Nhạc và tiếng gió",sound.music?L"Bật":L"Tắt");
            row(3,Motion,L"Chuyển động nền",reduced?L"Giảm":L"Đầy đủ");
            row(4,Rate,L"Giới hạn FPS",to_wstring(limits[rate]));
            row(5,Fps,L"Hiện FPS",displayFps?L"Bật":L"Tắt");
            row(6,Full,L"Toàn màn hình   [F11]",fullscreen?L"Bật":L"Tắt");
        }
        modal=false;
    }
    void draw()override{
        if(!art.init(target,id)){PostMessageW(hwnd,WM_CLOSE,0,0);return;}
        target->SetTransform(Matrix::Translation(width*.5f-640,height*.5f-360)*Matrix::Scale(scale,scale));
        keys.clear();
        art.world(view(),anim,page==Menu?0:f.distance,reduced);
        if(page==Menu)menu();
        else if(page==Flying || page==Aiming)course();
        else results();
        if(overlay!=None)popup();
        if(fade>0 && !reduced)fill(view(),paper,0,fade*.65f);
        if(displayFps){
            Rect area=box(view().left,view().top,79,23);
            fill(area,navy,4,.9f);text(area,to_wstring(measured)+L" FPS",14,paper,650);
        }
    }
    void clearKeys(){
        focus=pressed=-1;keys.clear();hover.fill(0);
        up=down=keyUp=keyDown=mouseDown=false;
        if(GetCapture()==hwnd)ReleaseCapture();
    }
    void change(Overlay o){
        under=(o==Guide || o==Options)?overlay:None;
        overlay=o;clearKeys();
    }
    void toMenu(){
        page=Menu;age=0;change(None);fade=1;
    }
    void prepare(){
        f.reset(unsigned(Clock::now().time_since_epoch().count()));f.aim(lastAngle);
        bank=age=windX=windY=0;
        page=Aiming;change(None);
        messages.clear();tail.clear();dust.clear();rings.clear();
        fade=.6f;
    }
    void fire(){
        if(page!=Aiming || overlay!=None)return;
        lastAngle=f.angle;f.fire();page=Flying;age=0;bank=0;
        change(None);sound.play(Sound::Rush);
    }
    void finishFlight(){
        page=Summary;age=0;change(None);
        messages.clear();rings.clear();dust.clear();tail.clear();
        sound.play(Sound::Splash);sound.play(Sound::Finish);
        int score=int(f.distance/10);
        recordUp=score>record;
        if(recordUp){
            record=score;
            prefs.save(L"BestMetres",record);
        }
    }
    void selectRoute(int d){
        id=(id+d+3)%3;prefs.save(L"Region",id);
        fade=.74f;
    }
    void back(){
        if(overlay!=None)change(under);
        else if(page==Menu)PostMessageW(hwnd,WM_CLOSE,0,0);
        else if(page==Summary || page==Aiming)toMenu();
        else change(Paused);
    }
    void action(int a){
        if(a<=0)return;
        if(a!=Audio && a!=Volume && a!=Rage && a!=Fire)sound.play(Sound::Click);
        switch(a){
        case Launch:case Restart:prepare();break;
        case Fire:fire();break;
        case Prev:selectRoute(-1);break;
        case Next:selectRoute(1);break;
        case Help:change(Guide);break;
        case Settings:change(Options);break;
        case PauseGame:change(Paused);break;
        case Continue:change(None);break;
        case Close:back();break;
        case Home:toMenu();break;
        case Volume:case Audio:case Melody:
            if(a==Volume){
                sound.volume=sound.volume>=100?10:sound.volume+10;
                prefs.save(L"Volume",sound.volume);sound.muted=false;
            }else if(a==Audio)sound.muted=!sound.muted;
            else {sound.music=!sound.music;prefs.save(L"Music",sound.music);}
            prefs.save(L"Muted",sound.muted);sound.update();sound.play(Sound::Click);
            break;
        case Rate:rate=(rate+1)%int(std::size(limits));prefs.save(L"Rate",rate);break;
        case Fps:displayFps=!displayFps;prefs.save(L"FPS",displayFps);break;
        case Motion:reduced=!reduced;prefs.save(L"Reduced",reduced);break;
        case Full:toggleFullscreen();break;
        case Rage:
            if(page==Flying && overlay==None && f.rage()){
                sound.play(Sound::Rush);
                rings.push_back({planeX,f.y,0,amber});
            }
            break;
        }
    }
    void event(Event e){
        bool crystal=e.kind==Shard;
        Color color=crystal?amber:0xff6046;
        if(!reduced)for(int i=0;i<(crystal?9:28);++i){
            float t=.32f+(random()%350)*.001f;
            float phase=random()%628*.01f,v=46+random()%156;
            dust.push_back({e.x,e.y,std::cos(phase)*v-100,std::sin(phase)*v,float(2+random()%7),t,t,i%2?paper:color});
        }
        if(crystal){
            sound.play(Sound::Note+(f.crystals-1)%10);
            if(e.chain==capacity && f.ready() && messages.empty())
                messages.push_back({576,158,.95f,L"Đầy nộ!   [Q]"});
        }else{
            rings.push_back({e.x,e.y,0,color});
            sound.play(Sound::Hit);
            messages.push_back({e.x+122,e.y-70,.78f,e.kind==Bird?L"Va phải chim!":L"Mất độ cao!"});
        }
    }
    void tick(float dt){
        int h=focus>0?focus:hit();
        for(int i=1;i<int(hover.size());++i)hover[i]+=((h==i?1.f:0.f)-hover[i])*sat(dt*15);
        fade=std::max(0.f,fade-dt*3.7f);
        if(overlay!=None)return;
        age+=dt;
        if(!reduced)anim+=dt;
        if(page==Aiming){
            int d=int(up||keyUp)-int(down||keyDown);
            if(d)f.aim(f.angle+d*dt*37);
        }
        if(page!=Flying)return;
        bank+=dt;
        Controls keysIn{int(down||keyDown)-int(up||keyUp),mouseDown,aimY};
        while(bank>=interval){
            bank-=interval;
            double before=f.distance;
            f.step(keysIn,[this](Event e){event(e);});
            windX+=f.wind.x*interval*2;windY+=f.wind.y*interval*2;
            for(auto& p:tail)p.x-=f.distance-before;
            tail.push_back({planeX-29,f.y+8});
            if(tail.size()>72)tail.pop_front();
            if(f.done){finishFlight();break;}
        }
        for(auto& q:dust){q.life-=dt;q.x+=q.vx*dt;q.y+=q.vy*dt;q.vy+=dt*146;}
        for(auto& q:rings){q.t+=dt;q.x-=92*dt;}
        for(auto& m:messages)m.t-=dt;
        std::erase_if(dust,[](auto d){return d.life<=0;});
        std::erase_if(rings,[](auto d){return d.t>.5f;});
        std::erase_if(messages,[](auto& d){return d.t<=0;});
    }
    void keyboard(int k,bool isDown){
        if(k==VK_UP || k==VK_DOWN || k=='W' || k=='S'){
            if((page==Flying || page==Aiming) && overlay==None){
                if(page==Aiming && isDown)f.aim(f.angle+((k==VK_UP || k=='W')?1:-1));
                if(k==VK_UP)up=isDown;
                if(k==VK_DOWN)down=isDown;
                if(k=='W')keyUp=isDown;
                if(k=='S')keyDown=isDown;
                focus=-1;
            }
            return;
        }
        if(!isDown)return;
        if(k=='M'){action(Audio);return;}
        if(k==VK_ESCAPE){back();return;}
        if(k==VK_F1 || k==VK_F2){
            if(overlay==Options || overlay==Guide)back();
            else action(k==VK_F1?Help:Settings);
            return;
        }
        if(k==VK_TAB && !keys.empty()){
            int dir=GetKeyState(VK_SHIFT)<0?-1:1,n=int(keys.size()),at=dir<0?0:-1;
            for(int j=0;j<n;++j)if(keys[j].action==focus)at=j;
            focus=keys[(at+dir+n)%n].action;return;
        }
        if(k==VK_RETURN && focus>0){action(focus);return;}
        if(overlay!=None){
            if(k==VK_RETURN || (overlay==Paused && k=='P'))back();
            return;
        }
        if(page==Aiming){
            if(k==VK_SPACE || k==VK_RETURN)fire();
            return;
        }
        if(page==Flying){
            if(k=='P')action(PauseGame);
            if(k=='Q')action(Rage);
            return;
        }
        if(page==Summary){
            if(k==VK_RETURN || k=='R' || k==VK_SPACE)action(Restart);
            return;
        }
        if(k==VK_LEFT || k=='A')action(Prev);
        if(k==VK_RIGHT || k=='D')action(Next);
        if(k==VK_SPACE || k==VK_RETURN)action(Launch);
    }
    LRESULT handle(UINT msg,WPARAM wp,LPARAM lp)override{
        switch(msg){
        case WM_MOUSEMOVE:
            focus=-1;
            // WM_MOUSELEAVE xóa tọa độ dùng cho nút. Giữ riêng độ cao cuối khi kéo.
            if(mouseDown){
                aimY=cursor().y;
                if(page==Aiming)f.aim(aimStart+(dragStart-aimY)*.19f);
            }
            return 0;
        case WM_LBUTTONDOWN:
            focus=-1;pressed=hit();
            if(pressed<0 && overlay==None && (page==Aiming ||
               (page==Flying && !inside(box(846,19,259,65),cursor())))){
                mouseDown=true;aimY=dragStart=cursor().y;aimStart=f.angle;
            }
            if(pressed>0 || mouseDown)SetCapture(hwnd);
            return 0;
        case WM_LBUTTONUP:{
            bool release=mouseDown && page==Aiming;
            int a=pressed;pressed=-1;mouseDown=false;
            if(GetCapture()==hwnd)ReleaseCapture();
            if(release)fire();
            else if(a>0 && hit()==a)action(a);
            return 0;
        }
        case WM_RBUTTONUP:action(Rage);return 0;
        case WM_CAPTURECHANGED:pressed=-1;mouseDown=false;break;
        case WM_KILLFOCUS:
            if(page==Flying && overlay==None)change(Paused);
            break;
        case WM_KEYDOWN:if(!(lp&(1LL<<30)))keyboard(int(wp),true);return 0;
        case WM_KEYUP:keyboard(int(wp),false);return 0;
        }
        return Window::handle(msg,wp,lp);
    }
    void loop(){
        HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
        if(!timer)timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
        auto last=Clock::now(),sample=last,next=last;
        int frames=0;
        while(running){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)running=false;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(!running)break;
            if(IsIconic(hwnd)){
                WaitMessage();last=sample=next=Clock::now();frames=0;continue;
            }
            auto now=Clock::now();
            if(now<next){
                LARGE_INTEGER delay{};
                delay.QuadPart=-std::max(1LL,std::chrono::duration_cast<std::chrono::nanoseconds>(next-now).count()/100);
                if(timer && SetWaitableTimer(timer,&delay,0,nullptr,nullptr,FALSE))
                    MsgWaitForMultipleObjectsEx(1,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                else MsgWaitForMultipleObjectsEx(0,nullptr,1,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                continue;
            }
            tick(std::min(.06f,std::chrono::duration<float>(now-last).count()));
            last=now;render();++frames;
            auto after=Clock::now();
            double duration=std::chrono::duration<double>(after-sample).count();
            if(duration>=.8){measured=int(std::round(frames/duration));frames=0;sample=after;}
            int hz=overlay!=None?30:page==Flying?limits[rate]:60;
            next+=std::chrono::nanoseconds(1000000000/hz);
            if(next<after)next=after;
        }
        if(timer)CloseHandle(timer);
    }
public:
    int run(int mode,const wstring& args){
        record=std::max(0,prefs.read(L"BestMetres"));
        id=clamp(prefs.read(L"Region"),0,2);
        BOOL animation=TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animation,0);
        reduced=prefs.read(L"Reduced",!animation)!=0;
        vsync=false;
        rate=clamp(prefs.read(L"Rate",2),0,int(std::size(limits))-1);
        displayFps=prefs.read(L"FPS")!=0;
        sound.volume=clamp(prefs.read(L"Volume",60),10,100);
        sound.music=prefs.read(L"Music",1)!=0;
        sound.muted=prefs.read(L"Muted") || args.find(L"--mute")!=wstring::npos;
        if(SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(dw.GetAddressOf())))){
            if(SUCCEEDED(dw->CreateTextFormat(L"Georgia",nullptr,DWRITE_FONT_WEIGHT_BOLD,DWRITE_FONT_STYLE_ITALIC,
                         DWRITE_FONT_STRETCH_NORMAL,109,L"en-US",&logoFont))){
                logoFont->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                logoFont->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }
        dust.reserve(128);rings.reserve(6);messages.reserve(5);keys.reserve(16);
        if(!open(L"PixelDeckSkybound",L"Skybound",1320,790,820,510,mode))return 1;
        sound.update();loop();return 0;
    }
};
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int mode){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    int result=Skybound().run(mode,args);
    CoUninitialize();return result;
}
