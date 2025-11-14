-- Copyright 2008 Steven Barth <steven@midlink.org>
-- Copyright 2011 Jo-Philipp Wich <jow@openwrt.org>
-- Licensed to the public under the Apache License 2.0.

module("luci.controller.admin.status", package.seeall)

function index()
	entry({"admin", "status"}, alias("admin", "status", "overview"), _("Router Statuses"), 10).index = true
	entry({"admin", "status", "overview"}, template("admin_status/index"), _("Status"), 1)
	entry({"admin", "status", "headers"}, call("action_header"), nil).leaf = true
	entry({"admin", "status", "routes"}, template("admin_status/routes"), _("Routes"), 3)
	--entry({"admin", "status", "syslog"}, call("action_syslog"), _("System Log"), 4)
	entry({"admin", "status", "syslog"}, alias("admin","status","syslog","syslog"), _("Log"), 4)
	entry({"admin", "status" ,"syslog","syslog"}, call("action_syslog"), _("System Log"), 5)
	if nixio.fs.access("/etc/debug_SIM") then
		entry({"admin", "status" ,"syslog","modemlog"}, call("action_modemlog"), _("Modem Log"), 6)
	end
	if nixio.fs.access("/etc/debug_SIM1") then
		entry({"admin", "status" ,"syslog","modemlog1"}, call("action_modemlog1"), _("Modem Log 1"), 7)
	end
	if nixio.fs.access("/etc/debug_SIM2") then
		entry({"admin", "status" ,"syslog","modemlog2"}, call("action_modemlog2"), _("Modem Log 2"), 8)
	end
	if string.find(luci.sys.exec("uci -q get modem.@default[0].gps_enable"),"1") then
		entry({"admin", "status" ,"syslog","gprslog"}, call("action_gprslog"), _("GPS Log"), 9)
	end
	if string.find(luci.sys.exec("uci -q get modem.SIM2.gps_enable"),"1") then
		entry({"admin", "status" ,"syslog","gprslog"}, call("action_gprslog"), _("GPS Log"), 9)
	end
	if nixio.fs.access("/etc/landebug.log") then
		entry({"admin", "status" ,"syslog","lanlog"}, call("action_lanlog"), _("LAN Control Log"), 10)
	end
	entry({"admin", "status", "syslog", "download_syslog"}, call("download_syslog"), nil).leaf = true
	entry({"admin", "status", "syslog", "download_modemlog"}, call("download_modemlog"), nil).leaf = true
end

function action_header()

	local modem_cpsi="NO"
	local modem_signal="NO"
	if string.find(luci.sys.exec("uci -q get modem.@default[0]"),"default") or string.find(luci.sys.exec("uci -q get modem.@default[0]"),"ndis") then
		modem_cpsi=string.gsub(luci.sys.exec("uci -q  -P /var/state get cellular.SIM.CPSI | grep '+CPSI' |awk -F ': ' '{print $2}'"),"%s+","")
		if modem_cpsi == nil or modem_cpsi == "" then
			modem_cpsi = "NO"
		end
	
		modem_signal=string.gsub(luci.sys.exec("uci -q  -P /var/state get cellular.SIM.SVAL | grep '+SVAL' |awk -F ': ' '{print $2}'"),"%s+","")
		if modem_signal == nil or modem_signal == "" then
			modem_signal = "NO"
		end
	end
	
	local modem1_cpsi="NO"
	local modem1_signal="NO"
	if string.find(luci.sys.exec("uci -q get modem.SIM1"),"ndis") then
		modem1_cpsi=string.gsub(luci.sys.exec("uci -q  -P /var/state get cellular.SIM1.CPSI | grep '+CPSI' |awk -F ': ' '{print $2}'"),"%s+","")
		if modem1_cpsi == nil or modem1_cpsi == "" then
			modem1_cpsi = "NO"
		end
	
		modem1_signal=string.gsub(luci.sys.exec("uci -q  -P /var/state get cellular.SIM1.SVAL | grep '+SVAL' |awk -F ': ' '{print $2}'"),"%s+","")
		if modem1_signal == nil or modem1_signal == "" then
			modem1_signal = "NO"
		end
	end
	
	local modem2_cpsi="NO"
	local modem2_signal="NO"
	if string.find(luci.sys.exec("uci -q get modem.SIM2"),"ndis") then
		modem2_cpsi=string.gsub(luci.sys.exec("uci -q  -P /var/state get cellular.SIM2.CPSI | grep '+CPSI' |awk -F ': ' '{print $2}'"),"%s+","")
		if modem2_cpsi == nil or modem2_cpsi == "" then
			modem2_cpsi = "NO"
		end
	
		modem2_signal=string.gsub(luci.sys.exec("uci -q  -P /var/state get cellular.SIM2.SVAL | grep '+SVAL' |awk -F ': ' '{print $2}'"),"%s+","")
		if modem2_signal == nil or modem2_signal == "" then
			modem2_signal = "NO"
		end
	end
	
	local rv={
		status="OK",
		modem_cpsi=modem_cpsi,
		modem_signal=modem_signal,
		modem1_cpsi=modem1_cpsi,
		modem1_signal=modem1_signal,
		modem2_cpsi=modem2_cpsi,
		modem2_signal=modem2_signal
	};
	luci.http.prepare_content("application/json")
	luci.http.write_json(rv)
	return
