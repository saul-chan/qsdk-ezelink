local sys   = require "luci.sys"
local m, s

m = Map("backup", translate("Network Backup"),translate("Network Backup can automatically switch network links by detecting whether the Ping Host is reachable."))
m:chain("luci")

function cbi_add_networks(field)
	uci.cursor():foreach("network", "interface",
		function (section)
			if section[".name"] ~= "loopback" then
				field:value(section[".name"])
			end
		end
	)
	field.titleref = luci.dispatcher.build_url("admin", "network", "network")
end

s = m:section(TypedSection, "backup", translate("General Settings"))
s.anonymous = true

enable = s:option(Flag, "enable", translate("Enable"))

ipaddress= s:option(Value, "ipaddress", translate("Ping Host"),translatef("Specify a ping host to check whether the network is reachable. If ping host is unreachable, switch the network link."))

l1 = s:option(ListValue, "link1", translate("Link 1"),translatef("Specify a network interface as Link 1."))
l1.default = "wan1"
cbi_add_networks(l1)

l2 = s:option(ListValue, "link2", translate("Link 2"),translatef("Specify a network interface as Link 2."))
l2.default = "wan2"
cbi_add_networks(l2)
l2:value("", translate("none"))

l3 = s:option(ListValue, "link3", translate("Link 3"),translatef("Specify a network interface as Link 3."))
l3.default = "SIM1"
cbi_add_networks(l3)
l3:value("", translate("none"))

l4 = s:option(ListValue, "link4", translate("Link 4"),translatef("Specify a network interface as Link 4."))
l4.default = "SIM2"
cbi_add_networks(l4)
l4:value("", translate("none"))

--Backup mode
modes=s:option(ListValue, "mode", translate("Link Switching Mode"), translatef("In 'Switch a Link with a high priority' mode, Link with a high priority will be selected automatically when it is back to normal."))
modes.default = "cold"
modes:value("cold", translate("Switch a Link with a high priority"))
modes:value("heat", translate("Switch only when current Link is abnormal"))
--modes:value("load", translate("Load Balance"))

--Recovery interval
-- Recoverys=s:option(Value, "Recovery",translate("Recovery Interval"),translatef("Specify the time to switch back to a Link with a high priority to check whether it is back to normal. you can use the suffix 's' for seconds, 'm' for minutes and 'h' for hours. Note: this function is only available in 'Switch a Link with a high priority' mode."))
-- Recoverys:depends({mode="cold"},"")
-- Recoverys.default = "60s"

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
