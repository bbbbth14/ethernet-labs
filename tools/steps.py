B="BBB"; W="Laptop"; W2="Laptop, PowerShell"; W3="Laptop, Cygwin"
A="fe80::86eb:18ff:feed:6727"
IFN=("Tìm số cổng LAN của laptop",W2,"Địa chỉ `fe80::` cần kèm số cổng để biết gửi ra dây nào.","Get-NetAdapter | Format-Table Name,ifIndex,Status,LinkSpeed","Dòng `Ethernet` có `Status` là `Up`, `100 Mbps`. Ghi lại `ifIndex`, hiện là `23`.","`Disconnected`: làm lại Lab 1. Số khác 23: thay số đó vào các lệnh sau.")
L=[]
def lab(n,d,title,goal,prep,done,steps): L.append(dict(n=n,dir=d,title=title,goal=goal,prep=prep,done=done,steps=steps))

lab(1,"lab1_link","Phần cứng, driver và link","Chứng minh cổng Ethernet được nhận đúng, từ Device Tree đến link, trước khi đụng tới IP.",
["Board đã bật nguồn, cáp LAN đã cắm vào laptop.","Vào board bằng USB: `ssh debian@192.168.7.2`."],
"`bash check.sh` in `7 of 7 passed`.",[
("Xem Device Tree khai cổng nào",B,"Biết kernel được mô tả đúng phần cứng.","cat /proc/device-tree/aliases/ethernet0; echo","`/ocp/interconnect@4a000000/segment@0/target-module@100000/ethernet@0/slave@200`","Không có file: sai DTB hoặc node bị `disabled`."),
("Xem driver MAC",B,"Biết driver nào đang giữ `eth0`, tức là probe đã thành công.","basename $(readlink /sys/class/net/eth0/device/driver)","`cpsw`","Không có `eth0`: xem `dmesg | grep cpsw`, kiểm tra `compatible` và clock."),
("Đọc PHY ID",B,"Chứng minh bus MDIO chạy và chip PHY còn sống.","cat /sys/bus/mdio_bus/devices/4a101000.mdio:00/phy_id","`0x0007c0f1` (SMSC LAN8710A)","Không có file: PHY không trả lời. Rút cả USB và 5V khoảng 10 giây rồi bật lại."),
("Xem driver PHY",B,"Biết kernel đã ghép đúng driver cho chip PHY.","basename \"$(readlink /sys/bus/mdio_bus/devices/4a101000.mdio:00/driver)\"","`SMSC LAN8710!LAN8720`","`Generic PHY`: thiếu `CONFIG_SMSC_PHY`."),
("Đọc log khởi động",B,"Thấy thứ tự thật: MAC, MDIO, PHY, rồi link.","dmesg | grep -iE \"cpsw|mdio|eth0\"","Có `initialized cpsw`, sau đó `phy[0]: ... SMSC LAN8710/LAN8720`, cuối cùng `Link is Up - 100Mbps/Full`. Dòng `couldn't get reset GPIO` lúc 9,05 giây là bình thường: MDIO được thử lại sau đó.","`MDIO device at address 0 is missing`: giống lỗi ở bước 3."),
("Kiểm tra link",B,"Biết hai đầu đã thỏa thuận xong tốc độ và duplex.","/sbin/ethtool eth0 | grep -E \"Speed|Duplex|Auto|Link\"","`Speed: 100Mb/s`, `Duplex: Full`, `Auto-negotiation: on`, `Link detected: yes`","`Link detected: no`: kiểm tra cáp, cổng laptop. `Half`: hai bên cấu hình autoneg khác nhau."),
("Kiểm tra lỗi trên dây",B,"Chứng minh đường MII và cáp truyền sạch, không chỉ có link.","/sbin/ethtool -S eth0 | grep -iE \"crc|align|overrun\"\ncat /sys/class/net/eth0/carrier_changes","Cả 5 bộ đếm bằng `0`. `carrier_changes` không tăng khi chạy lại sau vài giây.","CRC tăng: nghi cáp hoặc `phy-mode`. `carrier_changes` tăng: cáp lỏng hoặc nguồn yếu."),
("Kiểm tra tự động",B,"Gom các bước trên vào một lệnh, dùng lại mỗi khi nghi ngờ phần cứng. `dmesg` ở bước 5 vẫn phải tự đọc.","cd ~/lab1 && bash check.sh","Bảy dòng `PASS`, dòng cuối `7 of 7 passed`.","Dòng `FAIL` đầu tiên là tầng cần sửa trước."),
])
lab(2,"lab2_arp_icmp","ARP và ICMP","Xem hai máy tìm địa chỉ MAC của nhau và ping nhau như thế nào, đến từng gói.",
["Lab 1 đạt.","Cổng LAN của laptop đã đặt `10.0.0.1/24`.","Hai cửa sổ: một vào BBB, một trên laptop."],
"Script báo `Every ping was answered`, và bạn chỉ ra được đâu là ARP request, ARP reply.",[
("Kiểm tra IP laptop",W2,"Hai máy phải cùng mạng con thì mới hỏi ARP trực tiếp.","Get-NetIPAddress -InterfaceAlias Ethernet -AddressFamily IPv4","`IPAddress : 10.0.0.1`, `PrefixLength : 24`","Địa chỉ khác: đặt lại IP tĩnh cho cổng `Ethernet`."),
("Đặt IP cho board",B,"Cho `eth0` một địa chỉ IPv4. Địa chỉ này mất khi khởi động lại.","sudo ip addr add 10.0.0.2/24 dev eth0\nip -br addr show eth0","Dòng `eth0  UP  10.0.0.2/24 fe80::.../64`","`File exists`: đã có sẵn, bỏ qua."),
("Xóa bảng ARP",B,"Buộc board hỏi lại từ đầu, nếu không sẽ không thấy đủ gói ARP.","sudo ip neigh flush dev eth0\nip -4 neigh show dev eth0","Lệnh thứ hai không in gì.","Vẫn còn dòng: có máy vừa liên lạc, chạy lại."),
("Bắt đầu bắt gói",B,"Ghi lại mọi gói ARP và ping trong 20 giây.","cd ~/lab2 && bash capture.sh","`eth0 = 10.0.0.2/24, capturing for 20 s. Now ping 10.0.0.2 from the laptop.`","`has no IPv4 address`: làm lại bước 2."),
("Ping từ laptop",W2,"Tạo gói để quan sát. Chạy ngay khi bước 4 đang đợi.","ping 10.0.0.2","4 dòng `Reply from 10.0.0.2 ... TTL=64`. TTL 64 cho biết máy trả lời chạy Linux.","`Request timed out`: xem kết quả bước 6 để biết hỏng ở ARP hay ICMP."),
("Đọc các gói bắt được",B,"Nhận ra từng gói và thứ tự của chúng.","# script tự in khi hết 20 giây","Request gửi tới `ff:ff:ff:ff:ff:ff` (`who-has 10.0.0.2`), reply gửi thẳng cho laptop (`is-at 84:eb:18:ed:67:27`), rồi từng cặp `echo request` và `echo reply`. Cuối cùng: `ICMP: 4 request, 4 reply` và `Every ping was answered`.","ICMP có mà ARP bằng 0: laptop đã nhớ sẵn MAC. Chạy `arp -d 10.0.0.2` trên laptop bằng quyền admin rồi làm lại từ bước 4."),
("Xem bảng ARP",B,"Thấy kernel đã nhớ MAC của laptop.","ip -4 neigh show dev eth0","`10.0.0.1 lladdr c4:c6:e6:77:b9:16 REACHABLE`, hoặc `STALE` nếu để lâu.","`FAILED`: không ai trả lời ARP. Kiểm tra IP và cáp."),
("Ping chiều ngược lại",B,"Phân biệt lỗi mạng với tường lửa.","ping -c 3 10.0.0.1\nip -4 neigh show dev eth0","Trên laptop này: `100% packet loss`, nhưng bảng ARP vẫn có `lladdr`. Vậy dây và driver tốt, nhiều khả năng tường lửa Windows chặn ICMP.","Nếu ping được: tường lửa đang cho qua, cũng là đúng."),
])
lab(3,"lab3_tcp","TCP socket bằng C","Tự viết server và client, rồi thấy bắt tay, truyền data, đóng kết nối và RST trên dây.",
["Vào được board bằng USB. Lab này đi qua `usb0`, địa chỉ `192.168.7.2`.","Ba cửa sổ: hai vào BBB, một trên laptop."],
"Giải thích được ba kết thúc: client đóng trước, server đóng trước, cổng không ai nghe.",[
("Biên dịch và chạy server",B,"Mở cổng 5000 và chờ. `listen()` làm kernel sẵn sàng bắt tay.","cd ~/lab3 && gcc -Wall -Wextra -O2 -o server server.c\n./server 5000","Không có cảnh báo khi biên dịch, rồi in `listening on port 5000`.","`Address already in use`: server cũ còn chạy, xem `ss -tlnp`."),
("Bắt gói",B,"Quan sát thứ tự gói. Cửa sổ thứ hai.","tcpdump -i usb0 -n -S 'tcp port 5000 or tcp port 5001'","`listening on usb0 ...`, chưa có gói nào.","Báo thiếu quyền: chạy với `sudo`."),
("Biên dịch client",W3,"Có chương trình gọi `connect()` từ laptop.","cd Ethernet_Labs/lab3_tcp\ngcc -Wall -Wextra -O2 -o client client.c","Không có cảnh báo, có file `client.exe`.","Không có `gcc`: mở cửa sổ Cygwin."),
("Client đóng trước",W3,"Thấy một kết nối TCP trọn vẹn.","./client 192.168.7.2 5000 hello","Client in `reply: \"HELLO\"`. Server in `recv = 5 bytes` rồi `recv = 0: client closed first`. tcpdump: `[S]`, `[S.]`, `[.]`, data, `[F.]` từ laptop trước.","Đứng im: sai IP hoặc server chưa chạy."),
("Server đóng trước",W3,"Thấy TIME_WAIT nằm ở bên đóng trước.","./client 192.168.7.2 5000 quit","Client in `server closed first`. Server in `quit: server closes first`.",""),
("Tìm TIME_WAIT",B,"Xác nhận bằng bảng socket của kernel. Chạy trong vòng 60 giây sau bước 5.","ss -tan 'sport = :5000'","Một dòng `TIME-WAIT 192.168.7.2:5000 192.168.7.1:...`. Kết nối ở bước 4 không có ở đây vì TIME_WAIT của nó nằm ở laptop.","Không thấy: đã quá 60 giây."),
("Gọi vào cổng không ai nghe",W3,"Phân biệt \"bị từ chối\" với \"không trả lời\".","./client 192.168.7.2 5001 hello","`connect: Connection refused` sau khoảng 2 giây. tcpdump: mỗi `[S]` được trả bằng `[R.]`; Windows thử lại vài lần.","`timed out`: gói bị chặn, không phải bị từ chối."),
])
lab(4,"lab4_perf","Hiệu năng, ngắt và NAPI","Đo tốc độ thật, tìm xem dây hay CPU là giới hạn, và đếm số gói xử lý trong mỗi lần ngắt.",
["Lab 1 đạt, link 100 Mbps Full.","Không chạy việc nặng khác trên board lúc đo."],
"Tốc độ `U` gần 93,6 Mbit/s, `drop 0`, `retrans 0`, và bạn giải thích được vì sao kiểu `d` chậm.",[
("Chạy server đo",B,"Server đọc bộ đếm CPU, gói và ngắt của `eth0` trước và sau mỗi lần đo.","cd ~/lab4 && gcc -Wall -Wextra -O2 -o bench_server bench_server.c\n./bench_server","Không có cảnh báo. Server chờ, chưa in gì.","`Address already in use`: bản cũ còn chạy."),
IFN,
("Biên dịch client",W3,"Có chương trình tạo tải từ laptop.","cd Ethernet_Labs/lab4_perf\ngcc -Wall -Wextra -O2 -o bench_client bench_client.c","Có `bench_client.exe`, không cảnh báo.",""),
("Đo độ trễ",W3,"Đo thời gian 1 byte đi rồi về, 2000 lần.","./bench_client "+A+" 23 R","Trung vị khoảng 900 đến 1100 µs. Mức 99% dao động nhiều giữa các lần đo (đã gặp 2,9 và 10 ms).","Trung vị vài chục ms: còn sót `netem` của Lab 6. Xem `/sbin/tc qdisc show dev eth0`."),
("Đo chiều nhận",W3,"Xem dây hay CPU giới hạn khi board nhận.","./bench_client "+A+" 23 U","Server in khoảng `93.6 Mbit/s`, CPU 70–85%, `rx` khoảng 8100 gói mỗi giây và `1.0 pkt/irq`. Số laptop in cao hơn chút vì tính cả data còn trong bộ đệm.","Thấp hơn 80: xem duplex và CRC ở Lab 1."),
("Đo chiều gửi",W3,"Thấy một ngắt dọn được nhiều gói.","./bench_client "+A+" 23 D","90–94 Mbit/s, CPU 53–62%, `tx` khoảng `3 pkt/irq`.","`retrans` khác 0: có mất gói trên đường."),
("Đo gói nhỏ",W3,"Thấy chi phí tính theo số lần gọi, không theo số byte.","./bench_client "+A+" 23 d","CPU `100%` nhưng chỉ 7–15 Mbit/s. Con số thay đổi theo lần đo; điều cần thấy là CPU đầy mà dây còn trống.",""),
("So với giới hạn của dây",B,"Kết luận bằng phép tính, không đoán.","echo '100*1440/1538' | bc -l","`93.62...`, trùng với bước 5. Vậy ở kiểu `U`, dây là giới hạn chứ không phải CPU.","Không có `bc`: dùng `python3 -c 'print(100*1440/1538)'`."),
])
lab(5,"lab5_raw_arp","Tự tạo frame bằng AF_PACKET","Bỏ qua TCP/IP, tự ghép từng byte một frame ARP bằng C rồi gửi thẳng ra `eth0`.",
["Lab 1 đạt.","Cổng LAN của laptop có IP `10.0.0.1`. Board không cần IPv4."],
"Nhận được MAC của laptop, trùng với MAC mà Windows hiển thị.",[
("Biên dịch",B,"Kiểm tra struct khớp đúng 42 byte ngay lúc biên dịch.","cd ~/lab5 && gcc -std=gnu11 -Wall -Wextra -O2 -o arp_raw arp_raw.c","Không có cảnh báo hay lỗi.","Lỗi `static assertion`: struct bị chèn byte, thiếu `packed`."),
("Chạy khi chưa có quyền",B,"Thấy kernel bảo vệ raw socket.","./arp_raw eth0 10.0.0.2 10.0.0.1","Báo lỗi quyền và gợi ý `run with sudo, or give the program cap_net_raw`. Biên dịch lại làm mất quyền đã cấp trước đó.",""),
("Cấp quyền",B,"Cho riêng chương trình này quyền cần thiết, không chạy cả bằng root.","sudo setcap cap_net_raw=ep ./arp_raw\n/sbin/getcap ./arp_raw","`./arp_raw cap_net_raw=ep`","Làm lại mỗi khi biên dịch."),
("Bắt gói",B,"Đối chiếu gói trên dây với gói mình ghép. Cửa sổ khác.","tcpdump -i eth0 -n -e -X arp","Đang chờ, chưa có gói.",""),
("Gửi frame",B,"Gửi ARP request và đọc câu trả lời.","./arp_raw eth0 10.0.0.2 10.0.0.1","`sent (42 bytes)`, `received (60 bytes)`, rồi `10.0.0.1 is at c4:c6:e6:77:b9:16 (... ms)`. Thời gian đã gặp: 2,5 đến 12,5 ms.","`no answer, attempt 1 of 3`: kiểm tra link và IP laptop."),
("Đối chiếu MAC",W2,"Chứng minh câu trả lời là thật.","Get-NetAdapter -Name Ethernet | Format-List MacAddress","`C4-C6-E6-77-B9-16`, trùng bước 5.","Khác: có máy khác dùng cùng IP."),
("Xem bảng ARP của kernel",B,"Thấy raw socket đi vòng qua kernel.","ip -4 neigh show dev eth0","Trống nếu `eth0` không có IPv4: kernel không học gì từ gói do chương trình gửi.","Có dòng `10.0.0.1`: bạn còn giữ IP đã đặt ở Lab 2."),
])
lab(6,"lab6_faults","Gây lỗi và khoanh vùng","Nhìn triệu chứng, chỉ ra đúng tầng bị hỏng. Biết trễ và mất gói ảnh hưởng TCP ra sao.",
["Lab 4 đã chạy được.","**Vào board bằng USB** (`ssh debian@192.168.7.2`), để không mất SSH khi `eth0` hỏng.","`bench_server` đang chạy ở một cửa sổ khác."],
"Đo được tốc độ sụt khi có trễ và mất gói, sau đó `eth0` trở lại như cũ. Bước 8 đến 10 chưa chạy thử trên board này.",[
("Đo khi bình thường",W3,"Có số gốc để so sánh.","cd Ethernet_Labs/lab4_perf\n./bench_client "+A+" 23 R 50\n./bench_client "+A+" 23 D","Trung vị khoảng 1 ms; chiều gửi 90–94 Mbit/s.","Sửa ở Lab 4 trước rồi mới làm tiếp."),
("Gây trễ và mất gói",B,"Giả lập đường truyền xấu, chỉ ở chiều board gửi ra.","sudo tc qdisc replace dev eth0 root netem delay 100ms loss 5%\n/sbin/tc -s qdisc show dev eth0","Có dòng `qdisc netem ... delay 100ms loss 5%`.","Không có chữ `netem`: lệnh chưa có tác dụng, chạy lại. Đừng đo khi chưa thấy."),
("Đo lại độ trễ",W3,"Xác nhận độ trễ đúng như đã đặt. Chỉ đo 50 lần cho nhanh.","./bench_client "+A+" 23 R 50","Trung vị khoảng `103 ms`.",""),
("Đo lại tốc độ hai chiều",W3,"Thấy TCP phản ứng với mất gói.","./bench_client "+A+" 23 U\n./bench_client "+A+" 23 D","Chiều nhận còn khoảng 84 Mbit/s. Chiều gửi sụt còn khoảng 1 Mbit/s, CPU chỉ 2%: lỗi ở đường truyền, không ở board.",""),
("Xem TCP đang làm gì",B,"Tìm bằng chứng ngay trong kernel. Chạy trong lúc bước 4 đang đo chiều gửi.","ss -ti 'sport = :5200'","`rtt` khoảng 100 ms, `cwnd` thấp (đã gặp 6 đến 16), `retrans` tăng.","Không in gì: phép đo đã xong, chạy lại."),
("Gỡ lỗi ra",B,"Trả mạng về như cũ. Không được quên bước này.","sudo tc qdisc del dev eth0 root\n/sbin/tc qdisc show dev eth0","Còn `mq` và `pfifo_fast`, không còn `netem`.","`No such file or directory`: đã gỡ rồi."),
("Tách riêng trễ và mất gói",B,"Biết yếu tố nào gây hại. Chạy trong mạng ảo nên không cần sudo và không ảnh hưởng `eth0`.","cd ~/lab4 && unshare -rn bash split.sh","Khoảng 94 Mbit/s (bình thường), 84 (chỉ trễ), 57 (chỉ mất gói), 0,9 (cả hai). Từng lỗi thì chịu được, cộng lại thì sập.",""),
("Rút cáp 3 giây",B,"Thấy PHY báo mất link lên kernel. *Chưa chạy thử.*","cat /sys/class/net/eth0/carrier_changes\n# rút cáp, đợi 3 giây, cắm lại, đợi 5 giây\ndmesg | tail -5\ncat /sys/class/net/eth0/carrier_changes","`Link is Down` rồi `Link is Up`; `carrier_changes` tăng 2.","Link không lên lại: làm lại Lab 1."),
("Ép 10 Mbps",B,"Thấy tốc độ do PHY quyết định, MAC phải theo. *Chưa chạy thử.*","sudo /sbin/ethtool -s eth0 speed 10 duplex full autoneg off\n/sbin/ethtool eth0 | grep -E \"Speed|Duplex\"\n# đo xong thì trả lại:\nsudo /sbin/ethtool -s eth0 autoneg on","`Speed: 10Mb/s`. Laptop có thể hiện Half, gọi là lệch duplex: link vẫn lên nhưng nhiều lỗi. Sau khi trả lại: `100Mb/s`, `Full`.","Không lên lại 100: rút cáp cắm lại."),
("Giảm MTU",B,"Thấy MSS đi theo MTU. *Chưa chạy thử trên `eth0`.*","sudo ip link set eth0 mtu 1300\ntcpdump -i eth0 -n -c 2 'port 22'     # trong lúc mở SSH mới qua LAN\nsudo ip link set eth0 mtu 1500","Gói SYN-ACK của board có `mss 1240` (IPv6: 1300 − 40 − 20). Với IPv4 là 1260.","Đừng đặt dưới 1280: Linux sẽ gỡ địa chỉ IPv6 khỏi cổng. Đã kiểm tra điều này trong mạng ảo với MTU 1000."),
])
lab(7,"lab7_doip","ECU nói DoIP và UDS","BBB đóng vai ECU, laptop đóng vai máy chẩn đoán. Hiểu DoIP chở UDS qua TCP ra sao.",
["Lab 1 đạt.","Hai cửa sổ vào BBB, một cửa sổ Cygwin trên laptop."],
"Đọc được VIN, phân biệt được từ chối ở lớp DoIP với từ chối ở lớp UDS, thời gian trả lời dưới 50 ms.",[
("Chạy ECU",B,"Mở UDP và TCP cổng 13400.","cd ~/lab7 && gcc -std=gnu11 -Wall -Wextra -O2 -o ecu ecu.c\n./ecu","`ECU 1001 ready on port 13400`","`bind/listen: Address already in use`: ECU cũ còn chạy."),
("Bắt gói",B,"Xem byte thật của DoIP. Cửa sổ khác.","tcpdump -i eth0 -n -X port 13400","Đang chờ, chưa có gói.",""),
IFN,
("Biên dịch tester",W3,"Có máy chẩn đoán.","cd Ethernet_Labs/lab7_doip\ngcc -std=gnu11 -Wall -Wextra -O2 -o tester tester.c","Có `tester.exe`, không cảnh báo.",""),
("Tìm ECU và xin phép",W3,"Thấy hai bước bắt buộc trước khi chẩn đoán: tìm xe bằng UDP, xin phép bằng TCP.","./tester 23","Hai dòng đầu: `found ECU 1001, VIN TESTBBB0000000001 ...` và `routing activation: code 0x10 (ok)`.","`no ECU answered`: sai số cổng hoặc ECU chưa chạy."),
("Đọc các câu trả lời UDS",W3,"Phân biệt đồng ý và từ chối. Đây là phần còn lại của output bước 5.","# xem tiếp output của ./tester 23","`10 03` → `50 03 ...`; `22 f1 90` → `62 f1 90` kèm VIN; `22 12 34` → `7f 22 31` (không có mã này); `27 01` → `7f 27 11` (không có dịch vụ). Mỗi yêu cầu có `DoIP ack: 0x8002` trước.",""),
("Kiểm tra thời gian trả lời",W3,"So với hạn P2 = 50 ms của ECU.","./tester 23 | grep time","Mọi dòng dưới 50 ms, thường 2 đến 6 ms.","Khoảng 48 ms: thiếu `TCP_NODELAY`. Muốn thấy lỗi này, chạy `./ecu nagle`."),
("Bỏ qua bước xin phép",W3,"Thấy DoIP chặn trước khi tới UDS.","./tester 23 noroute","`DoIP nack: 0x8003, code 0x02`. ECU in `diagnostic message refused, routing is not active`.","Có câu trả lời `50 03`: ECU thiếu kiểm tra, là lỗi bảo mật."),
])
