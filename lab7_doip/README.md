# Lab 7: ECU nói DoIP và UDS

**Mục tiêu:** BBB đóng vai ECU, laptop đóng vai máy chẩn đoán. Hiểu DoIP chở UDS qua TCP ra sao.

**Chuẩn bị**

- Lab 1 đạt.
- Hai cửa sổ vào BBB, một cửa sổ Cygwin trên laptop.

**Đạt lab khi:** Đọc được VIN, phân biệt được từ chối ở lớp DoIP với từ chối ở lớp UDS, thời gian trả lời dưới 50 ms.

## Các bước

### Bước 1. Chạy ECU

- **Chạy trên:** BBB
- **Mục tiêu:** Mở UDP và TCP cổng 13400.

```bash
cd ~/lab7 && gcc -std=gnu11 -Wall -Wextra -O2 -o ecu ecu.c
./ecu
```

- **Kết quả mong đợi:** `ECU 1001 ready on port 13400`
- **Nếu không đạt:** `bind/listen: Address already in use`: ECU cũ còn chạy.

### Bước 2. Bắt gói

- **Chạy trên:** BBB
- **Mục tiêu:** Xem byte thật của DoIP. Cửa sổ khác.

```bash
tcpdump -i eth0 -n -X port 13400
```

- **Kết quả mong đợi:** Đang chờ, chưa có gói.

### Bước 3. Tìm số cổng LAN của laptop

- **Chạy trên:** Laptop, PowerShell
- **Mục tiêu:** Địa chỉ `fe80::` cần kèm số cổng để biết gửi ra dây nào.

```powershell
Get-NetAdapter | Format-Table Name,ifIndex,Status,LinkSpeed
```

- **Kết quả mong đợi:** Dòng `Ethernet` có `Status` là `Up`, `100 Mbps`. Ghi lại `ifIndex`, hiện là `23`.
- **Nếu không đạt:** `Disconnected`: làm lại Lab 1. Số khác 23: thay số đó vào các lệnh sau.

### Bước 4. Biên dịch tester

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Có máy chẩn đoán.

```bash
cd Ethernet_Labs/lab7_doip
gcc -std=gnu11 -Wall -Wextra -O2 -o tester tester.c
```

- **Kết quả mong đợi:** Có `tester.exe`, không cảnh báo.

### Bước 5. Tìm ECU và xin phép

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Thấy hai bước bắt buộc trước khi chẩn đoán: tìm xe bằng UDP, xin phép bằng TCP.

```bash
./tester 23
```

- **Kết quả mong đợi:** Hai dòng đầu: `found ECU 1001, VIN TESTBBB0000000001 ...` và `routing activation: code 0x10 (ok)`.
- **Nếu không đạt:** `no ECU answered`: sai số cổng hoặc ECU chưa chạy.

### Bước 6. Đọc các câu trả lời UDS

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Phân biệt đồng ý và từ chối. Đây là phần còn lại của output bước 5.

```bash
# xem tiếp output của ./tester 23
```

- **Kết quả mong đợi:** `10 03` → `50 03 ...`; `22 f1 90` → `62 f1 90` kèm VIN; `22 12 34` → `7f 22 31` (không có mã này); `27 01` → `7f 27 11` (không có dịch vụ). Mỗi yêu cầu có `DoIP ack: 0x8002` trước.

### Bước 7. Kiểm tra thời gian trả lời

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** So với hạn P2 = 50 ms của ECU.

```bash
./tester 23 | grep time
```

- **Kết quả mong đợi:** Mọi dòng dưới 50 ms, thường 2 đến 6 ms.
- **Nếu không đạt:** Khoảng 48 ms: thiếu `TCP_NODELAY`. Muốn thấy lỗi này, chạy `./ecu nagle`.

### Bước 8. Bỏ qua bước xin phép

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Thấy DoIP chặn trước khi tới UDS.

```bash
./tester 23 noroute
```

- **Kết quả mong đợi:** `DoIP nack: 0x8003, code 0x02`. ECU in `diagnostic message refused, routing is not active`.
- **Nếu không đạt:** Có câu trả lời `50 03`: ECU thiếu kiểm tra, là lỗi bảo mật.

---

Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab7)
