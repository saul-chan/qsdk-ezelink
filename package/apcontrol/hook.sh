#!/bin/sh
# UPDATE-POST-DATA-016 2023-04-13
CONFIG_VERSION=18

LOCKFILE="/tmp/ezehook.sh"
if [ -f  "$LOCKFILE" ]; then
    TLASTRUN=$(date +%s -r "$LOCKFILE")
    TNOW=$(date +%s)
    let TDIFF=TNOW-TLASTRUN
    [ "$TDIFF" -lt 120 ] && exit 0
    rm -f "$LOCKFILE"
fi

setDhcpOption43() {
    DOMAIN="$1"
    uci -q show dhcp > /dev/null
    if [ "$?" -eq 0 ] && [ ! -z "$DOMAIN" ]; then
    uci -q del dhcp.ezelink;uci set dhcp.ezelink='vendorclass'
    uci -q set dhcp.ezelink.vendorclass='EZE'
    uci -q set dhcp.ezelink.networkid='ezelink'
    uci -q set dhcp.ezelink.force='1'
    uci -q set dhcp.ezelink.dhcp_option="43,$DOMAIN"        
    uci set ezelink.updater.remoteurl="https://$DOMAIN/remotes/hook/ac"
    fi
}

updateRemoteUrl() {
# Below process for hotspot enabled devices which are having account number
EZEMR=$(uci -q get ezemanage.licence.registered)
if [ "$?" -eq 0 ] && [ "$EZEMR" -eq 1 ]; then
    CNTRY=$(uci -q get ezemanage.client.accountNumber | awk -F'-' '{print $1}')
    RES=$?
    #if [ "$RES" -eq 0 ] && [ "$CNTRY" == "968" ]; then
    #setDhcpOption43 "omancloud.ezelink.com"
    #elif [ "$RES" -eq 0 ] && [ "$CNTRY" == "966" ]; then
    #setDhcpOption43 "ksacloud.ezelink.com"
    #elif [ "$RES" -eq 0 ] && [ "$CNTRY" == "974" ]; then
    if [ "$RES" -eq 0 ] && [ "$CNTRY" == "974" ]; then
    setDhcpOption43 "qatarcloud.ezelink.com"
    fi    
    uci set ezelink.updater.remoteUrlSet='1' && uci commit ezelink
    uci -q commit dhcp && [ -f "/etc/init.d/dnsmasq" ] && /etc/init.d/dnsmasq restart
fi
}

touch "$LOCKFILE"

[ "$(uci -q get ezelink.updater.remoteUrlSet)" -eq 1 ] || updateRemoteUrl

if [ -f "/bin/wlan_scan.sh" ];then
/bin/sh /bin/wlan_scan.sh
fi

BASE64=0
which base64 > /dev/null
if [ "$?" -eq 1 ];then
    BASE64=1
    ping -c 3 -W 1 -q download.ezelink.com > /dev/null 2>&1
    [ "$?" -eq 0 ] && opkg update && opkg install coreutils-base64
fi

which iwconfig > /dev/null
if [ "$?" -eq 0 ]; then
IWIFACES=$(iwconfig 2>>/dev/null | grep "IEEE 802" | awk '{print $1}')
else
IWIFACES=$(/usr/bin/iwinfo | grep ESSID | awk '{print $1}')
fi

LASTWIPS=""
SCANNING=""
if [ -f /tmp/wlan_scan_list ];then
    SCANNING=$(cat /tmp/wlan_scan_list)
fi
if [ -f /tmp/rouge_aplist ];then
    LASTWIPS=$(cat /tmp/rouge_aplist | grep ATTACKED | cut -d'@' -f2,2)
fi

# Set current hook name
uci set ezelink.updater.apcontrol="OK"
uci commit ezelink

let DEVCOUNT=0
ASSOC_LIST=""
RADIO_LIST=""
IWSTATIONS=""
which iwinfo > /dev/null
if [ "$?" -eq 0 ]; then
for line in $IWIFACES;do
    /bin/sleep 1
    ASSOC_LIST="$ASSOC_LIST[[$line]]"$(/usr/bin/iwinfo $line assoclist | sed ':a;N;$!ba;s/\n/\|/g')
    IWSTATIONS="$IWSTATIONS||[[$line]]||"$(iw $line station dump | grep -E "(Station|bytes|connected)" | sed ':a;N;$!ba;s/\n/\||/g')
    COUNT=$(/usr/bin/iwinfo $line assoclist | grep "^[0-9A-Z]\{2\}:" | wc -l)
    let DEVCOUNT=DEVCOUNT+COUNT
    SSID="base64_"$(iwinfo $line info | grep "ESSID" | awk -F'ESSID:' '{print $2}' | base64 | sed ':a;N;$!ba;s/\n//g')
    CHAN=$(iwinfo $line info | grep Channel | awk -F'Channel:' '{print $2}' | awk '{print $1}')
    CHAN1=$(iwlist $line channel | grep 'Current Frequency' | awk '{print $NF}' | awk -F')' '{print $1}')
    [ -z "$RADIO_LIST" ] && RADIO_LIST="\"$line\":{\"ssid\":\"$SSID\",\"chan\":\"$CHAN\",\"chan1\":\"$CHAN1\"}" ||
        RADIO_LIST="$RADIO_LIST,\"$line\":{\"ssid\":\"$SSID\",\"chan\":\"$CHAN\",\"chan1\":\"$CHAN1\"}"
done
fi

ASSOC_LIST=$(echo $ASSOC_LIST | sed 's/\ +/ /g')

