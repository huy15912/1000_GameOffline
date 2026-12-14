#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string_view>

namespace bubble {
using std::array;
constexpr int cols=11, rows=16, cells=cols*rows;
constexpr float radius=24, spacing=41.569219f, limit=625, speed=1776;
constexpr float angleMax=1.3907963f, step=1.f/240;
struct Vec { float x,y; };
constexpr Vec launcher{264,704};
enum Orb { Empty=-1, Cyan, Pink, Mint, Gold, Violet, Orange, Rainbow, Nova };
enum Mode { Classic, Journey, Rush };
enum Result { Playing, Cleared, Crossed, TimeUp, NoShots };
enum Event { Launch, Switch, Bounce, Stick, Pop, Blast, Fall, Advance, Power, Slide };
struct Stage {
    const wchar_t* name;
    int shots, silver, gold;
    array<std::string_view,10> layout;
};
// Số là mã màu, dấu chấm là ô trống. Hai hàng liên tiếp lệch nửa ô.
// Mốc bạc và vàng tính theo số phát tối đa để dọn sạch màn.
constexpr Stage levels[]={
    {L"Khởi hành",15,9,6,{
        "00011111222",
        "0001111222",
        ".00.111.22.",
        "....11...."
    }},
    {L"Cánh bướm",17,11,8,{
        "33.......33",
        "333....333",
        ".000...000.",
        ".00011000.",
        "..2111112..",
        ".222..222.",
        ".22.....22."
    }},
    {L"Mưa sao",18,12,9,{
        "00112221100",
        "0111221110",
        "00..333..00",
        "22..33..22",
        "222..3..222",
        ".1..00..1.",
        "11..000..11"
    }},
    {L"Trăng khuyết",19,13,9,{
        "..4444333..",
        ".444...333",
        ".22......33",
        "022.......",
        "000........",
        "110.....44",
        ".111...444.",
        "..223333..",
        "...22333..."
    }},
    {L"Tinh vân",20,14,10,{
        "11223332211",
        "1122332211",
        ".00.444.00.",
        ".00444400.",
        "..1112111..",
        "..332233..",
        "...03330...",
        "...0000..."
    }},
    {L"Cổng sao",21,15,11,{
        "00011111222",
        "0333444332",
        "033..4..332",
        "11......11",
        "111.....111",
        "22......00",
        "224.....400",
        ".444..444.",
        "..00...22.."
    }},
    {L"Sao đôi",22,16,12,{
        ".333...444.",
        "3113..4224",
        "11111.22222",
        "1001552002",
        ".005555500.",
        "..33..44..",
        "..11...22..",
        ".0110.0220",
        ".000...000."
    }},
    {L"Xung điện",22,16,12,{
        "55522200111",
        "5522200111",
        "....334444.",
        "...33344..",
        "...1122....",
        "..110000..",
        "..0044555..",
        "....4455..",
        "...1333....",
        "..113....."
    }},
    {L"Lõi băng",23,17,13,{
        "00033444000",
        "0553333550",
        "55.11111.55",
        "2.114441.2",
        "22.44044.22",
        "22.0000.22",
        ".33.555.33.",
        "..334433..",
        "...11411...",
        "....11...."
    }},
    {L"Siêu tân tinh",24,17,13,{
        "22...1...22",
        "22..11..22",
        ".55.000.55.",
        ".55400455.",
        "11344444311",
        "1133553311",
        ".003555300.",
        "0022..2200",
        "022.....220",
        "33......33"
    }},
    {L"Chân trời",25,18,14,{
        "34411022443",
        "3441002443",
        ".550000055.",
        "5533..3355",
        "233.111.332",
        "22.1144.22",
        "002.444.200",
        ".02255220.",
        "..0333330..",
        "...0550..."
    }},
    {L"Thiên hà",26,19,14,{
        "00115552200",
        "0115335220",
        "22443334411",
        "2240000441",
        ".551101255.",
        "5531122335",
        "333.444.333",
        "1225445221",
        "11.05550.11",
        "00..00..00"
    }}
};
constexpr int countLevels=int(std::size(levels));
struct Path {
    array<Vec,12> node{};
    int n=0, slot=-1;
    float length=0;
    void push(Vec p) {
        if(n) length+=std::hypot(p.x-node[n-1].x,p.y-node[n-1].y);
        node[n++]=p;
    }
    Vec at(float distance,int& segment) const {
        segment=1;
        for(;segment<n;++segment) {
            Vec a=node[segment-1], b=node[segment];
            float dx=b.x-a.x,dy=b.y-a.y,d=std::hypot(dx,dy);
            if(distance<d) return {a.x+dx*distance/d,a.y+dy*distance/d};
            distance-=d;
        }
        return node[n-1];
    }
};

struct Board {
    array<int,cells> grid;
    int parity=0;
    Board(){ grid.fill(Empty); }
    int offset(int r) const { return (r+parity)&1; }
    int width(int r) const { return cols-offset(r); }
    Vec centerOf(int i) const {
        int r=i/cols;
        return {radius*(1+offset(r)+2*(i%cols)),40+spacing*r};
    }
    template<class F> void neighbors(int i,F visit) const {
        int r=i/cols,c=i%cols;
        if(c>0) visit(i-1);
        if(c+1<width(r)) visit(i+1);
        for(int y:{r-1,r+1}) if(y>=0 && y<rows) {
            int x=c+offset(r);
            if(x>0) visit(y*cols+x-1);
            if(x<width(y)) visit(y*cols+x);
        }
    }
    bool anchored(int i) const {
        bool ok=i<cols;
        neighbors(i,[&](int j){ok|=grid[j]!=Empty;});
        return ok;
    }
    int closest(Vec p) const {
        float best=1e9f;
        int index=-1;
        int row=int(std::round((p.y-40)/spacing));
        for(int r=std::max(0,row-2);r<=std::min(rows-1,row+2);++r) {
            for(int i=r*cols;i<r*cols+width(r);++i) if(grid[i]==Empty) {
                Vec q=centerOf(i);
                float d=(p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y);
                if(d<best && anchored(i)){index=i;best=d;}
            }
        }
        return index;
    }
    // Giao tia với đường tròn cho từng đoạn giữa hai tường. Đạn đi theo
    // chính đường dự báo này nên không xuyên bóng khi khung hình chậm.
    Path trace(float angle) const {
        angle=std::clamp(angle,-angleMax,angleMax);
        Vec p=launcher,dir{std::sin(angle),-std::cos(angle)};
        Path path;
        path.push(p);
        while(path.n<int(path.node.size())) {
            float wall=std::abs(dir.x)<1e-6f ? 1e8f : ((dir.x>0?504.f:24.f)-p.x)/dir.x;
            float t=(40-p.y)/dir.y;
            bool done=t<=wall;
            t=std::min(t,wall);
            constexpr float hit=1.82f*radius;
            for(int i=0;i<cells;++i) if(grid[i]!=Empty) {
                auto b=centerOf(i);
                float dx=b.x-p.x,dy=b.y-p.y;
                float along=dx*dir.x+dy*dir.y,across=dx*dir.y-dy*dir.x;
                if(along<=0 || along>t+hit || std::abs(across)>hit) continue;
                float enter=along-std::sqrt(std::max(0.f,hit*hit-across*across));
                if(enter>=0 && enter<=t){t=enter;done=true;}
            }
            p={p.x+dir.x*t,p.y+dir.y*t};
            path.push(p);
            if(done){path.slot=closest(p);break;}
            dir.x=-dir.x;
        }
        return path;
    }
    using Mask=array<int,cells>;
    // Khoảng cách trên lưới dùng cho cả tìm cụm và thứ tự nổ.
    Mask cluster(int origin) const {
        Mask out;
        out.fill(-1);
        int type=grid[origin];
        array<bool,6> use{};
        if(type==Rainbow) neighbors(origin,[&](int i){
            if(grid[i]>=0 && grid[i]<Rainbow) use[grid[i]]=true;
        });
        else if(type!=Nova) use[type]=true;
        out[origin]=0;
        for(int color=0;color<6;++color) if(use[color] || type==Nova) {
            Mask dist;
            dist.fill(-1);
            dist[origin]=0;
            array<int,cells> q{origin};
            int end=1;
            for(int k=0;k<end;++k) {
                int i=q[k];
                if(type==Nova && dist[i]>=2) continue;
                neighbors(i,[&](int j){
                    if(dist[j]!=-1 || (type!=Nova && grid[j]!=color && grid[j]!=Rainbow)) return;
                    dist[j]=dist[i]+1;
                    q[end++]=j;
                    if(grid[j]!=Empty && (out[j]<0 || dist[j]<out[j])) out[j]=dist[j];
                });
            }
            if(type==Nova) break;
        }
        return out;
    }
    array<bool,cells> connected() const {
        array<bool,cells> seen{};
        array<int,cells> q{};
        int end=0;
        auto visit=[&](int j){
            if(grid[j]!=Empty && !seen[j]) {q[end++]=j;seen[j]=true;}
        };
        for(int c=0;c<width(0);++c) visit(c);
        for(int k=0;k<end;++k) neighbors(q[k],visit);
        return seen;
    }
};

struct Game:Board {
    Mode mode=Classic;
    Result result=Playing;
    int stage=0,level=1,combo=0,score=0,popped=0,charge=0,special=Rainbow;
    int shots=0,misses=6,current=0,next=0,ball=Empty,segment=1;
    float timeLeft=90,angle=0,travel=0,slide=0,elapsed=0;
    Path flight;
    Vec projectile{};
    Mask delays{};
    int pending=0;
    bool bomb=false;
    std::mt19937 rng;
    struct Signal { Event kind; Vec pos; int color,value; };
    array<Signal,cells+16> events{};
    int eventCount=0;
    void emit(Event e,Vec p={},int color=0,int value=0) {
        if(eventCount<int(events.size())) events[eventCount++]={e,p,color,value};
    }
    int interval() const { return std::max(4,6-(level-1)/2); }
    void randomRow(int r) {
        int n=level>=3?6:5;
        int color=rng()%n;
        for(int i=0;i<width(r);++i) {
            if(rng()%100>=38) color=rng()%n;
            grid[r*cols+i]=color;
        }
    }
    int drawColor() {
        array<int,6> counts{};
        for(int v:grid) if(v>=0 && v<Rainbow) ++counts[v];
        array<int,6> options{};
        int n=0;
        for(int i=0;i<6;++i) if(counts[i]) options[n++]=i;
        return n?options[rng()%n]:Cyan;
    }
    void start(Mode m,int s,unsigned seed) {
        *this=Game{};
        mode=m;
        stage=std::clamp(s,0,countLevels-1);
        rng.seed(mode==Journey?117u+stage:seed);
        if(mode==Journey) {
            auto& layout=levels[stage].layout;
            for(int r=0;r<int(layout.size());++r)
                for(int c=0;c<int(layout[r].size());++c)
                    if(layout[r][c]!='.') grid[r*cols+c]=layout[r][c]-'0';
        } else for(int r=0;r<5;++r) randomRow(r);
        current=drawColor();
        next=drawColor();
    }
    int stars() const {
        return result!=Cleared?0:1+(shots<=levels[stage].silver)+(shots<=levels[stage].gold);
    }
    bool busy() const { return ball!=Empty || pending || slide>0; }
    bool ready() const { return result==Playing && !busy() && (mode!=Rush || timeLeft>0); }
    void swap() {
        if(!ready()) return;
        std::swap(current,next);
        emit(Switch);
    }
    void shoot() {
        if(!ready()) return;
        flight=trace(angle);
        if(flight.slot<0) return;
        ++shots;
        ball=current;
        current=next;
        next=drawColor();
        segment=1;
        travel=radius;
        projectile=flight.at(travel,segment);
        emit(Launch);
    }
    void finishTurn() {
        for(int i=0;i<cells;++i) if(grid[i]!=Empty && centerOf(i).y+radius>=limit)
            result=Crossed;
        if(result==Playing && mode==Journey && shots>=levels[stage].shots) result=NoShots;
        if(result==Playing && mode==Rush && timeLeft<=0) result=TimeUp;
        if(result!=Playing) return;
        for(int* slot:{&current,&next})
            if(*slot<Rainbow && std::find(grid.begin(),grid.end(),*slot)==grid.end()) *slot=drawColor();
        // Thưởng ngay khi đầy. Không ghi đè bóng đặc biệt đã giữ.
        if(charge>=100 && next<Rainbow) {
            next=special;
            special=special==Rainbow?Nova:Rainbow;
            charge=0;
            emit(Power,{},next);
        }
    }
    void cleanup() {
        auto seen=connected();
        int left=0;
        for(int i=0;i<cells;++i) if(grid[i]!=Empty) {
            if(seen[i]){++left;continue;}
            int points=150*combo;
            score+=points;
            charge=std::min(100,charge+6);
            emit(Fall,centerOf(i),grid[i],points);
            grid[i]=Empty;
        }
        if(mode==Journey) {
            if(!left) {
                score+=1500+300*(levels[stage].shots-shots);
                result=Cleared;
            }
        } else if(!left || 1+popped/38>level) {
            if(!left) score+=1500*level;
            ++level;
            misses=std::min(misses,interval());
            emit(Advance);
            if(!left) {
                parity=0;
                for(int r=0;r<std::min(6,4+level/2);++r) randomRow(r);
                slide=.18f;
            }
        }
        finishTurn();
    }
    void land(int i,int color) {
        ball=Empty;
        grid[i]=color;
        emit(Stick,centerOf(i),color);
        delays=cluster(i);
        pending=int(std::count_if(delays.begin(),delays.end(),[](int d){return d>=0;}));
        bomb=color==Nova;
        if(pending<3 && !bomb) {
            pending=combo=0;
            if(mode!=Journey && --misses==0) {
                parity^=1;
                std::move_backward(grid.begin(),grid.end()-cols,grid.end());
                std::fill_n(grid.begin(),cols,Empty);
                randomRow(0);
                misses=interval();
                slide=.18f;
                emit(Slide);
            }
            finishTurn();
            return;
        }
        ++combo;
        if(!bomb) charge=std::min(100,charge+pending*7+combo*8);
        else emit(Blast,centerOf(i),Nova);
        // Chừa một nhịp nén trước khi cụm vỡ lan từ tâm ra ngoài.
        for(int& d:delays) if(d>=0) d=14+std::min(82,d*12);
    }
    void tick() {
        if(result!=Playing) return;
        elapsed+=step;
        if(mode==Rush) timeLeft=std::max(0.f,90-elapsed);
        slide=std::max(0.f,slide-step);
        if(ball!=Empty) {
            travel+=speed*step;
            int prev=segment;
            projectile=flight.at(travel,segment);
            if(segment>prev && segment<flight.n) emit(Bounce,flight.node[prev],ball);
            if(travel>=flight.length) land(flight.slot,ball);
        }
        if(pending) {
            for(int i=0;i<cells;++i) if(delays[i]>0 && --delays[i]==0) {
                int points=(bomb?120:100)*combo;
                score+=points;
                ++popped;
                emit(Pop,centerOf(i),grid[i],points);
                grid[i]=Empty;
                --pending;
            }
            if(!pending) cleanup();
        }
        if(mode==Rush && !busy() && timeLeft<=0 && result==Playing) result=TimeUp;
    }
};
}
