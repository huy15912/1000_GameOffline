#include "../src/gemvale/match.hpp"
#include <cassert>
#include <iostream>
using namespace gem;
void settle(Game& g){
    for(int n=0;g.phase!=Ready && g.phase!=Won && g.phase!=Lost;++n){
        assert(n<200);
        g.advance();
        for(auto t:g.tiles)assert(t.item>=0 && t.item<=star && (t.item==star)==(t.power==Prism));
    }
    assert(g.stable());
    if(g.phase==Ready)assert(g.hint().first>=0);
}
int utility(Game& g,Wave w){
    int total=0;
    for(int i=0;i<count;++i)if(w.clear[i]){
        int t=g.tiles[i].item;
        total+=3+(g.taken[t]<g.need(t)?7:0)+(g.frost[i]?20:0)+w.create[i]*6;
    }
    return total;
}
// Chỉ dùng bàn đang thấy để chọn nước đi, không xem trước vật phẩm rơi.
std::pair<int,int> choose(Game& g){
    int a=-1,b=-1,best=-1;
    for(int i=0;i<count;++i){
        if(g.charge==chargeMax){
            int p=utility(g,g.scan(i,-1,true));
            if(p>best){best=p;a=i;}
        } else for(int d:{1,8})if(g.possible(i,i+d)){
            std::swap(g.tiles[i],g.tiles[i+d]);
            int p=utility(g,g.scan(i,i+d));
            std::swap(g.tiles[i],g.tiles[i+d]);
            if(p>best){best=p;a=i;b=i+d;}
        }
    }
    return {a,b};
}
void mechanics(){
    Game g;
    g.start(0);
    for(int i=0;i<count;++i)g.tiles[i]={(xof(i)+yof(i)*2)%5,Plain};
    assert(g.stable() && g.hint().first==-1);
    auto base=g.tiles;
    assert(!g.swap(7,8) && !g.swap(0,9) && !g.dig(1));
    assert(g.swap(0,1));
    g.advance();assert(g.phase==Returning);g.advance();
    assert(g.phase==Ready && g.tiles==base && g.moves==g.spec().moves);
    for(int i=0;i<4;++i)g.tiles[i].item=5;
    assert(g.scan(2,3).create[3]==Across);
    g.tiles[4].item=5;assert(g.scan().create[0]==Prism);
    g.tiles=base;
    for(int i:{2,10,18,17,19})g.tiles[i].item=5;
    assert(g.scan().create[18]==Bloom);
    g.tiles=base;
    g.tiles[0].power=Across;g.tiles[1].power=Down;
    assert(g.scan(0,1).removed==15);
    g.tiles[0]=g.tiles[1]={star,Prism};
    assert(g.scan(0,1).removed==64);
    g.start(3);g.charge=chargeMax;
    auto m=g.moves;
    assert(g.dig(27));assert(g.moves==m && g.taken[ice]>0);
    g.advance();assert(g.phase==Falling && !g.frost[27]);
    g.start(0);
    g.moves=1;
    auto p=g.hint();g.swap(p.first,p.second);
    settle(g);assert(g.phase==Lost);
    g.start(0);g.moves=1;g.taken.fill(90);
    g.swap(p.first,p.second);settle(g);assert(g.phase==Won && g.stars()==1);
    g.moves=1;assert(g.stars()==2);
    g.moves=2;assert(g.stars()==3);
    g.start(17);
    auto before=g.tiles;
    int iceBefore=g.iceTotal;
    Wave w;
    w.clear[0]=true;w.removed=1;
    g.chain=1;g.pop(w);
    assert(g.taken[ice]==3 && g.gained==100+3*55 && g.charge==1);
    assert(!g.wave.thaw[0] && g.wave.clear[0]);
    assert(g.wave.thaw[7]+g.wave.thaw[56]+g.wave.thaw[63]==2);
    g.advance();
    assert(std::count(g.frost.begin(),g.frost.end(),true)==iceBefore-3);
    for(int i=1;i<count;++i)assert(g.tiles[i]==before[i]);
    g.start(4);
    g.dryTurns=2;
    g.tiles=base;
    g.tiles[1].item=g.tiles[2].item=5;
    assert(g.stable());
    g.wave=w;before=g.tiles;g.collapse();
    assert(g.lined(0));
    for(int i=1;i<count;++i)assert(g.tiles[i]==before[i]);
    for(int s=0;s<levelCount;++s){
        g.start(s);
        while(g.phase==Ready){
            auto old=g.tiles;
            auto rng=g.rng;
            auto [a,b]=g.suggest();
            assert(g.tiles==old && g.rng==rng && g.possible(a,b));
            if(s==17)std::cout<<"("<<a<<","<<b<<",";
            assert(g.swap(a,b));
            settle(g);
            if(s==17)std::cout<<g.chain<<"),";
        }
        std::cout<<"Hint level "<<s+1<<" stars="<<g.stars()<<" spare="<<g.moves<<std::endl;
        assert(g.stars()==3);
    }
}
int main(){
    mechanics();
    int wins=0;
    for(int s=0;s<levelCount;++s){
        Game g;
        g.start(s);settle(g);
        int moves=0;
        while(g.phase==Ready){
            auto [a,b]=choose(g);
            if(!s)std::cout<<"("<<a<<","<<b<<") ";
            assert(b<0?g.dig(a):g.swap(a,b));
            settle(g);assert(++moves<100);
        }
        wins+=g.phase==Won;
        std::cout<<s+1<<" stars="<<g.stars()<<" spare="<<g.moves<<" missing";
        for(int t:{g.spec().a,g.spec().b,ice})std::cout<<" "<<std::max(0,g.need(t)-g.taken[t]);
        std::cout<<std::endl;
    }
    std::mt19937 r(311);
    int attempts=0;
    for(int k=0;k<500;++k){
        Game g;g.start(k%levelCount);g.rng.seed(r());
        while(g.phase==Ready){
            int a=r()%64,b=a+((r()&1)?1:8);
            if(g.charge==chargeMax)g.dig(a);
            else if(r()%3==0){if(g.swap(a,b))++attempts;}
            else {auto [i,j]=g.hint();assert(g.swap(i,j));++attempts;}
            settle(g);
        }
    }
    std::cout<<wins<<" levels cleared, "<<attempts<<" random swaps\n";
    return wins!=levelCount;
}
