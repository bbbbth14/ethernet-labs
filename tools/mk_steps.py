import re,html,sys,os
from steps import L
R=sys.argv[1]; P=sys.argv[2]
def md(l):
    o=["# Lab %d: %s"%(l["n"],l["title"]),"","**Mục tiêu:** "+l["goal"],"","**Chuẩn bị**",""]+["- "+x for x in l["prep"]]+["","**Đạt lab khi:** "+l["done"],"","## Các bước",""]
    for i,(t,w,g,c,e,f) in enumerate(l["steps"],1):
        o+=["### Bước %d. %s"%(i,t),"","- **Chạy trên:** "+w,"- **Mục tiêu:** "+g,"","```bash" if "PowerShell" not in w else "```powershell",c,"```","","- **Kết quả mong đợi:** "+e]
        if f: o.append("- **Nếu không đạt:** "+f)
        o.append("")
    o+=["---","","Phần giải thích, kết quả đo và sơ đồ: [ethernet_flow.html](../docs/ethernet_flow.html#lab%d)"%l["n"],""]
    return "\n".join(o)
for l in L: open(os.path.join(R,l["dir"],"README.md"),"w",encoding="utf-8",newline="\n").write(md(l))
idx=["# Ethernet Labs trên BeagleBone Black","","Làm theo thứ tự. Mỗi folder có `README.md` ghi từng bước: chạy ở đâu, mục tiêu, lệnh, kết quả mong đợi, và cách xử lý khi không đạt.","","| Lab | Folder | Mục tiêu | Số bước |","|---|---|---|---|"]+["| %d | [%s](%s/README.md) | %s | %d |"%(l["n"],l["dir"],l["dir"],l["goal"],len(l["steps"])) for l in L]
idx+=["","## Tài liệu","","- [docs/ethernet_flow.html](docs/ethernet_flow.html): sơ đồ, giải thích, kết quả đo, so sánh TI và Qualcomm","- [docs/packet_animation.html](docs/packet_animation.html): ảnh động một gói tin đi qua hệ thống","","Tải về rồi mở bằng trình duyệt, không cần mạng.","","## Sửa các bước","","Sửa `tools/steps.py`, rồi chạy `python tools/mk_steps.py . docs/ethernet_flow.html`. Lệnh này cập nhật cả README lẫn HTML.","","## Kết nối tới board","","| Đường | Lệnh |","|---|---|","| USB | `ssh debian@192.168.7.2` |","| LAN | `ssh debian@fe80::86eb:18ff:feed:6727%23` (`23` là số cổng LAN của laptop) |","","Trên board, code nằm ở `~/lab1` đến `~/lab7`. Riêng `split.sh` của Lab 6 nằm trong `~/lab4`.","Chép file lên board, ví dụ: `scp server.c debian@192.168.7.2:lab3/`",""]
open(os.path.join(R,"README.md"),"w",encoding="utf-8",newline="\n").write("\n".join(idx))
def c(s):
    s=html.escape(s,0); s=re.sub(r'`([^`]+)`',r'<code>\1</code>',s); s=re.sub(r'\*\*(.+?)\*\*',r'<b>\1</b>',s); return re.sub(r'(?<![\w*])\*([^*<>]+)\*',r'<i>\1</i>',s)
def ht(l):
    o='<p><b>Folder:</b> <code>Ethernet_Labs/%s</code>. <b>Đạt lab khi:</b> %s</p><h4>Chuẩn bị</h4><ul>%s</ul><h4>Các bước</h4><ol class="steps">'%(l["dir"],c(l["done"]),"".join("<li>%s</li>"%c(x) for x in l["prep"]))
    for t,w,g,k,e,f in l["steps"]:
        o+='<li><b class="t">%s</b> <span class="w %s">%s</span><p><b>Mục tiêu:</b> %s</p><pre>%s</pre><p class="ex"><b>Kết quả mong đợi:</b> %s</p>%s</li>'%(c(t),"b" if w=="BBB" else "l",w,c(g),html.escape(k,0),c(e),'<p class="no"><b>Nếu không đạt:</b> %s</p>'%c(f) if f else "")
    return '<!--steps-->'+o+'</ol><!--/steps-->'
p=open(P,encoding="utf-8").read()
css='.steps{padding-left:0;list-style:none;counter-reset:s}.steps>li{counter-increment:s;border-left:4px solid #0b57a4;padding:2px 0 2px 14px;margin:18px 0}.steps .t:before{content:"Bước " counter(s) ". "}.steps p{margin:6px 0}.w{font-size:13px;padding:1px 9px;border-radius:10px;margin-left:6px}.w.b{background:#d9efe9}.w.l{background:#e6e0f5}.ex{background:#eef7ee;padding:6px 10px;border-radius:5px}.no{background:#fff4e5;padding:6px 10px;border-radius:5px}'
if ".steps{" not in p: p=p.replace("</style></head>",css+"</style></head>",1)
for l in L:
    a=p.index('<article class="lab" id="lab%d">'%l["n"]); z=p.index("</article>",a); t=p[a:z]
    if "<!--steps-->" in t: t=re.sub(r'<!--steps-->.*?<!--/steps-->',lambda m:ht(l),t,flags=re.S)
    elif l["n"]==6: assert t.count("<h4>Ca 1")==1; t=t.replace("<h4>Ca 1",ht(l)+"<h4>Ca 1")
    else:
        t,n=re.subn(r'<h4>Các bước[^<]*</h4>\s*<pre>.*?</pre>',lambda m:ht(l),t,flags=re.S); assert n==1,(l["n"],n)
    if l["n"]==6 and "mtu 1000" in t:
        t,n=re.subn(r'<tr><td><code>sudo ip link set eth0 mtu 1000</code></td><td>.*?</td>','<tr><td><code>sudo ip link set eth0 mtu 1300</code></td><td>MSS trong gói SYN-ACK giảm còn 1240 (IPv6) hoặc 1260 (IPv4). Đừng đặt dưới 1280: cổng sẽ mất địa chỉ IPv6</td>',t,flags=re.S); assert n==1
    p=p[:a]+t+p[z:]
note='<p id="labdir">Code nằm trong <code>Ethernet_Labs/</code>, mỗi lab một folder. File <code>README.md</code> trong folder ghi cùng các bước như dưới đây.</p>'
if 'id="labdir"' not in p:
    a=p.index('<section id="lab">'); e=p.index('</h2>',a)+5; p=p[:e]+note+p[e:]
open(P,"w",encoding="utf-8").write(p)