end
function action_syslog()
	local syslog = luci.sys.syslog()
	luci.template.render("admin_status/syslog", {syslog=syslog})
end

function action_modemlog()
	local syslog = luci.sys.exec("cat /etc/debug_SIM")
	luci.template.render("admin_status/modemlog", {syslog=syslog,name="debug_SIM"})
end

function action_modemlog1()
	local syslog = luci.sys.exec("cat /etc/debug_SIM1")
	luci.template.render("admin_status/modemlog", {syslog=syslog,name="debug_SIM1"})
end

function action_modemlog2()
	local syslog = luci.sys.exec("cat /etc/debug_SIM2")
	luci.template.render("admin_status/modemlog", {syslog=syslog,name="debug_SIM2"})
end

function download_syslog()
	local file_path = "/tmp/system.log" -- 要下载的文件路径
    local file_name = "systemlog-%s-%s.log"%{
			luci.sys.hostname(),
			os.date("%Y-%m-%d")
		} -- 文件在电脑上的名称
    local f = io.open(file_path, "r")
    if f then
        local data = f:read("*a") -- 读取文件内容
        f:close()
        luci.http.header('Content-Disposition', 'attachment; filename=' .. file_name)
        luci.http.write(data)
        return
    end
    luci.http.status(404, "Not Found")
end

function download_modemlog(name)
	local file_path = "/etc/"..name.."" -- 要下载的文件路径
    local file_name = ""..name.."-%s-%s.log"%{
			luci.sys.hostname(),
			os.date("%Y-%m-%d")
		} -- 文件在电脑上的名称
    local f = io.open(file_path, "r")
    if f then
        local data = f:read("*a") -- 读取文件内容
        f:close()
        luci.http.header('Content-Disposition', 'attachment; filename=' .. file_name)
        luci.http.write(data)
        return
    end
    luci.http.status(404, "Not Found")
end

function action_lanlog()
	local syslog = luci.sys.exec("cat /etc/landebug.log")
	luci.template.render("admin_status/syslog", {syslog=syslog,name="LAN Control Log"})
end

function action_gprslog()
	local filepath =  luci.sys.exec("uci -q get modem.@default[0].gps_path")
	if string.len(filepath) > 0 then
		local syslog = luci.sys.exec("cat "..filepath.."")
		luci.template.render("admin_status/gpslog", {syslog=syslog,name="GPS Log"})
	else
		filepath =  luci.sys.exec("uci -q get modem.SIM2.gps_path")
		if string.len(filepath) > 0 then
			local syslog = luci.sys.exec("cat "..filepath.."")
			luci.template.render("admin_status/gpslog", {syslog=syslog,name="GPS Log"})
		end
	end
end

function action_dmesg()
	local dmesg = luci.sys.dmesg()
	luci.template.render("admin_status/dmesg", {dmesg=dmesg})
end

function action_iptables()
	if luci.http.formvalue("zero") then
		if luci.http.formvalue("zero") == "6" then
			luci.util.exec("ip6tables -Z")
		else
			luci.util.exec("iptables -Z")
		end
		luci.http.redirect(
			luci.dispatcher.build_url("admin", "status", "iptables")
		)
	elseif luci.http.formvalue("restart") == "1" then
		luci.util.exec("/etc/init.d/firewall reload")
		luci.http.redirect(
			luci.dispatcher.build_url("admin", "status", "iptables")
		)
	else
		luci.template.render("admin_status/iptables")
	end
end

function action_bandwidth(iface)
	luci.http.prepare_content("application/json")

	local bwc = io.popen("luci-bwc -i %q 2>/dev/null" % iface)
	if bwc then
		luci.http.write("[")

		while true do
			local ln = bwc:read("*l")
			if not ln then break end
			luci.http.write(ln)
		end

		luci.http.write("]")
		bwc:close()
	end
end

function action_wireless(iface)
	luci.http.prepare_content("application/json")

	local bwc = io.popen("luci-bwc -r %q 2>/dev/null" % iface)
	if bwc then
		luci.http.write("[")

		while true do
			local ln = bwc:read("*l")
			if not ln then break end
			luci.http.write(ln)
		end

		luci.http.write("]")
		bwc:close()
	end
end

function action_load()
	luci.http.prepare_content("application/json")

	local bwc = io.popen("luci-bwc -l 2>/dev/null")
	if bwc then
		luci.http.write("[")

		while true do
			local ln = bwc:read("*l")
			if not ln then break end
			luci.http.write(ln)
		end

		luci.http.write("]")
		bwc:close()
	end
end

function action_connections()
	local sys = require "luci.sys"

	luci.http.prepare_content("application/json")

	luci.http.write("{ connections: ")
	luci.http.write_json(sys.net.conntrack())

	local bwc = io.popen("luci-bwc -c 2>/dev/null")
	if bwc then
		luci.http.write(", statistics: [")

		while true do
			local ln = bwc:read("*l")
			if not ln then break end
			luci.http.write(ln)
		end

		luci.http.write("]")
		bwc:close()
	end

	luci.http.write(" }")
end

function action_nameinfo(...)
	local i
	local rv = { }
	for i = 1, select('#', ...) do
		local addr = select(i, ...)
		local fqdn = nixio.getnameinfo(addr)
		rv[addr] = fqdn or (addr:match(":") and "[%s]" % addr or addr)
	end

	luci.http.prepare_content("application/json")
	luci.http.write_json(rv)
end
