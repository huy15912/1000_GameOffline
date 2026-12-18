#pragma once
#include "art.hpp"

namespace rush {
constexpr Color iceBlue=0x69e3ff;
constexpr Color ember=0xff9958,bolt=0x4af5db;
// Dùng cùng tọa độ bàn cho lớp băng, vợt và đĩa để góc nhìn khách luôn khớp.
inline void frostField(Art& a,float home,float mid,float top,float bottom,float seconds,float t,bool still){
    const float span=mid-home,height=bottom-top,scale=std::abs(span)/500;
    auto at=[&](float x,float y){return V{home+span*x,top+height*y};};
    auto point=[&](float x,float y){return a.proj(at(x,y));};
    const float fade=still?1.f:clamp(seconds*3,.28f,1.f);
    const float age=life[Frost]-seconds;
    const Color snow=0xdbfbff;
    a.shape({point(0,0),point(1,0),point(1,1),point(0,1)},0x389eda,.30f*fade);
    // Các mảng kính và tinh thể mọc dọc hai mép, để trống vùng đánh chính.
    for(int j=0;j<7;++j){
        float x=j/7.f,b=(j+1)/7.f,m=x+.04f+.012f*((j*3)%7);
        float y=.26f+.083f*((j*5)%7);
        a.shape({point(x,0),point(b,0),point(m,y)},iceBlue,(.055f+.02f*(j%4))*fade);
        a.shape({point(x,1),point(b,1),point(m,y)},0x9cf5ff,(.038f+.015f*(j%3))*fade);
    }
    for(int side:{0,1}){
        float y=float(side),sign=side?-1.f:1.f;
        a.bar(at(0,y),at(1,y),iceBlue,7*scale,.55f*fade);
        for(int j=0;j<17;++j){
            float x=j/17.f,w=1.f/17,k=float((j*13+side*7)%17)/17;
            float h=(.029f+.076f*k*k)*sign;
            Point tip=point(x+w*(.27f+.53f*k),y+h);
            a.shape({point(x,y),point(x+w,y),tip},iceBlue,.55f*fade);
            a.shape({point(x,y),point(x+w*.44f,y),tip},snow,(.54f+.21f*k)*fade);
        }
    }
    a.bar(at(1,0),at(1,1),iceBlue,12*scale,.18f*fade);
    a.bar(at(1,0),at(1,1),snow,2*scale,.88f*fade);
    if(!still && age>=0 && age<.38f){
        float u=1-(1-age/.38f)*(1-age/.38f);
        a.bar(at(u,0),at(u,1),iceBlue,28*scale,.4f*(1-u));
    }
    for(int k=0;k<32;++k){
        float u=.04f+.91f*((k*73+13)%101)/101.f;
        float v=std::fmod(k*.618f+t*(.03f+.008f*(k%5)),1.f);
        V p=at(u+.018f*std::sin(t+k),v);
        float alpha=fade*(.5f+.24f*std::sin(t*2+k))*std::min(1.f,8*std::min(v,1-v));
        if(k%8==0){
            for(int n=0;n<6;++n){
                float angle=n*pi/3+t*.21f;
                V d=V{std::cos(angle),std::sin(angle)}*(10*scale),q{-d.y,d.x};
                a.bar(p,p+d,snow,1.5f*scale,alpha);
                for(float s:{-1.f,1.f})a.bar(p+d*.5f,p+d*.73f+q*(s*.24f),snow,scale,alpha);
            }
        }else a.disc(p,(1.4f+k%3*.65f)*scale,snow,alpha);
    }
}
inline void flames(Art& a,V p,float t,bool reduced){
    Point at=a.proj(p);
    a.glow(at,69,ember,.61f,a.tilt);
    if(!reduced)for(int j=-4;j<=4;++j){
        float x=at.x+j*8;
        float h=56-std::abs(j)*5+11*std::sin(16*t+j*4)+5*std::cos(t*23+j);
        Point tip{x+7*std::sin(8*t+j),at.y-h-11};
        a.shape({{x-10,at.y-13},tip,{x+11,at.y-13}},0xff4b2e,.75f);
        a.shape({{x-7,at.y-18},{x+3,at.y-h},{x+9,at.y-18}},0xffce56,.93f);
    }
    a.loop(p,41,ember,3);
}
inline void fireGuard(Art& a,V center,float span,float since,bool reduced){
    if(since<0){
        V top=center-V{0,span},bottom=center+V{0,span};
        a.bar(top,bottom,ember,19,.34f);a.bar(top,bottom,ember,4);
        for(int i=-2;i<=2;++i){
            V at=center+V{0,i*span*.39f};
            a.bar(at-V{0,span*.13f},at+V{0,span*.13f},0xffebac,7);
        }
    }else if(since<.36f){
        float k=since/.36f;
        a.loop(center,27+k*69,ember,4,1-k);
        if(!reduced)for(int i=0;i<18;++i){
            float dx=(center.x<500?1.f:-1.f)*(24+i*37%84);
            V p=center+V{dx*k,(i%7-3)*span*.26f*(k+1)};
            a.bar(p,p+V{dx*.18f,(i%3-1)*10.f},i%2?ember:white,4,1-k);
        }
    }
}
inline void flashEcho(Art& a,V from,V to,float progress,bool reduced){
    float alpha=1-clamp(progress,0.f,1.f);
    a.loop(from,37,bolt,3,.75f*alpha);
    a.loop(to,42,bolt,4,alpha);
    if(reduced)return;
    for(int j=1;j<=6;++j){
        V v=from+(to-from)*(j/7.f);
        a.disc(v,24,bolt,.16f*alpha);
        a.loop(v,24,bolt,2,.54f*alpha);
    }
    a.bar(from,to,white,2,.6f*alpha);
}
struct SkillCard{
    Color color;
    const wchar_t* label;
    const wchar_t* summary;
    const wchar_t* detail[3];
};
constexpr SkillCard skills[skillCount]={
    {0xff9060,L"Tấn công",L"Cú kế tiếp mạnh gấp 1,8 lần, vượt trần trong 1 giây.",
        {L"Đánh trong 6 giây sau khi bật để dùng Power Shot.",L"Đĩa bỏ giới hạn tốc độ trong 1 giây bay đầu tiên.",L"Sau đó trần là 1.740, hoặc 2.400 nếu còn Overdrive."}},
    {0x66aeff,L"Phòng thủ",L"Chắn khung thành của bạn trong 2 giây.",
        {L"Đĩa chạm cửa gôn của bạn sẽ bật ngược ra sân.",L"Lá chắn áp dụng cho tất cả đĩa trong 2 giây.",L"Bật ngay trước khi đĩa lọt qua vợt."}},
    {0xff78a6,L"Điều hướng",L"Bật sẵn. Đĩa vào sân nhà mới tính 4 giây hút.",
        {L"Bật được từ lúc đếm ngược. Bán kính hút 145.",L"Bắt xong, rê để ngắm rồi bấm lại để phóng.",L"Lực giảm từ 160% đến 80%. Sau 5 giây tự phóng."}},
    {0xba94ff,L"Điều hướng",L"Bấm để tích tối đa 4 giây. Đánh để sút cong.",
        {L"Tích càng lâu càng cong, đủ 4 giây giữ mức tối đa 55°.",L"Đánh ở nửa trên để cong xuống, nửa dưới để cong lên.",L"Xem đường bay 0,3 giây. Địch chỉ thấy đoạn đầu."}},
    {0xe98aff,L"Đánh lạc hướng",L"Tách hai bóng ảo bay riêng, đánh lừa cả bot.",
        {L"Bấm sau khi sút. Cả ba đĩa đều hiện trên minimap.",L"Chỉ bạn thấy viền tím của đĩa thật. Bóng ảo nảy tường,",L"tan khi chạm vợt, vào gôn hoặc sau 3 giây."}},
    {0x87bfff,L"Phòng thủ",L"Phủ băng sân nhà tối đa 10 giây. Cạn nộ là tan.",
        {L"Mỗi giây mất 5 nộ. Băng tan thì chờ 2 giây để bật lại.",L"Trong sân nhà, mọi đĩa bay tối đa 1.000 px/s.",L"Ra khỏi vùng, đĩa lấy lại tốc gốc và thêm tối đa 10%."}},
    {0xffcf54,L"Tăng tốc",L"Đĩa gần nhất tăng tốc 75% trong 0,25 giây.",
        {L"Đĩa tăng tốc ngay theo hướng đang bay.",L"Sau 0,25 giây, đĩa trở lại nhịp bình thường.",L"Nếu đang bị đóng băng, Dash chờ đến khi băng tan."}},
    {ember,L"Cuồng nộ",L"Tăng lực 4 giây và cứu một lần phản lưới.",
        {L"Cú đánh mạnh thêm 35%, trần tốc độ tăng lên 2.400.",L"Khi bạn chạm đĩa cuối cùng, khiên cứu phản lưới một lần.",L"Khiên vỡ, đĩa bật ra giữ nguyên tốc độ. Cú địch sút vẫn vào."}},
    {iceBlue,L"Khống chế",L"Đóng băng đĩa gần nhất 3 giây. Đánh để tích lực.",
        {L"Đĩa giữ lực cũ. Nhả vợt rồi đánh bồi để cộng thêm lực.",L"Bật Curve Shot và đánh đĩa khi còn băng.",L"Nếu tổng lực hướng sang sân địch, đĩa xoáy khi tan."}},
    {bolt,L"Công / thủ",L"Chặn hoặc đánh bồi khi đĩa còn ở nửa sân nhà.",
        {L"Đánh bồi tăng tốc 20%. Rê lên xuống để ngắm gôn.",L"Tâm đĩa qua vạch giữa là hết tầm Flash.",L"Sau 0,1 giây, vợt về theo hướng bạn đã rê."}},
    {0x69e6ff,L"Kiểm soát",L"Đưa đĩa gần nhất về tốc giao bóng.",
        {L"Giữ hướng, xóa động năng, Dash và lực vượt trần.",L"Chọn đĩa thật đang bay gần vợt nhất.",L"Hồi 3 giây. Không tác động đĩa bị giữ hoặc đóng băng."}},
    {0xffa6d6,L"Tài nguyên",L"Lấy 20% nộ hiện tại và 10% trần nộ của đối thủ.",
        {L"Nộ lấy được có màu hồng, trần nộ chuyển trong 2 ván.",L"Tối đa 2 lần mỗi trận. Hết hiệu lực mới dùng lại.",L"Phí 30 nộ được trừ trước khi chuyển nộ."}},
    {0xc7a0ff,L"Khống chế",L"Khóa hai kỹ năng đối thủ trong 1,5 giây.",
        {L"Không hủy hiệu ứng đã bật hoặc kỹ năng bị động.",L"Đối thủ vẫn di chuyển và đánh đĩa bình thường.",L"Hồi 3 giây tính từ lúc kích hoạt."}},
    {0x9985ff,L"Điều hướng",L"Đặt vùng hút cố định tại vợt trong 3 giây.",
        {L"Bán kính 160 px. Càng gần tâm, lực hút càng mạnh.",L"Đĩa đổi hướng liên tục, không bị giữ lại.",L"Vùng hút tác động cả đĩa của bạn."}},
    {0xffcd61,L"Tài nguyên",L"Cược 25 nộ. Xác suất thắng 50%.",
        {L"Thắng nhận 60 nộ, thua mất thêm 15 nộ.",L"Nộ nhận được vẫn chịu giới hạn của thanh nộ.",L"Chủ phòng quyết định kết quả cho cả hai máy."}},
    {0xff825e,L"Bẫy",L"Đặt mìn tại vợt, đẩy đĩa ra xa khi chạm.",
        {L"Mỗi quả tồn tại 5 giây, sẵn sàng sau 0,25 giây.",L"Mỗi bên đặt tối đa 3 quả cùng lúc.",L"Trần tốc ×2 đến khi chạm thành hoặc bị đánh lại."}},
    {0xff6396,L"Tấn công",L"Đốt toàn bộ nộ để tăng lực cú đánh kế tiếp.",
        {L"Cần 20 nộ cho lực 200%, đạt 300% từ 100 nộ.",L"Vẫn mất toàn bộ nếu thanh nộ vượt 100.",L"Bỏ trần tốc đến khi nảy tường hoặc bị đánh lại."}},
    {0x76efae,L"Địa hình",L"Mở rộng chiều ngang sân thêm 50% trong 5 ván.",
        {L"Tính cả ván bật. Mỗi ván sau trừ 10 nộ khi giao.",L"Nhấn lại để hủy. Thiếu nộ sẽ tự hủy.",L"Hai bên cùng bật thì sân rộng gấp đôi."}}
};

inline void skillArrow(Art& a,Point p,Point q,Color c,float w=3){
    V u=V{q.x-p.x,q.y-p.y}.unit(),v{-u.y,u.x};
    a.stroke(p,q,base,w+3);a.stroke(p,q,c,w);
    for(float s:{-1.f,1.f}){
        V wing=u*(-w*3)+v*(s*w*2);
        a.stroke(q,{q.x+wing.x,q.y+wing.y},c,w);
    }
}
inline void iceDisc(Art& a,V v,float r,float fraction,V force){
    Point p=a.proj(v,10);
    float size=r*a.depth(v.y);
    a.glow(p,size*2.7f,iceBlue,.73f);
    a.puck(v,r,iceBlue);
    for(int i=0;i<6;++i){
        float angle=pi*i/3;
        auto tip=[&](float k,float turn){return Point{p.x+size*k*std::cos(angle+turn),p.y+size*k*std::sin(angle+turn)};};
        a.shape({tip(.95f,-.38f),tip(1.39f,0),tip(.95f,.38f)},i%2?white:iceBlue,.93f);
        a.stroke(tip(.15f,0),tip(.8f,0),white,2);
    }
    for(int i=0;i<36;++i){
        float angle=-pi/2+i*pi/18;
        auto arc=[&](float x){return Point{p.x+size*1.63f*std::cos(x),p.y+size*1.63f*std::sin(x)};};
        a.stroke(arc(angle),arc(angle+.147f),i<36*fraction?iceBlue:0x384e70,3);
    }
    if(force.len()>1){
        V dir=a.view.direction(force.unit());
        float k=size*1.85f,l=k+17+50*std::min(1.f,force.len()/maxSpeed);
        skillArrow(a,{p.x+k*dir.x,p.y+k*dir.y},{p.x+l*dir.x,p.y+l*dir.y},white);
    }
}

inline void shatter(Art& a,Point p,float elapsed){
    if(elapsed<0 || elapsed>=.38f)return;
    float t=elapsed/.38f,k=1-(1-t)*(1-t);
    a.ring(p,19+44*k,iceBlue,2,1-t);
    for(int j=0;j<15;++j){
        float angle=j*2.4f,range=18+(46+(j*19)%47)*k;
        V dir{std::cos(angle),std::sin(angle)};
        Point q{p.x+dir.x*range,p.y+dir.y*range+17*t*t};
        float s=(1-.65f*t)*(4+j%5);
        a.shape({{q.x+dir.x*s,q.y+dir.y*s},{q.x-dir.y*s*.5f,q.y+dir.x*s*.5f},
                 {q.x-dir.x*s,q.y-dir.y*s}},j%3?iceBlue:white,1-t);
    }
}
// Biểu tượng cùng nét, vẽ trực tiếp ở độ phân giải của cửa sổ.
inline void skillIcon(Art& a,int id,Point p,float t){
    Color c=skills[id].color;
    auto at=[&](float x,float y){return Point{p.x+x,p.y+y};};
    auto line=[&](float x,float y,float u,float v,float w=5.f){
        a.stroke(at(x,y),at(u,v),c,w);a.dot(at(x,y),w/2,c);a.dot(at(u,v),w/2,c);
    };
    auto puck=[&](float x,float y,float r){
        a.dot(at(x,y+4),r+1,base);a.dot(at(x,y),r,c);
        a.ring(at(x,y),r,white,1.6f);a.ring(at(x,y),r*.67f,base,3);a.dot(at(x,y),r*.28f,white);
    };
    float wave=std::sin(t*4);
    a.glow(p,62,c,.28f);
    switch(id){
    case ResetSpeed:
        a.ring(p,23,c,4);line(-26,-12,-28,3);line(-28,3,-13,-1);puck(0,0,10);break;
    case Donate:
        for(int i:{-1,1}){line(-21,10*i,21,10*i,4);line(21*i,10*i,10*i,0,4);}
        puck(12*wave,0,11);break;
    case Silence:
        a.ring(p,25,c,4);for(int j=-2;j<=2;++j)line(j*6,-13+4*std::abs(j),j*6,13-4*std::abs(j),3);
        a.stroke(at(-21,21),at(21,-21),base,9);line(-21,21,21,-21);break;
    case Gravity:
        for(int k=0;k<45;++k){
            float u=.23f*k+t*3,r=31-.58f*k;
            a.dot(at(r*std::cos(u),r*std::sin(u)),2,c);
        }
        puck(0,0,9);break;
    case Gamble:
        for(int j:{-1,1}){line(-21,j*21,21,j*21,4);line(j*21,-21,j*21,21,4);
            for(int k:{-1,1})a.dot(at(j*11,k*11),4,c);}
        a.dot(p,4,white);break;
    case Mine:
        for(int j=0;j<8;++j){float u=j*pi/4;line(0,0,29*std::cos(u),29*std::sin(u),5);}
        a.dot(p,18,base);a.ring(p,18,c,4);a.dot(p,7+wave*2,c);break;
    case AllIn:
        for(int j:{-1,1}){line(-30,j*19,5,j*7,4);line(3,j*23,28,0,6);}
        puck(-3,0,13);break;
    case Expansion:
        for(int i:{-1,1}){line(i*29,-21,i*29,21,3);line(0,0,i*20,0,4);
            for(int j:{-1,1})line(i*20,0,i*10,j*10,4);}
        break;
    case 0:
        for(int i:{-1,0,1})line(-35+std::abs(i)*9,12*i+8,-11,12*i+3,3);
        puck(12,0,18);
        a.shape({at(29,-34),at(9,-11),at(20,-11),at(12,2),at(37,-20),at(24,-20)},white);
        break;
    case 1:
        for(int s:{-1,1}){
            line(0,-31,s*26,-21);line(s*26,-21,s*23,7);
            line(s*23,7,s*15,20);line(s*15,20,0,31);
        }
        line(-11,0,-3,8,4);line(-3,8,12,-9,4);break;
    case 2:
        for(int s:{-1,1}){
            line(22,s*19,-14,s*19,11);line(-14,s*19,-28,s*7,11);
            a.stroke(at(11,s*19),at(26,s*19),white,11);
        }
        line(-28,-7,-28,7,11);puck(25+5*wave,0,8);break;
    case 3:
        for(int j=0;j<20;++j){
            float a0=pi*(1+j*.05f),a1=a0+.16f;
            line(28*std::cos(a0),11+30*std::sin(a0),28*std::cos(a1),11+30*std::sin(a1),4);
        }
        line(28,14,18,4);line(28,14,37,2);puck(-28,16,10);break;
    case 4:
        puck(-21,-14-3*wave,13);puck(-21,14+3*wave,13);puck(17,0,17);break;
    case 5:
        for(int j=0;j<6;++j){
            float x=std::sin(j*pi/3),y=std::cos(j*pi/3);
            line(0,0,31*x,31*y,4);
            for(int s:{-1,1})line(16*x,16*y,23*x+9*s*y,23*y-9*s*x,4);
        }
        a.dot(p,6,white);break;
    case Dash:
        for(int j:{-1,0,1}){
            float x=20*j-10+wave*3;
            line(x,-19,x+16,0,7);line(x+16,0,x,19,7);
        }break;
    case 7:
        for(int i=0;i<13;++i){
            float k=pi*(1+i/12.f);
            line(24*std::cos(k),10+24*std::sin(k),31*std::cos(k),10+31*std::sin(k),4);
        }
        line(0,10,18+6*wave,-5+5*wave);a.dot(at(0,10),6,white);break;
    case Flash:
        a.ring(at(-3,0),28,c,2,.58f);
        a.shape({at(6,-33),at(-22,5),at(-4,5),at(-11,33),at(23,-7),at(5,-7),at(15,-33)},c);
        line(-36,-12,-23,-12,3);line(21,13,34,13,3);break;
    case IceLock:
        for(int j=0;j<6;++j){
            float k=pi*j/3-pi/2;
            Point u=at(31*std::cos(k),31*std::sin(k)),v=at(31*std::cos(k+pi/3),31*std::sin(k+pi/3));
            a.shape({p,u,v},c,.24f+j*.11f);a.stroke(u,v,iceBlue,3);a.stroke(u,p,white,1.5f,.9f);
        }
        puck(0,0,13);break;
    }
}

inline void chargeArc(Art& a,V p,float radius,float fraction,Color tint=skills[CurveShot].color){
    a.loop(p,radius,base,7,.8f);
    a.loop(p,radius,tint,2,.45f);
    constexpr int segments=40;
    auto at=[&](float t){return p+V{std::sin(t*2*pi),-std::cos(t*2*pi)}*radius;};
    for(int i=0;i<segments && i<fraction*segments;++i)
        a.bar(at(float(i)/segments),at(std::min(fraction,float(i+1)/segments)),tint,4);
    a.disc(at(fraction),4,white);
}
inline void curveGuide(Art& a,const std::vector<V>& path,bool full){
    if(path.size()<2)return;
    Color tint=skills[CurveShot].color;
    for(size_t k=1;k<path.size();++k){
        // Không vẽ nét nối xuyên qua bàn khi đĩa đi qua cổng dịch chuyển.
        V p=path[k-1],q=path[k];
        if((q-p).len()>80)continue;
        float alpha=full?1.f:1.f-.75f*k/path.size();
        a.bar(p,q,base,6,.82f*alpha);
        a.bar(p,q,tint,2.5f,alpha);
        if(k%4==0)a.disc(q,3,white,alpha);
    }
    if(full){
        a.loop(path.back(),10,tint,3);
        a.disc(path.back(),4,white);
    }
}

// Sân thu nhỏ mô tả diễn biến từng kỹ năng.
inline float demo(Art& a,int id,Point center,float time,bool still){
    Color c=skills[id].color;
    a.camera(center.x,center.y,1,.94f,0,0);
    float duration=id==IceLock?4.2f:id==CurveShot?3.f:2.6f;
    float u=still?(id==IceLock?.63f:id==Dash?.48f:.55f):std::fmod(time,duration)/duration;
    float t=u*duration;
    bool attack=id==Flash && !still && std::fmod(time,2*duration)>=duration;
    auto at=[](float x,float y){return V{500+x,M+y};};
    a.glow(center,216,c,.1f,.5f);
    a.loop({500,M},46,0x3d5576,1.5f);
    a.bar(at(0,-98),at(0,98),0x3d5576,1.5f);
    for(int s:{-1,1}){
        a.bar(at(-274,s*99),at(274,s*99),c,2,.62f);
        a.bar(at(274*s,-39),at(274*s,39),s<0?cyan:hot,5);
    }
    auto path=[=](float f){
        float x=-140+385*f,y=0;
        switch(id){
        case 0:x=-124+294*clamp((f-.28f)*duration,0.f,1.f)+80*clamp((f-.28f-1/duration)*4,0.f,1.f);break;
        case 1:x=208-445*(1-std::abs(2*f-1));break;
        case Magnet:{
            float held=clamp((f-.30f)/.36f,0.f,1.f),out=clamp((f-.66f)/.25f,0.f,1.f);
            x=212-329*std::min(f/.26f,1.f)-34*clamp((f-.26f)/.04f,0.f,1.f)+397*out;y=24*held+48*out;break;
        }
        case CurveShot:{
            float q=clamp((f-.60f)/.4f,0.f,1.f);
            x=230-381*std::min(f*2,1.f)+6*clamp((f-.5f)*10,0.f,1.f)+395*q;
            y=54-124*q*q;break;
        }
        case Frost:
            x=224-1120*std::min(f,.2f)-150*clamp((f-.2f)/.3f,0.f,1.f)
                +150*clamp((f-.5f)/.3f,0.f,1.f)+1232*std::max(0.f,f-.8f);break;
        case Dash:x=-138+144*f+225*clamp((f-.43f)/(.25f/duration),0.f,1.f);break;
        case Overdrive:
            x=-67-167*clamp(f/.44f,0.f,1.f)+481*clamp((f-.44f)/.52f,0.f,1.f);
            y=7;break;
        case Flash:
            if(attack){
                x=f<.46f?-218+174*f/.46f:-44+291*clamp((f-.46f)/.39f,0.f,1.f);
                y=f<.46f?38-66*f/.46f:-28+42*clamp((f-.46f)/.39f,0.f,1.f);
                break;
            }
            x=f<.46f?224-324*f/.46f:-100+345*(f-.46f)/.54f;
            y=-28;break;
        case Gravity:x=-175+365*f;y=60*std::sin(2*pi*f);break;
        case Mine:x=f<.5f?190-380*f:480*(f-.5f);y=f<.5f?0:-140*(f-.5f);break;
        case ResetSpeed:x=f<.3f?-170+820*f:76+98*(f-.3f);break;
        case AllIn:x=-115+345*clamp((f-.48f)*4,0.f,1.f);break;
        case Donate:x=190-350*f;break;
        case IceLock:x=f*duration<.5f?103-230*f*duration:-12+256*clamp((f*duration-3.5f)/.38f,0.f,1.f);break;
        }
        return at(x,y);
    };
    V v=path(u);
    if(id==Gravity){a.loop(at(0,0),82,c,3,.65f);skillIcon(a,id,center,t);}
    if(id==Mine && u<.5f)skillIcon(a,id,center,t);
    if(id==Mine && u>=.5f)a.loop(at(0,0),170*(u-.5f),c,5,2-2*u);
    if(id==AllIn && u<.5f)a.loop(v,23+u*70,c,5);
    if(id==Donate || id==Silence || id==Gamble || id==ResetSpeed)
        skillIcon(a,id,a.proj(at(id==Silence?180:0,-48)),t);
    if(id==Expansion)for(int j:{-1,1}){
        float x=j*(136+134*clamp(u*2,0.f,1.f));a.bar(at(x,-95),at(x,95),c,5);
    }
    if(id==Frost)frostField(a,226,500,M-98,M+98,life[Frost]-t,t,still);
    for(int k=1;k<=12;++k){
        float q=std::max(0.f,u-k*.012f);
        a.bar(path(q),path(std::min(u,q+.013f)),c,17-k,(13-k)*.045f);
    }
    float padX=-207,padY=0;
    if(id==0)padX=-214+35*std::exp(-std::pow((u-.28f)*16,2.f));
    if(id==1){
        padY=68;
        a.bar(at(-254,-64),at(-254,64),c,18,.28f);
        a.bar(at(-254,-64),at(-254,64),white,4);
    }
    if(id==Magnet){
        padY=24*clamp((u-.30f)/.36f,0.f,1.f);
        if(u<.30f){a.disc(at(padX,0),90,c,.10f);a.loop(at(padX,0),90,c,2);}
        if(u>=.30f && u<.66f){
            a.loop(v,25,c,3);
            skillArrow(a,a.proj(v),a.proj(v+V{113,14}),c,3);
        }
    }
    if(id==CurveShot){
        padY=54;
        if(u<.5f)chargeArc(a,at(padX,padY),46,u*2);
        else if(u<.60f){
            std::vector<V> guide{v};
            for(int k=0;k<=40;++k)guide.push_back(path(.60f+.01f*k));
            curveGuide(a,guide,true);
            chargeArc(a,v,27,(.60f-u)*10);
        }
    }
    if(id==Illusion && u>.2f){
        float d=(u-.2f)*240;
        for(int s:{-1,1})a.puck(v+V{-.19f*d,s*(79-std::abs(79-d))},19,lime);
        a.loop(v,27,c,3);
    }
    if(id==Frost){
        skillIcon(a,Frost,{center.x-71,center.y-51},t);
    }
    if(id==PowerShot){
        if(u<.28f)chargeArc(a,at(padX,padY),51,1-u*duration/life[PowerShot],c);
        else if((u-.28f)*duration<1)chargeArc(a,v,31,1-(u-.28f)*duration,c);
    }
    if(id==Overdrive){
        padX=-105;padY=65;
        flames(a,at(padX,padY),t,still);
        fireGuard(a,at(-254,0),64,still?-1.f:t-duration*.44f,still);
    }
    if(id==Flash){
        bool intercept=still || (u>=.46f && u<.56f);
        float landing=attack?-100.f:-156.f;
        V home=at(-202,58),save=at(landing,-28);
        if(intercept || (u>=.56f && u<.75f)){
            flashEcho(a,home,save,still?.15f:(u-.46f)/.29f,still);
            if(intercept){padX=landing;padY=-28;}
            else {padX=-202;padY=58;}
        }else {padX=-202;padY=58;}
    }
    if(id==IceLock)padX=-148+80*std::pow(std::max(0.f,std::cos((t-1.15f)*2*pi)),8.f);
    a.striker(at(padX,padY),c,0,80);
    if(id==IceLock && t>=.5f && t<3.5f){
        int hits=int(t>=1.15f)+int(t>=2.15f)+int(t>=3.15f);
        iceDisc(a,v,19,(3.5f-t)/3,{-230.f+hits*570,0});
    }else{
        if(id==IceLock && !still)shatter(a,a.proj(at(-12,0)),t-3.5f);
        bool burst=id==Dash && t>=.43f*duration && t<.43f*duration+.25f;
        a.puck(v,19,id==Frost && v.x<500?iceBlue:burst?skills[Dash].color:lime);
    }
    return u;
}
}
