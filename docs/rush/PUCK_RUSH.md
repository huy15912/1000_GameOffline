# Puck Rush

Air hockey cho Windows 10/11 x64. Mở `Puck Rush.exe` hoặc chọn Puck Rush trong PixelDeck. Không cần tài khoản. Single chạy offline. Duel dùng mạng nội bộ.

## Nhật ký cập nhật

Ở sảnh chính, chọn **Changelog** hoặc nhấn **F3**. Chọn mục bên trái, cuộn chuột hoặc dùng phím mũi tên để đổi trang. Nhấn **Esc** hoặc **F3** để quay lại. Biểu tượng sáng kèm nhãn **Mới** đến khi bạn mở nhật ký. Game lưu phiên bản đã xem trong `ChangelogSeen` và báo lại khi có phiên bản mới hơn.

**Puck Rush 2.7.0** có 18 kỹ năng chủ động. Cuộn con lăn hoặc kéo dọc danh sách để xem thêm. Phòng cấm/chọn có 6 ô mỗi hàng, bảng trang bị có 4 ô mỗi hàng. Trong Duel, chủ phòng, khách và người xem cần dùng cùng phiên bản. Mỗi bên cấm 2 và chọn 2 kỹ năng. Khi đã xác nhận, hãy đợi chủ phòng chuyển lượt.

| Kỹ năng | Nộ | Cách dùng |
| --- | ---: | --- |
| Reset | 20 | Đưa đĩa đang bay gần nhất về tốc giao bóng, giữ hướng. Hồi 3 giây. |
| Donate | 30 | Lấy 20% nộ hiện tại và 10% trần nộ đối thủ. Phần nộ nhận thêm có màu hồng. Hiệu lực 2 ván, tối đa 2 lần mỗi trận. |
| Silence | 50 | Khóa kỹ năng chủ động đối thủ 1,5 giây. Hồi 3 giây. |
| Gravity | 40 | Đặt vùng hút cố định tại vị trí vợt trong 3 giây. Đĩa càng gần tâm càng bị hút mạnh. |
| Gamble | 25 | Sau khi trả phí, cơ hội nhận 60 nộ hoặc mất thêm 15 nộ đều là 50%. |
| Mine | 35 | Đặt mìn tại vợt, kích hoạt sau 0,25 giây và hết hạn sau 5 giây. Mỗi bên giữ tối đa 3 quả. Trần tốc cú nổ bằng 200% mức thường. |
| All In | ≥20 | Đốt hết nộ cho cú đánh kế. 20, 60 và 100 nộ tương ứng lực ×2, ×2,5 và ×3. Trên 100 vẫn là ×3. HUD báo trước phần tăng. Đĩa vượt trần đến khi nảy tường hoặc bị đánh trả. |
| Expansion | 100 | Tăng chiều ngang sân thêm 50% trong tối đa 5 ván tính cả ván kích hoạt. Hai bên cùng bật sẽ gấp đôi chiều ngang. Mỗi ván tiếp theo tốn 10 nộ, thiếu thì tự hủy. Nhấn lại để hủy sớm. |

**Puck Rush 2.6.2** giữ vật lý 240 TPS. Khi mạng chập chờn, máy khách đệm hình đĩa tối đa 26 ms và dự đoán tối đa 200 ms. Độ trễ hiển thị giảm khi đĩa đến gần vợt. Máy khách gửi thao tác thường mỗi 8 ms, ưu tiên gửi sớm cú đánh gần đĩa và lệnh kỹ năng. Bảng mạng mặc định ẩn khi vào phòng và khi bắt đầu trận. Nhấn F8 để bật hoặc tắt. Tính năng ghi CSV vẫn nằm ở LAN Lab.

Vào **Cài đặt → Hình ảnh & âm thanh → Giới hạn FPS** hoặc nhấn **F6** trong trận. Sau 240 FPS là **Không giới hạn**. Menu vẫn giới hạn ở 60 FPS.

