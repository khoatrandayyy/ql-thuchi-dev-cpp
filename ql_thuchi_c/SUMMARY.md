# Tổng kết kỹ thuật

- `struct` gom các trường thành một bản ghi. Mảng `Transaction` và biến đếm biểu diễn sổ. Hàm thêm giao dịch và hàm nhập dữ liệu nhận con trỏ tới biến đếm để cập nhật số bản ghi cho chương trình gọi.
- Xóa mềm đổi `isDeleted` thành 1. Khôi phục đổi về 0. ID luôn được tra trên toàn mảng, trong khi danh sách thường chỉ in bản ghi hoạt động.
- Tìm kiếm dùng so khớp chuỗi con không phân biệt hoa thường đối với dữ liệu ASCII và so sánh tiền tố năm-tháng cho chế độ tìm theo tháng. Sắp xếp chèn làm việc trên mảng tạm đã lọc. Ngày dạng ISO cho thứ tự thời gian khi so sánh chuỗi.
- `fread` và `fwrite` xử lý mảng struct trong DAT. TXT dùng dấu phân cách và kiểm tra theo từng trường. Tiền được giữ kiểu `double` trong struct theo thiết kế và cộng theo đơn vị 0,01 để so sánh hạn mức đúng tại các mốc.
- Cấu hình C99, mỗi tệp nguồn một đơn vị biên dịch, khai báo hàm trong tệp tiêu đề và cờ `-Wall` giúp phát hiện sớm lỗi kiểu dữ liệu và lỗi tích hợp.

## Tình huống kỹ thuật và cách xử lý

| Tình huống | Cách xử lý trong dự án |
| --- | --- |
| Trình biên dịch mặc định dùng chuẩn C cũ | Gắn `-std=c99` trong project, dùng F12 khi đổi khai báo dùng chung. |
| Đọc số rồi bỏ lại ký tự xuống dòng | Đọc trọn dòng cho từng câu hỏi, kiểm tra rồi mới chuyển đổi số. |
| Bản ghi đã xóa lọt vào tổng chi hoặc kết quả tra cứu | Lọc cờ `isDeleted` trước khi tìm, sắp xếp hoặc cộng dồn. |
| Ổ đĩa không ghi được hoặc DAT thiếu, hỏng | Ghi tệp tạm rồi thay tệp chính khi ghi xong. Giữ sổ hiện tại nếu thao tác lưu thất bại. Khôi phục DAT bị thiếu từ TXT hợp lệ. |
| Làm tròn số tiền khiến ngưỡng cảnh báo sai tại 80% hoặc 100% | Cộng tiền bằng số nguyên theo đơn vị 0,01 và so sánh các mốc bằng số nguyên. |

## Kiểm thử

Tám ca bắt buộc trong `DEMO.md` đã chạy đạt trên GCC/Linux gồm đăng nhập, nhập lỗi, sổ rỗng, xóa mềm, khởi động lại, thiếu DAT, sắp xếp và ngân sách. Các kiểm tra bổ sung bao gồm nhập và xuất TXT, khôi phục trạng thái khi ghi thất bại, giữ nguyên DAT hỏng và ngăn hai phiên sửa cùng lúc. Bộ ca cũng chạy đạt với AddressSanitizer và UndefinedBehaviorSanitizer. Mã nguồn đã biên dịch chéo thành ứng dụng console Windows x64 với MinGW-w64. Nhóm cần chạy F11 và diễn tập trên bản Orwell Dev-C++ 5.11 dùng để trình bày.

## AI Usage

ChatGPT hỗ trợ đọc kế hoạch, tạo mã nguồn, dữ liệu mẫu, tài liệu và chạy kiểm thử tự động trong môi trường Linux. Nhóm cần bổ sung nhật ký những phần mình trực tiếp thực hiện, kết quả chạy tại máy của nhóm và khó khăn thực tế trước khi nộp.
