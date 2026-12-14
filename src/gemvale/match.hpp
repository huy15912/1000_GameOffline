#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <utility>

namespace gem {
using std::array;
constexpr int size=8, count=size*size, star=6, ice=7, chargeMax=36;
enum Power { Plain, Across, Down, Bloom, Prism };
struct Tile {
    int item=-1;
    Power power=Plain;
    bool operator==(const Tile&) const=default;
};
struct Level {
    const wchar_t* title;
    int moves,types,a,na,b,nb,pattern;
};
constexpr Level levels[]={
    {L"Vườn táo",16,5,1,9,0,6,0},
    {L"Bờ suối",17,5,2,12,3,9,0},
    {L"Đồi thạch anh",18,5,4,15,0,10,0},
    {L"Sương sớm",19,5,3,10,1,8,1},
    {L"Cánh đồng",21,6,5,15,2,12,0},
    {L"Cổng rừng",21,6,1,13,0,9,2},
    {L"Hẻm đá",20,6,4,15,3,13,1},
    {L"Phố đèn",22,6,3,17,5,12,2},
    {L"Suối băng",21,5,0,16,2,16,3},
    {L"Tháp cổ",22,6,2,13,4,14,4},
    {L"Mỏ vàng",23,6,3,20,1,15,3},
    {L"Lò rèn",24,6,0,18,4,15,5},
    {L"Trăng tím",21,6,5,16,4,15,4},
    {L"Hồ sao",23,6,0,18,2,15,6},
    {L"Động pha lê",24,6,4,20,1,16,5},
    {L"Đỉnh tuyết",24,6,3,16,0,17,7},
    {L"Vực sâu",24,6,2,20,5,18,8},
    {L"Tim thung lũng",26,6,0,22,4,20,9}
};
constexpr int levelCount=int(std::size(levels));
constexpr const wchar_t* regions[]={L"Rừng ngọc",L"Miền hoàng hôn",L"Miền cực quang"};
constexpr const wchar_t* names[]={L"Kim cương",L"Táo",L"Ngọc lục bảo",L"Thỏi vàng",L"Thạch anh tím",L"Cà rốt",L"Sao",L"Băng"};
inline bool valid(int i){return i>=0 && i<count;}
inline int xof(int i){return i%size;}
inline int yof(int i){return i/size;}
inline bool adjacent(int a,int b){
    return valid(a) && valid(b) && std::abs(xof(a)-xof(b))+std::abs(yof(a)-yof(b))==1;
}
inline bool frozen(int pattern,int x,int y){
    int a=std::min(x,7-x),b=std::min(y,7-y);
    switch(pattern){
    case 1:return a==3 && b>=2;
    case 2:return a+b==3;
    case 3:return a==b;
    case 4:return (a==1 && b>=1) || (b==1 && a>=1);
    case 5:return (a==3 || b==3) && a+b!=5;
    case 6:return a+b==2 || a+b==4;
    case 7:return a+b<=2 || a+b==6;
    case 8:return a==0 || b==0;
    case 9:return a==0 || b==0 || a+b>=5;
    default:return false;
    }
}
enum Phase { Ready, Sliding, Returning, Popping, Falling, Shuffling, Won, Lost };
struct Wave {
    array<bool,count> clear{};
    array<bool,count> thaw{};
    array<Power,count> create{};
    int removed=0;
    bool boost=false;
};
struct Game {
    array<Tile,count> tiles{};
    array<bool,count> frost{};
    array<int,count> fall{};
    array<int,8> taken{};
    std::mt19937 rng;
    Wave wave;
    int level=0,score=0,moves=0,chain=0,charge=0,iceTotal=0,src=-1,dst=-1;
    int gained=0,dryTurns=0;
    Phase phase=Ready;
    const Level& spec()const{return levels[level];}
    int roll(){return int(rng()%spec().types);}
    int refill(){
        // Ưu tiên món còn thiếu, không để chuỗi tự kéo dài khi mục tiêu đã đủ.
        if(level<4 || chain>3)return roll();
        int a=spec().a,b=spec().b;
        int missingA=std::max(0,need(a)-taken[a]),missingB=std::max(0,need(b)-taken[b]);
        int total=missingA+missingB;
        if(total && rng()%100<(moves<=8?48u:32u))
            return int(rng()%total)<missingA?a:b;
        return roll();
    }
    int need(int type)const{
        auto l=spec();
        return type==ice?iceTotal:type==l.a?l.na:type==l.b?l.nb:0;
    }
    bool complete()const{
        for(int t:{spec().a,spec().b,ice}) if(taken[t]<need(t)) return false;
        return true;
    }
    int stars()const{
        return phase!=Won?0:1+std::min(moves,2);
    }
    bool lined(int i)const{
        int t=tiles[i].item;
        if(t<0 || t>=star) return false;
        for(int step:{1,size}){
            int n=1;
            for(int dir:{-step,step})
                for(int j=i+dir;adjacent(j-dir,j) && tiles[j].item==t;j+=dir) ++n;
            if(n>=3)return true;
        }
        return false;
    }
    bool possible(int a,int b){
        if(!adjacent(a,b)) return false;
        if(tiles[a].power==Prism || tiles[b].power==Prism ||
           (tiles[a].power && tiles[b].power)) return true;
        if(tiles[a].item==tiles[b].item) return false;
        std::swap(tiles[a],tiles[b]);
        bool ok=lined(a) || lined(b);
        std::swap(tiles[a],tiles[b]);
        return ok;
    }
    std::pair<int,int> hint(){
        for(int i=0;i<count;++i) for(int d:{1,size}) if(possible(i,i+d))return {i,i+d};
        return {-1,-1};
    }
    bool stable()const{
        for(int i=0;i<count;++i) if(lined(i))return false;
        return true;
    }
    void arrange(bool fresh){
        // Thử giữ nguyên toàn bộ vật phẩm khi đảo bàn hết nước.
        if(!fresh) for(int k=0;k<120;++k){
            std::shuffle(tiles.begin(),tiles.end(),rng);
            if(stable() && hint().first>=0) return;
        }
        do {
            for(int i=0;i<count;++i){
                if(!fresh && tiles[i].power==Prism) continue;
                int t;
                do t=roll(); while((xof(i)>1 && tiles[i-1].item==t && tiles[i-2].item==t)
                    || (i>=16 && tiles[i-8].item==t && tiles[i-16].item==t));
                tiles[i]={t,fresh?Plain:tiles[i].power};
            }
        } while(hint().first<0);
    }
    void start(int index){
        *this=Game{};
        level=std::clamp(index,0,levelCount-1);
        moves=spec().moves;
        rng.seed(38013+level*47);
        arrange(true);
        for(int i=0;i<count;++i){
            frost[i]=frozen(spec().pattern,xof(i),yof(i));
            iceTotal+=frost[i];
        }
    }
    // Gộp các đoạn thẳng giao nhau. Các cụm rời cùng màu vẫn cho phần thưởng riêng.
    Wave scan(int first=-1,int last=-1,bool hammer=false)const{
        Wave w;
        array<int,count> group{},h{},v{};
        for(int i=0;i<count;++i)group[i]=i;
        auto root=[&](int i){while(group[i]!=i)i=group[i];return i;};
        for(int d:{1,size}) for(int i=0;i<count;++i){
            int t=tiles[i].item;
            if(t<0 || t>=star || (adjacent(i,i-d) && tiles[i-d].item==t))continue;
            int n=1;
            while(adjacent(i+(n-1)*d,i+n*d) && tiles[i+n*d].item==t)++n;
            if(n<3)continue;
            for(int j=i;j<i+n*d;j+=d){
                w.clear[j]=true;
                (d==1?h:v)[j]=n;
                group[root(j)]=root(i);
            }
        }
        array<int,count> at{},rank{};
        at.fill(-1);
        for(int i=0;i<count;++i)if(w.clear[i]){
            int r=root(i);
            int priority=1+(i==first?4:0)+(i==last?5:0)+(h[i] && v[i]?10:0);
            if(tiles[i].power==Plain && priority>rank[r]){at[r]=i;rank[r]=priority;}
        }
        for(int i=0;i<count;++i)if(w.clear[i]){
            int k=at[root(i)];
            if(k<0)continue;
            Power p=std::max(h[i],v[i])>=5?Prism:h[i]&&v[i]?Bloom:h[i]==4?Across:v[i]==4?Down:Plain;
            if(p>w.create[k]) w.create[k]=p;
        }
        auto square=[&](int pos){
            for(int j=0;j<count;++j)
                if(std::abs(xof(pos)-xof(j))<=1 && std::abs(yof(pos)-yof(j))<=1)w.clear[j]=true;
        };
        if(hammer){square(first);w.boost=true;}
        if(valid(last) && valid(first)){
            auto a=tiles[first],b=tiles[last];
            if(a.power==Prism || b.power==Prism){
                int target=a.power==Prism?b.item:a.item;
                for(int j=0;j<count;++j)if(target==star || tiles[j].item==target)w.clear[j]=true;
                w.clear[first]=w.clear[last]=true;
                w.boost=true;
            } else if(a.power && b.power){
                w.clear[first]=w.clear[last]=true;
            }
        }
        // Mỗi ô đặc biệt chỉ kích hoạt một lần, kể cả khi hai tia cắt nhau.
        array<bool,count> fired{};
        bool changed=true;
        while(changed){
            changed=false;
            for(int i=0;i<count;++i)if(w.clear[i] && !fired[i] && tiles[i].power){
                fired[i]=changed=w.boost=true;
                switch(tiles[i].power){
                case Across:for(int j=0;j<size;++j)w.clear[yof(i)*size+j]=true;break;
                case Down:for(int j=0;j<size;++j)w.clear[j*size+xof(i)]=true;break;
                case Bloom:square(i);break;
                case Prism:
                    if(i!=first && i!=last){
                        array<int,6> freq{};
                        for(auto t:tiles)if(t.item>=0 && t.item<star)++freq[t.item];
                        int most=int(std::max_element(freq.begin(),freq.end())-freq.begin());
                        for(int j=0;j<count;++j)if(tiles[j].item==most)w.clear[j]=true;
                    }
                    break;
                default:break;
                }
            }
        }
        w.removed=int(std::count(w.clear.begin(),w.clear.end(),true));
        return w;
    }
    // Gợi ý dựa trên những gì đang thấy, không lấy trước số ngẫu nhiên của lượt sau.
    std::pair<int,int> suggest(){
        int best=0;
        std::pair<int,int> answer{-1,-1};
        for(int i=0;i<count;++i)for(int d:{1,size}){
            int j=i+d;
            if(!possible(i,j))continue;
            std::swap(tiles[i],tiles[j]);
            Wave w=scan(i,j);
            int value=w.removed;
            auto progress=taken;
            for(int k=0;k<count;++k)if(w.clear[k]){
                int t=tiles[k].item;
                if(progress[t]++<need(t))value+=4;
                if(frost[k])value+=8;
                if(w.create[k])value+=w.create[k]==Prism?10:5;
            }
            std::swap(tiles[i],tiles[j]);
            if(value>best){answer={i,j};best=value;}
        }
        return answer;
    }
    void pop(Wave w){
        phase=Popping;++chain;
        // Từ nhịp thứ hai, mỗi đợt combo làm tan thêm hai ô băng.
        // Chỉ phá lớp băng, vật phẩm bên trên vẫn ở nguyên vị trí.
        if(chain>=2 && taken[ice]<iceTotal){
            // Góc và mép khó ghép hơn nên được ưu tiên trước.
            for(int j=0;j<2;++j){
                int best=-1,pick=-1;
                for(int i=0;i<count;++i)if(frost[i] && !w.clear[i] && !w.thaw[i]){
                    int edges=(xof(i)==0 || xof(i)==7)+(yof(i)==0 || yof(i)==7);
                    int rank=100*edges+int(rng()%100);
                    if(rank>best){pick=i;best=rank;}
                }
                if(pick<0)break;
                w.thaw[pick]=true;
            }
        }
        wave=w;
        gained=0;
        for(int i=0;i<count;++i){
            if(w.clear[i])++taken[tiles[i].item];
            if((w.clear[i] && frost[i]) || w.thaw[i]){++taken[ice];gained+=55;}
        }
        charge=std::min(chargeMax,charge+w.removed);
        gained+=w.removed*50*std::min(chain,9);
        score+=gained;
    }
    bool swap(int a,int b){
        if(phase!=Ready || !adjacent(a,b))return false;
        src=a;dst=b;chain=0;phase=Sliding;
        return true;
    }
    bool dig(int i){
        if(phase!=Ready || !valid(i) || charge<chargeMax)return false;
        chain=charge=0;src=i;dst=-1;
        pop(scan(i,-1,true));return true;
    }
    void collapse(){
        fall.fill(0);
        for(int i=0;i<count;++i)if(wave.thaw[i])frost[i]=false;
        for(int i=0;i<count;++i)if(wave.clear[i]){
            auto p=wave.create[i];
            frost[i]=false;
            tiles[i]=p?Tile{p==Prism?star:tiles[i].item,p}:Tile{};
        }
        for(int x=0;x<size;++x){
            int empty=0;
            for(int i=56+x;i>=0;i-=8){
                if(tiles[i].item<0){++empty;continue;}
                if(empty){
                    tiles[i+empty*8]=tiles[i];
                    fall[i+empty*8]=empty;
                }
            }
            for(int y=0;y<empty;++y){
                int i=y*8+x;
                tiles[i]={refill(),Plain};
                fall[i]=empty;
            }
        }
        // Sau hai lượt không có combo, thử nối chuỗi bằng đúng một món
        // sắp rơi. Không đổi các món đang nằm sẵn trên bàn.
        if(level>=4 && dryTurns>=2 && chain==1 && stable() && !complete()){
            int choice=-1,item=-1,best=-1;
            for(int i=0;i<count;++i){
                if(fall[i]<=yof(i))continue;
                int old=tiles[i].item;
                for(int t=0;t<spec().types;++t){
                    tiles[i].item=t;
                    if(!lined(i))continue;
                    int rank=(taken[t]<need(t)?100:0)+int(rng()%100);
                    if(rank>best){best=rank;choice=i;item=t;}
                }
                tiles[i].item=old;
            }
            if(choice>=0)tiles[choice].item=item;
        }
        phase=Falling;
    }
    void advance(){
        switch(phase){
        case Sliding:{
            std::swap(tiles[src],tiles[dst]);
            Wave w=scan(src,dst);
            if(!w.removed){phase=Returning;break;}
            --moves;pop(w);break;
        }
        case Returning:std::swap(tiles[src],tiles[dst]);phase=Ready;break;
        case Popping:collapse();break;
        case Falling:{
            Wave w=scan();
            if(w.removed){pop(w);break;}
            dryTurns=chain==1?dryTurns+1:0;
            if(complete()){score+=moves*150;phase=Won;}
            else if(!moves)phase=Lost;
            else if(hint().first<0){arrange(false);phase=Shuffling;}
            else phase=Ready;
            break;
        }
        case Shuffling:phase=Ready;break;
        default:break;
        }
    }
};
}
