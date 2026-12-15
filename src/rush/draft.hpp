#pragma once
#include "engine.hpp"

namespace rush {
// Thứ tự cố định A cấm, B chọn, B cấm, A chọn. Lặp lại đúng hai vòng.
struct Draft{
    static constexpr int limit=15000;
    uint16_t ms=limit;
    int8_t first=0,turn=0,log[8]{};
    static bool ban(int n){return n%2==0;}
    int actor(int n)const{return first ^ (n%4==1 || n%4==2);}
    bool complete()const{return turn==8;}
    int find(int id)const{
        for(int j=0;j<turn;++j)if(log[j]==id)return j;
        return -1;
    }
    bool valid()const{
        if(first<0 || first>1 || turn<0 || turn>8 || ms>limit)return false;
        for(int j=0;j<turn;++j)
            if(log[j]<0 || log[j]>=skillCount || find(log[j])!=j)return false;
        return true;
    }
    bool place(int side,int expected,int id){
        if(complete() || turn!=expected || side!=actor(turn) || id<0 || id>=skillCount || find(id)>=0)return false;
        log[turn++]=int8_t(id);ms=limit;return true;
    }
    int selection(int side,int slot)const{
        int j=(side==first?3:1)+4*slot;
        return j<turn?log[j]:-1;
    }
    void equip(Gear& g,int side,bool swap=false)const{
        if(complete())for(int j:{0,1})g.skill[j]=selection(side,j^swap);
    }
    // Chỉ nhìn các lựa chọn đã khóa. Bot có sở trường nhưng vẫn có thể đổi bài.
    int choose(std::mt19937& rng,int bot=-1,int previous=-1)const{
        if(complete())return -1;
        constexpr int style[][3]={{Frost,Magnet,Dash},{1,Frost,IceLock},{PowerShot,Dash,Flash},
                                  {CurveShot,Illusion,Magnet},{Flash,Illusion,IceLock},{Overdrive,CurveShot,PowerShot},
                                  {Flash,Dash,IceLock},{Magnet,CurveShot,Illusion}};
        static_assert(std::size(style)==botCount);
        int picked=-1,total=0;
        for(int id=0;id<skillCount;++id)if(find(id)<0){
            int weight=10;
            if(bot>=0 && bot<botCount){
                if(ban(turn)){
                    int enemy=selection(0,0);
                    if((enemy==IceLock && id==Flash) || (enemy==Magnet && id==CurveShot) ||
                       (enemy==CurveShot && id==Dash) || (enemy==Flash && id==IceLock))weight+=35;
                    if(id==style[bot][0])weight=3;
                }else{
                    for(int fav:style[bot])if(id==fav)weight+=24;
                    int other=selection(1,0);
                    if(other>=0 && cost[id]+cost[other]<=100)weight+=6;
                    if(previous>=0 && (previous&(1<<id))){
                        if(other>=0 && (previous&(1<<other)))continue;
                        weight=4;
                    }
                }
            }
            total+=weight;
            if(int(rng()%total)<weight)picked=id;
        }
        return picked;
    }
};
}
