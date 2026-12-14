#include "../src/skybound/flight.hpp"
#include <cassert>
#include <iostream>
using namespace sky;
void noop(Event){}
int main(){
    Flight f;
    for(int angle:{12,25,36,48,65}){
        f.reset(5);f.aim(float(angle));
        f.step({},noop);assert(f.distance==0);
        f.fire();float top=ground;
        for(int i=0;i<120*90 && !f.done;++i){
            f.step({},noop);
            top=std::min(top,f.y);
            if(i%60==0 && i<540)std::cout<<int(f.distance)<<":"<<int(f.y)<<" ";
        }
        std::cout<<"angle "<<angle<<" apex "<<top<<" idle "<<f.elapsed<<" gold "<<f.crystals<<" hits "<<f.hits<<"\n";
        assert(f.done && f.y==ground);
    }
    for(int s=0;s<10;++s){
        f.reset(s);f.fire();
        for(int i=0;i<120*120 && !f.done;++i){
            if(f.ready() && (f.y>295 || f.reserve<120))f.rage();
            float goal=330;
            double near=900;
            for(const auto& o:f.objects)if(o.kind==Shard && !o.used && o.x-f.distance>42 && o.x-f.distance<near){
                near=o.x-f.distance;goal=o.y;
            }
            int axis=goal>f.y+17?1:goal<f.y-17?-1:0;
            f.step({axis},noop);
            assert(f.y>=ceiling && f.y<=ground && f.charge<=capacity && f.objects.size()<65);
        }
        std::cout<<"seed "<<s<<" sec "<<f.elapsed<<" gold "<<f.crystals<<" hits "<<f.hits<<" Q "<<f.bursts<<"\n";
    }
    // Bệ phóng đứng yên, đổi góc tác động cả độ cao và tầm ngang.
    Flight a,b;
    a.reset(93);b.reset(93);a.aim(0);b.aim(90);
    assert(a.angle==12 && b.angle==65 && !a.rage());
    a.fire();b.fire();
    for(int i=0;i<120;++i){a.step({},noop);b.step({},noop);}
    assert(a.distance>b.distance && a.y>b.y+150);
    // Trên mặt nước 0,2 m, nộ đủ cứu, thiếu một viên thì không.
    a.reset(1);a.fire();a.objects.clear();a.launchLift=0;
    a.y=ground-2;a.vy=119;a.charge=capacity-1;
    assert(!a.rage());
    b=a;b.charge++;assert(b.rage() && !b.rage());
    for(int i=0;i<130;++i){a.step({},noop);b.step({},noop);}
    assert(a.done && !b.done && b.y<ground-60 && b.speed>340 && b.charge==0);
    // Không được cộng điểm hai lần, hoặc lách va chạm khi đang bật nộ.
    for(auto k:{Bird,Island,Balloon}){
        f.reset(3);f.fire();
        f.objects.assign(capacity,{Shard,0,f.y});
        f.step({},noop);f.step({},noop);
        assert(f.crystals==capacity && f.rage());
        f.objects={{k,f.distance,f.y}};
        float h=f.y;
        for(int i=0;i<42;++i)f.step({},noop);
        assert(f.y>h+46 && f.hits==1);
        f.y=ground-4;f.bump=0;
        // Chọn pha để tâm vật cản trùng độ cao máy bay ở khung kế tiếp.
        f.objects={{k,f.distance,f.y,-float(f.elapsed+interval)*(k==Bird?2.2f:1.5f)}};
        f.step({},noop);assert(f.done && f.altitude()==0);
    }
    // So cùng vận tốc ban đầu trong hai luồng ngược chiều.
    a.reset(42);a.fire();a.objects.clear();b=a;
    a.to={-67,42};b.to={67,-42};
    for(int i=0;i<120;++i){a.step({},noop);b.step({},noop);}
    assert(a.distance+95<b.distance && a.y>b.y+60);
    // Thử đường dài và giới hạn bộ nhớ bằng bộ lái được tiếp vàng định kỳ.
    f.reset(9);f.fire();
    int flags=0;
    for(int i=0;i<120*1800;++i){
        if(f.y>370 && !f.boost){f.charge=capacity;f.rage();}
        f.step({f.y<280?1:0},noop);
        if(f.wind.x>25)flags|=1;
        if(f.wind.x<-25)flags|=2;
        if(f.wind.y>15)flags|=4;
        if(f.wind.y<-15)flags|=8;
        assert(!f.done && f.objects.size()<65);
    }
    assert(flags==15 && f.distance>300000);
    std::cout<<"30 min extended simulation passed at "<<int(f.distance/10)<<" m\n";
}
