

local wa = require "luci.tools.webadmin"
mp = Map("11nat", "1:1 NAT",translate("The specified address performs a one-to-one mapping"))

function cbi_add_networks(field)
	uci.cursor():foreach("network", "interface",
		function (section)
			if section[".name"] == "wan" then
				field:value(section[".name"],translate("WAN"))
			-- elseif section[".name"] == "SIM" then
				-- field:value(section[".name"],translate("SIM"))
			-- elseif section[".name"] == "SIM1" then
				-- field:value(section[".name"],translate("SIM1"))
			-- elseif section[".name"] == "SIM2" then
				field:value(section[".name"],translate("SIM2"))
			elseif section[".name"] == "openvpn" then
				field:value(section[".name"],translate("OPENVPN"))
			elseif section[".name"] == "pptp" then
				field:value(section[".name"],translate("PPTP"))
			elseif section[".name"] == "l2tp" then
				field:value(section[".name"],translate("L2TP"))
			elseif section[".name"] == "wific" then
				field:value(section[".name"],translate("WIFI"))
			end
		end
	)
	field.titleref = luci.dispatcher.build_url("admin", "network", "network")
end

-- records = mp:section(NamedSection, "records", "records", "1:1 NAT Records")
records = mp:section(TypedSection, "record", translate("1:1 NAT Records"))
-- records.addremove = true
records.anonymouse = true
records.template = "cbi/tblsection"

en = records:option(Flag, "enabled", translate("Enable"))
en.rmempty = false

iface = records:option(ListValue, "interface", translate("External Interface"))
cbi_add_networks(iface)

src_ip = records:option(Value, "src_ip", translate("External IP address"))
src_ip.datatype = "ip4addr"
src_ip.rmempty = true
dest_ip = records:option(Value, "dest_ip", translate("Internal IP address"))
dest_ip.datatype = "ip4addr"
dest_ip.rmempty = true

local apply = luci.http.formvalue("cbi.apply")
if apply then
    io.popen("/etc/init.d/firewallon restart &")
end

return mp
