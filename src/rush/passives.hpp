#pragma once
#include "art.hpp"

namespace rush {
struct PassiveInfo{
    const wchar_t *name,*vn,*first,*second;
    Color tint;
    int glyph;
};
inline constexpr PassiveInfo passives[]={
    {L"Spammer",L"Tích nộ",L"Tăng giới hạn nộ từ 100 lên 150.",L"Bạn vẫn bắt đầu trận với 50 nộ.",0x70e2fe,0xe945},
    {L"Parry",L"Phản đòn",L"Nhấn phím Parry hoặc chuột trái. Đỡ trong 0,3 giây nhận thêm 15 nộ và 1% tốc đĩa.",L"Đỡ trúng nghỉ 0,1 giây, hụt nghỉ 0,7 giây. Mỗi lần chỉ thưởng một đĩa.",0x69e6c9,0xea18},
    {L"Gambler",L"Con bạc",L"Mỗi lần bật kỹ năng có 25% cơ hội nhận lại nửa phí kích hoạt.",L"Không tính phí duy trì Frost hoặc thao tác nhả Magnet.",0xffcc68,0xe8ab},
    {L"Momentum",L"Quán tính",L"Mỗi cú trả đĩa tăng 3% lực đánh, tối đa 5 tầng.",L"Dùng kỹ năng chủ động hoặc kết thúc ván sẽ mất toàn bộ tầng.",0xff997a,0xe945},
    {L"Last Stand",L"Đường cùng",L"Khi đối thủ còn cách chiến thắng 1 bàn, nhận thêm 50% nộ từ cú trả và cứu thua.",L"Tắt khi cả hai cùng ở điểm quyết định.",0xfb89a4,0xeb51},
    {L"Bank Master",L"Đánh băng",L"Mỗi lần đĩa bạn đánh nảy tường, tốc độ tăng 8% trong giới hạn trần.",L"Tối đa 2 lần nảy cho mỗi cú đánh.",0x65dbff,0xe8ab},
    {L"Capacitor",L"Tụ điện",L"Khi thanh nộ đầy, tích tối đa 30 nộ dư vào tụ.",L"Dùng kỹ năng sẽ rút nộ từ tụ. Tụ xả hết sau mỗi bàn thắng.",0x82daff,0xe83e},
    {L"Precision",L"Thiện xạ",L"Trả đĩa trong góc 15° chính diện vợt để nhận thêm 8 nộ.",L"Giảm 60% xoáy ngoài ý muốn. Curve Shot vẫn giữ nguyên.",0x85ecbc,0xe81d},
    {L"Berserker",L"Cuồng chiến",L"Dưới 25 nộ, lực đánh tăng 20% và tốc độ vợt tối đa tăng 10%.",L"Mất hiệu lực khi bạn hồi đủ 25 nộ.",0xff9264,0xe945},
    {L"Quick Draw",L"Đánh chặn",L"Trả đĩa trong 0,25 giây sau khi đĩa vào sân nhà để nhận thêm 12 nộ.",L"Mỗi đĩa chỉ thưởng một lần cho mỗi lần qua vạch.",0xffcf77,0xe916},
    {L"Insurance",L"Bảo hiểm",L"Nhận thêm 20 nộ khi đối phương ghi bàn.",L"Không thưởng nếu bạn tự đánh phản lưới.",0x69ceff,0xea18},
    {L"Echo",L"Dư âm",L"Bật hai kỹ năng khác nhau trong vòng 1 giây sẽ hoàn 15 nộ.",L"Hồi chiêu 6 giây. Chỉ tính các lần kích hoạt có trừ nộ.",0xc1a2ff,0xe8ee},
    {L"Payback",L"Ăn miếng trả miếng",L"Thua một ván, ván kế tiếp có 200 nộ tối đa, hồi nộ gấp đôi và trần tốc 2.000.",L"Hết ván, bỏ nộ dư và nghỉ 3 ván. Overdrive vẫn có trần 2.400.",0xff927c,0xe72a},
    {L"Oracle",L"Tiên tri",L"Mỗi 3 giây, bạn có 1 giây nhìn trước đường bay khoảng 1,5 giây.",L"Chỉ bạn thấy. Đĩa ảo cũng có đường dự báo. Va chạm có thể đổi quỹ đạo.",0xc3a8ff,0xe7b3},
    {L"Juggernaut",L"Lực lưỡng",L"Vợt lớn hơn 10% khi cách gôn nhà ít nhất 215 đơn vị.",L"Vợt nhỏ dần khi lùi về và về cỡ thường trong 120 đơn vị sát gôn.",0xacec77,0xe740}
};
static_assert(std::size(passives)==passiveCount);

inline std::wstring hudTime(float seconds){
    int n=std::max(1,int(std::ceil(seconds*10-.0001f)));
    return std::to_wstring(n/10)+L","+std::to_wstring(n%10)+L"s";
}
// Parry chỉ gửi số bước còn lại. Nhớ loại hồi từ đầu nhịp để 0,1s cuối
// của một lần đỡ hụt không bị vẽ nhầm thành một lần đỡ trúng.
struct ParryMeter{
    int previous=0,span=parryMiss;
    float lastTime=-1;
    int observe(const Player& p,float time){
        if(p.parry<0 && (previous>=0 || p.parry<previous || time<lastTime))
            span=-p.parry<=parryHit?parryHit:parryMiss;
        previous=p.parry;lastTime=time;
        return span;
    }
};
struct PassiveMeter{
    std::wstring label;
    float fraction=-1;
    bool cooling=false;
};
inline PassiveMeter passiveMeter(const Frame& f,int i,int limit,int parrySpan){
    using std::to_wstring;
    const auto& p=f.side[i];
    auto cooldown=[](float left,float total)->PassiveMeter{
        return {L"Hồi "+hudTime(left),clamp(1-left/total,0.f,1.f),true};
    };
    switch(p.passive){
        case Spammer:return {L"150 nộ"};
        case Parry:
            if(p.parry<0)return cooldown(-p.parry*dt,parrySpan*dt);
            if(p.parry>0)return {L"Đỡ "+hudTime(p.parry*dt),float(p.parry)/parrySteps};
            return {L"Sẵn sàng",1};
        case Momentum:return {L"+"+to_wstring(p.layers*3)+L"%",p.layers/5.f};
        case LastStand:
            if(f.side[1-i].score==limit-1 && p.score<limit-1)return {L"+50% nộ",1};
            break;
        case Capacitor:return {to_wstring(int(p.reserve))+L"/30",p.reserve/30};
        case Berserker:return {p.enraged()?L"+20% lực":L"Chờ <25 nộ"};
        case QuickDraw:{
            int steps=0;
            for(int j=0;j<f.count;++j)steps=std::max(steps,(i?-1:1)*f.puck[j].entry);
            if(steps)return {L"Đỡ "+hudTime(steps*dt),steps/60.f};
            break;
        }
        case Echo:
            if(p.echo)return cooldown(p.echo*dt,echoRestSteps*dt);
            if(p.link)return {L"Nối "+hudTime(p.link*dt),float(p.link)/echoLinkSteps};
            return {L"Sẵn sàng",1};
        case Payback:
            if(p.pay<0)return {L"Hồi "+to_wstring(-p.pay)+L" ván",(3+p.pay)/3.f,true};
            return {p.pay==1?L"×2 nộ":L"Sẵn sàng",1};
        case Oracle:{
            float cycle=std::fmod(f.time,3.f);
            if(cycle<2)return cooldown(2-cycle,2);
            return {L"Soi "+hudTime(3-cycle),3-cycle};
        }
        case Juggernaut:return {L"+"+to_wstring(int(std::round(100*(p.radius()/R-1))))+L"%"};
    }
    return {};
}
inline int hudSpeed(const Frame& f,int phase){
    if(phase!=Live && phase!=Replay)return 0;
    float speed=0;
    for(int j=0;j<f.count;++j)speed=std::max(speed,f.puck[j].travel().len());
    return int(std::lround(speed));
}
struct CastMeter{
    int used=0;
    float lastTime=-1,litUntil[2]{};
    void observe(const Player& p,const Gear& kit,float time){
        if(time<lastTime || p.used<used || p.prior<0)litUntil[0]=litUntil[1]=0;
        // Hai phím có thể cùng kích hoạt giữa hai khung hình, kể cả trên máy khách.
        if(lastTime>=0 && time>=lastTime && p.used>used && p.prior>=0)
            for(int j:{0,1})if(kit.skill[j]==p.prior || p.used-used==2)litUntil[j]=time+.4f;
        used=p.used;lastTime=time;
    }
};
inline std::wstring skillStatus(const Frame& f,int i,int z){
    const auto& p=f.side[i];
    if(z==CurveShot && f.windingShot(i)>=0)return L"Sút";
    if(p.fx[z]<=0)return {};
    if(z==CurveShot)return std::to_wstring(int(100*p.fx[z]/life[z]))+L"%";
    if(z==Magnet && p.magnetWaiting)return L"Chờ";
    return hudTime(p.fx[z]);
}
}
