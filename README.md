# PixelDeck 2.7.0

Thư viện 5 game chơi đơn offline cho Windows 10/11 x64. [Puck Rush](docs/rush/PUCK_RUSH.md) còn hỗ trợ đấu qua mạng LAN.

**[Tải trọn bộ 5 game (.zip)](https://github.com/huy15912/1000_GameOffline/releases/latest/download/PixelDeck-Windows-x64.zip)** · [Tải riêng Puck Rush (.zip)](https://github.com/huy15912/1000_GameOffline/releases/latest/download/Puck-Rush-Windows-x64.zip) · [Xem các bản phát hành](https://github.com/huy15912/1000_GameOffline/releases)

1. Tải `PixelDeck-Windows-x64.zip` rồi giải nén toàn bộ.
2. Giữ thư mục `games` bên cạnh `PixelDeck.exe`. Mở `PixelDeck.exe`.
3. Chọn game rồi nhấn **Chơi ngay** hoặc **Enter**. Khi thoát game, thư viện hiện lại.

**Puck Rush 2.7.0** có 18 kỹ năng chủ động. Cuộn hoặc kéo dọc để xem thêm trong bảng trang bị và cấm/chọn. Nhấn **F8** trong Duel để xem thông số mạng. Cả phòng cần cập nhật cùng bản.

Game mặc định ẩn chuột khi thi đấu. Trong sảnh, nhấn **F2** để đổi chế độ chuột, **F3** để xem nhật ký. Trong trận, nhấn **Esc** để thả con trỏ, **− / +** để chỉnh độ nhạy và **F7** để chọn độ dài mũi tên.

Nếu chỉ tải Puck Rush, giải nén rồi chạy `Puck Rush.exe`. Nhấn **F3** tại sảnh để xem nhật ký cập nhật. Khi đấu LAN, hãy dùng cùng mạng nội bộ và cùng tệp EXE để vào phòng Fair Play. Hai gói tải ở trên chứa cùng bản Puck Rush.

| Game | Cách chơi |
| --- | --- |
| [Puck Rush](docs/rush/PUCK_RUSH.md) | Air hockey với 8 bot, 5 mức khó và chế độ thích nghi. Đấu LAN, cấm/chọn kỹ năng và chọn 1 trong 15 nội tại. Đổi bàn sau mỗi 3 lần ghi bàn của hai bên. |
| [Skybound](#skybound) | Căn góc phóng máy bay giấy, đón gió và nhặt vàng để bay xa. |
| [Gemvale](#gemvale) | Ghép vật phẩm, phá băng và hoàn thành 18 màn chơi. |
| [Neon Bubble Pop](#neon-bubble-pop-111) | Ngắm bắn, nối màu và thả rơi các cụm bóng. |
| [Neon Breaker](#neon-breaker) | Đỡ bóng, phá gạch và tích kỹ năng. |

Nút **Code → Download ZIP** tải mã nguồn. Nếu muốn tự biên dịch, cài MinGW-w64 có C++20, Direct2D, WIC, XAudio2 và chạy lần lượt trong PowerShell từ thư mục dự án.

```powershell
.\build.ps1
.\build-bubble.ps1
.\build-gemvale.ps1
.\build-skybound.ps1
.\tools\rush\build-rush.ps1
```

Mã nguồn PixelDeck dùng [giấy phép MIT](LICENSE). Hình vật phẩm, khối và cây trong Gemvale thuộc [Faithful 32x](https://faithfulpack.net/) và có [giấy phép riêng](games/Gemvale/LICENSE.txt). Đây là dự án độc lập, phát hành miễn phí.

Chạy `.\tools\rush\build-rush.ps1 -Test` để kiểm thử Puck Rush và mạng loopback trước khi cài vào `games\Puck Rush`. Thêm `-Stage` để chỉ xuất EXE vào `build`. Game dùng Winsock, IP Helper và BCrypt của Windows.

Chạy `.\tools\rush\build-rush-lab.ps1 -Test` để tạo bản thử va chạm trong `games\Puck Rush\Lab`. Chuột phải lưu sáu giây gần nhất vào thư mục `Puck Rush Logs` cạnh bản thử.

Trong Lab, nhấp trái hoặc bấm **Space** để ẩn con trỏ và lái vợt bằng chuyển động chuột. Bấm **Space** lần nữa để tạm dừng và trả con trỏ. Lab cũng tự thả chuột khi chuyển sang cửa sổ khác. Dùng **− / +** để chỉnh độ nhạy trong phiên, **R** để giao lại và **T** để đổi nhịp. Log ghi độ dịch chuyển được chia cho từng bước vật lý ở `raw_dx`, `raw_dy` và độ nhạy ở `gain_pct`.

Trong nhịp **Động năng** của Lab, từ 700 đến 1.740 px/s động năng tích lũy, đường kính hiển thị của đĩa tăng từ 100% lên 120%, đường kính va chạm tăng từ 100% lên 110%. Log ghi hai bán kính ở `visual_radius` và `hit_radius`. Ở cả hai nhịp, đĩa sáng hơn theo tốc độ thực.

Nhấn **F7** để chuyển giữa tự động và các mức dự báo cố định 3, 6, 9 tick. Ở chế độ tự động, mũi tên dự báo 3 tick dưới 700 px/s, 6 tick từ 700 đến dưới 1.300 px/s và 9 tick từ 1.300 px/s. Dự báo tính cả xoáy và nảy thành, bỏ qua cú đánh sắp tới của vợt. Khi quãng bay quá ngắn, đầu mũi tên nằm ngay ngoài viền đĩa.

## Thêm game

- Dùng **Thêm game** hoặc kéo thả file `.exe` vào PixelDeck. Client lưu đường dẫn. Nếu muốn gỡ, bấm **Gỡ liên kết** để giữ nguyên file game trên ổ đĩa.
- Muốn mang cả bộ sang máy khác, đặt mỗi game trong `games\Tên game\Tên game.exe`. Giữ các thư viện và tài nguyên riêng của game cùng cấu trúc ban đầu. Có thể thêm `cover.png` hoặc `cover.jpg` vào thư mục game.
- Client cũng nhận `games\Tên game.exe`, `games\Tên game\game.exe` hoặc một thư mục con có đúng một EXE. Ảnh cùng tên EXE được ưu tiên. Nhấn **F5** để quét lại.
- Chỉ chạy EXE từ nguồn bạn tin cậy. PixelDeck mở tiến trình Windows trực tiếp với thư mục game làm thư mục làm việc.
- **Ctrl+F** tìm tên game, hỗ trợ gõ không dấu. **Esc** khi đang nhập sẽ xóa nội dung tìm kiếm. **F11** bật hoặc tắt toàn màn hình.

## Skybound

Mở `games\Skybound\Skybound.exe` hoặc nhấn **F5** trong PixelDeck rồi chọn **Skybound**. Đây là game một người chơi offline trên Windows x64. Cảnh giấy cắt lớp, máy bay, nhạc và hiệu ứng đều được tạo bằng C++ trong EXE.

Chỉ có một chế độ bay vô tận. Mục tiêu là bay xa nhất trước khi độ cao về 0 m. Ba phong cảnh mở sẵn và dùng chung kỷ lục quãng đường. Điểm của bản theo chặng vẫn được giữ nguyên trong tệp cũ.

- Dùng **← / →** hoặc **A / D** chọn phong cảnh. Nhấn **Enter** ra bệ phóng. Chỉnh góc 12°–65° bằng **↑ / ↓** hoặc **W / S**, nhấn **Space** để phóng. Có thể kéo chuột lên xuống rồi thả. Đường chấm biểu thị quỹ đạo ban đầu khi thả tay.
- Máy bay tự lượn và dần mất độ cao. Nhấn **↑** để ngóc mũi, **↓** để chúi xuống lấy đà. Giữ **↑** quá lâu sẽ hụt đà. Có thể giữ chuột trái và rê lên xuống để lái.
- Nhặt **8 viên vàng** rồi nhấn **Q**, chuột phải hoặc nút **Bật nộ** để tăng tốc, kéo máy bay lên và phục hồi đà. Nộ kéo dài 1,8 giây. Bạn có thể nhặt vàng trong lúc tăng tốc để tích cho lượt sau.
- Mũi tên chỉ chiều gió thổi. Gió xuôi đẩy nhanh, gió ngược làm chậm, gió chéo còn đẩy lên hoặc ép xuống. Né chim lớn, đảo nổi và khinh khí cầu kể cả khi bật nộ. Va chạm làm mất tốc và độ cao.
- Chạm nước sẽ kết thúc lượt và tự lưu kỷ lục. Nhấn **Enter** để trở lại bệ phóng. **Esc / P** tạm dừng khi bay, **F1** xem hướng dẫn, **F2** cài đặt, **M** tắt/bật tiếng, **F11** toàn màn hình.

Kỷ lục và tùy chọn nằm trong mục `[Skybound]` của `%LOCALAPPDATA%\PixelDeck\native.ini`. Để biên dịch và kiểm thử bằng MinGW-w64 có Direct2D và XAudio2, chạy từ thư mục gốc trong PowerShell.

```powershell
.\build-skybound.ps1 -Test
```

Thêm `-Stage` để chỉ biên dịch vào `build` và giữ nguyên bản trong thư viện.

## Gemvale

Mở `games\Gemvale\Gemvale.exe` trên Windows x64 hoặc nhấn **F5** trong PixelDeck rồi chọn **Gemvale**. Bản C++20 chạy offline, dùng Direct2D và XAudio2. Hình và âm thanh nằm trong EXE.

Ở menu và bản đồ, mây trôi qua các đỉnh núi, nước đổ xuống hồ và ánh sáng phản chiếu theo gợn sóng. Vùng thứ ba có cực quang chuyển động. Game cập nhật phong cảnh 30 lần mỗi giây và dừng hoạt cảnh này khi vào bàn ghép. Để dùng nền tĩnh, mở **F2 → Hiệu ứng → Giảm chuyển động**. Ảnh bìa trong thư viện PixelDeck vẫn là PNG tĩnh.

Thu đủ vật phẩm ở cột trái và phá hết băng trước khi hết lượt. Mỗi vùng có 6 màn. Mỗi màn có bàn khởi đầu cố định để bạn thử lại chiến thuật khác. Bàn tự đảo khi hết nước đi.

- Kéo một ô sang ô kề hoặc bấm lần lượt hai ô. Ghép ít nhất 3 món giống nhau theo hàng hoặc cột. Đổi sai không mất lượt.
- Ghép 4 tạo tia quét hàng hoặc cột. Ghép hình L hoặc T tạo ô phá vùng 3 × 3. Ghép lại để kích hoạt, hoặc đổi chỗ hai ô đặc biệt liền nhau.
- Ghép 5 thẳng hàng tạo sao. Đổi sao với một món để thu cả loại đó. Đổi hai sao để dọn bàn.
- Từ màn 5, vật phẩm rơi ưu tiên món còn thiếu, đặc biệt trong 8 lượt cuối. Sau 2 lượt liên tiếp không có combo, game thử nối chuỗi bằng một món mới rơi. Các món đã nằm trên bàn vẫn giữ nguyên.
- Ghép trên ô băng để phá băng. Từ combo ×2, mỗi đợt ghép liên tiếp làm tan thêm tối đa 2 ô băng, ưu tiên góc và mép. Những ô tan thêm giữ nguyên vật phẩm.
- Sau 5 giây chờ hoặc khi nhấn **H**, game gợi ý nước đi có lợi cho mục tiêu hoặc tạo vật phẩm đặc biệt.
- Thu 36 món để nạp cuốc. Nhấn **Q** rồi chọn ô muốn đào. Cuốc phá vùng 3 × 3 và không trừ lượt. Nhấp phải để bỏ chọn.
- Mỗi món cho 50 điểm nhân với độ dài chuỗi, tối đa ×9. Phá băng cộng 55 điểm mỗi ô. Khi thắng, mỗi lượt dư cộng 150 điểm. Thắng ở lượt cuối nhận 1 sao, dư 1 lượt nhận 2 sao, dư từ 2 lượt nhận 3 sao.

| Phím | Thao tác |
| --- | --- |
| Mũi tên, Space hoặc Enter | Di chuyển và chọn ô |
| Tab hoặc Shift + Tab, Enter | Đổi nút và kích hoạt |
| H, Q | Gợi ý, bật hoặc tắt cuốc |
| P, Esc | Tạm dừng, bỏ chọn hoặc quay lại |
| F1, F2 | Sổ tay, cài đặt |
| M, F11 | Âm thanh, toàn màn hình |

Game lưu sao, kỷ lục và tuỳ chọn trong mục `[Gemvale]` của `%LOCALAPPDATA%\PixelDeck\native.ini`. **Chơi tiếp** mở lại từ đầu màn cao nhất đã mở khoá. Ván đang chơi dở không được lưu.

Biên dịch bằng MinGW-w64 với `.\build-gemvale.ps1 -Test`. Thêm `-RefreshArt` để dựng lại ảnh bìa. Luật chơi và tranh nền ở `src/gemvale`, cửa sổ game ở `src/gemvale.cpp`. Bản thử tự chơi cả 18 màn, mô phỏng 500 ván và đo đỉnh tín hiệu PCM của chuỗi combo ở âm lượng tối đa. Bài đo cân bằng chạy thêm 300 ván mỗi màn từ 5 đến 18, chọn ngẫu nhiên nước hợp lệ, không dùng cuốc hoặc gợi ý.

Gemvale sử dụng 24 hình vật phẩm, khối và cây từ [Faithful 32x](https://faithfulpack.net/) phiên bản 1.21.11. Xin giữ nguyên [giấy phép gốc của Faithful](games/Gemvale/LICENSE.txt) khi chia sẻ, ghi nguồn và không thương mại hóa nội dung có sử dụng các hình này. Phong cảnh, logo, giao diện và bố cục màn chơi được tạo riêng cho Gemvale.

## Neon Bubble Pop 1.1.1

Mở `games\Neon Bubble Pop\Neon Bubble Pop.exe` hoặc chọn game trong PixelDeck. Chỉ cần EXE để chơi offline trên Windows x64. PixelDeck ưu tiên ảnh `Neon Bubble Pop.png` cùng thư mục. Nhấn F5 trong thư viện để quét lại.

- **Vô tận** giữ lối chơi của bản HTML. Nối ít nhất 3 bóng cùng màu để phá cụm. Bóng mất liên kết với trần sẽ rơi và cho thêm điểm. Cứ 6 lần bắn không nổ, trần hạ một hàng. Khi lên cấp, ngưỡng giảm dần xuống 4. Chạm vạch hồng là thua.
- **Hành trình** có 12 màn mở sẵn. Dọn sạch trước khi hết lượt để nhận 1–3 sao theo số phát đã dùng. Mỗi màn có bố cục và chuỗi bóng khởi đầu cố định. Trần không hạ.
- **Đua điểm** dùng luật Vô tận với 90 giây. Cú bắn đã rời nòng khi hết giờ vẫn được tính. Tạm dừng cũng dừng đồng hồ.

Mỗi bóng nổ cho 100 điểm, bom cho 120 điểm mỗi bóng, bóng rơi cho 150 điểm. Các điểm này nhân với combo. Bắn trượt làm mất chuỗi. Khi đầy năng lượng, ô kế tiếp nhận luân phiên **Cầu vồng** và **Bom Nova**. Cầu vồng nối các cụm màu chạm nó, tổng cộng cần ít nhất 3 bóng. Nova phá trong phạm vi 2 ô, kể cả qua khoảng trống.

| Phím | Thao tác |
| --- | --- |
| Di chuột, giữ và thả chuột trái | Ngắm và bắn, có thể bật tường |
| A/D hoặc ←/→, Enter | Chỉnh góc và bắn. Giữ Shift để chỉnh chậm |
| Space, chuột phải hoặc bấm bóng kế tiếp | Đổi bóng |
| P hoặc Esc | Tạm dừng hoặc tiếp tục |
| F1 | Xem cách chơi trong ván, nhấn lần nữa để tiếp tục |
| F2 | Đổi giới hạn FPS, VSync, chuyển động, ký hiệu bóng, hiển thị FPS và âm thanh |
| Tab / Shift + Tab, Enter | Chọn nút tiếp theo hoặc trước đó, nhấn Enter để kích hoạt |
| M, F11 | Bật tắt tiếng, bật tắt toàn màn hình |

Mỗi màu có một ký hiệu riêng. Trong **F2**, bấm **Ký hiệu trên bóng** để bật hoặc tắt. Chọn **Chuyển động → Giảm** để bỏ rung, hạt sáng, hiệu ứng phồng bóng và chuyển cảnh. Các chuyển động cần cho việc ngắm và bắn vẫn hoạt động.

Âm lượng trong game mặc định 80%, mỗi lần bấm đổi 20% và quay về 20% sau 100%. Nhấn M để tắt hẳn. Tiếng nổ thay đổi theo nhịp vỡ và hướng trái phải. Bản 1.1.1 sử dụng XAudio2 2.9 để phát trọn từng hiệu ứng stereo. Cần mở lại game sau khi cập nhật EXE. Âm lượng hệ thống được giữ nguyên.

Mặc định 120 FPS, VSync tắt. Có các mức 60, 90, 120, 144, 165, 240 và tự do. Game tính chuyển động 240 bước/giây, dùng chung quỹ đạo giữa đường ngắm và phát bắn. Cài đặt, sao và kỷ lục lưu trong mục `[NeonBubblePop]` của `%LOCALAPPDATA%\PixelDeck\native.ini`. Điểm từ trình duyệt không tự chuyển sang.

### Build riêng Neon Bubble Pop

Đóng game rồi chạy `.\build-bubble.ps1` trong PowerShell với MinGW-w64. Dùng `-RefreshArt` để tạo lại icon và bìa. Thêm `-Test` để kiểm tra luật, 12 màn và 5.000 phát ngẫu nhiên. Thêm `-Benchmark` để mở cửa sổ thử tự ngắm và bắn ở hai mức 120 và 144 FPS, mỗi mức làm nóng 1 giây rồi đo 8 giây. Bài đo dùng hồ sơ riêng trong `build`, tắt tiếng và VSync, bật hiệu ứng. FPS đo số khung game vẽ, có thể khác tần số quét màn hình.

Sau khi chạy `-Test`, có thể nghe thử tiếng vỡ cụm, bóng rơi và Nova trong `build\bubble-sound.wav`. File này được trộn trong bộ nhớ. Để kiểm tra đường phát thực trên máy có hỗ trợ Windows process loopback, dùng `.\build-bubble.ps1 -TestOutput`. Phép thử phát hiệu ứng ở mức 6%, chỉ thu đầu ra của tiến trình thử, không dùng mic. Kiểm tra khoảng mất âm từ 3 ms trong năm đoạn đã biết có tiếng. Dữ liệu thu ở `build\output-fixed.pcm` là stereo 48 kHz, 16 bit.

Để đo tải hiệu ứng, chạy đoạn sau trong PowerShell sau khi đã build với `-Benchmark`. Chế độ thử này dùng bàn tổng hợp 9 hàng, luân phiên bóng thường, Nova và cầu vồng. Cả hai bài đo FPS đều tắt tiếng.

```powershell
$env:BUBBLE_BURSTS = '1'
try {
    .\build\bubble_bench.exe 120
    .\build\bubble_bench.exe 144
} finally {
    Remove-Item Env:BUBBLE_BURSTS
}
```

Mã giao diện nằm ở `src\neon_bubble_pop.cpp`, âm thanh ở `src\bubble_audio.hpp`, luật và nội dung màn ở `src\bubble_game.hpp`, đồ họa ở `src\bubble_art.hpp`. Script `build.ps1` bên dưới vẫn dành riêng cho client và Neon Breaker.

## Neon Breaker

Chơi riêng bằng `games\Neon Breaker\Neon Breaker.exe`. Âm thanh và đồ họa được tạo trong game. Ảnh bìa chỉ dùng ở thư viện.

| Phím | Thao tác |
| --- | --- |
| Chuột, A/D hoặc ←/→ | Di chuyển bệ |
| Chuột trái, Space hoặc Enter | Phóng bóng, giữ để bắn nhanh khi có Laser |
| P hoặc Esc | Tạm dừng, tiếp tục hoặc đóng cài đặt |
| 1, 2, 3, 4 hoặc bấm vào ô | Dùng 1 lượt skill dự trữ |
| F2 | Đổi phím skill, giao diện, FPS, VSync và hiệu ứng. Xem mô tả 8 buff |
| M | Bật hoặc tắt âm thanh |
| F11 | Bật hoặc tắt toàn màn hình |

Mặc định giới hạn 120 FPS, tắt VSync. Vật lý chạy 240 bước mỗi giây. Bộ đếm FPS đo số khung hình game vẽ mỗi giây. Tần số quét màn hình quyết định số lần màn hình làm mới. Sau màn 12, bạn có thể tiếp tục vòng thử thách.

Cài đặt, mục yêu thích và kỷ lục lưu trong `%LOCALAPPDATA%\PixelDeck\native.ini`. Các game thêm qua đường dẫn lưu trong `games.ini` bên cạnh.

### Skill dự trữ

Nhặt **cùng một loại buff 3 lần** khi hiệu ứng còn chạy để tích 1 lượt dự trữ. Mỗi lần nhặt đều làm mới hiệu ứng, kể cả khi kho đầy. Ba vạch nhỏ dưới tên buff báo tiến độ. Nhặt xen kẽ các loại khác vẫn giữ chuỗi. Khi hiệu ứng kết thúc hoặc dùng hết số lần đỡ của Khiên hay Nam châm, chuỗi của loại đó về 0.

- Tích được Bệ dài, Laser, Cầu lửa, Khiên, Nam châm và Chậm. +2 bóng và +1 mạng có hiệu lực tức thì nên không tích.
- Kho có 4 ô, mỗi loại chiếm 1 ô và giữ tối đa 2 lượt. Khi đủ 3 lần nhặt, bộ đếm về 0. Nếu hết chỗ, game báo đầy và giữ nguyên các lượt đã có.
- Các lượt đã tích đi theo bạn qua màn và khi mất mạng. Chơi lại từ đầu sẽ xóa kho. Ô dùng hết sẽ trống, các ô khác giữ nguyên vị trí.
- Dùng 1 lượt sẽ bật lại buff với đầy đủ thời gian và số lần đỡ. Dùng skill không cộng điểm hay tăng chuỗi nhặt.
- Để đổi phím, nhấn **F2 → Skill dự trữ và phím**, bấm phím hiện tại của ô rồi nhấn phím mới. Hỗ trợ chữ cái, số và bàn phím số khi bật Num Lock. A, D, P và M dành cho điều khiển game. Nhấn Esc để hủy hoặc **Khôi phục 1, 2, 3, 4** để quay về mặc định. Các phím đã chọn được lưu cho lần chơi sau.

## Biên dịch với MinGW-w64

Client dùng Win32, Direct2D, DirectWrite và WIC. Game dùng thêm WinMM. Mã nguồn chính nằm trong `src\main.cpp`, `src\neon_breaker.cpp` và phần dùng chung `src\native.hpp`.

Đóng PixelDeck và Neon Breaker trước khi build lại. Trong PowerShell tại thư mục dự án, chạy `.\build.ps1` với `g++.exe` trong PATH và `windres.exe` cùng thư mục với g++.

Để thêm game mới từ một file C++ đã viết, ví dụ với hàm vào `wWinMain`, thay tên và đường dẫn trong lệnh dưới đây.

```powershell
.\build-game.ps1 -Name 'Tên game' -Source '.\src\game_moi.cpp' -Cover '.\bia.png'
```

Có thể bỏ `-Cover`. Với hàm vào khác, dùng `-Entry WinMain` hoặc `-Entry main`. Khi cập nhật game đã có, thêm `-Replace`. Script biên dịch bằng C++20 và đưa EXE vào thư viện, không cần build lại client. Với game HTML, cần viết lại logic, phần vẽ và điều khiển bằng C++ trước bước này.

## Chia sẻ

- Riêng Neon Breaker chỉ cần file EXE của game.
- Để gửi thư viện kèm game, nén `PixelDeck.exe` cùng `games\`. Các liên kết trỏ ra ngoài thư mục này chỉ có hiệu lực trên máy đã thêm chúng.
