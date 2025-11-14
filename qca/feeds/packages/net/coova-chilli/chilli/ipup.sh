#!/bin/sh
iptables -D POSTROUTING -t nat -o $HS_WANIF -j MASQUERADE
iptables -I POSTROUTING -t nat -o $HS_WANIF -j MASQUERADE

# Disable Offloads for all interfaces
for DEV in $(ls /sys/class/net) ; do
echo -n "$DEV "
ethtool -K ${DEV} tso off
ethtool -K ${DEV} ufo off
ethtool -K ${DEV} gso off
ethtool -K ${DEV} gro off
ethtool -K ${DEV} lro off
ethtool -K ${DEV} rxvlan off
ethtool -K ${DEV} txvlan off
echo "Offloads Disabled"
done