URLSYSTEM=$(uci get ezelink.updater.remoteurl)
[ ! -z "$URLSYSTEM" ] && URL=$URLSYSTEM || URL="http://ezecontrol/remotes/hook/ac/"
SCANSTATUS=$(uci -q get ezelink.updater.devscan)
SCANRES=""
[ "$SCANSTATUS" -eq 1 ] && [ -f /proc/net/scanresults/list ] && SCANRES=$(cat /proc/net/scanresults/list | grep 'AP-MAC\|Scanning\|Associated\|Authenticated')
MAC=$(ip link show eth0 | grep ether | awk '{print $2}')
UCIWIRELESS=$(uci -q show wireless | base64 | sed ':a;N;$!ba;s/\n//g')
HOSTNAME=$(uci -q get system.info.hostname | base64 | sed ':a;N;$!ba;s/\n//g')
HOSTNAME1=$(uci -q get system.@system[0].hostname | base64 | sed ':a;N;$!ba;s/\n//g')
VERSION=$(uci get ezelink.updater.version)
PATCHVERSION=$(uci get ezelink.updater.patchversion)
GROUP=$(uci get ezelink.updater.groupid)
ROUTER=$(uci get ezelink.updater.router)
UPTIME=$(uptime | base64 | sed ':a;N;$!ba;s/\n//g')
DGIF=$(ip route show | grep default | awk '{print $5}')
LICACTIVE=$(uci get ezelink.updater.licactive)
CODENAME=$(grep '^DISTRIB_CODENAME' /etc/openwrt_release | awk -F"'" '{print $2}')
IP=""
[ -z "$DGIF" ] || IP=$(ifconfig $DGIF | grep "inet addr" | awk '{print $2}' | awk -F':' '{print $2}')
[ -z "$IP" ] && IP=$(ip -4 a | grep 'inet' | grep -v '127.0.0.1' | head -n1 | awk '{print $2}' | awk -F'/' '{print $1}')
[ -f "/etc/ezelink_version" ] && VERSION=$(cat /etc/ezelink_version)
FVERSION="$VERSION"
[ -f "/etc/version" ] && FVERSION=$(cat /etc/version)
[ -z "$HOSTNAME" ] && HOSTNAME="$HOSTNAME1"
[ -z $GROUP ] || [ $GROUP -eq 0 ] && [ ! -z $(uci -q get ezemanage.client.accountNumber) ] && HOSTNAME=$(uci -q get ezemanage.client.accountNumber | base64 | sed ':a;N;$!ba;s/\n//g')
GPSDATA="";GPSLAT="";GPSLNG="";DEVID=""
if [ -f /tmp/gps ];then
GPSDATA=$(cat /tmp/gps)
GPSLAT=$(echo $GPSDATA | awk -F',' '{print $1}')
GPSLNG=$(echo $GPSDATA | awk -F',' '{print $2}')
DEVID=""
fi
UPGRDSTS=""
if [ -f "/root/upgrade_status" ];then
UPGRDSTS=$(cat /root/upgrade_status)
fi

DEVID=$(uci -q get ezemon.main.id)
CONFIGTYPE=$(uci -q get ezelink.updater.configtype)
PROFILEVER=$(uci -q get ezelink.updater.profileversion=)

MOBINFO=""
GENVPN="0"
EZEVPN="0"
[ -f /tmp/4ginfo ] && MOBINFO=$(cat /tmp/4ginfo | base64)
[ -d /sys/class/net/VPN ] && GENVPN=$(ls /sys/class/net/VPN | wc -l)
[ -d /sys/class/net/eze ] && EZEVPN=$(ls /sys/class/net/eze | wc -l)
VPNDEVICE=""
VPNIP=""
RCOUNT="0"
if [ "$EZEVPN" -gt 0 ];then VPNDEVICE="eze"; elif [ "$GENVPN" -gt 0 ];then VPNDEVICE="VPN"; fi
if [ ! -z "$VPNDEVICE" ];then VPNIP=$(ifconfig $VPNDEVICE | grep "inet addr" | awk '{print $2}' | awk -F':' '{print $2}'); fi

COLLECTED_JSON=""
L=$(which micropython)
[ $? -eq 0 ] && [ -f "/etc/ezecontrol/process-config.py" ] && COLLECTED_JSON=$(micropython /etc/ezecontrol/process-config.py collect)

[ -f /root/reboot_counter ] && RCOUNT=$(cat /root/reboot_counter | wc -l)
echo "" > /tmp/hook_reply.sh

URLVTHQUERY="$URL?mac=$MAC&ver=$VERSION&fver=$FVERSION&g=$GROUP&ip=$IP&vpn=$VPNIP&dev=$DEVCOUNT&rtr=$ROUTER&rcount=$RCOUNT&cv=$CONFIG_VERSION&cn=$CODENAME"
curl -k -s --connect-timeout 15 --max-time 15 --data "c=apcontrol&ct=$CONFIGTYPE&pv=$PROFILEVER&UPGRDSTS=$UPGRDSTS&IWSTATIONS=$IWSTATIONS&ASSOC_LIST=$ASSOC_LIST&uci=$UCIWIRELESS&RADIO_LIST={$RADIO_LIST}&patchversion=$PATCHVERSION&uptime=$UPTIME&host=$HOSTNAME&scanning=$SCANNING&lastwips=$LASTWIPS&licactive=$LICACTIVE&scanres=$SCANRES&lat=$GPSLAT&lng=$GPSLNG&device_id=$DEVID&4ginfo=$MOBINFO&wireless_info=$COLLECTED_JSON" $URLVTHQUERY -o /tmp/hook_reply.sh
#curl $URLVTHQUERY -o /tmp/hook_reply.sh


if [ $? -eq 0 ]; then
    chmod +x /tmp/hook_reply.sh
    /tmp/hook_reply.sh
    rm -f "$LOCKFILE"
    echo "CURL success"
    exit 0
else
    echo "CURL Failed"
    rm -f "$LOCKFILE"
    exit 1
fi