**Puck Rush 2.6.1** tìm phòng trên từng mạng IPv4 nội bộ và thử lại khi nhập IP. Nếu không thấy phòng, nhập địa chỉ Wi-Fi của chủ phòng. Khi chơi cùng Wi-Fi, chọn địa chỉ của card Wi-Fi thay vì IP VPN hay WSL. Không cần tắt VPN nếu hai máy liên lạc được qua LAN.

- Trong Duel, nhấn **F8** ở phòng chờ hoặc trong trận để xem ping khứ hồi, jitter (độ dao động của ping), tỉ lệ hụt gói ước tính theo số thứ tự, số gói nhận mỗi giây và số bước vật lý mỗi giây (TPS). Gói đến muộn cũng có thể bị tính là hụt. TPS đo khi đĩa đang chơi.
- **Chờ** là thời gian kể từ khi có dữ liệu và xác nhận hai chiều gần nhất. **Loại** đếm gói trạng thái sai dữ liệu mà khách bỏ qua. Khi gián đoạn hơn 0,8 giây trong trận, game tạm dừng và giữ chỗ tối đa 15 giây từ lần liên lạc gần nhất. Chủ động rời phòng sẽ kết thúc kết nối ngay.
- Vào **Cài đặt → Gán phím tắt**, chọn thao tác rồi nhấn phím mới. Nếu trùng, hai thao tác tự đổi phím. Esc hủy gán. Các phím được ghi trong hướng dẫn là phím mặc định.

**Puck Rush 2.6.0** đưa điều khiển chuột ẩn, chống đánh dồn và chỉ hướng đĩa từ Lab vào Single và Duel. Khách LAN nhận thời gian khóa cú đánh từ chủ phòng và nội suy vị trí đĩa giữa các bước vật lý. Khi đấu Fair Play, cả hai nên dùng cùng tệp EXE trong bản phát hành này.

Trong Puck Rush 2.5.0, Reaper canh góc đánh bồi bằng Flash. Các bot xử lý tốt hơn khi đĩa lọt ra sau vợt. Để thử mức khó nhất, chọn Reaper, kéo lên **5 · Inferno** và tắt **Thích nghi**.

## Đánh đĩa

Mở **F2 → Chế độ chuột** ở sảnh để chọn cách lái vợt.

- **Ẩn chuột** mặc định. Chuyển động tay điều khiển vợt trực tiếp. Nhấn **− / +** trong trận để giảm hoặc tăng độ nhạy mỗi lần 5%, mặc định 60%. Khi chạm thành, chỉ cần rê ngược lại là vợt rời thành. **Esc** mở menu và trả con trỏ.
- **Hiện chuột** để vợt đi theo vị trí con trỏ trên sân.
- **F7** chuyển giữa tự động và mũi tên dự báo cố định 3, 6 hoặc 9 tick. Mỗi giây có 240 tick. Tự động dùng 3 tick dưới 700 px/s, 6 tick từ 700 đến dưới 1.300 px/s, 9 tick từ 1.300 px/s. Mũi tên tính cả xoáy và nảy thành. Khi đường dự báo ngắn hơn bán kính đĩa, đầu mũi tên nhô ra khỏi viền để chỉ hướng.
- **F6** đổi giới hạn FPS. Các thiết lập này được giữ khi mở lại game.

Rê chuột trong nửa sân của bạn. Quét vợt nhanh để tăng lực, đánh lệch tâm để tạo xoáy. Đánh đĩa màu xanh chanh vào khe sáng cuối sân đối phương. Cú trả đĩa và cứu thua giúp tích năng lượng. Bấm **Q** hoặc **E** khi đủ năng lượng để dùng kỹ năng tương ứng.

Sau khi vợt đánh trúng, cùng vợt đó phải chờ 5 tick nếu tốc độ đĩa không quá 500 px/s, 4 tick đến 900, 3 tick đến 1.300 và 2 tick ở tốc cao hơn. Từng đĩa và từng vợt có thời gian chờ riêng. Nảy tường không đặt lại bộ đếm.

