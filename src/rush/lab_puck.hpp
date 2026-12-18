#pragma once
#include "art.hpp"

namespace rush {
// Chạy lại vật lý trên một sân riêng, bỏ qua các cú đánh chưa xảy ra.
struct PuckGuide{
    static constexpr int maxTicks=9;
    int fixedTicks=0;
    static int autoTicks(float speed){return speed<700?3:speed<1300?6:9;}
    Match sim;
    V path[maxTicks+1]{};
    int predict(const Frame& scene,Config table,Disc d){
        const int ticks=fixedTicks?fixedTicks:autoTicks(d.travel().len());
        sim.f=scene;sim.cfg=table;sim.phase=Live;sim.solo=false;
        for(auto& s:sim.f.side)s.score=0;
        path[0]=d.p;
        for(int i=1;i<=ticks;++i){
            sim.f.time+=dt;
            sim.accelerate(d);
            sim.play(d,-1);
            // Không nối đường xuyên cổng hoặc vượt qua gôn.
            if(d.v.len()<.01f || (d.warp>.47f && (d.p-path[i-1]).len()>120))return i-1;
            for(auto& s:sim.f.side){
                Match::tickFrost(s);
                if(s.fury)--s.fury;
            }
            sim.finishFlight(d);
            if(d.dash)--d.dash;
            float r=sim.f.radius(d),edge=sim.f.edge(table.map())+r;
            path[i]=d.p={clamp(d.p.x,scene.leftX()+r,scene.rightX()-r),clamp(d.p.y,edge,H-edge)};
        }
        return ticks;
    }
    static float brightness(const Disc& d){
        return clamp((d.travel().len()-serveSpeed)/(maxSpeed-serveSpeed),0.f,1.f);
    }
    void draw(Art& a,const Frame& f,Config table,const Disc& d){
        if(d.preview || d.travel().len()<.01f)return;
        const int ticks=predict(f,table,d);
        if(!ticks)return;
        float r=f.visualRadius(d),light=brightness(d);
        int end=ticks;
        // Khi đường bật ngược chồng lên đĩa, đặt mũi ở điểm xa nhất còn nhìn thấy.
        auto distance=[&](int i){return (path[i]-path[0]).len();};
        if(distance(end)<r+10){
            for(int i=1;i<ticks;++i)if(distance(i)>distance(end))end=i;
        }
        if(distance(end)<.01f)return;
        float alpha=.57f+.34f*light;
        Color ink=tone(lime,white,.32f);
        // Gộp các đoạn thẳng để nét không lấm chấm tại ranh giới từng tick.
        int start=0;
        for(int i=1;i<=end;++i){
            if(i<end){
                V u=path[i]-path[start],v=path[i+1]-path[i];
                if(u.dot(v)>0 && std::abs(u.x*v.y-u.y*v.x)<.018f*u.dot(v))continue;
            }
            a.bar(path[start],path[i],base,4,.54f);
            a.bar(path[start],path[i],ink,1.8f,alpha);
            start=i;
        }
        V tip=path[end],dir=(tip-path[end-1]).unit(),side{-dir.y,dir.x};
        // Nếu điểm dự báo còn trong đĩa, chỉ nhô đầu mũi tên ra ngoài viền.
        // Không kéo dài đường mô phỏng hay vẽ xuyên qua thành bàn.
        if(distance(end)<r+13){
            tip=path[0]+(tip-path[0]).unit()*(r+13);
            if(tip.x<f.leftX()||tip.x>f.rightX()||tip.y<0||tip.y>H)return;
        }
        float len=10.f;
        auto head=[&](float size,Color color){
            V back=tip-dir*size,wing=side*(size*.56f);
            a.shape({a.proj(tip),a.proj(back+wing),a.proj(back+dir*(size*.24f)),a.proj(back-wing)},color,alpha);
        };
        head(len+2,base);head(len,ink);
    }
    static void puck(Art& a,const Frame& f,const Disc& d,Color color){
        float r=f.visualRadius(d),light=brightness(d);
        a.puck(d.p,r,color);
        if(light>0){
            // Tăng tương phản ngay trên mặt đĩa, giữ viền tối để tách khỏi vạch sân.
            a.loop(d.p,r-1,white,2+1.35f*light,light,10);
            a.disc(d.p,r*.68f,white,.26f*light,11);
            a.disc(d.p,r*(.34f+.14f*light),white,1,11);
        }
    }
#ifdef PUCK_RUSH_CONTACT_LAB
    void paint(Art& a,const Match& m,const std::deque<V>& trail){
        const auto& d=m.f.puck[0];
        float r=m.f.visualRadius();
        for(size_t i=1;i<trail.size();++i){
            float k=float(i)/trail.size();
            a.bar(trail[i-1],trail[i],lime,r*.8f*k,.40f*k);
        }
        draw(a,m.f,m.table(),d);
        a.striker(m.f.side[0].p,cyan,0,100);
        puck(a,m.f,d,lime);
    }
#endif
};
}
