-- Copyright 2008 Steven Barth <steven@midlink.org>
-- Copyright 2011 Jo-Philipp Wich <jow@openwrt.org>
-- Licensed to the public under the Apache License 2.0.

local fs = require "nixio.fs"

--if fs.access("/etc/config/dropbear") then

m = Map("system", translate("TTYD Access"))

s = m:section(TypedSection, "ttyd", translate("Ttyd Instance"))
s.anonymous = true
--s.addremove = true


-- ni = s:option(Value, "Interface", translate("Interface"),
	-- translate("Listen only on the given interface or, if unspecified, on all"))

-- ni.template    = "cbi/network_netlist"
-- ni.nocreate    = true
-- ni.unspecified = true
en = s:option(Flag, "enable", translate("Enable"))

pt = s:option(Value, "listenport", translate("Port"),
	translate("Specifies the listening port of this <em>ttyd</em> instance"))


pt.datatype = "port"
pt.default  = 7681

function m.on_after_commit(map)
    io.popen("/etc/init.d/ttyd restart &")
end

return m