Đĩa sáng hơn khi tăng tốc. Ở nhịp **Động năng**, từ 700 đến 1.740 px/s tích lũy, đường kính hiển thị tăng dần đến 120% và đường kính va chạm đến 110%. Mỗi đĩa trong Multi Puck có kích thước riêng.

Để đánh bồi trên đường thẳng, nhả vợt cho tách khỏi đĩa rồi quét lên đón lại khi đĩa còn ở nửa sân của bạn. Giữ vợt tì sát chỉ tính một cú. Khi rê nhanh qua tâm đĩa, vợt dừng ở mép tiếp xúc rồi theo đĩa đến khi đường đi thông thoáng.

- **Single** cho bạn chơi bên trái với một trong 8 đối thủ. Dùng mũi tên để đổi sân. Nhấp vào thẻ đối thủ để chọn bot. Nhấp trái để đổi luật, mục tiêu hoặc nhịp độ, nhấp phải để quay lại lựa chọn trước. Chọn Q, E hoặc nội tại trong **Trang bị**.
- **Vợt & kỹ năng** cho phép chọn màu, vệt đĩa, hiệu ứng ghi bàn và hai kỹ năng khác nhau. Mọi lựa chọn đều mở sẵn.
- **N** bật hoặc tắt minimap. Vòng tròn màu là hai vợt. Chấm vàng lõi trắng là đĩa, vệt ngắn phía sau cho biết hướng di chuyển. Multi Puck hiển thị đủ ba đĩa. Illusion tạo thêm hai chấm giống hệt, chỉ người dùng kỹ năng thấy viền tím quanh đĩa thật.
- **Esc** mở menu trong trận. Giữ chuột trái kéo minimap tới vị trí bạn muốn rồi thả để lưu. **F2** tại menu chính cho chọn giữa phía trên hoặc một trong bốn góc. Minimap mặc định bật ở giữa phía trên.
- **R** bật hoặc tắt phát lại sau bàn thắng, mặc định tắt. Trong Duel, chủ phòng chọn cho cả trận. **Space** bỏ qua đoạn đang phát.
- **Esc** tạm dừng khi đấu máy. Trận LAN vẫn tiếp diễn khi mở menu. **M** bật/tắt tiếng. **F11** chuyển toàn màn hình. Tại menu chính nhấn **F1** để xem cách chơi hoặc **F2** để cài đặt.

## Cấm / Chọn

Trong **Single** hoặc **Duel → Tạo phòng**, bấm dòng **Kỹ năng** để chuyển giữa **Tự chọn** và **Cấm / Chọn**. Classic và One Shot tắt cả hai. Với **Tự chọn**, bạn có thể đổi Q/E ngay trong phòng chờ. Mở bảng đổi kỹ năng sẽ hủy sẵn sàng của bạn. Giao diện ẩn bộ kỹ năng của đối thủ đến khi trận đấu bắt đầu.

Ở chế độ **Cấm / Chọn**, mỗi bên cấm 2 và chọn 2 kỹ năng. Bên đi trước được chọn ngẫu nhiên ở trận đầu, rồi đổi bên khi đấu lại. A là bên đi trước.

| Vòng | Lượt 1 | Lượt 2 | Lượt 3 | Lượt 4 |
|---|---|---|---|---|
| 1 | A cấm | B chọn | B cấm | A chọn |
| 2 | A cấm | B chọn | B cấm | A chọn |

Nhấp ô rồi xác nhận. Bạn cũng có thể dùng phím mũi tên và Enter. Giữ Shift để đọc chi tiết. Mỗi lượt có 15 giây. Hết giờ, game tự chốt ngẫu nhiên một kỹ năng hợp lệ. Kỹ năng đã cấm hoặc chọn sẽ bị khóa cho cả hai bên. Sau 8 lượt còn 2 kỹ năng không dùng. Bạn có thêm 15 giây để đảo Q/E hoặc bấm **Sẵn sàng** ngay. Bộ kỹ năng này áp dụng suốt trận, kể cả khi đổi bàn, và không ghi đè bộ tự chọn của bạn.

