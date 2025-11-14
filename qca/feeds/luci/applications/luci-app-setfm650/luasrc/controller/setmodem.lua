local http = require "luci.http"
local uci = require "luci.model.uci".cursor()
local sys = require "luci.sys"

module("luci.controller.setmodem", package.seeall)

function index()
	entry({"admin", "system", "setmodem"}, template("admin_system/setmodem"))
	entry({"admin", "system", "usbmode_update"}, call("action_update"),nil).leaf=true
	entry({"admin", "system", "usbmode_set"}, call("action_set"),nil).leaf=true
	entry({"admin", "system", "usbmode_get"}, call("action_get"),nil).leaf=true	
	entry({"admin", "system", "usbmode_cat"}, call("action_cat"),nil).leaf=true	
	
end

function command(cmd)
	if cmd then
		luci.http.prepare_content("text/plain")
		local util = io.popen(cmd)
		if util then
			while true do
				local ln = util:read("*l")
				if not ln then break end
				luci.http.write(ln)
				luci.http.write("\n")
			end
			util:close()
		end
		return
	end
end

function Returnpopen(liunxmsg)
	local result = io.popen(liunxmsg) 
	local get_result = result:read("*all")
	result:close()
	get_result = string.gsub(get_result,"%s+","")
	if tonumber(get_result) then 
		get_result = tonumber(get_result)
	end
	return get_result
end

function action_update()
	local pid = Returnpopen("ps | grep  vhusbdmipsel | grep -v grep | awk '{print$1}'")
	if pid then
		luci.sys.exec("echo "..pid.." > /tmp/test")
		luci.sys.exec("kill -9 "..pid.."")
	end
	luci.sys.exec("vhusbdmipsel &")
	command("ps | grep  vhusbdmipsel | grep -v grep")
end

function setusbmode()
	luci.sys.exec("/etc/init.d/setmodem start &")
	
	action_cat()
end

function action_get()
	luci.sys.exec("/etc/init.d/setmodem stop &")
end

function action_set()
	setusbmode()
end

function action_cat()
	command("cat /tmp/debug_logel.log")
end