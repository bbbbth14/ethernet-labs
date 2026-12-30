# Lab 6: separate the effect of delay and loss, without sudo. Run on the BBB:  unshare -rn bash split.sh
# A second network space plays the laptop. netem also limits the speed to 100 Mbit/s, like eth0.
cd ~/lab4 || exit 1
unshare -n sleep 55 & P=$!; sleep 0.5
ip link add va type veth peer name vb; ip link set vb netns $P
/sbin/ethtool -K va tso off gso off sg off >/dev/null 2>&1      # one packet at a time, like cpsw
ip link set lo up; ip addr add fd00::1/64 dev va nodad; ip link set va up
nsenter -t $P -n sh -c 'ip addr add fd00::2/64 dev vb nodad; ip link set vb up'
sleep 1; ./bench_server 5200 > /tmp/split.log & S=$!
for c in "rate 100mbit" "rate 100mbit delay 100ms" "rate 100mbit loss 5%" "rate 100mbit delay 100ms loss 5%"; do
    /sbin/tc qdisc replace dev va root netem limit 2000 $c || exit 1
    echo "$c: $(timeout 13 nsenter -t $P -n ./bench_client fd00::1 0 D || echo 'stopped before the end')"
done
kill $S $P; grep -E "retrans" /tmp/split.log | grep -oE "retrans [0-9]+"; rm /tmp/split.log