## Đọc bảng đấu

- Hai biểu tượng cạnh tên mỗi người sáng lên trong 0,4 giây khi dùng chiêu. Hai ô **Q** và **E** dưới sân cho biết chi phí hoặc trạng thái của chiêu bạn mang. Thanh nộ bên dưới ghi số nộ hiện có và giới hạn.
- Ba vạch cạnh tên sân cho biết bạn đang ở ván thứ mấy trên sân này. Mở **Esc** để xem luật, nhịp độ, chuỗi đánh trả và sân tiếp theo.
- Thanh dưới tên nội tại **vơi dần** trong lúc hiệu ứng có tác dụng và **đầy dần** khi hồi. Parry, Echo và Oracle đếm theo giây. Payback hồi theo ván, mỗi vạch tương ứng một ván. Cấp AI thích nghi nằm cạnh tên bot.
- **Tốc độ đĩa** ở góc dưới phải dùng đơn vị px/s của sân. Khi có nhiều đĩa, bảng lấy tốc độ lớn nhất trong số các đĩa thật. Đĩa đang bị giữ hoặc đóng băng có tốc độ 0.

## Nội tại

Chọn một nội tại trong **Vợt & kỹ năng**, khi chuẩn bị đấu máy hoặc trong phòng chờ tự chọn. Mặc định là Spammer. Khi cấm/chọn, dùng 15 giây chốt Q/E để chọn nội tại cho riêng trận đó. Hai người có thể chọn giống nhau. Game chỉ công khai nội tại khi vào trận. Classic và One Shot tắt nội tại.

| Nội tại | Hiệu ứng |
|---|---|
| Spammer | Giữ tối đa 150 nộ. Vẫn bắt đầu với 50. |
| Parry | Nhấn Space hoặc chuột trái khi đang thi đấu. Trong 0,3 giây, cú đỡ đầu tiên cho thêm 15 nộ và 1% tốc đĩa trong giới hạn trần. Trúng thì nghỉ 0,1 giây, hụt thì nghỉ 0,7 giây. Nhả và nhấn lại để dùng tiếp. |
| Gambler | Mỗi lần bật kỹ năng có 25% cơ hội hoàn một nửa phí bật. Không tính phí duy trì và lần nhả Magnet. |
| Momentum | Mỗi cú trả thêm 3% lực, tối đa 5 tầng. Mất tầng khi bật kỹ năng hoặc kết thúc ván. |
| Last Stand | Khi đối thủ chỉ thiếu một bàn để thắng, nhận thêm 50% nộ từ trả đĩa và cứu thua. Tắt khi cả hai cùng ở điểm quyết định. |
| Bank Master | Hai lần nảy tường đầu sau mỗi cú đánh tăng 8% tốc đĩa mỗi lần, không vượt trần. |
| Capacitor | Tích tối đa 30 nộ dư khi đã đầy thanh chính. Dùng kỹ năng sẽ rút phần tích trữ. Xóa nộ dư khi ghi bàn. |
| Precision | Trả đĩa chính diện trong góc 15° nhận thêm 8 nộ và giảm 60% xoáy do rê vợt. |
| Berserker | Dưới 25 nộ, lực đánh tăng 20% và tốc độ vợt tối đa tăng 10%. |
| Quick Draw | Trả đĩa trong 0,25 giây đầu khi nó vào sân nhà cho thêm 12 nộ. Tính riêng từng đĩa. |
| Insurance | Thủng lưới được thêm 20 nộ, trừ khi tự phản lưới. |
| Echo | Dùng hai kỹ năng khác nhau trong vòng 1 giây hoàn 15 nộ. Hồi 6 giây. |
| Payback | Thua một ván sẽ tăng trần nộ lên 200, nhân đôi nộ nhận và tăng trần tốc đĩa lên 2.000 trong ván kế. Overdrive vẫn đạt 2.400. Hết ván xóa nộ vượt 100 và nghỉ 3 ván. |
| Oracle | Cứ 3 giây có 1 giây thấy nét đứt dự báo 1,5 giây tới, kể cả đĩa ảo. Chỉ người trang bị thấy. Va chạm mới có thể thay đổi đường bay. |
| Juggernaut | Tăng 10% bán kính vợt khi cách gôn nhà từ 215 đơn vị. Giảm dần về cỡ thường khi lùi vào 120 đơn vị cuối sân. |

