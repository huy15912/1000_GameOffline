#pragma once
#include "identity.hpp"
#include "engine.hpp"

namespace rush {
// Mỗi mục vừa một trang. Ghi rõ nguồn phiên bản cho hai đợt phát hành cùng PixelDeck.
struct ChangeItem {const wchar_t *title,*first,*second;};
struct ChangePage {
    int version;
    const wchar_t *tab,*title;
    ChangeItem items[4];
    int botIcon=-1;
};
inline constexpr ChangePage changes[]={
    {20700,L"Điểm mới",L"8 kỹ năng chủ động mới",{
        {L"All In và Reset",L"Đốt hết nộ để đánh với lực 200–300% cho đến khi đĩa nảy tường hoặc bị trả.",
         L"Reset đưa đĩa gần nhất về tốc độ giao bóng. Hồi 3 giây."},
        {L"Donate và Gamble",L"Donate chuyển nộ và một phần trần nộ của đối thủ trong 2 ván.",
         L"Gamble cược 25 nộ. Có 50% nhận 60 nộ, 50% mất thêm 15."},
        {L"Gravity, Mine và Silence",L"Đặt vùng hút hoặc tối đa 3 mìn để đổi đường bay của đĩa.",
         L"Silence khóa kỹ năng chủ động của đối thủ trong 1,5 giây. Hồi 3 giây."},
        {L"Expansion",L"Mỗi bên có thể mở rộng sân 50% trong 5 ván. Bấm lại để hủy.",
         L"Đấu LAN cần cùng phiên bản. Vật lý vẫn chạy 240 TPS."}
    }},
    {20602,L"2.6.2",L"Duel LAN và cài đặt mới",{
        {L"Đường bay ổn định hơn",
         L"Khi dữ liệu đến không đều, máy khách đệm hình đĩa và dự đoán đường bay.",
         L"Đĩa càng gần vợt của bạn, thời gian đệm càng ngắn."},
        {L"Giảm giật khi gói về dồn",
         L"Máy khách dùng trạng thái mới nhất và điều chỉnh dần vị trí đĩa.",
         L"Các hiệu ứng đánh đĩa và kỹ năng trong cùng đợt vẫn được xử lý."},
        {L"Ưu tiên cú đánh",
         L"Máy khách gửi thao tác thường mỗi 8 ms và gửi sớm khi vung vợt gần đĩa.",
         L"Lệnh dùng kỹ năng cũng được ưu tiên gửi ngay."},
        {L"Gán phím tắt và mở giới hạn FPS",
         L"Đổi phím ở tab Gán phím tắt. F8 bật bảng mạng, mặc định ẩn khi vào trận.",
         L"Nhấn F6 để chọn FPS không giới hạn. Vật lý vẫn chạy 240 TPS."}
    }},
    {20601,L"2.6.1",L"Kết nối LAN và phím tắt",{
        {L"Giữ trận khi Wi-Fi gián đoạn",
         L"Khi mất tín hiệu 0,8 giây, chủ phòng tạm ngừng trận và chờ tín hiệu trở lại.",
         L"Game giữ chỗ tối đa 15 giây tính từ lần liên lạc gần nhất."},
        {L"F8 mở bảng mạng trong Duel",
         L"Xem ping, độ dao động, ước tính mất gói, số gói mỗi giây và nhịp mô phỏng.",
         L"Chờ là thời gian chưa nhận xác nhận. Loại đếm các trạng thái không hợp lệ."},
        {L"Đánh đĩa bên khách",
         L"Game gửi thao tác sớm khi vung vợt gần đĩa và làm mượt sai lệch nhỏ sau cú đánh.",
         L"Chủ phòng vẫn quyết định va chạm và tỉ số."},
        {L"Chọn phím theo tay",
         L"Vào Cài đặt → Gán phím tắt để đổi 12 thao tác. Phím trùng sẽ đổi chỗ.",
         L"Nhấn Esc để hủy gán phím. Chuột trái vẫn có thể dùng Parry."}
    }},
    {20600,L"Vợt và đường bay",L"Điều khiển vợt và đường bay",{
        {L"Ẩn chuột mặc định",
         L"Rê để lái vợt, nhấn − hoặc + để chỉnh độ nhạy. Esc trả lại con trỏ.",
         L"Thích cách cũ? Chọn Cài đặt → Chế độ chuột → Hiện chuột."},
        {L"Flash theo tay bạn",
         L"Sau 0,1 giây, vợt về vị trí cũ cộng phần bạn vừa rê khi ẩn chuột.",
         L"Khi hiện chuột, vợt về con trỏ. Đường về không tạo thêm cú đánh."},
        {L"Đọc hướng đĩa ở tốc độ cao",
         L"F7 đổi dự báo giữa tự động và 3, 6, 9 tick. Đĩa sáng hơn khi bay nhanh.",
         L"Ở nhịp Động năng, đĩa to hơn tối đa 20%, vùng va chạm rộng hơn 10%."},
        {L"Giảm đánh dồn và khựng hình khi đấu LAN",
         L"Sau cú đánh, cùng vợt phải chờ 2–5 tick để đánh lại. Nảy tường không tính.",
         L"Máy khách vẽ chuyển động giữa các tick và nhận thời gian chờ từ chủ phòng."}
    }},
    {20500,L"Reaper và HUD",L"Reaper và bảng đấu mới",{
        {L"Reaper biết tận dụng góc trống",
         L"Reaper canh điểm đón và dùng Flash đánh bồi cả khi cú trước đi chệch gôn.",
         L"Muốn thử sức tối đa, chọn Reaper mức 5 và tắt Thích nghi."},
        {L"Bot xử lý tốt hơn khi đĩa lọt ra sau",
         L"Bot tìm cách né đường đĩa để hạn chế tự đẩy vào gôn nhà.",
         L"Ở mức 4 và 5, bot còn căn góc trả đĩa để phản công."},
        {L"Nhìn nhanh kỹ năng của hai bên",
         L"Hai biểu tượng cạnh tên sáng lên khi người chơi dùng chiêu.",
         L"Thanh dưới nội tại cho biết hiệu ứng còn bao lâu hoặc khi nào hồi xong."},
        {L"Gọn hơn ở mép sân",
         L"Q/E và thanh nộ vẫn ở giữa. Bên trái là tên sân, bên phải là tốc độ đĩa.",
         L"Nhấn Esc để xem chuỗi đánh trả và sân kế tiếp. Mở Changelog bằng F3."}
    },reaper},
    {20400,L"Đấu với máy",L"Tự chọn đối thủ và độ khó",{
        {L"Tám đối thủ với tám lối đánh",
         L"Reaper áp sát và nối Flash với Dash. Maestro thích giữ đĩa bằng Magnet,",
         L"chờ khiên hết rồi dùng Curve Shot đưa đĩa vào góc trống."},
        {L"Chọn từ Chill đến Inferno",
         L"Trong Single, nhấp vào đối thủ để xem cách đánh và bộ chiêu minh họa.",
         L"Kéo thanh độ khó hoặc nhấn phím 1 đến 5. Esc hủy thay đổi."},
        {L"Thích nghi theo từng trận",
         L"Đỡ đĩa nhanh, giữ chuỗi và ghi bàn khiến bot tăng sức ép. Lọt lưới thì bot",
         L"giảm nhịp. Mức này giữ qua các lần đổi sân và đặt lại khi đấu lại."},
        {L"Mỗi trận một kèo",
         L"Bạn có thể bốc ngẫu nhiên bot, độ khó hoặc cả hai khi vào trận.",
         L"Bot đổi cặp kỹ năng giữa các trận và chọn chiêu theo lối đánh khi cấm/chọn."}
    },maestro},
    {20400,L"Duel và cấm chọn",L"Cùng chơi bên trái, cùng chọn luật",{
        {L"Góc nhìn riêng của khách",
         L"Cả hai người chơi đều giữ gôn trái và tấn công sang phải.",
         L"Khán giả thấy sân theo góc nhìn của chủ phòng."},
        {L"Fair Play mặc định bật",
         L"Phòng so phiên bản và mã băm của game. Khác bản chỉ được vào xem.",
         L"Tắt Fair Play thì khách vẫn vào đấu được và thấy cảnh báo nếu khác bản."},
        {L"Đổi trang bị trong phòng chờ",
         L"Với luật Tự chọn, đổi Q/E và nội tại ngay trong sảnh. Chủ phòng có thể",
         L"đổi sân, luật và nhịp độ. Cả hai cần sẵn sàng lại sau khi đổi luật."},
        {L"Mỗi bên cấm 2 và chọn 2 kỹ năng",
         L"A cấm, B chọn, B cấm, A chọn. Lặp lại một vòng. Mỗi lượt có 15 giây.",
         L"Cuối cùng, đổi thứ tự Q/E và chọn nội tại. Single cũng hỗ trợ cấm/chọn."}
    }},
    {20400,L"Kỹ năng chủ động",L"Bắt đĩa, tăng tốc và phòng thủ",{
        {L"Magnet  ·  45 nộ",
         L"Bật trước khi giao đĩa. Đĩa về sân nhà mới bắt đầu tính 4 giây hút.",
         L"Giữ tối đa 5 giây. Lực phóng giảm từ 160% xuống 80% và có thể vượt trần."},
        {L"Power Shot  ·  45 nộ",
         L"Cú đánh tiếp theo trong 6 giây nhân lực lên 1,8 lần và vượt trần trong 1 giây.",
         L"Sau đó đĩa trở về trần hiện tại, kể cả khi người đánh đang dùng Overdrive."},
        {L"Frost  ·  50 nộ và 5 nộ mỗi giây",
         L"Trong tối đa 10 giây, mọi đĩa trên sân nhà bị giới hạn ở 1.000 px/s.",
         L"Cạn nộ thì băng tan ngay. Phải chờ 2 giây mới bật lại được."},
        {L"Khi đĩa rời vùng băng",
         L"Đĩa lấy lại tốc độ gốc và được cộng tối đa 10% trong giới hạn tốc độ.",
         L"Hiệu ứng áp dụng riêng cho từng đĩa, kể cả khi chơi Multi Puck."}
    }},
    {20400,L"Nội tại  ·  1/2",L"Chọn cách tích và tiêu nộ",{
        {L"Spammer  /  Capacitor",
         L"Spammer tăng sức chứa lên 150 nộ. Capacitor giữ tối đa 30 nộ dư,",
         L"bù lại sau khi dùng kỹ năng. Phần dự trữ mất khi có bàn thắng."},
        {L"Parry  /  Precision",
         L"Nhấn Space hoặc chuột trái trong 0,3 giây trước cú đỡ để nhận 15 nộ và 1% tốc.",
         L"Precision thưởng 8 nộ cho cú đỡ chính diện và giảm 60% xoáy do rê vợt."},
        {L"Echo  /  Gambler",
         L"Echo hoàn 15 nộ khi dùng hai chiêu khác nhau trong 1 giây, hồi sau 6 giây.",
         L"Gambler có 25% cơ hội hoàn một nửa phí kích hoạt mỗi chiêu."},
        {L"Quick Draw  /  Insurance",
         L"Quick Draw thưởng 12 nộ nếu trả đĩa trong 0,25 giây đầu khi đĩa về sân.",
         L"Insurance cho thêm 20 nộ khi thủng lưới, trừ pha tự phản lưới."}
    }},
    {20400,L"Nội tại  ·  2/2",L"Phản công và lật ngược tỉ số",{
        {L"Payback",
         L"Thua một ván, ván sau được trữ 200 nộ, nhận gấp đôi nộ và tăng trần tốc",
         L"lên 2.000 px/s. Sau ván đó, Payback nghỉ 3 ván."},
        {L"Momentum  /  Bank Master",
         L"Momentum tăng 3% lực mỗi lần trả, tối đa 5 tầng. Dùng chiêu sẽ mất tầng.",
         L"Bank Master tăng 8% tốc cho mỗi lần nảy trong hai lần đầu sau cú đánh."},
        {L"Berserker  /  Last Stand",
         L"Dưới 25 nộ, Berserker tăng 20% lực và 10% tốc độ vợt tối đa. Last Stand",
         L"tăng 50% nộ khi chỉ đối thủ còn cách chiến thắng một bàn."},
        {L"Oracle  /  Juggernaut",
         L"Cứ 3 giây, Oracle cho bạn 1 giây nhìn trước đường đĩa. Chỉ bạn thấy nét đứt.",
         L"Juggernaut tăng 10% bán kính vợt khi lên cao. Lùi sát gôn thì vợt nhỏ lại."}
    }},
    {20400,L"Giao đĩa và thi đấu",L"Những thay đổi trên sân",{
        {L"Giữ khoảng cách khi giao đĩa",
         L"Khi đếm ngược, cả hai vợt phải ở ngoài vòng giữa và tránh hai đĩa phụ.",
         L"Đĩa có 0,15 giây để rời tâm, tránh tăng tốc đột ngột khi hai bên cùng ép."},
        {L"Xem tốc độ ở góc phải",
         L"Tốc độ tính bằng px/s. Với Multi Puck, bạn thấy tốc độ của đĩa thật nhanh nhất.",
         L"Đĩa bị đóng băng hoặc đang nằm trong Magnet có tốc độ bằng 0."},
        {L"Theo dõi nội tại",
         L"Thanh dưới tên nội tại vơi dần khi hiệu ứng đang chạy và đầy dần khi hồi.",
         L"Payback tính theo ván. Parry, Echo và Oracle tính theo thời gian."},
        {L"Trang bị trước trận",
         L"Chọn một trong 15 nội tại. Đối thủ chỉ biết lựa chọn của bạn khi vào trận.",
         L"Classic và One Shot tắt cả kỹ năng chủ động lẫn nội tại."}
    }},
    {20101,L"Combo và kết nối",L"Đánh bồi và phối hợp kỹ năng",{
        {L"Ice Lock kết hợp Curve Shot",
         L"Đóng băng đĩa, bật Curve Shot rồi đánh về phía đối thủ. Khi băng tan,",
         L"đĩa bay cong nếu bạn chạm cuối và tổng lực hướng sang sân bên kia."},
        {L"Flash dùng được cả khi tấn công",
         L"Đón đĩa đang lao về hoặc đánh bồi trước khi đĩa qua vạch giữa sân.",
         L"Vợt trở về con trỏ sau 0,1 giây. Không có điểm đáp hợp lệ sẽ không mất nộ."},
        {L"Khách LAN thấy phản hồi sớm hơn",
         L"Máy khách dự đoán chuyển động của đĩa và va chạm theo thao tác vừa nhận.",
         L"Chủ phòng vẫn xác nhận diễn biến và điểm số."},
        {L"Canh thời điểm ra chiêu",
         L"Ô Flash báo Công hoặc Thủ. Trong Multi Puck, Flash ưu tiên cứu gôn.",
         L"Với Ice Lock, vòng tím quanh băng cho biết cú xoáy đã sẵn sàng."}
    }},
    {20100,L"Bộ chiêu ban đầu",L"Những cách đổi nhịp trận đấu",{
        {L"Curve Shot và Dash",
         L"Tích xoáy tối đa 4 giây. Trong 0,3 giây xem đường bay, đối thủ chỉ thấy đoạn đầu.",
         L"Bấm Dash trong lúc đó để đĩa tăng tốc 75% trong 0,25 giây khi phóng đi."},
        {L"Ice Lock",
         L"Đóng băng đĩa trong 3 giây. Mỗi cú đánh của hai bên đều cộng vào tổng lực.",
         L"Nhả vợt rồi đánh bồi để tích lực hoặc đánh ngược để đảo hướng."},
        {L"Illusion",
         L"Tạo hai đĩa ảo sau khi đánh sang sân đối thủ. Chúng nảy tường và có thể",
         L"đánh lừa cả bot. Chỉ đĩa thật mới ghi bàn."},
        {L"Shield và Overdrive",
         L"Shield chặn đĩa ở gôn nhà. Overdrive tăng lực 35% và nâng trần lên 2.400 px/s.",
         L"Trong 4 giây đó, bạn được cứu một lần nếu tự đánh đĩa vào lưới nhà."}
    }},
    {20100,L"Ngày ra mắt",L"Puck Rush đến với PixelDeck",{
        {L"Single và Duel",
         L"Đấu máy khi chơi một mình hoặc tạo phòng LAN cho hai người và tối đa",
         L"bốn khán giả. Có thể đặt mã phòng riêng và tìm phòng theo địa chỉ IP."},
        {L"10 sân và 6 luật chơi",
         L"Chọn Classic, Arcade, Chaos, Multi Puck, One Shot hoặc Survival.",
         L"Cứ 3 bàn thắng của hai bên cộng lại, trận đấu chuyển sang sân kế tiếp."},
        {L"Động năng và 10 kỹ năng",
         L"Ở nhịp Động năng, đĩa tăng tốc qua từng cú đánh và mỗi lần nảy gần góc.",
         L"Chọn hai kỹ năng cho Q/E. Giữ Shift trong bảng kỹ năng để đọc chi tiết."},
        {L"Tùy chỉnh theo cách chơi",
         L"Đổi màu vợt, vệt đĩa và hiệu ứng ghi bàn. Nhấn N để bật hoặc tắt bản đồ nhỏ.",
         L"Mở Esc rồi kéo bản đồ đến vị trí muốn đặt. Nhấn R để bật hoặc tắt phát lại."}
    }}
};
inline constexpr int changeCount=int(std::size(changes));
static_assert(changes[0].version==gameVersion);
}
