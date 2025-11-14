-- Copyright 2012 Christian Gagneraud <chris@techworks.ie>
-- Licensed to the public under the Apache License 2.0.

m = Map("system", 
	translate("Watchcat"), 
	translate("Watchcat allows configuring a periodic reboot when the " ..
		  "Internet connection has been lost for a certain period of time."
		 ))

s = m:section(TypedSection, "watchcat")
s.anonymous = true
s.addremove = true


mode = s:option(ListValue, "mode",
		translate("Operating mode"))
mode.default = "allways"
mode:value("ping", translate"Reboot on internet connection lost")
--mode:value("allways", translate"Periodic reboot")
mode.default = "ping"

pinghost = s:option(DynamicList, "pinghosts", 
		    translate("Ping host"),
		    translate("Host address to ping"))
pinghost.datatype = "host(1)"
--pinghost.default = "8.8.8.8"
pinghost:depends({mode="ping"})

-- forcedelay = s:option(Value, "forcedelay",
		      -- translate("Forced reboot delay"),
		      -- translate("When rebooting the system, the watchcat will trigger a soft reboot. " ..
				-- "Entering a non zero value here will trigger a delayed hard reboot " ..
				-- "if the soft reboot fails. Enter a number of seconds to enable, " ..
				-- "use 0 to disable"))
-- forcedelay.datatype = "uinteger"
-- forcedelay.default = "30"

period = s:option(Value, "period", 
		  translate("Detection Period"),
		  translate("If internet connection remains lost during the detection period, reboot. 'm' for minutes, 'h' for hours."))
period.default = "30m"

-- pingperiod = s:option(Value, "pingperiod", 
		      -- translate("Ping period"),
		      -- translate("How often to check internet connection. " ..
				-- "Default unit is seconds, you can you use the " ..
				-- "suffix 'm' for minutes, 'h' for hours or 'd' " ..
				-- "for days"))
-- pingperiod:depends({mode="ping"})

return m
