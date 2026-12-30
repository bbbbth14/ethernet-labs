# Ethernet Labs trên BeagleBone Black

Làm theo thứ tự. Mỗi folder có `README.md` ghi từng bước: chạy ở đâu, mục tiêu, lệnh, kết quả mong đợi, và cách xử lý khi không đạt.

| Lab | Folder | Mục tiêu | Số bước |
|---|---|---|---|
| 1 | [lab1_link](lab1_link/README.md) | Chứng minh cổng Ethernet được nhận đúng, từ Device Tree đến link, trước khi đụng tới IP. | 8 |
| 2 | [lab2_arp_icmp](lab2_arp_icmp/README.md) | Xem hai máy tìm địa chỉ MAC của nhau và ping nhau như thế nào, đến từng gói. | 8 |
| 3 | [lab3_tcp](lab3_tcp/README.md) | Tự viết server và client, rồi thấy bắt tay, truyền data, đóng kết nối và RST trên dây. | 7 |
| 4 | [lab4_perf](lab4_perf/README.md) | Đo tốc độ thật, tìm xem dây hay CPU là giới hạn, và đếm số gói xử lý trong mỗi lần ngắt. | 8 |
| 5 | [lab5_raw_arp](lab5_raw_arp/README.md) | Bỏ qua TCP/IP, tự ghép từng byte một frame ARP bằng C rồi gửi thẳng ra `eth0`. | 7 |
| 6 | [lab6_faults](lab6_faults/README.md) | Nhìn triệu chứng, chỉ ra đúng tầng bị hỏng. Biết trễ và mất gói ảnh hưởng TCP ra sao. | 10 |
| 7 | [lab7_doip](lab7_doip/README.md) | BBB đóng vai ECU, laptop đóng vai máy chẩn đoán. Hiểu DoIP chở UDS qua TCP ra sao. | 8 |

## Tài liệu

- [docs/ethernet_flow.html](docs/ethernet_flow.html): sơ đồ, giải thích, kết quả đo, so sánh TI và Qualcomm
- [docs/packet_animation.html](docs/packet_animation.html): ảnh động một gói tin đi qua hệ thống

Tải về rồi mở bằng trình duyệt, không cần mạng.

## Sửa các bước

Sửa `tools/steps.py`, rồi chạy `python tools/mk_steps.py . docs/ethernet_flow.html`. Lệnh này cập nhật cả README lẫn HTML.

## Kết nối tới board

| Đường | Lệnh |
|---|---|
| USB | `ssh debian@192.168.7.2` |
| LAN | `ssh debian@fe80::86eb:18ff:feed:6727%23` (`23` là số cổng LAN của laptop) |

Trên board, code nằm ở `~/lab1` đến `~/lab7`. Riêng `split.sh` của Lab 6 nằm trong `~/lab4`.
Chép file lên board, ví dụ: `scp server.c debian@192.168.7.2:lab3/`
