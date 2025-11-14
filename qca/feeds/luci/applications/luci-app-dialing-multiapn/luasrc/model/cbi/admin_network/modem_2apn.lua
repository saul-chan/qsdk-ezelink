-- Copyright 2012 Jo-Philipp Wich <jow@openwrt.org>
-- Licensed to the public under the Apache License 2.0.

local m, common, s1, s2, ping
net=string.gsub(luci.sys.exec("uci -q get modem.@default[0].net"),"%s+","")
m = Map("modem", net..translate(" Network"))

-- local function set_status(self)
		-- st.template = "admin_network/iface_status"
		-- st.network  = self
		-- st.value    = nil
-- end

--查询模块型号--
function modem_name(name)
	name=string.gsub(luci.sys.exec("uci -q get system.@system[0].module_name | grep "..name.." | wc -l"),"%s+","")
	return name
end

common = m:section(TypedSection, "default", translate("Common Settings"))
common.anonymous = true
common.addremove = false

-- st = common:option(DummyValue, "__statuswifi", translate("Status"))
-- st.on_init = set_status("SIM")

enable = common:option(Flag, "enable", translate("Enable"))
enable.rmempty  = false

switch = common:option(ListValue, "default_card", translate("Card Slot"), translate("Automatically: SIM1 is preferred for network registration after the system starts."))
switch:value("auto", translate("Automatically"))
switch:value("sim1", translate("Only SIM1"))
switch:value("sim2", translate("Only SIM2"))
switch.default="auto"

if ( modem_name("160") == "1" or modem_name("668-EU") == "1" ) then
	gps = common:option(Flag, "gps_enable", translate("Enable GPS"))
	gps_log = common:option(Flag, "gpslog_enable", translate("Enable GPS Log"))
	gps_log:depends("gps_enable","1")
	gpslog_file = common:option(Value, "gps_path", translate("GPS Log Path"))
	gpslog_file:depends("gpslog_enable","1")
	gpslog_file.default = "/var/log/gps.log"
end

if modem_name("668") == "1" then
	natmode = common:option(Flag, "natmode", translate("Shared Connection(NAT)"))
end

mtu = common:option(Value, "mtu", translate("Override MTU"))
mtu.default='1500'
mtu.datatype = "max(9200)"

metric = common:option(Value, "metric", translate("Metric"))
metric.default = "10"

s1 = m:section(NamedSection, "sim1", translate("SIM1"), translate("SIM1 Settings"))
s1.anonymous = true
s1.addremove = false
	s1:tab("general", translate("General Settings"))
	s1:tab("advanced", translate("Advanced Settings"))
	s1:tab("physical", translate("Physical Settings"))

apn = s1:taboption("general", Value, "apn", translate("APN"))

username = s1:taboption("general", Value, "username", translate("Username"))

password = s1:taboption("general", Value, "password", translate("Password"))
password.password = true

auth_type = s1:taboption("general", ListValue, "auth_type", translate("Auth Type"))
auth_type:value("0", translate"none")
auth_type:value("1", "pap")
auth_type:value("2", "chap")
if modem_name("mv31w") == "1" then
	auth_type:value("3", "mschapv2")
elseif modem_name("650") == "1" or modem_name("160") == "1" or modem_name("150-NA") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("500U") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("500Q") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("520N") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("7600") == "1" then
	auth_type:value("3", "pap/chap")
end

pincode = s1:taboption("general", Value, "pincode", translate("PIN Code"))


---------------------------advanced------------------------------


smode = s1:taboption("advanced", ListValue, "smode", translate("Server Type"))
smode.default = "0"
smode:value("0", translate"Automatically")
if modem_name("7600") == "1" then
	smode:value("5", "2G (GSM) Only")
	smode:value("1", "3G (WCDMA) Only")
	smode:value("2", "4G (LTE) Only")
	smode:value("8", "2/3G (GSM/WCDMA)")
	smode:value("9", "2/4G (GSM/LTE)")
	smode:value("3", "3/4G (WCDMA/LTE)")
	smode:value("10", "2/3/4G (GSM/WCDMA/LTE)")
