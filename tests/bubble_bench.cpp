#include "../src/native.hpp"
#include <chrono>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include "../src/bubble_game.hpp"

// Chạy 1 giây làm nóng và 8 giây đo, tự ngắm rồi bắn sau mỗi 0,55 giây.
struct Benchmark {
    using Clock=std::chrono::steady_clock;
    Clock::time_point start=Clock::now(),last=start;
    double nextShot=.6;
    bool bursts=std::getenv("BUBBLE_BURSTS")!=nullptr;
    int triggered=0;
    std::vector<double> times;
    bool input(bubble::Game& g,Clock::time_point now){
        double t=std::chrono::duration<double>(now-start).count();
        if(t>=9){
            if(times.empty()) return false;
            std::sort(times.begin(),times.end());
            std::cout<<"frames="<<times.size()<<" fps="<<times.size()/std::chrono::duration<double>(last-start-std::chrono::seconds(1)).count()
                <<" median="<<times[times.size()/2]<<"ms p95="<<times[times.size()*95/100]
                <<"ms p99="<<times[times.size()*99/100]<<"ms shots="<<g.shots<<" score="<<g.score
                <<" popped="<<g.popped<<" bursts="<<triggered<<std::endl;
            return false;
        }
        g.angle=float(std::sin(t*2.78)*.98);
        if(t>=nextShot && g.ready()){
            // Bàn tổng hợp riêng cho đo hiệu ứng. Luân phiên cụm lớn, Nova
            // và cầu vồng, giữ nguyên xử lý va chạm, nổ, rơi và kết xuất.
            if(bursts){
                g.grid.fill(bubble::Empty);
                g.parity=0;
                for(int r=0;r<9;++r) for(int c=0;c<g.width(r);++c){
                    int x=c*2+g.offset(r);
                    g.grid[r*bubble::cols+c]=(x<7?1:x>13?4:r<6?0:3);
                }
                g.angle=.055f;
                g.current=triggered%3==0?int(bubble::Gold):triggered%3==1?int(bubble::Nova):int(bubble::Rainbow);
                ++triggered;
            }
            g.shoot();nextShot=t+(bursts?.88:.55);
        }
        return true;
    }
    void record(Clock::time_point after){
        if(last>=start+std::chrono::seconds(1))
            times.push_back(std::chrono::duration<double,std::milli>(after-last).count());
        last=after;
    }
};
#define BUBBLE_BENCH
#include "../src/neon_bubble_pop.cpp"