## Giao đĩa

Trong lúc đếm ngược, mép vợt phải nằm ngoài vòng giữa và vùng quanh hai đĩa phụ của Multi Puck. Đĩa có 0,15 giây để rời tâm. Nếu cả hai vẫn ghì chuột vào giữa, vùng chặn được giữ đến khi một bên lùi ra hoặc đĩa rời khu giao.

## Chọn kỹ năng

Nhấp ô **Q** hoặc **E** trước trận hoặc trong **Vợt & kỹ năng** để xem bảng 18 kỹ năng. Rê chuột lên từng ô hoặc dùng phím mũi tên để xem thử. Giữ **Shift** để đọc chi tiết. Bấm Q hoặc E để chuyển ô trang bị. Nhấp ô hoặc nhấn **Enter** để gán. Nếu kỹ năng đã nằm ở phím kia, Q và E sẽ đổi chỗ. **Esc** quay lại mà không đổi lựa chọn.

- **Ice Lock** tốn 50 năng lượng. Đĩa gần vợt nhất đứng yên trong 3 giây. Mũi tên chỉ tổng lực hiện tại, vòng băng và đồng hồ báo thời gian còn lại. Vận tốc trước khi đóng băng được giữ lại. Mỗi lần vợt chạm vào đĩa sẽ cộng lực theo hướng đánh. Cả hai bên đều có thể đánh nếu với tới. Nhả vợt rồi đánh bồi để tích lực, đánh ngược chiều để hãm hoặc đảo hướng.
- **Dash** tốn 30 năng lượng. Đĩa gần nhất tăng tốc 75% trong 0,25 giây theo hướng đang bay. Hãy canh lúc đĩa hướng về phía đối thủ. Khi dùng trên đĩa bị đóng băng, Dash kích hoạt ngay khi băng tan.
- **Magnet** tốn 45 năng lượng. Bạn có thể bật sẵn ngay từ lúc đếm ngược giao đĩa. Khi ô kỹ năng hiện **Chờ**, đồng hồ chưa chạy. Ngay khi có đĩa đang bay trên nửa sân nhà, vòng hút bán kính 145 có hiệu lực trong 4 giây. Vòng đi theo vợt và tự bắt một đĩa. Bấm lại miễn phí để phóng theo mũi tên. Lực phóng giảm đều từ 160% tốc độ nền lúc bắt xuống 120% sau 2,5 giây và 80% khi tự phóng sau 5 giây. Cú phóng được vượt trần cho đến lần chạm vợt tiếp theo.
- **Magnet + Power Shot** cần tổng cộng 90 năng lượng. Bật Magnet trước. Khi đĩa sắp vào vòng hoặc đang được giữ, bấm Power Shot rồi bấm Magnet lần nữa để phóng.
- **Power Shot** tốn 45 năng lượng. Vòng cam quanh vợt đếm ngược 6 giây chờ đánh. Cú đầu tiên nhân lực với 1,8 trước khi áp trần, kể cả ở chế độ Động năng. Vòng cam trên đĩa đếm 1 giây được vượt trần. Thời gian đóng băng và xem đường Curve Shot không tính vào giây này. Khi hết hiệu lực, tốc độ nền quá cao sẽ hạ xuống 1.740 px/s hoặc 2.400 px/s nếu người đánh cuối vẫn còn Overdrive. Đĩa chậm hơn trần giữ nguyên tốc độ hiện tại.
  - Dải tăng tốc trên bàn Neon Circuit và tường lò xo vẫn cộng tốc khi đĩa nảy. Trong 1 giây của Power Shot, thành bàn chỉ tính phần cộng thêm trên tốc độ đến trần thường hoặc trần Overdrive.
