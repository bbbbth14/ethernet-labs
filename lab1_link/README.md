# Lab 1: Phần cứng, driver và link

**Mục tiêu:** Chứng minh cổng Ethernet được nhận đúng, từ Device Tree đến link, trước khi đụng tới IP.

**Chuẩn bị**

- Board đã bật nguồn, cáp LAN đã cắm vào laptop.
- Vào board bằng USB: `ssh debian@192.168.7.2`.

**Đạt lab khi:** `bash check.sh` in `7 of 7 passed`.

## Các bước

### Bước 1. Xem Device Tree khai cổng nào

- **Chạy trên:** BBB
- **Mục tiêu:** Biết kernel được mô tả đúng phần cứng.

```bash
cat /proc/device-tree/aliases/ethernet0; echo
```

- **Kết quả mong đợi:** `/ocp/interconnect@4a000000/segment@0/target-module@100000/ethernet@0/slave@200`
- **Nếu không đạt:** Không có file: sai DTB hoặc node bị `disabled`.

### Bước 2. Xem driver MAC

- **Chạy trên:** BBB
- **Mục tiêu:** Biết driver nào đang giữ `eth0`, tức là probe đã thành công.

```bash
basename $(readlink /sys/class/net/eth0/device/driver)
```

- **Kết quả mong đợi:** `cpsw`
- **Nếu không đạt:** Không có `eth0`: xem `dmesg | grep cpsw`, kiểm tra `compatible` và clock.

### Bước 3. Đọc PHY ID

- **Chạy trên:** BBB
- **Mục tiêu:** Chứng minh bus MDIO chạy và chip PHY còn sống.

```bash
cat /sys/bus/mdio_bus/devices/4a101000.mdio:00/phy_id
```

- **Kết quả mong đợi:** `0x0007c0f1` (SMSC LAN8710A)
- **Nếu không đạt:** Không có file: PHY không trả lời. Rút cả USB và 5V khoảng 10 giây rồi bật lại.

### Bước 4. Xem driver PHY

- **Chạy trên:** BBB
- **Mục tiêu:** Biết kernel đã ghép đúng driver cho chip PHY.

```bash
basename "$(readlink /sys/bus/mdio_bus/devices/4a101000.mdio:00/driver)"
```

- **Kết quả mong đợi:** `SMSC LAN8710!LAN8720`
- **Nếu không đạt:** `Generic PHY`: thiếu `CONFIG_SMSC_PHY`.

### Bước 5. Đọc log khởi động

- **Chạy trên:** BBB
- **Mục tiêu:** Thấy thứ tự thật: MAC, MDIO, PHY, rồi link.

```bash
dmesg | grep -iE "cpsw|mdio|eth0"
```

- **Kết quả mong đợi:** Có `initialized cpsw`, sau đó `phy[0]: ... SMSC LAN8710/LAN8720`, cuối cùng `Link is Up - 100Mbps/Full`. Dòng `couldn't get reset GPIO` lúc 9,05 giây là bình thường: MDIO được thử lại sau đó.
- **Nếu không đạt:** `MDIO device at address 0 is missing`: giống lỗi ở bước 3.

### Bước 6. Kiểm tra link

- **Chạy trên:** BBB
- **Mục tiêu:** Biết hai đầu đã thỏa thuận xong tốc độ và duplex.

```bash
/sbin/ethtool eth0 | grep -E "Speed|Duplex|Auto|Link"
```

- **Kết quả mong đợi:** `Speed: 100Mb/s`, `Duplex: Full`, `Auto-negotiation: on`, `Link detected: yes`
- **Nếu không đạt:** `Link detected: no`: kiểm tra cáp, cổng laptop. `Half`: hai bên cấu hình autoneg khác nhau.

### Bước 7. Kiểm tra lỗi trên dây

- **Chạy trên:** BBB
- **Mục tiêu:** Chứng minh đường MII và cáp truyền sạch, không chỉ có link.

```bash
/sbin/ethtool -S eth0 | grep -iE "crc|align|overrun"
cat /sys/class/net/eth0/carrier_changes
```

- **Kết quả mong đợi:** Cả 5 bộ đếm bằng `0`. `carrier_changes` không tăng khi chạy lại sau vài giây.
- **Nếu không đạt:** CRC tăng: nghi cáp hoặc `phy-mode`. `carrier_changes` tăng: cáp lỏng hoặc nguồn yếu.

### Bước 8. Kiểm tra tự động

- **Chạy trên:** BBB
- **Mục tiêu:** Gom các bước trên vào một lệnh, dùng lại mỗi khi nghi ngờ phần cứng. `dmesg` ở bước 5 vẫn phải tự đọc.

```bash
cd ~/lab1 && bash check.sh
```

- **Kết quả mong đợi:** Bảy dòng `PASS`, dòng cuối `7 of 7 passed`.
- **Nếu không đạt:** Dòng `FAIL` đầu tiên là tầng cần sửa trước.

---

Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab1)