elseif modem_name("668-LA") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
elseif modem_name("668-EU") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
elseif modem_name("668-EAU") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
elseif modem_name("668-JP") == "1" then
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("5", "LTE And UMTS")
elseif modem_name("668-CN") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
	smode:value("8", "TD-SCDMA")
	smode:value("11", "CDMA")
	smode:value("12", "CDMA And EVDO")
	smode:value("13", "EVDO Only")
elseif modem_name("226P") == "1" then
	smode:value("3", "LTE Only")
else
	smode:value("1", "3G (WCDMA) Only")
	smode:value("2", "4G (LTE) Only")
	smode:value("4", "5G (NR) Only")
	smode:value("3", "3/4G (WCDMA/LTE)")
	smode:value("6", "4/5G (LTE/NR)")
	smode:value("7", "3/4/5G(WCDMA/LTE/NR5G)")
end

if modem_name("650") == "1" then
if string.gsub(luci.sys.exec("uci -q get system.@system[0].module_version | awk -F '.' '{print$(NF-1)}'"),"%s+","") == "17" then
	bandlist_wcdma = s1:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
else
	bandlist_wcdma = s1:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
end
	arfcn = s1:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~16777215]")
	
	pci = s1:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = s1:taboption("advanced", Value, "psc", translate("PcellId"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")

end

if modem_name("160-CN") == "1" then
	bandlist_wcdma = s1:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = s1:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~4294967295]")
	
	pci = s1:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = s1:taboption("advanced", Value, "psc", translate("PcellId"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")
	
	scs = s1:taboption("advanced", ListValue, "scs", translate("SCS"))
	scs:value("0", translate("15kHz(FDD)"))
	scs:value("1", translate("30kHz(TDD)"))
	scs.default = "1"
	scs:depends("smode","4")

end

if modem_name("160-EAU") == "1" then
	bandlist_wcdma = s1:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = s1:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~4294967295]")
	
	pci = s1:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = s1:taboption("advanced", Value, "psc", translate("PcellId"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")
	
	scs = s1:taboption("advanced", ListValue, "scs", translate("SCS"))
	scs:value("0", translate("15kHz(FDD)"))
	scs:value("1", translate("30kHz(TDD)"))
	scs.default = "1"
	scs:depends("smode","4")

end

if modem_name("668-CN") == "1" then
	bandlist_gsm = s1:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s1:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_scdma = s1:taboption("advanced", Value, "band_scdma", translate("Lock TD-SCDMA Band"))
	bandlist_scdma.template = "cbi/cellular_bandlist"
	bandlist_scdma.widget = "checkbox"
	bandlist_scdma:depends({smode="8"})
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
	
	bandlist_cdma = s1:taboption("advanced", Value, "band_cdma", translate("Lock CDMA or EVDO Band"))
	bandlist_cdma.template = "cbi/cellular_bandlist"
	bandlist_cdma.widget = "checkbox"
	bandlist_cdma:depends({smode="11"})
	bandlist_cdma:depends({smode="12"})
	bandlist_cdma:depends({smode="13"})
elseif modem_name("668-LA") == "1" then
	bandlist_gsm = s1:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s1:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-EU") == "1" then
	bandlist_gsm = s1:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s1:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-EAU") == "1" then
	bandlist_gsm = s1:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s1:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-JP") == "1" then
	bandlist_umts = s1:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})

	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
end

if modem_name("GD226P") == "1" then
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
end

if modem_name("8200") == "1" then
	bandlist_wcdma = s1:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s1:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", Value, "band_nr", translate("Lock 5G(SA) Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	bandlist_nsa = s1:taboption("advanced", Value, "band_nsa", translate("Lock 5G(NSA) Band List"))
	bandlist_nsa.template = "cbi/cellular_bandlist"
	bandlist_nsa.widget = "checkbox"
	bandlist_nsa:depends("smode","4")
	bandlist_nsa:depends("smode","6")
	bandlist_nsa:depends("smode","7")
end

if modem_name("500U-CN") == "1" then
	bandlist_wcdma = s1:taboption("advanced", ListValue, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma:value("0", translate("Automatically"))
	bandlist_wcdma:value("1", translate("BAND 1"))
	bandlist_wcdma:value("2", translate("BAND 2"))
	bandlist_wcdma:value("5", translate("BAND 5"))
	bandlist_wcdma:value("8", translate("BAND 8"))
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s1:taboption("advanced", ListValue, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte:value("0", translate("Automatically"))
	bandlist_lte:value("1", translate("BAND 1"))
	bandlist_lte:value("2", translate("BAND 2"))
	bandlist_lte:value("3", translate("BAND 3"))
	bandlist_lte:value("5", translate("BAND 5"))
	bandlist_lte:value("7", translate("BAND 7"))
	bandlist_lte:value("8", translate("BAND 8"))
	bandlist_lte:value("20", translate("BAND 20"))
	bandlist_lte:value("28", translate("BAND 28"))
	bandlist_lte:value("34", translate("BAND 34"))
	bandlist_lte:value("38", translate("BAND 38"))
	bandlist_lte:value("39", translate("BAND 39"))
	bandlist_lte:value("40", translate("BAND 40"))
	bandlist_lte:value("41", translate("BAND 41"))
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", ListValue, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr:value("0", translate("Automatically"))
	bandlist_nr:value("1", translate("BAND 1"))
	bandlist_nr:value("28", translate("BAND 28"))
	bandlist_nr:value("41", translate("BAND 41"))
	bandlist_nr:value("77", translate("BAND 77"))
	bandlist_nr:value("78", translate("BAND 78"))
	bandlist_nr:value("79", translate("BAND 79"))
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
end

if modem_name("500Q-GL") == "1" then
	bandlist_wcdma = s1:taboption("advanced", ListValue, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma:value("0", translate("Automatically"))
	bandlist_wcdma:value("1", translate("BAND 1"))
	bandlist_wcdma:value("2", translate("BAND 2"))
	bandlist_wcdma:value("3", translate("BAND 3"))
	bandlist_wcdma:value("4", translate("BAND 4"))
	bandlist_wcdma:value("5", translate("BAND 5"))
	bandlist_wcdma:value("6", translate("BAND 6"))
	bandlist_wcdma:value("8", translate("BAND 8"))
	bandlist_wcdma:value("19", translate("BAND 19"))
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s1:taboption("advanced", ListValue, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte:value("0", translate("Automatically"))
	bandlist_lte:value("1", translate("BAND 1"))
	bandlist_lte:value("2", translate("BAND 2"))
	bandlist_lte:value("3", translate("BAND 3"))
	bandlist_lte:value("4", translate("BAND 4"))
	bandlist_lte:value("5", translate("BAND 5"))
	bandlist_lte:value("7", translate("BAND 7"))
	bandlist_lte:value("8", translate("BAND 8"))
	bandlist_lte:value("12", translate("BAND 12"))
	bandlist_lte:value("13", translate("BAND 13"))
	bandlist_lte:value("14", translate("BAND 14"))
	bandlist_lte:value("17", translate("BAND 17"))
	bandlist_lte:value("18", translate("BAND 18"))
	bandlist_lte:value("19", translate("BAND 19"))
	bandlist_lte:value("20", translate("BAND 20"))
	bandlist_lte:value("25", translate("BAND 25"))
	bandlist_lte:value("26", translate("BAND 26"))
	bandlist_lte:value("28", translate("BAND 28"))
	bandlist_lte:value("29", translate("BAND 29"))
	bandlist_lte:value("30", translate("BAND 30"))
	bandlist_lte:value("32", translate("BAND 32"))
	bandlist_lte:value("34", translate("BAND 34"))
	bandlist_lte:value("38", translate("BAND 38"))
	bandlist_lte:value("39", translate("BAND 39"))
	bandlist_lte:value("40", translate("BAND 40"))
	bandlist_lte:value("41", translate("BAND 41"))
	bandlist_lte:value("42", translate("BAND 42"))
	bandlist_lte:value("43", translate("BAND 43"))
	bandlist_lte:value("46", translate("BAND 46"))
	bandlist_lte:value("48", translate("BAND 48"))
	bandlist_lte:value("66", translate("BAND 66"))
	bandlist_lte:value("71", translate("BAND 71"))
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", ListValue, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr:value("0", translate("Automatically"))
	bandlist_nr:value("1", translate("BAND 1"))
	bandlist_nr:value("2", translate("BAND 2"))
	bandlist_nr:value("3", translate("BAND 3"))
	bandlist_nr:value("5", translate("BAND 5"))
	bandlist_nr:value("7", translate("BAND 7"))
	bandlist_nr:value("8", translate("BAND 8"))
	bandlist_nr:value("12", translate("BAND 12"))
	bandlist_nr:value("20", translate("BAND 20"))
	bandlist_nr:value("25", translate("BAND 25"))
	bandlist_nr:value("28", translate("BAND 28"))
	bandlist_nr:value("38", translate("BAND 38"))
	bandlist_nr:value("40", translate("BAND 40"))
	bandlist_nr:value("41", translate("BAND 41"))
	bandlist_nr:value("48", translate("BAND 48"))
	bandlist_nr:value("66", translate("BAND 66"))
	bandlist_nr:value("71", translate("BAND 71"))
	bandlist_nr:value("77", translate("BAND 77"))
	bandlist_nr:value("78", translate("BAND 78"))
	bandlist_nr:value("79", translate("BAND 79"))
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
end

if modem_name("520N-EU") == "1" then
	bandlist_wcdma = s1:taboption("advanced", ListValue, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma:value("0", translate("Automatically"))
	bandlist_wcdma:value("1", translate("BAND 1"))
	bandlist_wcdma:value("5", translate("BAND 5"))
	bandlist_wcdma:value("8", translate("BAND 8"))
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s1:taboption("advanced", ListValue, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte:value("0", translate("Automatically"))
	bandlist_lte:value("1", translate("BAND 1"))
	bandlist_lte:value("3", translate("BAND 3"))
	bandlist_lte:value("5", translate("BAND 5"))
	bandlist_lte:value("7", translate("BAND 7"))
	bandlist_lte:value("8", translate("BAND 8"))
	bandlist_lte:value("20", translate("BAND 20"))
	bandlist_lte:value("28", translate("BAND 28"))
	bandlist_lte:value("32", translate("BAND 32"))
	bandlist_lte:value("38", translate("BAND 38"))
	bandlist_lte:value("40", translate("BAND 40"))
	bandlist_lte:value("41", translate("BAND 41"))
	bandlist_lte:value("42", translate("BAND 42"))
	bandlist_lte:value("43", translate("BAND 43"))
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s1:taboption("advanced", ListValue, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr:value("0", translate("Automatically"))
	bandlist_nr:value("1", translate("BAND 1"))
	bandlist_nr:value("3", translate("BAND 3"))
	bandlist_nr:value("5", translate("BAND 5"))
	bandlist_nr:value("7", translate("BAND 7"))
	bandlist_nr:value("8", translate("BAND 8"))
	bandlist_nr:value("20", translate("BAND 20"))
	bandlist_nr:value("28", translate("BAND 28"))
	bandlist_nr:value("38", translate("BAND 38"))
	bandlist_nr:value("40", translate("BAND 40"))
	bandlist_nr:value("41", translate("BAND 41"))
	bandlist_nr:value("75", translate("BAND 75"))
	bandlist_nr:value("76", translate("BAND 76"))
	bandlist_nr:value("77", translate("BAND 77"))
	bandlist_nr:value("78", translate("BAND 78"))
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = s1:taboption("advanced", Value, "arfcn", translate("Cell Frequency"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	
	pci = s1:taboption("advanced", Value, "pci", translate("Cell physical ID"))
	pci:depends("smode","2")
	
	psc = s1:taboption("advanced", Value, "psc", translate("Cell physical ID"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	
	scs = s1:taboption("advanced", ListValue, "scs", translate("NR sub carrier space(SCS)"))
	scs:value("15", translate("15kHz(FDD)"))
	scs:value("30", translate("30kHz(TDD)"))
	scs:value("120", translate("120kHz(TDD)"))
	scs:value("240", translate("240kHz(TDD)"))
	scs.default = "15"
	scs:depends("smode","4")
end

ipv4v6 = s1:taboption("advanced", ListValue, "ipv4v6", translate("IP Type"))
ipv4v6:value("IP", "IPV4")
--ipv4v6:value("IPV6", "IPV6")
ipv4v6:value("IPV4V6", "IPV4V6")

s2 = m:section(NamedSection, "sim2", translate("SIM2"), translate("SIM2 Settings"))
s2.anonymous = true
s2.addremove = false
	s2:tab("general", translate("General Settings"))
	s2:tab("advanced", translate("Advanced Settings"))
	s2:tab("physical", translate("Physical Settings"))

apn = s2:taboption("general", Value, "apn", translate("APN"))

username = s2:taboption("general", Value, "username", translate("Username"))

password = s2:taboption("general", Value, "password", translate("Password"))
password.password = true

auth_type = s2:taboption("general", ListValue, "auth_type", translate("Auth Type"))
auth_type:value("0", translate"none")
auth_type:value("1", "pap")
auth_type:value("2", "chap")
if modem_name("mv31w") == "1" then
	auth_type:value("3", "mschapv2")
elseif modem_name("650") == "1" or modem_name("160") == "1" or modem_name("150-NA") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("500U") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("500Q") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("520N") == "1" then
	auth_type:value("3", "pap/chap")
elseif modem_name("7600") == "1" then
	auth_type:value("3", "pap/chap")
end

pincode = s2:taboption("general", Value, "pincode", translate("PIN Code"))
---------------------------advanced------------------------------
if modem_name("668") == "1" then
	natmode = s2:taboption("advanced", Flag, "natmode", translate("Shared Connection(NAT)"))
end

smode = s2:taboption("advanced", ListValue, "smode", translate("Server Type"))
smode.default = "0"
smode:value("0", translate"Automatically")
if modem_name("7600") == "1" then
	smode:value("5", "2G (GSM) Only")
	smode:value("1", "3G (WCDMA) Only")
	smode:value("2", "4G (LTE) Only")
	smode:value("8", "2/3G (GSM/WCDMA)")
	smode:value("9", "2/4G (GSM/LTE)")
	smode:value("3", "3/4G (WCDMA/LTE)")
	smode:value("10", "2/3/4G (GSM/WCDMA/LTE)")
elseif modem_name("668-LA") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
elseif modem_name("668-EU") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
elseif modem_name("668-EAU") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
elseif modem_name("668-JP") == "1" then
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("5", "LTE And UMTS")
elseif modem_name("668-CN") == "1" then
	smode:value("1", "GSM Only")
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("4", "GSM And UMTS")
	smode:value("5", "LTE And UMTS")
	smode:value("6", "LTE And GSM")
	smode:value("7", "LTE And UMTS And GSM")
	smode:value("8", "TD-SCDMA")
	smode:value("11", "CDMA")
	smode:value("12", "CDMA And EVDO")
	smode:value("13", "EVDO Only")
elseif modem_name("226P") == "1" then
	smode:value("3", "LTE Only")
else
	smode:value("1", "3G (WCDMA) Only")
	smode:value("2", "4G (LTE) Only")
	smode:value("4", "5G (NR) Only")
	smode:value("3", "3/4G (WCDMA/LTE)")
	smode:value("6", "4/5G (LTE/NR)")
	smode:value("7", "3/4/5G(WCDMA/LTE/NR5G)")
end

if modem_name("650") == "1" then
if string.gsub(luci.sys.exec("uci -q get system.@system[0].module_version | awk -F '.' '{print$(NF-1)}'"),"%s+","") == "17" then
	bandlist_wcdma = s2:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
else
	bandlist_wcdma = s2:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
end
	arfcn = s2:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~16777215]")
	
	pci = s2:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = s2:taboption("advanced", Value, "psc", translate("PcellId"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")

end

if modem_name("160-CN") == "1" then
	bandlist_wcdma = s2:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = s2:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~4294967295]")
	
	pci = s2:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = s2:taboption("advanced", Value, "psc", translate("PcellId"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")
	
	scs = s2:taboption("advanced", ListValue, "scs", translate("SCS"))
	scs:value("0", translate("15kHz(FDD)"))
	scs:value("1", translate("30kHz(TDD)"))
	scs.default = "1"
	scs:depends("smode","4")

end

if modem_name("160-EAU") == "1" then
	bandlist_wcdma = s2:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = s2:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~4294967295]")
	
	pci = s2:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = s2:taboption("advanced", Value, "psc", translate("PcellId"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")
	
	scs = s2:taboption("advanced", ListValue, "scs", translate("SCS"))
	scs:value("0", translate("15kHz(FDD)"))
	scs:value("1", translate("30kHz(TDD)"))
	scs.default = "1"
	scs:depends("smode","4")

end

if modem_name("668-CN") == "1" then
	bandlist_gsm = s2:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s2:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_scdma = s2:taboption("advanced", Value, "band_scdma", translate("Lock TD-SCDMA Band"))
	bandlist_scdma.template = "cbi/cellular_bandlist"
	bandlist_scdma.widget = "checkbox"
	bandlist_scdma:depends({smode="8"})
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
	
	bandlist_cdma = s2:taboption("advanced", Value, "band_cdma", translate("Lock CDMA or EVDO Band"))
	bandlist_cdma.template = "cbi/cellular_bandlist"
	bandlist_cdma.widget = "checkbox"
	bandlist_cdma:depends({smode="11"})
	bandlist_cdma:depends({smode="12"})
	bandlist_cdma:depends({smode="13"})
elseif modem_name("668-LA") == "1" then
	bandlist_gsm = s2:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s2:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-EU") == "1" then
	bandlist_gsm = s2:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s2:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-EAU") == "1" then
	bandlist_gsm = s2:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = s2:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-JP") == "1" then
	bandlist_umts = s2:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})

	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
end

if modem_name("GD226P") == "1" then
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
end

if modem_name("8200") == "1" then
	bandlist_wcdma = s2:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s2:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", Value, "band_nr", translate("Lock 5G(SA) Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	bandlist_nsa = s2:taboption("advanced", Value, "band_nsa", translate("Lock 5G(NSA) Band List"))
	bandlist_nsa.template = "cbi/cellular_bandlist"
	bandlist_nsa.widget = "checkbox"
	bandlist_nsa:depends("smode","4")
	bandlist_nsa:depends("smode","6")
	bandlist_nsa:depends("smode","7")
end

if modem_name("500U-CN") == "1" then
	bandlist_wcdma = s2:taboption("advanced", ListValue, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma:value("0", translate("Automatically"))
	bandlist_wcdma:value("1", translate("BAND 1"))
	bandlist_wcdma:value("2", translate("BAND 2"))
	bandlist_wcdma:value("5", translate("BAND 5"))
	bandlist_wcdma:value("8", translate("BAND 8"))
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s2:taboption("advanced", ListValue, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte:value("0", translate("Automatically"))
	bandlist_lte:value("1", translate("BAND 1"))
	bandlist_lte:value("2", translate("BAND 2"))
	bandlist_lte:value("3", translate("BAND 3"))
	bandlist_lte:value("5", translate("BAND 5"))
	bandlist_lte:value("7", translate("BAND 7"))
	bandlist_lte:value("8", translate("BAND 8"))
	bandlist_lte:value("20", translate("BAND 20"))
	bandlist_lte:value("28", translate("BAND 28"))
	bandlist_lte:value("34", translate("BAND 34"))
	bandlist_lte:value("38", translate("BAND 38"))
	bandlist_lte:value("39", translate("BAND 39"))
	bandlist_lte:value("40", translate("BAND 40"))
	bandlist_lte:value("41", translate("BAND 41"))
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", ListValue, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr:value("0", translate("Automatically"))
	bandlist_nr:value("1", translate("BAND 1"))
	bandlist_nr:value("28", translate("BAND 28"))
	bandlist_nr:value("41", translate("BAND 41"))
	bandlist_nr:value("77", translate("BAND 77"))
	bandlist_nr:value("78", translate("BAND 78"))
	bandlist_nr:value("79", translate("BAND 79"))
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
end

if modem_name("500Q-GL") == "1" then
	bandlist_wcdma = s2:taboption("advanced", ListValue, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma:value("0", translate("Automatically"))
	bandlist_wcdma:value("1", translate("BAND 1"))
	bandlist_wcdma:value("2", translate("BAND 2"))
	bandlist_wcdma:value("3", translate("BAND 3"))
	bandlist_wcdma:value("4", translate("BAND 4"))
	bandlist_wcdma:value("5", translate("BAND 5"))
	bandlist_wcdma:value("6", translate("BAND 6"))
	bandlist_wcdma:value("8", translate("BAND 8"))
	bandlist_wcdma:value("19", translate("BAND 19"))
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s2:taboption("advanced", ListValue, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte:value("0", translate("Automatically"))
	bandlist_lte:value("1", translate("BAND 1"))
	bandlist_lte:value("2", translate("BAND 2"))
	bandlist_lte:value("3", translate("BAND 3"))
	bandlist_lte:value("4", translate("BAND 4"))
	bandlist_lte:value("5", translate("BAND 5"))
	bandlist_lte:value("7", translate("BAND 7"))
	bandlist_lte:value("8", translate("BAND 8"))
	bandlist_lte:value("12", translate("BAND 12"))
	bandlist_lte:value("13", translate("BAND 13"))
	bandlist_lte:value("14", translate("BAND 14"))
	bandlist_lte:value("17", translate("BAND 17"))
	bandlist_lte:value("18", translate("BAND 18"))
	bandlist_lte:value("19", translate("BAND 19"))
	bandlist_lte:value("20", translate("BAND 20"))
	bandlist_lte:value("25", translate("BAND 25"))
	bandlist_lte:value("26", translate("BAND 26"))
	bandlist_lte:value("28", translate("BAND 28"))
	bandlist_lte:value("29", translate("BAND 29"))
	bandlist_lte:value("30", translate("BAND 30"))
	bandlist_lte:value("32", translate("BAND 32"))
	bandlist_lte:value("34", translate("BAND 34"))
	bandlist_lte:value("38", translate("BAND 38"))
	bandlist_lte:value("39", translate("BAND 39"))
	bandlist_lte:value("40", translate("BAND 40"))
	bandlist_lte:value("41", translate("BAND 41"))
	bandlist_lte:value("42", translate("BAND 42"))
	bandlist_lte:value("43", translate("BAND 43"))
	bandlist_lte:value("46", translate("BAND 46"))
	bandlist_lte:value("48", translate("BAND 48"))
	bandlist_lte:value("66", translate("BAND 66"))
	bandlist_lte:value("71", translate("BAND 71"))
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", ListValue, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr:value("0", translate("Automatically"))
	bandlist_nr:value("1", translate("BAND 1"))
	bandlist_nr:value("2", translate("BAND 2"))
	bandlist_nr:value("3", translate("BAND 3"))
	bandlist_nr:value("5", translate("BAND 5"))
	bandlist_nr:value("7", translate("BAND 7"))
	bandlist_nr:value("8", translate("BAND 8"))
	bandlist_nr:value("12", translate("BAND 12"))
	bandlist_nr:value("20", translate("BAND 20"))
	bandlist_nr:value("25", translate("BAND 25"))
	bandlist_nr:value("28", translate("BAND 28"))
	bandlist_nr:value("38", translate("BAND 38"))
	bandlist_nr:value("40", translate("BAND 40"))
	bandlist_nr:value("41", translate("BAND 41"))
	bandlist_nr:value("48", translate("BAND 48"))
	bandlist_nr:value("66", translate("BAND 66"))
	bandlist_nr:value("71", translate("BAND 71"))
	bandlist_nr:value("77", translate("BAND 77"))
	bandlist_nr:value("78", translate("BAND 78"))
	bandlist_nr:value("79", translate("BAND 79"))
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
end

if modem_name("520N-EU") == "1" then
	bandlist_wcdma = s2:taboption("advanced", ListValue, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma:value("0", translate("Automatically"))
	bandlist_wcdma:value("1", translate("BAND 1"))
	bandlist_wcdma:value("5", translate("BAND 5"))
	bandlist_wcdma:value("8", translate("BAND 8"))
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = s2:taboption("advanced", ListValue, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte:value("0", translate("Automatically"))
	bandlist_lte:value("1", translate("BAND 1"))
	bandlist_lte:value("3", translate("BAND 3"))
	bandlist_lte:value("5", translate("BAND 5"))
	bandlist_lte:value("7", translate("BAND 7"))
	bandlist_lte:value("8", translate("BAND 8"))
	bandlist_lte:value("20", translate("BAND 20"))
	bandlist_lte:value("28", translate("BAND 28"))
	bandlist_lte:value("32", translate("BAND 32"))
	bandlist_lte:value("38", translate("BAND 38"))
	bandlist_lte:value("40", translate("BAND 40"))
	bandlist_lte:value("41", translate("BAND 41"))
	bandlist_lte:value("42", translate("BAND 42"))
	bandlist_lte:value("43", translate("BAND 43"))
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = s2:taboption("advanced", ListValue, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr:value("0", translate("Automatically"))
	bandlist_nr:value("1", translate("BAND 1"))
	bandlist_nr:value("3", translate("BAND 3"))
	bandlist_nr:value("5", translate("BAND 5"))
	bandlist_nr:value("7", translate("BAND 7"))
	bandlist_nr:value("8", translate("BAND 8"))
	bandlist_nr:value("20", translate("BAND 20"))
	bandlist_nr:value("28", translate("BAND 28"))
	bandlist_nr:value("38", translate("BAND 38"))
	bandlist_nr:value("40", translate("BAND 40"))
	bandlist_nr:value("41", translate("BAND 41"))
	bandlist_nr:value("75", translate("BAND 75"))
	bandlist_nr:value("76", translate("BAND 76"))
	bandlist_nr:value("77", translate("BAND 77"))
	bandlist_nr:value("78", translate("BAND 78"))
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = s2:taboption("advanced", Value, "arfcn", translate("Cell Frequency"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	
	pci = s2:taboption("advanced", Value, "pci", translate("Cell physical ID"))
	pci:depends("smode","2")
	
	psc = s2:taboption("advanced", Value, "psc", translate("Cell physical ID"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	
	scs = s2:taboption("advanced", ListValue, "scs", translate("NR sub carrier space(SCS)"))
	scs:value("15", translate("15kHz(FDD)"))
	scs:value("30", translate("30kHz(TDD)"))
	scs:value("120", translate("120kHz(TDD)"))
	scs:value("240", translate("240kHz(TDD)"))
	scs.default = "15"
	scs:depends("smode","4")
end

ipv4v6 = s2:taboption("advanced", ListValue, "ipv4v6", translate("IP Type"))
ipv4v6:value("IP", "IPV4")
--ipv4v6:value("IPV6", "IPV6")
ipv4v6:value("IPV4V6", "IPV4V6")

ping = m:section(TypedSection, "default", translate(net.." Network Abnormal Handler"),translate(net.." Network exception handling: \
This function detects the connection to the destination IP address every 5 or 90 seconds(Depends on the time required for network registration). If the Ping the destination IP address is not successful, After the network \
exceeds the abnormal number, switch SIM card."))
ping.anonymous = true
ping.addremove = false

en = ping:option(Flag, "pingen", translate("Enable"))
en.rmempty = false

ipaddress= ping:option(Value, "pingaddr", translate("Ping IP address"))

opera_mode = ping:option(ListValue, "opera_mode", translate("Operating mode"))
opera_mode.default = "switch_card"
--opera_mode:value("reboot_route", translate("Reboot on internet connection lost"))
--opera_mode:value("airplane_mode", translate("Set airplane mode"))
opera_mode:value("switch_card", translate("Switch SIM card"))

an = ping:option(Value, "count", translate("Abnormal number"))
an.default = "15"
an:value("3", "3")
an:value("5", "5")
an:value("10", "10")
an:value("15", "15")
an:value("20", "20")
an:value("25", "25")
an:value("30", "30")
an.rmempty=false

function m.on_after_commit(map)
    io.popen("/etc/init.d/modeminit restart &")
end

return m
