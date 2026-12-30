# Lab 5: Tự tạo frame bằng AF_PACKET

**Mục tiêu:** Bỏ qua TCP/IP, tự ghép từng byte một frame ARP bằng C rồi gửi thẳng ra `eth0`.

**Chuẩn bị**

- Lab 1 đạt.
- Cổng LAN của laptop có IP `10.0.0.1`. Board không cần IPv4.

**Đạt lab khi:** Nhận được MAC của laptop, trùng với MAC mà Windows hiển thị.

## Các bước

### Bước 1. Biên dịch

- **Chạy trên:** BBB
- **Mục tiêu:** Kiểm tra struct khớp đúng 42 byte ngay lúc biên dịch.

```bash
cd ~/lab5 && gcc -std=gnu11 -Wall -Wextra -O2 -o arp_raw arp_raw.c
```

- **Kết quả mong đợi:** Không có cảnh báo hay lỗi.
- **Nếu không đạt:** Lỗi `static assertion`: struct bị chèn byte, thiếu `packed`.

### Bước 2. Chạy khi chưa có quyền

- **Chạy trên:** BBB
- **Mục tiêu:** Thấy kernel bảo vệ raw socket.

```bash
./arp_raw eth0 10.0.0.2 10.0.0.1
```

- **Kết quả mong đợi:** Báo lỗi quyền và gợi ý `run with sudo, or give the program cap_net_raw`. Biên dịch lại làm mất quyền đã cấp trước đó.

### Bước 3. Cấp quyền

- **Chạy trên:** BBB
- **Mục tiêu:** Cho riêng chương trình này quyền cần thiết, không chạy cả bằng root.

```bash
sudo setcap cap_net_raw=ep ./arp_raw
/sbin/getcap ./arp_raw
```

- **Kết quả mong đợi:** `./arp_raw cap_net_raw=ep`
- **Nếu không đạt:** Làm lại mỗi khi biên dịch.

### Bước 4. Bắt gói

- **Chạy trên:** BBB
- **Mục tiêu:** Đối chiếu gói trên dây với gói mình ghép. Cửa sổ khác.

```bash
tcpdump -i eth0 -n -e -X arp
```

- **Kết quả mong đợi:** Đang chờ, chưa có gói.

### Bước 5. Gửi frame

- **Chạy trên:** BBB
- **Mục tiêu:** Gửi ARP request và đọc câu trả lời.

```bash
./arp_raw eth0 10.0.0.2 10.0.0.1
```

- **Kết quả mong đợi:** `sent (42 bytes)`, `received (60 bytes)`, rồi `10.0.0.1 is at c4:c6:e6:77:b9:16 (... ms)`. Thời gian đã gặp: 2,5 đến 12,5 ms.
- **Nếu không đạt:** `no answer, attempt 1 of 3`: kiểm tra link và IP laptop.

### Bước 6. Đối chiếu MAC

- **Chạy trên:** Laptop, PowerShell
- **Mục tiêu:** Chứng minh câu trả lời là thật.

```powershell
Get-NetAdapter -Name Ethernet | Format-List MacAddress
```

- **Kết quả mong đợi:** `C4-C6-E6-77-B9-16`, trùng bước 5.
- **Nếu không đạt:** Khác: có máy khác dùng cùng IP.

### Bước 7. Xem bảng ARP của kernel

- **Chạy trên:** BBB
- **Mục tiêu:** Thấy raw socket đi vòng qua kernel.

```bash
ip -4 neigh show dev eth0
```

- **Kết quả mong đợi:** Trống nếu `eth0` không có IPv4: kernel không học gì từ gói do chương trình gửi.
- **Nếu không đạt:** Có dòng `10.0.0.1`: bạn còn giữ IP đã đặt ở Lab 2.

---

Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab5)
