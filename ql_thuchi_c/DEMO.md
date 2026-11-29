# Kịch bản demo 11 phút

Giải nén một bản riêng để trình bày với 12 giao dịch và hạn mức mẫu. Dùng tháng `2026-11` để so đối chiếu kết quả. Hai bản ghi ban đầu trong thùng rác là 1003 và 1011.

| Thời lượng | Người trình bày | Thao tác và kết quả |
| --- | --- | --- |
| 3 phút 30 giây | A | Đăng nhập thử sai một lần rồi vào bằng `admin` / `123456`. Mục 8 cho thấy đã chi 800.000 VND, chạm 80% của hạn mức 1.000.000 VND. Mục 9 đổi hạn mức xuống 750.000 VND và thấy cảnh báo vượt 100%, rồi đặt lại 1.000.000 VND. |
| 3 phút 30 giây | B | Mục 1 thử ID 1011 đã nằm trong thùng rác. Thêm ID 2001 loại chi, danh mục `Hoc tap`, số tiền 30.000, ngày `2026-11-29`, mô tả `But viet`. Mục 3 sửa thành 35.000. Mục 4 xóa mềm rồi kiểm tra mục 2. Mục 5 khôi phục ID 2001 và kiểm tra giao dịch xuất hiện trở lại. |
| 4 phút | C | Mục 6 tìm `BUT VIET`, sau đó tìm tháng `2026-11`. Mục 7 sắp xếp giảm dần theo tiền. Mục 8 xem thanh ASCII và số dư. Mục 10 xuất TXT, mở tệp để xem các cột và cờ xóa mềm. Mục 11 nhập lại bản TXT vừa xuất. Thoát, mở lại và xem ID 2001 vẫn còn nhờ DAT. |

## Kiểm tra trước khi trình bày

Dùng bản sao thư mục dữ liệu riêng cho từng ca có thay đổi. Bắt đầu từ dữ liệu mẫu trừ khi ca ghi cần sổ rỗng.

| Ca | Cách thử | Kết quả mong đợi |
| --- | --- | --- |
| TC01 | Đăng nhập sai, thử lại đúng, chọn 0. Mở phiên mới và thử sai liên tiếp 5 lần. | Sai thông tin không vào menu. Đăng xuất về màn hình bắt đầu. Phiên kết thúc sau 5 lần sai. |
| TC02 | Nhập chữ vào menu, để trống danh mục, nhập tiền 0 hoặc âm, ngày `2023-02-29`, ngày `2000-02-29` và thử ID 1003. | Menu và các trường sai yêu cầu nhập lại. Ngày năm nhuận hợp lệ được nhận. ID trùng trong thùng rác bị từ chối. |
| TC03 | Trong bản sao, chuyển cả TXT và DAT ra khỏi thư mục `data/`. Đăng nhập rồi xem danh sách, tìm và sắp xếp. | Tạo sổ rỗng, báo danh sách rỗng hoặc không tìm thấy. |
| TC04 | Xóa mềm ID 1005, xem danh sách, tìm `COM TRUA`, sắp xếp, rồi vào thùng rác khôi phục. | Chỉ thùng rác hiển thị ID đó khi đã xóa. Sau khôi phục, danh sách và kết quả tìm hiển thị lại. |
| TC05 | Thêm một ID mới, xóa mềm ID 1006, thoát rồi mở lại. | ID mới vẫn ở danh sách. ID 1006 còn trong thùng rác. |
| TC06 | Trong bản sao, chuyển DAT sang tên khác và giữ TXT. Đăng nhập. | Báo thiếu DAT, đọc 12 bản ghi từ TXT và tạo DAT mới. |
| TC07 | Chạy đủ bốn kết hợp của hai khóa ngày/số tiền với hai chiều tăng/giảm. | Kết quả đúng thứ tự. ID 1003 và 1011 vắng mặt. Nếu đồng hạng thì ID nhỏ đứng trước. |
| TC08 | Với hạn mức mẫu, xem thống kê tháng 11 để thấy 80%. Thêm khoản chi 200.000, rồi sửa thành 200.000,01 VND bằng cách nhập `200000.01`. | Hiện đúng ba trạng thái đạt 80%, chạm 100% và vượt 100%. |

Kết quả ban đầu cho tháng 11/2026 là tổng thu 2.950.000 VND, tổng chi 800.000 VND và số dư 2.150.000 VND. Danh mục `An uong` chiếm 37,50% tổng chi.
