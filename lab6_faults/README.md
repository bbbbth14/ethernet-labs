# Lab 6: Gây lỗi và khoanh vùng

**Mục tiêu:** Nhìn triệu chứng, chỉ ra đúng tầng bị hỏng. Biết trễ và mất gói ảnh hưởng TCP ra sao.

**Chuẩn bị**

- Lab 4 đã chạy được.
- **Vào board bằng USB** (`ssh debian@192.168.7.2`), để không mất SSH khi `eth0` hỏng.
- `bench_server` đang chạy ở một cửa sổ khác.

**Đạt lab khi:** Đo được tốc độ sụt khi có trễ và mất gói, sau đó `eth0` trở lại như cũ. Bước 8 đến 10 chưa chạy thử trên board này.

## Các bước

### Bước 1. Đo khi bình thường

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Có số gốc để so sánh.

```bash
cd Ethernet_Labs/lab4_perf
./bench_client fe80::86eb:18ff:feed:6727 23 R 50
./bench_client fe80::86eb:18ff:feed:6727 23 D
```

- **Kết quả mong đợi:** Trung vị khoảng 1 ms; chiều gửi 90–94 Mbit/s.
- **Nếu không đạt:** Sửa ở Lab 4 trước rồi mới làm tiếp.

### Bước 2. Gây trễ và mất gói

- **Chạy trên:** BBB
- **Mục tiêu:** Giả lập đường truyền xấu, chỉ ở chiều board gửi ra.

```bash
sudo tc qdisc replace dev eth0 root netem delay 100ms loss 5%
/sbin/tc -s qdisc show dev eth0
```

- **Kết quả mong đợi:** Có dòng `qdisc netem ... delay 100ms loss 5%`.
- **Nếu không đạt:** Không có chữ `netem`: lệnh chưa có tác dụng, chạy lại. Đừng đo khi chưa thấy.

### Bước 3. Đo lại độ trễ

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Xác nhận độ trễ đúng như đã đặt. Chỉ đo 50 lần cho nhanh.

```bash
./bench_client fe80::86eb:18ff:feed:6727 23 R 50
```

- **Kết quả mong đợi:** Trung vị khoảng `103 ms`.

### Bước 4. Đo lại tốc độ hai chiều

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Thấy TCP phản ứng với mất gói.

```bash
./bench_client fe80::86eb:18ff:feed:6727 23 U
./bench_client fe80::86eb:18ff:feed:6727 23 D
```

- **Kết quả mong đợi:** Chiều nhận còn khoảng 84 Mbit/s. Chiều gửi sụt còn khoảng 1 Mbit/s, CPU chỉ 2%: lỗi ở đường truyền, không ở board.

### Bước 5. Xem TCP đang làm gì

- **Chạy trên:** BBB
- **Mục tiêu:** Tìm bằng chứng ngay trong kernel. Chạy trong lúc bước 4 đang đo chiều gửi.

```bash
ss -ti 'sport = :5200'
```

- **Kết quả mong đợi:** `rtt` khoảng 100 ms, `cwnd` thấp (đã gặp 6 đến 16), `retrans` tăng.
- **Nếu không đạt:** Không in gì: phép đo đã xong, chạy lại.

### Bước 6. Gỡ lỗi ra

- **Chạy trên:** BBB
- **Mục tiêu:** Trả mạng về như cũ. Không được quên bước này.

```bash
sudo tc qdisc del dev eth0 root
/sbin/tc qdisc show dev eth0
```

- **Kết quả mong đợi:** Còn `mq` và `pfifo_fast`, không còn `netem`.
- **Nếu không đạt:** `No such file or directory`: đã gỡ rồi.

### Bước 7. Tách riêng trễ và mất gói

- **Chạy trên:** BBB
- **Mục tiêu:** Biết yếu tố nào gây hại. Chạy trong mạng ảo nên không cần sudo và không ảnh hưởng `eth0`.

```bash
cd ~/lab4 && unshare -rn bash split.sh
```

- **Kết quả mong đợi:** Khoảng 94 Mbit/s (bình thường), 84 (chỉ trễ), 57 (chỉ mất gói), 0,9 (cả hai). Từng lỗi thì chịu được, cộng lại thì sập.

### Bước 8. Rút cáp 3 giây

- **Chạy trên:** BBB
- **Mục tiêu:** Thấy PHY báo mất link lên kernel. *Chưa chạy thử.*

```bash
cat /sys/class/net/eth0/carrier_changes
# rút cáp, đợi 3 giây, cắm lại, đợi 5 giây
dmesg | tail -5
cat /sys/class/net/eth0/carrier_changes
```

- **Kết quả mong đợi:** `Link is Down` rồi `Link is Up`; `carrier_changes` tăng 2.
- **Nếu không đạt:** Link không lên lại: làm lại Lab 1.

### Bước 9. Ép 10 Mbps

- **Chạy trên:** BBB
- **Mục tiêu:** Thấy tốc độ do PHY quyết định, MAC phải theo. *Chưa chạy thử.*

```bash
sudo /sbin/ethtool -s eth0 speed 10 duplex full autoneg off
/sbin/ethtool eth0 | grep -E "Speed|Duplex"
# đo xong thì trả lại:
sudo /sbin/ethtool -s eth0 autoneg on
```

- **Kết quả mong đợi:** `Speed: 10Mb/s`. Laptop có thể hiện Half, gọi là lệch duplex: link vẫn lên nhưng nhiều lỗi. Sau khi trả lại: `100Mb/s`, `Full`.
- **Nếu không đạt:** Không lên lại 100: rút cáp cắm lại.

### Bước 10. Giảm MTU

- **Chạy trên:** BBB
- **Mục tiêu:** Thấy MSS đi theo MTU. *Chưa chạy thử trên `eth0`.*

```bash
sudo ip link set eth0 mtu 1300
tcpdump -i eth0 -n -c 2 'port 22'     # trong lúc mở SSH mới qua LAN
sudo ip link set eth0 mtu 1500
```

- **Kết quả mong đợi:** Gói SYN-ACK của board có `mss 1240` (IPv6: 1300 − 40 − 20). Với IPv4 là 1260.
- **Nếu không đạt:** Đừng đặt dưới 1280: Linux sẽ gỡ địa chỉ IPv6 khỏi cổng. Đã kiểm tra điều này trong mạng ảo với MTU 1000.

---

Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab6)
