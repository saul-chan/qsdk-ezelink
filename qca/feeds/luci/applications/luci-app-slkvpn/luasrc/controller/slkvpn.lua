local http = require "luci.http"
local uci = require "luci.model.uci".cursor()
local sys = require "luci.sys"

module("luci.controller.slkvpn", package.seeall)

function index()
	if nixio.fs.access("/etc/config/slkvpn") then
		if string.find(luci.sys.exec("uci get luci.main.mediaurlbase"),"shenglu") then
			entry({"admin", "vpn", "slkvpn"}, cbi("admin_vpn/slkvpn"), _("Shenglu VPN"), 6)
		else
			entry({"admin", "vpn", "slkvpn"}, cbi("admin_vpn/slkvpn"), _("SERIALLINK VPN"), 6)
		end
		entry({"admin", "vpn", "slkvpn", "status"}, call("action_status"))	
	end
end

function action_status()
	local running = false
	
	local client = uci:get("slkvpn", "sample", "mode")
	if client and client ~= "" then
		local file_name = "vpn"..client..""
		running = sys.call("pidof %s >/dev/null" % file_name) == 0
	end

	http.prepare_content("application/json")
	http.write_json({
		running = running
	})
end