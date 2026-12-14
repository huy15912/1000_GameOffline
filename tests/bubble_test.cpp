#include "../src/bubble_game.hpp"
#include <iostream>
#include <chrono>
#include <cassert>
using namespace bubble;

void settle(Game& g){
    for(int k=0;g.busy() && g.result==Playing;++k){
        assert(k<700);
        g.tick();
        g.eventCount=0;
    }
}
void checkGrid(const Game& g) {
    auto linked=g.connected();
    for(int i=0;i<cells;++i) if(g.grid[i]!=Empty) {
        assert(g.grid[i]>=0 && g.grid[i]<=Rainbow);
        assert(i%cols<g.width(i/cols));
        assert(linked[i]);
        g.neighbors(i,[&](int j){
            assert(j>=0 && j<cells && j%cols<g.width(j/cols));
            Vec a=g.centerOf(i),b=g.centerOf(j);
            assert(std::abs(std::hypot(a.x-b.x,a.y-b.y)-48)<.001);
        });
    }
}
void checkModes(){
    Game g;
    g.grid[0]=0;g.grid[1]=1;
    g.grid[22]=0;g.grid[33]=2;
    g.land(11,Rainbow);
    settle(g);
    assert(g.level==2 && g.score==2050 && g.popped==4 && g.charge==42);
    g=Game{};
    g.grid[2]=0;g.grid[3]=1;
    g.land(0,Nova);
    settle(g);
    assert(g.grid[2]==Empty && g.grid[3]==1 && g.score==240);
    g=Game{};
    g.grid[0]=g.grid[1]=1;g.grid[8]=2;
    g.charge=90;
    g.land(11,1);settle(g);
    assert(g.next==Rainbow && g.special==Nova && !g.charge);
    g.start(Rush,0,1);
    for(int i=0;i<21610;++i) g.tick();
    assert(g.result==TimeUp && !g.ready());
    g.start(Rush,0,1);g.elapsed=89.99f;
    g.shoot();settle(g);
    assert(g.result==TimeUp && g.shots==1);
    g.start(Journey,0,1);
    g.shots=levels[0].shots;g.finishTurn();
    assert(g.result==NoShots);
    g.start(Classic,0,1);
    g.grid[13*cols]=1;g.misses=1;g.land(5*cols,4);
    assert(g.result==Crossed && g.parity==1 && g.grid[14*cols]==1);
}
int main(){
    checkModes();
    int failed=0;
    for(int s=0;s<countLevels;++s) {
        Game g;
        g.start(Journey,s,0);
        std::cout<<"stage "<<s+1<<std::flush;
        for(int r=0;r<10;++r) assert(int(levels[s].layout[r].size())<=g.width(r));
        checkGrid(g);
        // Chỉ nhìn hai bóng đang có, ưu tiên cú bắn ghi nhiều điểm.
        while(g.ready()){
            float best=-1e9f,angle=0;
            int swap=0;
            array<bool,cells> tried{};
            for(int a=-115;a<=115;++a) {
                float aim=a*.011f;
                auto path=g.trace(aim);
                assert(path.slot>=0 && g.grid[path.slot]==Empty && g.anchored(path.slot));
                if(tried[path.slot]) continue;
                tried[path.slot]=true;
                for(int k=0;k<2;++k){
                    Game copy=g;
                    if(k) copy.swap();
                    copy.angle=aim;
                    copy.shoot();
                    settle(copy);
                    float value=copy.score-g.score-path.length*.001f;
                    if(copy.combo==0) g.neighbors(path.slot,[&](int i){
                        if(g.grid[i]==(k?g.next:g.current)) value+=10;
                    });
                    if(value>best){angle=aim;best=value;swap=k;}
                }
            }
            if(!s) std::cout<<" ("<<angle<<","<<swap<<")";
            if(swap) g.swap();
            g.angle=angle;
            g.shoot();
            settle(g);
            checkGrid(g);
        }
        std::cout<<" shots="<<g.shots<<" stars="<<g.stars()<<std::endl;
        failed+=g.result!=Cleared;
    }
    Game g;
    g.start(Classic,0,123);
    std::mt19937 rng{811};
    int restarts=0;
    for(int i=0;i<5000;++i){
        if(!g.ready()) {++restarts;g.start(Classic,0,rng());}
        g.angle=(int(rng()%2001)-1000)*angleMax/1000;
        if(rng()%2) g.swap();
        auto path=g.trace(g.angle);
        assert(path.slot>=0 && path.slot<cells);
        g.shoot();
        assert(g.flight.slot==path.slot);
        settle(g);
        checkGrid(g);
    }
    std::cout<<"5000 shots, "<<restarts<<" restarts\n";
    int sum=0;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<100000;++i) sum+=g.trace((i%2001-1000)*angleMax/1000).slot;
    double duration=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"100k trajectories "<<duration<<" s, checksum "<<sum<<std::endl;
    return failed;
}
