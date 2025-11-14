#!/bin/sh
# UPDATE-POST-DATA-012 2019-09-15

if [ -f "/bin/wlan_scan.sh" ];then
/bin/sh /bin/wlan_scan.sh
fi

let DEVCOUNT=0
ASSOC_LIST=""
RADIO_LIST=""
IWSTATIONS=""
IWIFACES=$(iwconfig 2>>/dev/null | grep "IEEE 802" | awk '{print $1}')
for line in $IWIFACES;do
    ASSOC_LIST="$ASSOC_LIST[[$line]]"$(/usr/bin/iwinfo $line assoclist | sed ':a;N;$!ba;s/\n/\|/g')
    IWSTATIONS="$IWSTATIONS||[[$line]]||"$(iw $line station dump | grep -E "(Station|bytes|connected)" | sed ':a;N;$!ba;s/\n/\||/g')
    COUNT=$(/usr/bin/iwinfo $line assoclist | grep "^[0-9A-Z]\{2\}:" | wc -l)
    let DEVCOUNT=DEVCOUNT+COUNT
    SSID=$(iwinfo $line info | grep "ESSID" | awk -F'ESSID:' '{print $2}')
    CHAN=$(iwinfo $line info | grep Channel | awk -F'Channel:' '{print $2}' | awk '{print $1}')
    [ -z "$RADIO_LIST" ] && RADIO_LIST="\"$line\":{\"ssid\":$SSID,\"chan\":\"$CHAN\"}" ||
        RADIO_LIST="$RADIO_LIST,\"$line\":{\"ssid\":$SSID,\"chan\":\"$CHAN\"}"
done

ASSOC_LIST=$(echo $ASSOC_LIST | sed 's/\ +/ /g')

LASTWIPS=""
SCANNING=""
if [ -f /tmp/wlan_scan_list ];then
    SCANNING=$(cat /tmp/wlan_scan_list)
fi
if [ -f /tmp/rouge_aplist ];then
    LASTWIPS=$(cat /tmp/rouge_aplist | grep ATTACKED | cut -d'@' -f2,2)
fi

MAC=$(ip link show eth0 | grep ether | awk '{print $2}')
UCIWIRELESS=$(uci show wireless | base64 | sed ':a;N;$!ba;s/\n//g')
HOSTNAME=$(uci get system.info.hostname | base64 | sed ':a;N;$!ba;s/\n//g')
HOSTNAME1=$(uci get system.@system[0].hostname | base64 | sed ':a;N;$!ba;s/\n//g')
VERSION=$(uci get ezelink.updater.version)
PATCHVERSION=$(uci get ezelink.updater.patchversion)
GROUP=$(uci get ezelink.updater.groupid)
ROUTER=$(uci get ezelink.updater.router)
UPTIME=$(uptime | base64 | sed ':a;N;$!ba;s/\n//g')
DGIF=$(ip route show | grep default | awk '{print $5}')
IP=""
[ -z "$DGIF" ] || IP=$(ifconfig $DGIF | grep "inet addr" | awk '{print $2}' | awk -F':' '{print $2}')
[ -f "/etc/ezelink_version" ] && VERSION=$(cat /etc/ezelink_version)
FVERSION="$VERSION"
[ -f "/etc/version" ] && FVERSION=$(cat /etc/version)
[ -z "$HOSTNAME" ] && HOSTNAME="$HOSTNAME1"
GPSLAT="";GPSLNG=""
if [ -f /tmp/gps ];then
GPSLAT=$(jsonfilter -i /tmp/gps -e '@.lat')
GPSLNG=$(jsonfilter -i /tmp/gps -e '@.lon')
fi

DEVID=$(uci get ezemon.main.id)
if [[ -f /tmp/4ginfo ]]; then
    MOBINFO=$(cat /tmp/4ginfo | base64)
fi
if [[ -f /sys/class/net/VPN ]]; then
    GENVPN=$(ls /sys/class/net/VPN | wc -l)
fi
if [[ -f /sys/class/net/eze ]]; then
    EZEVPN=$(ls /sys/class/net/eze | wc -l)
fi
VPNDEVICE=""
VPNIP=""
RCOUNT="0"
if [[ ! -z "$EZEVPN" || ! -z "$GENVPN" ]]; then
    if [ "$EZEVPN" -gt 0 ];then VPNDEVICE="eze"; elif [ "$GENVPN" -gt 0 ];then VPNDEVICE="VPN"; fi
    if [ ! -z "$VPNDEVICE" ];then VPNIP=$(ifconfig $VPNDEVICE | grep "inet addr" | awk '{print $2}' | awk -F':' '{print $2}'); fi
fi

[ -f /root/reboot_counter ] && RCOUNT=$(cat /root/reboot_counter | wc -l)
echo "" > /tmp/rpc.sh

echo "{$RADIO_LIST}" > /tmp/radiolist

URLVTHQUERY="mac=$MAC&ver=$VERSION&fver=$FVERSION&g=$GROUP&ip=$IP&vpn=$VPNIP&dev=$DEVCOUNT"
URLVTHQUERY="$URLVTHQUERY&rtr=$ROUTER&rcount=$RCOUNT&lat=$GPSLAT&lng=$GPSLNG&device_id=$DEVID"
URLVTHQUERY="$URLVTHQUERY&IWSTATIONS=$IWSTATIONS&ASSOC_LIST=$ASSOC_LIST&uci=$UCIWIRELESS&RADIO_LIST={$RADIO_LIST}"
echo "$URLVTHQUERY&patchversion=$PATCHVERSION&uptime=$UPTIME&host=$HOSTNAME&scanning=$SCANNING&lastwips=$LASTWIPS&4ginfo=$MOBINFO"
