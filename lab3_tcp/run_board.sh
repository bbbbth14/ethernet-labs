cd ~/lab3 && gcc -Wall -Wextra -O2 -o server server.c && echo server-ok || exit 1
timeout 14 tcpdump -i usb0 -n -S -l 'tcp port 5000 or tcp port 5001' > cap.txt 2>/dev/null & 
timeout 14 ./server 5000 > srv.txt 2>&1 &
sleep 2; echo "-- LISTEN"; ss -tlnp 'sport = :5000'
sleep 7; echo "-- after both connections"; ss -tan 'sport = :5000'
wait; echo "-- server log"; cat srv.txt; echo "-- packets"; cat cap.txt
