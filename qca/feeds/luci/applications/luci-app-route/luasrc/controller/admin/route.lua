-- Copyright 2008 Steven Barth <steven@midlink.org>
-- Licensed to the public under the Apache License 2.0.

module("luci.controller.admin.route", package.seeall)

function index()
	entry({"admin", "route"}, alias("admin","route","routing"), _("Router Settings"), 50)
	entry({"admin", "route" ,"routing"}, cbi("admin_route/routing"), _("Static Routes"), 1)
	entry({"admin", "route", "diag_ping"}, call("diag_ping"), nil).leaf = true
	entry({"admin", "route" ,"firewall"}, cbi("admin_route/firewallon"), _("Firewall"))
	entry({"admin", "route" ,"mapping"}, arcombine(cbi("admin_route/forwards"), cbi("admin_route/forward-details")), _("Port Forwards"), 4)
	--entry({"admin", "route" ,"dmz"}, cbi("admin_route/dmz"), _("DMZ"), 6)
	entry({"admin", "route" ,"bwlist"}, cbi("admin_route/bwlist"), _("Black/White List"), 7)
	entry({"admin", "route", "11nat"}, cbi("admin_route/11nat"), _("1:1 NAT"), 8).dependent=false
	entry({"admin", "route", "dnsfilter"}, cbi("admin_route/dnsfilter"), _("DNS Filter"), 9)
end

