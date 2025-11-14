-- Author 2022 Michael
local   uci = require("luci.model.uci").cursor()
local   datatypes = require("luci.cbi.datatypes")
local   util = require("luci.util")
local   sys = require("luci.sys")
local   m, s, s1, s2

m = Map("snmpd", translate("SNMP"))

s = m:section(TypedSection, "snmpd", translate("General Settings"))
s.anonymous = true
s.addremove = false

o = s:option(Flag, "enabled", translate("Enable"))
o.default = o.disabled

s1 = m:section(TypedSection, "pass", "OID"..translate("Settings"))
s1.anonymous = true
s1.addremove = false

o = s1:option(Value, "miboid", translate("miboid"))

o = s1:option(Flag, "persist", translate("persist"))

s2 = m:section(TypedSection, "system", translate("System")..translate("Settings"))
s2.anonymous = true
s2.addremove = false

o = s2:option(Value, "sysName", translate("sysName"))

o = s2:option(Value, "sysLocation", translate("sysLocation"))

o = s2:option(Value, "sysContact", translate("sysContact"))

return m

