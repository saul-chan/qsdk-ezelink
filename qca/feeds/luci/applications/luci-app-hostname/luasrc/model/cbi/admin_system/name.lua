-- Copyright 2008 Steven Barth <steven@midlink.org>
-- Copyright 2011 Jo-Philipp Wich <jow@openwrt.org>
-- Licensed to the public under the Apache License 2.0.

local sys   = require "luci.sys"
local zones = require "luci.sys.zoneinfo"
local fs    = require "nixio.fs"
local conf  = require "luci.config"

local m, s, o
m = Map("system", translate("Configuration"))
m:chain("luci")

s = m:section(TypedSection, "system", translate("Configuration Name"))
s.anonymous = true
s.addremove = false

o = s:option(Value, "hostname", translate("Hostname"))

return m
