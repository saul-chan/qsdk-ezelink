-- Copyright 2022 Michael Liu
-- Licensed to the public under the Apache License 2.0.

module("luci.controller.admin.snmp", package.seeall)

function index()
	if (nixio.fs.access("/etc/config/snmpd"))then
        	entry({"admin", "application", "snmp"}, cbi("admin_system/snmp"), _("SNMP"), 20)
	end
end
