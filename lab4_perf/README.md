# Lab 4: Hiệu năng, ngắt và NAPI

**Mục tiêu:** Đo tốc độ thật, tìm xem dây hay CPU là giới hạn, và đếm số gói xử lý trong mỗi lần ngắt.

**Chuẩn bị**

- Lab 1 đạt, link 100 Mbps Full.
- Không chạy việc nặng khác trên board lúc đo.

**Đạt lab khi:** Tốc độ `U` gần 93,6 Mbit/s, `drop 0`, `retrans 0`, và bạn giải thích được vì sao kiểu `d` chậm.

## Các bước

### Bước 1. Chạy server đo

- **Chạy trên:** BBB
- **Mục tiêu:** Server đọc bộ đếm CPU, gói và ngắt của `eth0` trước và sau mỗi lần đo.

```bash
cd ~/lab4 && gcc -Wall -Wextra -O2 -o bench_server bench_server.c
./bench_server
```

- **Kết quả mong đợi:** Không có cảnh báo. Server chờ, chưa in gì.
- **Nếu không đạt:** `Address already in use`: bản cũ còn chạy.

### Bước 2. Tìm số cổng LAN của laptop

- **Chạy trên:** Laptop, PowerShell
- **Mục tiêu:** Địa chỉ `fe80::` cần kèm số cổng để biết gửi ra dây nào.

```powershell
Get-NetAdapter | Format-Table Name,ifIndex,Status,LinkSpeed
```

- **Kết quả mong đợi:** Dòng `Ethernet` có `Status` là `Up`, `100 Mbps`. Ghi lại `ifIndex`, hiện là `23`.
- **Nếu không đạt:** `Disconnected`: làm lại Lab 1. Số khác 23: thay số đó vào các lệnh sau.

### Bước 3. Biên dịch client

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Có chương trình tạo tải từ laptop.

```bash
cd Ethernet_Labs/lab4_perf
gcc -Wall -Wextra -O2 -o bench_client bench_client.c
```

- **Kết quả mong đợi:** Có `bench_client.exe`, không cảnh báo.

### Bước 4. Đo độ trễ

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Đo thời gian 1 byte đi rồi về, 2000 lần.

```bash
./bench_client fe80::86eb:18ff:feed:6727 23 R
```

- **Kết quả mong đợi:** Trung vị khoảng 900 đến 1100 µs. Mức 99% dao động nhiều giữa các lần đo (đã gặp 2,9 và 10 ms).
- **Nếu không đạt:** Trung vị vài chục ms: còn sót `netem` của Lab 6. Xem `/sbin/tc qdisc show dev eth0`.

### Bước 5. Đo chiều nhận

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Xem dây hay CPU giới hạn khi board nhận.

```bash
./bench_client fe80::86eb:18ff:feed:6727 23 U
```

- **Kết quả mong đợi:** Server in khoảng `93.6 Mbit/s`, CPU 70–85%, `rx` khoảng 8100 gói mỗi giây và `1.0 pkt/irq`. Số laptop in cao hơn chút vì tính cả data còn trong bộ đệm.
- **Nếu không đạt:** Thấp hơn 80: xem duplex và CRC ở Lab 1.

### Bước 6. Đo chiều gửi

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Thấy một ngắt dọn được nhiều gói.

```bash
./bench_client fe80::86eb:18ff:feed:6727 23 D
```

- **Kết quả mong đợi:** 90–94 Mbit/s, CPU 53–62%, `tx` khoảng `3 pkt/irq`.
- **Nếu không đạt:** `retrans` khác 0: có mất gói trên đường.

### Bước 7. Đo gói nhỏ

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Thấy chi phí tính theo số lần gọi, không theo số byte.

```bash
./bench_client fe80::86eb:18ff:feed:6727 23 d
```

- **Kết quả mong đợi:** CPU `100%` nhưng chỉ 7–15 Mbit/s. Con số thay đổi theo lần đo; điều cần thấy là CPU đầy mà dây còn trống.

### Bước 8. So với giới hạn của dây

- **Chạy trên:** BBB
- **Mục tiêu:** Kết luận bằng phép tính, không đoán.

```bash
echo '100*1440/1538' | bc -l
```

- **Kết quả mong đợi:** `93.62...`, trùng với bước 5. Vậy ở kiểu `U`, dây là giới hạn chứ không phải CPU.
- **Nếu không đạt:** Không có `bc`: dùng `python3 -c 'print(100*1440/1538)'`.

---

Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab4)
