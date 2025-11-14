local sys   = require "luci.sys"
local m, s

local types=luci.sys.exec("uci -q get modem.@default[0].net")
if string.find(types,"4G") then
	types="4G"
elseif string.find(types,"5G") then
	types="5G"
else
	types=""
end

m = Map("backup", translate("Network Backup"),translate("Network Backup can automatically switch network links by detecting whether the Ping Host is reachable."))
m:chain("luci")



s = m:section(TypedSection, "backup", translate("General Settings"))
s.anonymous = true
--s.addremove = false
--document.getElementsByClassName("cbi-value-field")[1].children[0].after("<div>1<//div>")

enable = s:option(Flag, "enable", translate("Enable"))
--enable:value("enable", translate("On"))
--enable:value("disable", translate("Off"))

ipaddress= s:option(Value, "ipaddress", translate("Ping Host"),translatef("Specify a ping host to check whether the network is reachable. If ping host is unreachable, switch the network link."))
--ipaddress.default = "114.114.114.114"
--ipaddress.rmempty=false

--Main chain
chains = s:option(ListValue, "MainChain", translate("Main Link"),translatef("Specify a network interface as Main Link."))
--[[,translatef("</br>SIM1: select SIM card 1 as the main link"
																				.."</br>SIM2: select SIM card 2 as the main link"..
																				"</br>WAN: select WAN Prot as the main link"..
																				"<br>WiFi:select WiFi Client as the main link"..
																				"</br>Note: the WiFi link is only available when the client mode of WiFi is turned on"))
]]--
chains.default = "modem1"
if types ~= "" then
chains:value("modem", translate(types))
end
chains:value("wan", translate("WAN"))
chains:value("wifi", translate("WIFI"))

--Backup link --none is no backup link.
links = s:option(ListValue, "BackupLink", translate("Backup Link"),translatef("Specify another network interface as Backup Link. Network Bakcup will not work if None is selected as Backup Link."))--[[,translatef("</br>SIM1: select SIM card 1 as the backup link"
																				.."</br>SIM2: select SIM card 2 as the backup link"..
																				"</br>WAN: select WAN Prot as the backup link"..
																				"<br>WiFi:select WiFi Client as the backup link"..
																				"</br>None:the backup link is not set"..
																				"</br>Note: the WiFi link is only available when the client mode of WiFi is turned on"))
]]--

links.default = "modem1"
if types ~= "" then
links:value("modem", translate(types))
end
links:value("wan", translate("WAN"))
links:value("wifi", translate("WIFI"))
links:value("none", translate("None"))

--Backup mode
modes=s:option(ListValue, "mode", translate("Link Switching Mode"), translatef("In 'Main Link is preferred' mode, Main Link will be selected automatically when Main link is back to normal."))
modes.default = "cold"
modes:value("cold", translate("Main Link is preferred"))
modes:value("heat", translate("Switch only when current Link is abnormal"))
--modes:value("load", translate("Load Balance"))

--Recovery interval
Recoverys=s:option(Value, "Recovery",translate("Recovery Interval"),translatef("Specify the time to switch back to Main Link to check whether Main Link is back to normal. you can use the suffix 's' for seconds, 'm' for minutes and 'h' for hours. Note: this function is only available in 'Main Link is preferred' mode."))
Recoverys:depends({mode="cold"},"")
Recoverys.default = "60s"

--Abnormal restart
-- Abnormals = s:option(Value, "Abnormal", translate("Abnormal Restart"),translatef("Note: when enabled, the whole system will restart when no link is available."))
-- Abnormals.template = "admin_network/Abnormal"

function fork_exec(command) --luci.sys.exec() 可能导致页面卡死
	local pid = nixio.fork()
	if pid > 0 then
		return
	elseif pid == 0 then
		-- change to root dir
		nixio.chdir("/")

		-- patch stdin, out, err to /dev/null
		local null = nixio.open("/dev/null", "w+")
		if null then
			nixio.dup(null, nixio.stderr)
			nixio.dup(null, nixio.stdout)
			nixio.dup(null, nixio.stdin)
			if null:fileno() > 2 then
				null:close()
			end
		end

		-- replace with target command
		nixio.exec("/bin/sh", "-c", command)
	end
end

local apply = luci.http.formvalue("cbi.apply")
if apply then
	fork_exec("/etc/init.d/backup_init restart &")
end
return m
