#include "../src/gemvale/match.hpp"
#include <cassert>
#include <iostream>
#include <iomanip>

using namespace gem;
// Chọn đều giữa các cặp kề đổi được, bỏ qua điểm, mục tiêu, gợi ý và cuốc.
std::pair<int,int> casual(Game& g,std::mt19937& r){
    array<std::pair<int,int>,112> choices{};
    int n=0;
    for(int i=0;i<count;++i)for(int d:{1,8})
        if(g.possible(i,i+d))choices[n++]={i,i+d};
    assert(n);
    return choices[r()%n];
}
struct Stats {
    int runs=0,wins=0,perfect=0,moves=0,cascades=0,longest=0,failIce=0,failItem=0;
    void print(){
        std::cout<<std::fixed<<std::setprecision(1)
            <<" runs "<<runs<<" win "<<wins*100./runs<<"% 3-star "<<perfect*100./runs
            <<"% avg moves "<<moves*1./runs<<" combo "<<cascades*100./moves
            <<"% max "<<longest<<" missing ice/items "<<failIce<<"/"<<failItem<<std::endl;
    }
};
int main(int argc,char** argv){
    int runs=argc>1?std::stoi(argv[1]):200;
    Stats total;
    for(int level=4;level<levelCount;++level){
        Stats stats;
        for(int j=0;j<runs;++j){
            Game g;g.start(level);
            std::mt19937 r(7919*level+53*j+1049);
            while(g.phase==Ready){
                auto [a,b]=casual(g,r);
                bool ok=g.swap(a,b);assert(ok);
                int phases=0;
                do {g.advance();assert(++phases<200);}while(g.phase!=Ready && g.phase!=Won && g.phase!=Lost);
                assert(g.stable() && g.chain>0);
                assert(g.taken[ice]+std::count(g.frost.begin(),g.frost.end(),true)==g.iceTotal);
                for(auto p:{&stats,&total}){
                    ++p->moves;p->cascades+=g.chain>=2;
                    p->longest=std::max(p->longest,g.chain);
                }
            }
            for(auto p:{&stats,&total}){
                ++p->runs;p->wins+=g.phase==Won;p->perfect+=g.stars()==3;
                p->failIce+=g.taken[ice]<g.iceTotal;
                p->failItem+=g.taken[g.spec().a]<g.spec().na || g.taken[g.spec().b]<g.spec().nb;
            }
        }
        std::cout<<level+1;stats.print();
    }
    std::cout<<"5-18";total.print();
}