- **Curve Shot** tốn 35 năng lượng. Bấm một lần trước khi đánh để tích lực. Sau 2 giây góc cong tối đa là 27,5°, sau 4 giây là 55° và giữ đến cú đánh sang phía đối thủ. Chạm đĩa ở nửa trên bàn để cong xuống, nửa dưới để cong lên. Đĩa đi chậm trong 0,3 giây. Bạn thấy đường dự kiến đến biên gôn, đối thủ và người xem chỉ thấy 145 đơn vị đầu. Vợt, đĩa khác và thay đổi trên sân có thể làm lệch dự báo. Hết nhịp chậm, đĩa trở lại tốc độ cú đánh. Bấm **Dash** trong lúc xem đường để tăng tốc ngay khi đĩa phóng đi, đủ 0,25 giây.
- **Illusion** tốn 50 năng lượng. Bấm khi đĩa bạn đánh đang bay sang phía đối thủ để tạo hai bóng ảo. Chúng bay riêng, nảy tường và biến mất khi chạm vợt, lọt gôn hoặc sau 3 giây. Bóng ảo có thể đánh lừa bot nhưng không tính điểm.
- **Frost** tốn 50 nộ khi bật, sau đó trừ 5 nộ mỗi giây trong tối đa 10 giây (tổng 100 nộ). Nếu chỉ có đúng 50 nộ, game giữ lại nộ và nhắc bạn đánh trả thêm để tránh băng tan tức thì. Cả vùng băng trên nửa sân nhà chỉ tính phí một lần mỗi giây, kể cả khi có 3 đĩa. Cạn nộ thì băng tan ngay, kể cả khi dùng kỹ năng khác. Mỗi lần băng tan phải đợi 2 giây mới bật lại được. Thời gian báo bàn và chờ giao đĩa cũng tính vào 2 giây này. Mọi đĩa trong vùng đều bay tối đa 1.000 px/s, kể cả khi Dash. Qua vạch giữa, đĩa lấy lại tốc gốc và được cộng tối đa 10% cho lượt bay đó. Phần cộng thêm không vượt trần hiện tại và không cộng dồn. Ví dụ, tốc gốc 1.500 sẽ lên 1.650, còn 1.700 chỉ lên 1.740 khi dùng trần thường. Nếu đối thủ cũng bật Frost, trần 1.000 của họ vẫn áp dụng.

Magnet và Frost trừ năng lượng ngay khi bật, kể cả lúc chưa có đĩa trong vùng. Illusion cần có mục tiêu hợp lệ. Curve Shot trừ năng lượng ngay khi bắt đầu tích. Khi chơi LAN, chủ phòng, khách và người xem cần cùng giao thức.
- **Overdrive** tốn 65 năng lượng. Trong 4 giây, lực đánh tăng 35%, trần tốc độ cơ bản của cú đánh tăng từ 1.740 lên 2.400, vợt có hiệu ứng lửa. Khiên cam ở gôn nhà cứu đúng một lần nếu bạn là người chạm đĩa cuối cùng. Đĩa bật ra với tốc độ đang có, giữ chuỗi và động năng. Cú sút của đối thủ vẫn có thể ghi bàn. Nếu Shield cũng đang bật thì Shield đỡ trước.
- **Flash** tốn 45 năng lượng. Tâm đĩa phải ở nửa sân nhà hoặc ngay trên vạch giữa và vợt phải có chỗ đáp. Ô kỹ năng hiện **Thủ** khi có thể chặn đĩa lao về gôn nhà. Khi đĩa đang bay về phía đối thủ, ô hiện **Công**. Rê chuột lên hoặc xuống để ngắm gôn rồi bấm Flash đánh bồi trước khi đĩa qua vạch. Cú đánh bồi tăng tốc 20% từ tốc độ nền tối thiểu 520, vẫn chịu giới hạn tốc độ. Sau 0,1 giây, khi ẩn chuột, vợt trở về vị trí trước Flash cộng phần bạn vừa rê. Khi hiện chuột, vợt về con trỏ. Quãng dịch chuyển này không tạo cú đánh mới. Khi không có mục tiêu hợp lệ, bạn giữ nguyên năng lượng. Multi Puck chỉ xét đĩa trên nửa sân nhà và ưu tiên cứu gôn trước.

