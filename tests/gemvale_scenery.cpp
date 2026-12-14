#include "../src/gemvale/art.hpp"
#include <cassert>
#include <chrono>
#include <iostream>

using namespace valeart;
int changed(const Canvas& a,const Canvas& b,int x,int y,int w,int h){
    int n=0;
    for(int row=y;row<y+h;++row)for(int col=x;col<x+w;++col){
        int i=row*a.w+col;
        n+=a.data[i]!=b.data[i];
    }
    return n;
}

int main(){
    for(int region=0;region<3;++region){
        Valley scene(region);
        Canvas start(0,0),frame(0,0);
        scene.render(start,0);
        assert(start.w==480 && start.h==270);
        scene.render(frame,.2f);
        assert(changed(start,frame,112,165,15,33)>40);
        assert(changed(start,frame,353,165,15,33)>40);
        assert(changed(start,frame,195,218,90,52)>40);
        scene.render(frame,3);
        // Kiểm tra riêng mây và cực quang dù cùng nằm trong bầu trời.
        int movingCloud=0,light=0;
        auto p=skies[region];
        for(int i=0;i<480*90;++i){
            auto a=start.data[i]&0xffffff,b=frame.data[i]&0xffffff;
            if(a==b)continue;
            if(a==p.cloud || b==p.cloud)++movingCloud;
            else if(a!=p.under && b!=p.under)++light;
        }
        assert(movingCloud>100);
        if(region==2)assert(light>5000);
        assert(changed(start,frame,0,246,175,24)==0);
        assert(changed(start,frame,305,246,175,24)==0);
        // Kiểm tra tính xác định khi tắt chuyển động và lúc đổi vùng.
        scene.render(frame,0);
        assert(frame.data==start.data);
        auto data=frame.data.data();
        auto begin=std::chrono::steady_clock::now();
        unsigned checksum=0;
        for(int n=0;n<300;++n){
            scene.render(frame,n/30.f);
            assert(data==frame.data.data());
            checksum+=frame.data[480*235+n%100+180];
        }
        double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()/300;
        std::cout<<"Scene "<<region+1<<": "<<ms<<" ms/frame (CPU), cloud "<<movingCloud
                 <<", sky "<<light<<", checksum "<<checksum<<std::endl;
        for(float t:{.01f,21.3f,77.4f,132.f,600.4f,3601.f}){
            scene.render(frame,t);
            for(auto pixel:frame.data)assert((pixel>>24)==255);
        }
    }
}
