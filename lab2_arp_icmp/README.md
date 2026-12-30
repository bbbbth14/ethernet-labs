# Lab 2: ARP và ICMP

**Mục tiêu:** Xem hai máy tìm địa chỉ MAC của nhau và ping nhau như thế nào, đến từng gói.

**Chuẩn bị**

- Lab 1 đạt.
- Cổng LAN của laptop đã đặt `10.0.0.1/24`.
- Hai cửa sổ: một vào BBB, một trên laptop.

**Đạt lab khi:** Script báo `Every ping was answered`, và bạn chỉ ra được đâu là ARP request, ARP reply.

## Các bước

### Bước 1. Kiểm tra IP laptop

- **Chạy trên:** Laptop, PowerShell
- **Mục tiêu:** Hai máy phải cùng mạng con thì mới hỏi ARP trực tiếp.

```powershell
Get-NetIPAddress -InterfaceAlias Ethernet -AddressFamily IPv4
```

- **Kết quả mong đợi:** `IPAddress : 10.0.0.1`, `PrefixLength : 24`
- **Nếu không đạt:** Địa chỉ khác: đặt lại IP tĩnh cho cổng `Ethernet`.

### Bước 2. Đặt IP cho board

- **Chạy trên:** BBB
- **Mục tiêu:** Cho `eth0` một địa chỉ IPv4. Địa chỉ này mất khi khởi động lại.

```bash
sudo ip addr add 10.0.0.2/24 dev eth0
ip -br addr show eth0
```

- **Kết quả mong đợi:** Dòng `eth0  UP  10.0.0.2/24 fe80::.../64`
- **Nếu không đạt:** `File exists`: đã có sẵn, bỏ qua.

### Bước 3. Xóa bảng ARP

- **Chạy trên:** BBB
- **Mục tiêu:** Buộc board hỏi lại từ đầu, nếu không sẽ không thấy đủ gói ARP.

```bash
sudo ip neigh flush dev eth0
ip -4 neigh show dev eth0
```

- **Kết quả mong đợi:** Lệnh thứ hai không in gì.
- **Nếu không đạt:** Vẫn còn dòng: có máy vừa liên lạc, chạy lại.

### Bước 4. Bắt đầu bắt gói

- **Chạy trên:** BBB
- **Mục tiêu:** Ghi lại mọi gói ARP và ping trong 20 giây.

```bash
cd ~/lab2 && bash capture.sh
```

- **Kết quả mong đợi:** `eth0 = 10.0.0.2/24, capturing for 20 s. Now ping 10.0.0.2 from the laptop.`
- **Nếu không đạt:** `has no IPv4 address`: làm lại bước 2.

### Bước 5. Ping từ laptop

- **Chạy trên:** Laptop, PowerShell
- **Mục tiêu:** Tạo gói để quan sát. Chạy ngay khi bước 4 đang đợi.

```powershell
ping 10.0.0.2
```

- **Kết quả mong đợi:** 4 dòng `Reply from 10.0.0.2 ... TTL=64`. TTL 64 cho biết máy trả lời chạy Linux.
- **Nếu không đạt:** `Request timed out`: xem kết quả bước 6 để biết hỏng ở ARP hay ICMP.

### Bước 6. Đọc các gói bắt được

- **Chạy trên:** BBB
- **Mục tiêu:** Nhận ra từng gói và thứ tự của chúng.

```bash
# script tự in khi hết 20 giây
```

- **Kết quả mong đợi:** Request gửi tới `ff:ff:ff:ff:ff:ff` (`who-has 10.0.0.2`), reply gửi thẳng cho laptop (`is-at 84:eb:18:ed:67:27`), rồi từng cặp `echo request` và `echo reply`. Cuối cùng: `ICMP: 4 request, 4 reply` và `Every ping was answered`.
- **Nếu không đạt:** ICMP có mà ARP bằng 0: laptop đã nhớ sẵn MAC. Chạy `arp -d 10.0.0.2` trên laptop bằng quyền admin rồi làm lại từ bước 4.

### Bước 7. Xem bảng ARP

- **Chạy trên:** BBB
- **Mục tiêu:** Thấy kernel đã nhớ MAC của laptop.

```bash
ip -4 neigh show dev eth0
```

- **Kết quả mong đợi:** `10.0.0.1 lladdr c4:c6:e6:77:b9:16 REACHABLE`, hoặc `STALE` nếu để lâu.
- **Nếu không đạt:** `FAILED`: không ai trả lời ARP. Kiểm tra IP và cáp.

### Bước 8. Ping chiều ngược lại

- **Chạy trên:** BBB
- **Mục tiêu:** Phân biệt lỗi mạng với tường lửa.

```bash
ping -c 3 10.0.0.1
ip -4 neigh show dev eth0
```

- **Kết quả mong đợi:** Trên laptop này: `100% packet loss`, nhưng bảng ARP vẫn có `lladdr`. Vậy dây và driver tốt, nhiều khả năng tường lửa Windows chặn ICMP.
- **Nếu không đạt:** Nếu ping được: tường lửa đang cho qua, cũng là đúng.

---

Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab2)