### Combo Ice Lock + Curve Shot

Chuẩn bị **85 năng lượng**. Đóng băng đĩa trong tầm với, bật Curve Shot rồi đánh vào đĩa khi băng còn nguyên. Nhấc vợt ra và đánh bồi nếu mũi tên vẫn chỉ về sân nhà. Vòng tím quanh băng báo cú xoáy đã sẵn sàng. Khi băng tan, người chạm cuối sẽ tung cú xoáy nếu đã bật Curve Shot và tổng lực hướng về sân đối thủ. Bạn có 0,3 giây xem đường bay. Muốn đủ 4 giây tích xoáy, hãy bật Curve Shot ít nhất 1 giây trước Ice Lock.

## Chọn đối thủ

Mở **Đấu với máy → Đổi** hoặc **Cài đặt → Đối thủ Single**. Rê chuột lên một bot để xem lối đánh, nhấp để chọn rồi xác nhận bằng nút dưới cùng bên phải. **Esc** hủy thay đổi. Bàn phím hỗ trợ Tab, phím mũi tên và Enter.

- Chọn mức **1–5** bằng thanh kéo, nhấp vào mốc hoặc nhấn phím số. Mức mặc định là 3. Tắt bớt hiệu ứng lửa trong **Cài đặt → Chuyển động → Giảm**.
- Bật ngẫu nhiên cho bot, độ khó hoặc cả hai. Game bốc lại khi bắt đầu trận và khi đấu lại, giữ nguyên trong mỗi trận. Khi bốc độ khó, thanh kéo tạm ẩn và vẫn nhớ mức bạn đã chọn.
- **Reaper** áp sát, có thể dùng Flash để đánh bồi rồi nối Dash. **Maestro** để ý vị trí phòng thủ của bạn, có thể giữ đĩa bằng Magnet chờ khiên hết hạn rồi phóng Curve Shot. Combo minh họa là một trong các bộ kỹ năng bot có thể mang.
- Bật **Thích nghi** để lấy cấp đã chọn hoặc bốc được làm mốc khởi đầu. Xem mức hiện tại cạnh tên bot. Đỡ được đĩa nhanh, đánh trả mạnh, cứu thua, giữ chuỗi và ghi bàn giúp tăng mức. Khi bạn để lọt lưới, bot giảm áp lực.
- Bot thay đổi thời gian phản ứng, tốc độ vợt, khả năng đoán đường đĩa và độ chính xác. Trong Cấm / Chọn, bot ưu tiên kỹ năng theo phong cách chơi, xem lựa chọn đã chốt và tránh lặp cả cặp ở trận kế tiếp. Bật Bot thích nghi vẫn giữ kết quả cấm/chọn. Classic và One Shot vẫn tắt kỹ năng.
- Mức thích nghi giữ nguyên khi đổi sân trong trận và được tính lại từ đầu khi đấu lại. Công tắc không ảnh hưởng Duel.

## Nhịp độ

Chọn **Nhịp độ** trước khi vào trận Single hoặc tạo phòng Duel. Game nhớ lựa chọn của bạn. Trong LAN, chủ phòng chọn cho cả trận và mọi người cần dùng cùng phiên bản.

