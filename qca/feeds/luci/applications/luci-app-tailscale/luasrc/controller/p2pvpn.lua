-- Copyright 2016-2017 Dan Luedtke <mail@danrl.com>
-- Licensed to the public under the Apache License 2.0.

module("luci.controller.p2pvpn", package.seeall)

function index()
  entry({"admin", "vpn" ,"p2pvpn"}, cbi("admin_vpn/p2pvpn"), _("P2P VPN"), 8)
  entry({"admin", "status", "p2pvpn"}, template("p2pvpn"), _("P2P Status"), 93)
end
