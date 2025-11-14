local uci = require "uci"
local sys = require "luci.sys"
local stat = require "luci.tools.status"

	-- --[[ 操作指令，并读取内容
function Returnpopen(liunxmsg)
	local brightness = io.popen(liunxmsg) --io.popen()每一次使用，都必须使用close()关闭 否则长时间使用程序崩溃。
	local get_brightness = brightness:read("*all")
	brightness:close()
	get_brightness = string.gsub(get_brightness,"%s+","")
	if tonumber(get_brightness,10) then --判断字符串是否可以转成数字，true 转成数字，否则字符串。
		get_brightness = tonumber(get_brightness)
	end
	return get_brightness
end


function split_string(inputstr, sep)		--分割字符串为表		
	sep = sep or "\n%s*" -- 默认使用冒号后跟任意空格作为分隔符
	local t = {}
	for str in string.gmatch(inputstr, "([^" .. sep .. "]+)") do
		table.insert(t, str)
	end
	return t
end

function link_wifi(device)

	local link_SSID=split_string(Returnpopen("iwinfo %s info | grep ESSID | cut -f 2 -s -d \":\" " % device),"\"%s*")
	local link_Signal=Returnpopen("iwinfo %s info | grep Signal | cut -f 2 -d \":\" | cut -f 1 -d \"d\" " %device )
	local link_MAC=Returnpopen("iwinfo %s info | grep Access | cut -f 2 -d \":\" " %device )
	return link_SSID[1],link_Signal,link_MAC
end

function chech(ssid)

-- 载入配置文件
local wifi_config = uci.cursor()
 
	wifi_config:foreach("wificonfig", "list", function (s)
		if ( s['ssid'] == ssid )then
			 return 0
		end
		
	end)

	return 1
	
end

function set_connected_wifi(s)
	print("连接已连接过的wifi名称------>",s['ssid'])
	luci.sys.exec("uci set wireless.sta0.ssid=%s" % s['ssid'])
	luci.sys.exec("uci set wireless.sta0.key=%s" % s['key'])
	luci.sys.exec("uci set wireless.sta0.encryption=%s" % s['security'])
	luci.sys.exec("uci set wificonfig.sta0.ssid=%s" % s['ssid'])
	luci.sys.exec("uci set wificonfig.sta0.key=%s" % s['key'])
	luci.sys.exec("uci set wificonfig.sta0.security=%s" % s['security'])	
	luci.sys.exec("uci commit")	
	luci.sys.exec("wifi up")
	luci.sys.exec("sleep 30")  -- 在Unix/Linux系统中，延时5秒
end

function Connect_new_wifi(link_number,ssid,key,ifname,encryption)

	--以附加的方式打开只写文件
	local w_flag = chech(ssid)
	
	if ( w_flag == 1 )then
		print("正在写入新的wifi名称------>",ssid)
		luci.sys.exec("uci add wificonfig list")
		luci.sys.exec(string.format("uci set wificonfig.@list[%s].ssid=%s", link_number, ssid))
		luci.sys.exec(string.format("uci set wificonfig.@list[%s].key=%s", link_number, key))
		luci.sys.exec(string.format("uci set wificonfig.@list[%s].device=%s", link_number, ifname))
		luci.sys.exec(string.format("uci set wificonfig.@list[%s].security=%s", link_number, encryption))
		if ( ifname == "ath01" )then
			luci.sys.exec(string.format("uci set wificonfig.@list[%s].interface=WiFi-5.8G", link_number))
		else
			luci.sys.exec(string.format("uci set wificonfig.@list[%s].interface=WiFi-2.4G", link_number))
		end
		luci.sys.exec("uci commit wificonfig")
	else
		print("wifi已存在不写入")	
	end
	luci.sys.exec("wifi up")
	luci.sys.exec("sleep 30")  -- 在Unix/Linux系统中，延时5秒			
end


function auto_wifi(max_ssid,max_key,max_encryption)

	print("正在更换最强信号wifi------->",max_ssid)
	luci.sys.exec("uci set wireless.sta0.ssid=%s" % max_ssid)
	local ssid=Returnpopen("uci -q get wireless.sta0.ssid")
	print("更强wifi为",ssid)
	luci.sys.exec("uci set wireless.sta0.key=%s" % max_key)
	luci.sys.exec("uci set wireless.sta0.encryption=%s" % max_encryption)
	luci.sys.exec("uci set wificonfig.sta0.ssid=%s" % max_ssid)
	luci.sys.exec("uci set wificonfig.sta0.key=%s" % max_key)
	luci.sys.exec("uci set wificonfig.sta0.security=%s" % max_encryption)	
	luci.sys.exec("uci commit")
	luci.sys.exec("wifi up")
	luci.sys.exec("sleep 30")  -- 在Unix/Linux系统中，延时5秒
	print("...............")
	
end



while true do
	local link_number=0
	local link_SSID
	local link_Signal
	local link_flag=0
	local link_MAC=11
	local flag=0
	local ssid=Returnpopen("uci -q get wireless.sta0.ssid")
	local key=Returnpopen("uci -q get wireless.sta0.key")
	local ifname=Returnpopen("uci -q get wireless.sta0.ifname")
	local encryption=Returnpopen("uci -q get wireless.sta0.encryption")
	local device=Returnpopen("uci get wireless.sta0.device")
	print(ssid,key,ifname,encryption)

	if ( ssid == "Selectwifissid" )
	then
		print(ssid)
		flag=1
	end	
	
	if ( device == "wifi0" or device == "wifi1" )
	then
	link_SSID,link_Signal,link_MAC=link_wifi(ifname)
	print(link_SSID,link_Signal,link_MAC)
		if ( link_SSID  == nil )then
			print("启动wifi")
			if ( flag == 0 )then
				link_flag=1
				link_Signal=-100
				link_MAC=0			
			print("有设置wifi名称")
			else
			print("无设置wifi名称")
				luci.sys.exec("wifi up")
				luci.sys.exec("sleep 30") 
				link_Signal=0
				link_MAC=11				
			end
		elseif ( link_SSID ~= ssid and flag == 0 )then
			link_flag=1	
		end
	else
	print("没有链接wifi客户端")
	link_Signal=0
	link_MAC=11
	end

if( link_Signal < -95  or  link_MAC == 0 or link_flag==1 )
then
	
	print("执行wifi up操作了")	
	local iw = luci.sys.wifi.getiwinfo(device)
	local config = uci.cursor()
	local max_signal=-1000
	local max_ssid=""
	local max_key=""
	local max_encryption=""

	for k, v in ipairs(iw.scanlist or { }) do
		if v.ssid then
			link_number=0
		local config = uci.cursor()
			config:foreach("wificonfig", "list", function (s)						
				if ( s['ssid'] == v.ssid  )then
					print(s['ssid'])
					print(s['key'])
						if( v.signal > max_signal )
						then
							max_signal=v.signal
							max_ssid=v.ssid
							max_key=s['key']
							max_encryption=s['security']
						end					
				end
				
				if ( s['ssid']  == ssid )then
						flag=1
					if ( link_flag == 1  and v.ssid == ssid )then		--连接已连接过的wifi
						set_connected_wifi(s)
					end		
						
				end
				link_number=link_number+1
			end)										
		end
	end

	print("---------------")
	print(max_signal,max_ssid,max_key,max_encryption)
			
	if ( (flag == 0 and #max_ssid ~= 0 and link_flag == 1) or link_number ==0 )				--连接新的wifi
	then
		Connect_new_wifi(link_number,ssid,key,ifname,encryption)
	end		
		
	print(#max_ssid,max_ssid,"-------","link_flag==",link_flag)			
		
	if ( max_ssid  ~= ssid   and  max_ssid ~= "unknown" and  #max_ssid ~= 0 and link_flag == 0 )	--信号不好时连接信号最强的wifi
	then	
			auto_wifi(max_ssid,max_key,max_encryption)
	else
	print("没有执行wifi客户端")
	end
	
 end
 
 
	luci.sys.exec("sleep 1")  -- 在Unix/Linux系统中，延时5秒

end

