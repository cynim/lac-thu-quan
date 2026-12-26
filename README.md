# Lạc Thư Quán 樂書館 – firmware máy đọc sách cho người Việt

Firmware cho **Xteink X3, X4, X4 Pro** và **Metalio E-Ink 4 Plus**, làm lại từ [CrossInk](https://github.com/uxjulia/CrossInk) 2.1.0 để đọc truyện tiếng Việt thoải mái hơn: giao diện tiếng Việt, lịch âm, font có dấu rõ ràng và mở được những bộ truyện hàng nghìn chương.

Bản cộng đồng, miễn phí, không phải bản chính thức của CrossInk hay CrossPoint.

![Bảng điều khiển trên X3 và X4 Pro, dữ liệu mẫu](docs/images/ltq/dashboard.png)

## Dành cho người đọc Việt Nam

- **Tiếng Việt là ngôn ngữ mặc định.** Máy chỉ cài sẵn tiếng Việt và tiếng Anh cho gọn; ngôn ngữ khác tải thêm khi cần.
- **Lịch dương kèm lịch âm** ngay trên trang chủ: ngày âm dưới từng ngày, tên năm Can Chi, thứ viết tiếng Việt, tuần bắt đầu từ Thứ Hai.
- **Font Bitter cho cả giao diện lẫn trang sách.** Nét dày, dấu tiếng Việt rõ trên màn hình mực điện tử.
- **Chữ nút bấm vừa ô.** Nhãn tiếng Việt dài có dạng ngắn ("Trang sau" → "Sau") hoặc biểu tượng, không còn tràn ra ngoài.
- **Lề và giãn dòng thoáng hơn** (20 px, 110%), để dấu của hai dòng không dính nhau.
- **Hợp với kho truyện dịch.** Tên truyện và tác giả lấy từ tên file `Tên truyện - Tác giả.epub`, không phụ thuộc thông tin bên trong file vốn hay bị lẫn "[Dịch Full]", "AI Translator".
- **Truyện không có bìa** hiện con dấu 樂 thay cho ô trống.

## Cải thiện so với CrossInk 2.1.0

Hai bản được đo cùng một cách, trên trình giả lập X3, với truyện thật. Càng ít lượt đọc thẻ nhớ thì máy càng nhanh.

| Việc | CrossInk 2.1.0* | Lạc Thư Quán 2.1 |
|---|---|---|
| Mở truyện 7.093 chương khi còn 140 KB RAM trống | Báo "Memory Error" | Mở và đọc được |
| RAM cao nhất khi mở truyện đó lần đầu | 184 KB | 102 KB |
| Mở danh sách chương của truyện đó | hơn 15.000 lượt đọc thẻ | 160 lượt |
| Mở lại truyện 1.600 chương, tới khi hiện trang | 710 lượt | 55 lượt |
| Mở lại truyện đang ở trang bìa | 1.169 lượt | 227 lượt |
| Quét thư viện 100 truyện lần đầu | 8.757 lượt | 1.630 lượt |

\*Mã nguồn CrossInk 2.1.0 trong nhánh crossink-xray, trước khi có thay đổi của Lạc Thư Quán. Tốc độ trên máy thật còn tùy thẻ nhớ.

Tính năng thêm vào:

- **Bảng điều khiển:** truyện đang đọc, đồng hồ, lịch, biểu đồ 7 ngày, chuỗi ngày đọc, pin và thẻ nhớ trên một màn hình.
- **Tự hỏi vị trí khi mở sách:** đọc dở trên máy này, mở máy kia sẽ được hỏi "Tiếp tục từ 45% (X4 Pro)?". Cần Wi-Fi và tài khoản đồng bộ, mặc định tắt.
- **Đồng bộ giờ và lịch** bằng một nút trên trang chủ.
- **Cập nhật qua Wi-Fi** từ chính trang phát hành này.

## So với CrossPoint

CrossInk phát triển từ [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader), nên bản này cũng có sẵn những thứ CrossInk đã bổ sung: thống kê đọc, font đọc Bitter và Lexend Deca, thêm tùy chọn trình bày trang và phím tắt. Cộng thêm phần dành cho người Việt ở trên.

Các con số trong bảng chỉ so với CrossInk. Chúng tôi chưa đo trực tiếp với CrossPoint.

## Tải và cài đặt

Tải ở trang [Releases](https://github.com/cynim/lac-thu-quan/releases/latest). **Chọn đúng file cho máy của bạn, không nạp chéo.**

| Máy | File |
|---|---|
| Xteink X3, X4 | `lac-thu-quan-2.1-x3-x4-firmware.bin` |
| Xteink X4 Pro | `lac-thu-quan-2.1-x4-pro-firmware.bin` |
| Metalio E-Ink 4 Plus | `lac-thu-quan-2.1-metalio_eink4_plus-firmware.bin` |

**Máy đang chạy CrossInk, CrossPoint hoặc bản Lạc Thư Quán cũ (ltq.9 trở về trước):** chép file vào thẻ nhớ, rồi vào `Cài đặt → Hệ thống → Cập nhật chương trình cơ sở thẻ SD`.

**Từ bản 2.1 trở đi:** `Cài đặt → Hệ thống → Kiểm tra cập nhật`, máy tự tải bản mới qua Wi-Fi.

**Cài qua USB:** mở [trang cài đặt của CrossPoint](https://crosspointreader.com/install) bằng Chrome hoặc Edge, chọn đúng máy, vào `Advanced options → Custom .bin` rồi chọn file ở trên.

### Đọc trước khi nạp

- Sao lưu firmware gốc trước. Việc nạp là tự chịu rủi ro.
- Máy Xteink bị khóa USB cần mở khóa trước.
- **Metalio E-Ink 4 Plus:** firmware chỉ hỗ trợ máy dùng chip nguồn màn hình TPS65185. Chưa thấy file firmware gốc đầy đủ được công bố, nên không sao lưu thì có thể không quay lại được.

## Tình trạng thử nghiệm

| Máy | Đã thử |
|---|---|
| X3, X4 | Trình giả lập với truyện thật; các bản trước đã chạy trên X4 thật. Bản 2.1 chưa thử trên máy thật |
| X4 Pro | Trình giả lập. Chưa thử trên máy thật |
| Metalio E-Ink 4 Plus | Mới biên dịch thành công. Chưa thử trên máy thật |

Gặp lỗi, xin báo ở [Issues](https://github.com/cynim/lac-thu-quan/issues), kèm tên máy và phiên bản trong `Cài đặt → Hệ thống → Giới thiệu`. Đừng gửi lỗi của bản này cho CrossInk hay CrossPoint.

## Nguồn gốc và giấy phép

Lạc Thư Quán đứng trên công sức của nhiều người:

- [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) – firmware gốc
- [CrossInk](https://github.com/uxjulia/CrossInk) – bản phát triển mà dự án này dựa vào
- [crossink-xray](https://github.com/glaucon1984/crossink-xray) – hỗ trợ Metalio E-Ink 4 Plus và tính năng X-Ray
- [FreeInk SDK](https://github.com/Free-Ink/freeink-sdk) và [firmware của CloudZao](https://github.com/CloudZao/Metalio-E-INK4-Plus) – điều khiển màn hình
- Font [Bitter](https://fonts.google.com/specimen/Bitter), giấy phép SIL Open Font

Mã nguồn theo giấy phép [MIT](LICENSE); giấy phép của các phần dùng lại nằm trong thư mục [licenses](licenses). Repo không chứa truyện.

Tài liệu gốc tiếng Anh: [hướng dẫn sử dụng](docs/user-guide.md) · [X-Ray](docs/xray.md) · [Metalio E-Ink 4 Plus](docs/metalio-eink4-plus.md)
