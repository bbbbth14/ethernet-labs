# Lab 3: TCP socket bằng C

**Mục tiêu:** Tự viết server và client, rồi thấy bắt tay, truyền data, đóng kết nối và RST trên dây.

**Chuẩn bị**

- Vào được board bằng USB. Lab này đi qua `usb0`, địa chỉ `192.168.7.2`.
- Ba cửa sổ: hai vào BBB, một trên laptop.

**Đạt lab khi:** Giải thích được ba kết thúc: client đóng trước, server đóng trước, cổng không ai nghe.

## Các bước

### Bước 1. Biên dịch và chạy server

- **Chạy trên:** BBB
- **Mục tiêu:** Mở cổng 5000 và chờ. `listen()` làm kernel sẵn sàng bắt tay.

```bash
cd ~/lab3 && gcc -Wall -Wextra -O2 -o server server.c
./server 5000
```

- **Kết quả mong đợi:** Không có cảnh báo khi biên dịch, rồi in `listening on port 5000`.
- **Nếu không đạt:** `Address already in use`: server cũ còn chạy, xem `ss -tlnp`.

### Bước 2. Bắt gói

- **Chạy trên:** BBB
- **Mục tiêu:** Quan sát thứ tự gói. Cửa sổ thứ hai.

```bash
tcpdump -i usb0 -n -S 'tcp port 5000 or tcp port 5001'
```

- **Kết quả mong đợi:** `listening on usb0 ...`, chưa có gói nào.
- **Nếu không đạt:** Báo thiếu quyền: chạy với `sudo`.

### Bước 3. Biên dịch client

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Có chương trình gọi `connect()` từ laptop.

```bash
cd Ethernet_Labs/lab3_tcp
gcc -Wall -Wextra -O2 -o client client.c
```

- **Kết quả mong đợi:** Không có cảnh báo, có file `client.exe`.
- **Nếu không đạt:** Không có `gcc`: mở cửa sổ Cygwin.

### Bước 4. Client đóng trước

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Thấy một kết nối TCP trọn vẹn.

```bash
./client 192.168.7.2 5000 hello
```

- **Kết quả mong đợi:** Client in `reply: "HELLO"`. Server in `recv = 5 bytes` rồi `recv = 0: client closed first`. tcpdump: `[S]`, `[S.]`, `[.]`, data, `[F.]` từ laptop trước.
- **Nếu không đạt:** Đứng im: sai IP hoặc server chưa chạy.

### Bước 5. Server đóng trước

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Thấy TIME_WAIT nằm ở bên đóng trước.

```bash
./client 192.168.7.2 5000 quit
```

- **Kết quả mong đợi:** Client in `server closed first`. Server in `quit: server closes first`.

### Bước 6. Tìm TIME_WAIT

- **Chạy trên:** BBB
- **Mục tiêu:** Xác nhận bằng bảng socket của kernel. Chạy trong vòng 60 giây sau bước 5.

```bash
ss -tan 'sport = :5000'
```

- **Kết quả mong đợi:** Một dòng `TIME-WAIT 192.168.7.2:5000 192.168.7.1:...`. Kết nối ở bước 4 không có ở đây vì TIME_WAIT của nó nằm ở laptop.
- **Nếu không đạt:** Không thấy: đã quá 60 giây.

### Bước 7. Gọi vào cổng không ai nghe

- **Chạy trên:** Laptop, Cygwin
- **Mục tiêu:** Phân biệt "bị từ chối" với "không trả lời".

```bash
./client 192.168.7.2 5001 hello
```

- **Kết quả mong đợi:** `connect: Connection refused` sau khoảng 2 giây. tcpdump: mỗi `[S]` được trả bằng `[R.]`; Windows thử lại vài lần.
- **Nếu không đạt:** `timed out`: gói bị chặn, không phải bị từ chối.

---

Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab3)