- **Nhanh** là mặc định, dùng tốc độ giao đĩa và lực đánh gốc. Quét vợt nhanh để đánh mạnh ngay từ đầu.
- **Động năng** tăng tốc qua mỗi cú đánh và mỗi lần nảy thành. Nảy càng gần góc càng được cộng nhiều. Các đĩa tích riêng và trở về mức ban đầu khi giao lại.

## Đổi bàn

Mỗi lần ghi bàn của bất kỳ bên nào tính là một ván. Cứ đủ 3 ván, bàn thi đấu đổi khi giao đĩa tiếp theo. Ví dụ, đang chơi đến 5 bàn và tỉ số là 2–1 thì đĩa tiếp theo được giao trên bàn mới, vẫn giữ tỉ số 2–1. Phát lại luôn dùng sân lúc ghi bàn.

Ván lẻ được tính tiếp sang trận sau. Single lưu sau mỗi bàn thắng, kể cả khi rời trận. Chọn bàn thủ công bắt đầu lại từ ván 1/3. Duel tính theo phòng, bấm **Đấu lại** để chơi tiếp. Hết 10 bàn thi đấu thì quay về bàn đầu.

## Duel qua mạng LAN

Bản này đổi giao thức LAN. Chủ phòng, khách và người xem cần dùng các bản có giao thức tương thích để thấy phòng. Máy khách dự đoán chuyển động của đĩa và va chạm từ thao tác gần nhất. Chủ phòng xác nhận kết quả và điểm số.

**Fair Play** mặc định bật khi tạo phòng. ID hiển thị gồm phiên bản Puck Rush và 6 ký tự rút gọn từ SHA-256 của tệp EXE. Hai máy đối chiếu phiên bản và toàn bộ SHA-256. Nếu khác, người chơi không vào được phòng. Khán giả vẫn được vào nếu đúng mã phòng. Khi tắt Fair Play, khách khác bản thấy cảnh báo ở góc màn hình.

Tự biên dịch có thể tạo ID khác dù cùng mã nguồn. Để chơi Fair Play, hãy dùng cùng tệp EXE. ID do mỗi máy tự báo nên bản game đã bị sửa có thể báo sai. Tính năng này không bảo đảm chống gian lận.

Chủ phòng có thể đổi bàn, luật hoặc nhịp độ trong sảnh. Khi đổi, cả hai phải sẵn sàng lại.

1. Dùng cùng mạng LAN. Trên Windows, nếu được hỏi thì cho phép game kết nối trong mạng riêng đáng tin cậy.
2. Chủ phòng chọn **Duel → Tạo phòng**, đặt tên, mã phòng tùy chọn, chọn bàn và luật.
3. Máy thứ hai chọn **Duel**, nhập tên và mã nếu cần rồi chọn **Vào phòng**. Nếu không thấy phòng, nhập IPv4 ở màn hình chờ của chủ phòng rồi chọn **Tìm theo IP**. Cả hai người chơi đều thấy sân mình ở bên trái và tấn công sang phải. Khán giả xem theo góc của chủ phòng.
4. Cả hai bấm **Sẵn sàng**. Nếu muốn xem, đổi vai trò thành **Khán giả** trước khi vào. Mỗi phòng có 2 người chơi và tối đa 4 khán giả.

Duel dùng UDP 39281. Mỗi máy tạo được một phòng tại một thời điểm. Wi-Fi khách có thể chặn liên lạc giữa các máy. Chủ phòng điều khiển diễn biến trận và phải giữ game mở. Menu Esc không dừng trận LAN. Chỉ dùng mã riêng cho trò chơi.

## Luật

- **Classic** tắt kỹ năng. **Arcade** cho dùng Q/E.
- **Chaos** thay đổi điều kiện sau mỗi 15 giây thi đấu và báo trước 4 giây.
- **Multi Puck** có 3 đĩa. **One Shot** thắng 3 trong tối đa 5 pha. **Survival** mỗi bên có 5 mạng.

Tùy chọn được lưu tại `%LOCALAPPDATA%\PixelDeck\native.ini` trong mục `[PuckRush]`. Mã phòng chỉ dùng trong phiên chơi.
