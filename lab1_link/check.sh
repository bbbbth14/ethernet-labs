#!/bin/bash
# Lab 1: check the Ethernet port from Device Tree up to the link. Runs on the BBB, no sudo.
# Usage: bash check.sh [interface]      Stops at nothing: every step is tested, first FAIL is the layer to fix.
IF=${1:-eth0}; N=/sys/class/net/$IF; PHY=/sys/bus/mdio_bus/devices/4a101000.mdio:00; bad=0
step() {    # step <number and name> <what we got> <ok: 0 or 1>
    if [ "$3" = 1 ]; then r=PASS; else r=FAIL; bad=$((bad + 1)); fi
    printf '%-4s %-22s %s\n' "$r" "$1" "${2:-nothing found}"
}
has() { [[ $1 == *"$2"* ]] && echo 1 || echo 0; }

v=$(tr -d '\0' 2>/dev/null < /proc/device-tree/aliases/ethernet0); step "1 Device Tree" "$v" "$(has "$v" ethernet@)"
v=$(basename "$(readlink $N/device/driver)" 2>/dev/null);          step "2 MAC driver" "$v" "$(has "$v" cpsw)"
v=$(cat $PHY/phy_id 2>/dev/null);                                  step "3 PHY id over MDIO" "$v" "$(has "$v" 0x0007c0f1)"
v=$(basename "$(readlink $PHY/driver)" 2>/dev/null);               step "4 PHY driver" "$v" "$(has "$v" LAN8710)"
v="$(cat $N/speed 2>/dev/null) Mbps, $(cat $N/duplex 2>/dev/null), carrier $(cat $N/carrier 2>/dev/null)"
step "5 Link" "$v" "$(has "$v" '100 Mbps, full, carrier 1')"
v=$(/sbin/ethtool -S $IF 2>/dev/null | grep -iE 'crc|align|overrun')
sum=$(echo "$v" | awk -F: '{s += $2} END {print s + 0}')
step "6 Errors on the wire" "$([ -n "$v" ] && echo "sum of CRC, align, overrun = $sum")" "$([ -n "$v" ] && [ "$sum" = 0 ] && echo 1 || echo 0)"
a=$(cat $N/carrier_changes 2>/dev/null); sleep 3; b=$(cat $N/carrier_changes 2>/dev/null)
step "7 Link is stable" "carrier_changes $a -> $b in 3 s" "$([ -n "$a" ] && [ "$a" = "$b" ] && echo 1 || echo 0)"
echo "$((7 - bad)) of 7 passed"
[ $bad = 0 ]
