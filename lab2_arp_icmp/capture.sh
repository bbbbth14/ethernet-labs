#!/bin/bash
# Lab 2: capture ARP and ping, then count them. Runs on the BBB, no sudo (tcpdump has the rights).
# Usage: bash capture.sh [interface] [seconds]     While it runs, ping the board from the laptop.
IF=${1:-eth0}; T=${2:-20}; F=$(mktemp); trap 'rm -f "$F" "$F.err"' EXIT
ip=$(ip -4 -o addr show dev "$IF" 2>/dev/null | awk '{print $4; exit}')
if [ -z "$ip" ]; then
    echo "$IF has no IPv4 address. Run first:  sudo ip addr add 10.0.0.2/24 dev $IF"; exit 1
fi
echo "$IF = $ip, capturing for $T s. Now ping ${ip%/*} from the laptop."
timeout "$T" tcpdump -i "$IF" -n -e -l 'arp or icmp' 2>"$F.err" | tee "$F"
if [ "${PIPESTATUS[0]}" != 124 ]; then      # 124 = stopped by timeout, which is the normal end
    echo "tcpdump failed:"; cat "$F.err"; exit 2
fi
c() { grep -c "$1" "$F"; }
aq=$(c 'Request who-has'); ar=$(c 'Reply .* is-at'); iq=$(c 'ICMP echo request'); ir=$(c 'ICMP echo reply')
echo; echo "ARP : $aq request, $ar reply"; echo "ICMP: $iq request, $ir reply"
if   [ $((aq + iq)) = 0 ]; then echo "=> No packet: check the link (Lab 1) and the laptop address."
elif [ "$iq" = 0 ];        then echo "=> ARP only: no ping was seen."
elif [ "$ir" -ge "$iq" ];  then echo "=> Every ping was answered."
elif [ "$ir" = 0 ];        then echo "=> Ping not answered. If ARP has a reply, cable and driver are fine: suspect a firewall."
else echo "=> Some pings were not answered."; fi
