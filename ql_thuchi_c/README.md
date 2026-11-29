# Quản lý Thu Chi Cá Nhân

Đồ án Nhóm 5 dùng C99 trên console để ghi chép giao dịch, xem số dư tháng và theo dõi hạn mức chi tiêu. Thư mục `data/` có 12 giao dịch mẫu, trong đó 2 giao dịch nằm trong thùng rác.

## Chạy trên Orwell Dev-C++ 5.11

1. Giải nén thư mục dự án vào đường dẫn ngắn, không dấu và không có khoảng trắng, ví dụ `D:\ql_thuchi_c`.
2. Trong Dev-C++, mở `ql_thuchi.dev` bằng **File → Open**. Thư mục `data/` cần nằm cạnh project và tệp chạy `ql_thuchi.exe`.
3. Bấm **F11** để biên dịch và chạy. Project cài sẵn các cờ `-std=c99 -Wall -g` và bật định dạng in C99 của MinGW. Khi sửa `models.h`, bấm **F12** để biên dịch lại tất cả.
4. Chọn **1** để đăng nhập bằng tài khoản **admin** và mật khẩu **123456**. Trong menu chính, **0** đăng xuất. Tại màn hình bắt đầu, **0** thoát chương trình.

Nếu cần chỉnh cấu hình compiler, chọn bộ **TDM-GCC 4.9.2** đi kèm bản cài Orwell Dev-C++ 5.11. Trong **Tools → Compiler Options → Settings → Code Generation**, có thể chọn **ISO C99**. Để bảng console hiển thị thẳng cột, hãy dùng tiếng Việt không dấu như trong menu và dữ liệu mẫu.

Trên Linux, có thể kiểm tra bằng GCC. Chạy lệnh từ thư mục chứa `data/`:

```sh
gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -g main.c auth.c transaction.c storage.c analytics.c -o ql_thuchi
./ql_thuchi
```

## Menu chính

| Phím | Chức năng |
| --- | --- |
| 1, 2, 3, 4 | Thêm, xem, sửa hoặc xóa mềm giao dịch |
| 5 | Xem thùng rác và khôi phục theo ID |
| 6 | Tìm từ khóa trong danh mục hoặc mô tả, hoặc tìm theo tháng |
| 7 | Sắp xếp tăng hoặc giảm theo số tiền hoặc ngày |
| 8 | Xem tổng thu, tổng chi, số dư và biểu đồ ASCII theo danh mục chi |
| 9 | Đặt hạn mức cho một tháng |
| 10, 11 | Xuất hoặc nhập toàn bộ giao dịch qua tệp TXT |
| 0 | Đăng xuất |

- Mỗi giao dịch có một ID nguyên dương, duy nhất trong cả danh sách và thùng rác. Sửa giao dịch giữ nguyên ID. Số tiền từ 0,01 đến 1.000.000.000.000 VND, dùng dấu chấm và tối đa hai chữ số thập phân khi nhập. Ngày dùng `YYYY-MM-DD`, tháng dùng `YYYY-MM`. Danh mục có tối đa 29 byte và mô tả có tối đa 99 byte. Cả hai phải có nội dung và không chứa dấu `|`.
- Sổ chứa tối đa 1.000 giao dịch, tính cả bản ghi đã xóa. Danh sách thường, tìm kiếm, sắp xếp, thống kê và kiểm tra ngân sách chỉ tính bản ghi đang hoạt động. Khi hai bản ghi có cùng khóa sắp xếp, bản có ID nhỏ hơn đứng trước.
- Tổng thu và tổng chi dùng để tính số dư của tháng đã chọn. Các thanh ASCII biểu diễn tỷ trọng từng danh mục trên tổng chi của tháng. Hạn mức được lưu cho một tháng. Lưu hạn mức mới sẽ thay giá trị trước đó. Mức từ 80% đến dưới 100%, đúng 100% và vượt 100% có thông báo riêng.

## Dữ liệu và định dạng

| Tệp | Nội dung |
| --- | --- |
| `data/users.txt` | Một hoặc hai dòng `username\|password`. Các tài khoản cố định dùng chung sổ demo. |
| `data/transactions.dat` | Sổ chính. Gồm một `int` ghi số bản ghi, sau đó là mảng `Transaction` được ghi bằng `fwrite`. Có cả cờ `isDeleted`. |
| `data/transactions.txt` | Bản văn bản. Mỗi dòng có 7 trường theo ví dụ bên dưới, gồm cả bản ghi đã xóa. Dòng rỗng được bỏ qua. |
| `data/budget.txt` | Một dòng `YYYY-MM\|HanMuc`, ví dụ `2026-11\|1000000.00`. |

```text
1005|2|An uong|120000.00|2026-11-03|Com trua|0
```

Thứ tự các trường là ID, loại (1 thu hoặc 2 chi), danh mục, số tiền, ngày, mô tả và trạng thái (0 hoạt động hoặc 1 đã xóa).

Chương trình nạp DAT sau lần đăng nhập đầu tiên và tự lưu sau khi thêm, sửa, xóa mềm, khôi phục hoặc nhập TXT thành công. Khi thiếu DAT, chương trình dựng lại từ TXT hợp lệ. Khi thiếu cả hai, chương trình tạo sổ rỗng. Nếu DAT hỏng hoặc khác bố cục struct, chương trình báo lỗi và giữ nguyên tệp. Để phục hồi từ TXT trong trường hợp này, sao lưu DAT hỏng sang tên khác rồi đăng nhập lại. Bố cục DAT phụ thuộc trình biên dịch và kiến trúc máy. Dùng TXT để chuyển dữ liệu giữa những môi trường có bố cục struct khác nhau.

Xuất TXT thay nội dung tệp `data/transactions.txt`. Nhập TXT kiểm tra toàn bộ tệp trước, báo dòng lỗi khi có dữ liệu sai hoặc ID trùng, rồi yêu cầu xác nhận trước khi thay sổ hiện tại. Một tệp TXT rỗng là một sổ rỗng hợp lệ. Chép riêng bản TXT cần giữ trước khi xuất đè. Chương trình chỉ cho một phiên sửa cùng thư mục dữ liệu tại một thời điểm.

## Mã nguồn và tài liệu

- `models.h` định nghĩa `Transaction`, `Account`, `Budget` và các giới hạn.
- `main.c` nối các menu với luồng đăng nhập, giao dịch, thống kê và lưu trữ.
- `auth.c` nạp tài khoản, đối chiếu thông tin và giới hạn 5 lần đăng nhập sai.
- `transaction.c` kiểm tra đầu vào, in bảng và quản lý thêm, sửa, xóa mềm, khôi phục.
- `storage.c` đọc, kiểm tra và ghi các tệp dữ liệu.
- `analytics.c` tìm kiếm, sắp xếp, biểu đồ và ngân sách.
- `DEMO.md` có kịch bản trình bày và 8 ca kiểm thử. `TASK_ASSIGNMENT.md` ghi phân công dự kiến. `SUMMARY.md` ghi kỹ thuật và việc sử dụng AI.

[Kế hoạch 6 tuần](https://sites.google.com/view/seal9-thuchicanhan/full-page-embed) · [Yêu cầu chung](https://docs.google.com/document/d/11s7hl_ZHC4gzp_giWyqBZm-CkpFAf9emgLEKn3XYvBI/edit)
