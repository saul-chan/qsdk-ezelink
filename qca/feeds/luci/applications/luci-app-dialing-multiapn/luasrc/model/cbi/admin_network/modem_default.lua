-- Copyright 2012 Jo-Philipp Wich <jow@openwrt.org>
-- Licensed to the public under the Apache License 2.0.

local m, section, m2, s2

m = Map("modem", translate("Mobile Network"))
section = m:section(NamedSection, "SIM", "rndis", translate("SIM Settings"))
section.anonymous = true
section.addremove = false
	section:tab("general", translate("General Settings"))
	section:tab("advanced", translate("Advanced Settings"))
	section:tab("physical", translate("Physical Settings"))

local function set_status(self)
	st.template = "admin_network/iface_status"
	st.network  = self
	st.value    = nil
end

st = section:taboption("general", DummyValue, "__statuswifi", translate("Status"))
st.on_init = set_status("SIM")

--查询模块型号--
function modem_name(name)
	name=string.gsub(luci.sys.exec("uci -q get system.@system[0].module_name | grep "..name.." | wc -l"),"%s+","")
	return name
end

enable = section:taboption("general", Flag, "enable", translate("Enable"))
enable.rmempty  = false

apn = section:taboption("general", Value, "apn", translate("APN"))

username = section:taboption("general", Value, "username", translate("Username"))

password = section:taboption("general", Value, "password", translate("Password"))
password.password = true

auth_type = section:taboption("general", ListValue, "auth_type", translate("Auth Type"))
auth_type:value("0", translate"none")
auth_type:value("1", "pap")
auth_type:value("2", "chap")
auth_type:value("3", "pap/chap")

pincode = section:taboption("general", Value, "pincode", translate("PIN Code"))

---------------------------advanced------------------------------
enable = section:taboption("advanced", Flag, "force_dial", translate("Force Dial"))
enable.rmempty  = false

if modem_name("668") == "1" then
	natmode = section:taboption("advanced", Flag, "natmode", translate("Shared Connection(NAT)"))
end

smode = section:taboption("advanced", ListValue, "smode", translate("Server Type"))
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
elseif modem_name("668-JP") == "1" then
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("5", "LTE And UMTS")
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
elseif modem_name("668-AM") == "1" then
	smode:value("2", "UMTS Only")
	smode:value("3", "LTE Only")
	smode:value("5", "LTE And UMTS")
elseif modem_name("EC20") == "1" then
	smode:value("1", "WCDMA Only")
	smode:value("2", "LTE Only")
	smode:value("5", "GSM Only")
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
	bandlist_wcdma = section:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = section:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
else
	bandlist_wcdma = section:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = section:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
end
	arfcn = section:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~16777215]")
	
	pci = section:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = section:taboption("advanced", Value, "psc", translate("PcellId"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")

end

if modem_name("160-CN") == "1" then
	bandlist_wcdma = section:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = section:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = section:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~4294967295]")
	
	pci = section:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = section:taboption("advanced", Value, "psc", translate("PcellId"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")
	
	scs = section:taboption("advanced", ListValue, "scs", translate("SCS"))
	scs:value("0", translate("15kHz(FDD)"))
	scs:value("1", translate("30kHz(TDD)"))
	scs.default = "1"
	scs:depends("smode","4")

end

if modem_name("160-EAU") == "1" then
	bandlist_wcdma = section:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = section:taboption("advanced", Value, "band_nr", translate("Lock 5G Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	arfcn = section:taboption("advanced", Value, "arfcn", translate("Arfcn"))
	arfcn:depends("smode","2")
	arfcn:depends("smode","4")
	arfcn.placeholder=translate("[range: 0~4294967295]")
	
	pci = section:taboption("advanced", Value, "pci", translate("PcellId"))
	pci:depends("smode","2")
	pci.placeholder=translate("[range: 0~503]")
	
	psc = section:taboption("advanced", Value, "psc", translate("PcellId"), translate("To lock a cell, specify the frequency band at the same time"))
	psc:depends("smode","4")
	psc.placeholder=translate("[range: 0~1007]")
	
	scs = section:taboption("advanced", ListValue, "scs", translate("SCS"))
	scs:value("0", translate("15kHz(FDD)"))
	scs:value("1", translate("30kHz(TDD)"))
	scs.default = "1"
	scs:depends("smode","4")

end

if modem_name("668-CN") == "1" then
	bandlist_gsm = section:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = section:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_scdma = section:taboption("advanced", Value, "band_scdma", translate("Lock TD-SCDMA Band"))
	bandlist_scdma.template = "cbi/cellular_bandlist"
	bandlist_scdma.widget = "checkbox"
	bandlist_scdma:depends({smode="8"})
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
	
	bandlist_cdma = section:taboption("advanced", Value, "band_cdma", translate("Lock CDMA or EVDO Band"))
	bandlist_cdma.template = "cbi/cellular_bandlist"
	bandlist_cdma.widget = "checkbox"
	bandlist_cdma:depends({smode="11"})
	bandlist_cdma:depends({smode="12"})
	bandlist_cdma:depends({smode="13"})
elseif modem_name("668-LA") == "1" then
	bandlist_gsm = section:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = section:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-EU") == "1" then
	bandlist_gsm = section:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = section:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-EAU") == "1" then
	bandlist_gsm = section:taboption("advanced", Value, "band_gsm", translate("Lock GSM Band"))
	bandlist_gsm.template = "cbi/cellular_bandlist"
	bandlist_gsm.widget = "checkbox"
	bandlist_gsm:depends({smode="1"})
	bandlist_gsm:depends({smode="4"})
	bandlist_gsm:depends({smode="6"})
	bandlist_gsm:depends({smode="7"})
	
	bandlist_umts = section:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
elseif modem_name("668-JP") == "1" then
	bandlist_umts = section:taboption("advanced", Value, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.template = "cbi/cellular_bandlist"
	bandlist_umts.widget = "checkbox"
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})

	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
end

if modem_name("GD226P") == "1" then
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
end

if modem_name("8200") == "1" then
	bandlist_wcdma = section:taboption("advanced", Value, "band_wcdma", translate("Lock 3G Band List"))
	bandlist_wcdma.template = "cbi/cellular_bandlist"
	bandlist_wcdma.widget = "checkbox"
	bandlist_wcdma:depends("smode","1")
	bandlist_wcdma:depends("smode","3")
	bandlist_wcdma:depends("smode","7")
	
	bandlist_lte = section:taboption("advanced", Value, "band_lte", translate("Lock 4G Band List"))
	bandlist_lte.template = "cbi/cellular_bandlist"
	bandlist_lte.widget = "checkbox"
	bandlist_lte:depends("smode","2")
	bandlist_lte:depends("smode","3")
	bandlist_lte:depends("smode","6")
	bandlist_lte:depends("smode","7")
	
	bandlist_nr = section:taboption("advanced", Value, "band_nr", translate("Lock 5G(SA) Band List"))
	bandlist_nr.template = "cbi/cellular_bandlist"
	bandlist_nr.widget = "checkbox"
	bandlist_nr:depends("smode","4")
	bandlist_nr:depends("smode","6")
	bandlist_nr:depends("smode","7")
	
	bandlist_nsa = section:taboption("advanced", Value, "band_nsa", translate("Lock 5G(NSA) Band List"))
	bandlist_nsa.template = "cbi/cellular_bandlist"
	bandlist_nsa.widget = "checkbox"
	bandlist_nsa:depends("smode","4")
	bandlist_nsa:depends("smode","6")
	bandlist_nsa:depends("smode","7")
end


if modem_name("668-AM") == "1" then
	bandlist_umts = section:taboption("advanced", ListValue, "band_umts", translate("Lock UMTS Band"))
	bandlist_umts.default = "0"
	bandlist_umts:value("0", translate"Automatically")
	bandlist_umts:value("2", translate"BAND_UMTS_II")
	bandlist_umts:value("4", translate"BAND_UMTS_IV")
	bandlist_umts:value("5", translate"BAND_UMTS_V")
	bandlist_umts:depends({smode="2"})
	bandlist_umts:depends({smode="4"})
	bandlist_umts:depends({smode="5"})
	bandlist_umts:depends({smode="7"})
	
	bandlist_lte = section:taboption("advanced", ListValue, "band_lte", translate("Lock LTE Band"))
	bandlist_lte.default = "0"
	bandlist_lte:value("0", translate"Automatically")
	bandlist_lte:value("102", translate"BAND 2")
	bandlist_lte:value("104", translate"BAND 4")
	bandlist_lte:value("105", translate"BAND 5")
	bandlist_lte:value("112", translate"BAND 12")
	bandlist_lte:value("113", translate"BAND 13")
	bandlist_lte:value("117", translate"BAND 17")
	bandlist_lte:value("166", translate"BAND 66")
	bandlist_lte:value("171", translate"BAND 71")
	bandlist_lte:depends({smode="3"})
	bandlist_lte:depends({smode="5"})
	bandlist_lte:depends({smode="6"})
	bandlist_lte:depends({smode="7"})
	
	bandlist_cdma = section:taboption("advanced", ListValue, "band_cdma", translate("Lock CDMA or EVDO Band"))
	bandlist_cdma.default = "0"
	bandlist_cdma:value("0", translate"Automatically")
	bandlist_cdma:value("300", translate"BAND_BC0")
	bandlist_cdma:depends({smode="11"})
	bandlist_cdma:depends({smode="12"})
	bandlist_cdma:depends({smode="13"})
elseif modem_name("EC20") == "1" then
	gps = section:taboption("advanced", Flag, "gps_enable", translate("Enable GPS"))
end

if modem_name("160") == "1" or modem_name("668-EU") == "1" then
	gps = section:taboption("advanced", Flag, "gps_enable", translate("Enable GPS"))
	gps_log = section:taboption("advanced", Flag, "gpslog_enable", translate("Enable GPS Log"))
	gps_log:depends("gps_enable","1")
	gpslog_file = section:taboption("advanced", Value, "gps_path", translate("GPS Log Path"))
	gpslog_file:depends("gpslog_enable","1")
	gpslog_file.default = "/var/log/gps.log"
end

ipv4v6 = section:taboption("advanced", ListValue, "ipv4v6", translate("IP Type"))
ipv4v6:value("IP", "IPV4")
--ipv4v6:value("IPV6", "IPV6")
ipv4v6:value("IPV4V6", "IPV4V6")

metric = section:taboption("physical", Value, "metric", translate("Metric"))
metric.default='50'

mtu = section:taboption("physical", Value, "mtu", translate("Override MTU"))
mtu.default='1500'
mtu.datatype = "max(9200)"


-- add by slk 2024.06.18
dsp = require "luci.dispatcher"
function count() --读取/etc/config/modem中type为mpdn的seciton数目count
require "uci"
local count=1
x = uci.cursor()
x:foreach("modem", "mpdn", function (s) 
		count=count+1
	end)
return count
end
peers = m:section(
  TypedSection,
  "mpdn",
  translate("MPDN")
)
peers.template = "cbi/tsection"
peers.anonymous = true
peers.addremove = true
peers:tab("general", translate("General Settings"))
peers:tab("advanced", translate("Advanced Settings"))
peers:tab("physical", translate("Physical Settings"))
function peers.create(self, section)
	created = TypedSection.create(self, section)
	--根据count的数量在/etc/config/modem中创建新section，type是mpdn，interface的值是网络接口
	--注意这并不会在/etc/config/network中创建新的网络接口，网络接口还是由拨号脚本或者手动创建
	--但网络接口的名称必须与这里interface的值一一对应，否则是无法通过网络的luci页面读取apn的
	self.map:set(created, "interface", "SIM"..count()) 
	m.uci:commit("modem") --创建立刻commit
	luci.http.redirect(dsp.build_url("admin", "network", "modem"))

end
function peers.remove(self, section)
	removed = TypedSection.remove(self, section)
	m.uci:commit("modem") --删除立刻commit
	luci.http.redirect(dsp.build_url("admin", "network", "modem"))
end
apn = peers:taboption("general", Value, "apn", translate("APN"))

username = peers:taboption("general", Value, "username", translate("Username"))

password = peers:taboption("general", Value, "password", translate("Password"))
password.password = true

auth_type = peers:taboption("general", ListValue, "auth_type", translate("Auth Type"))
auth_type:value("0", translate"none")
auth_type:value("1", "pap")
auth_type:value("2", "chap")
auth_type:value("3", "pap/chap")

ipv4v6 = peers:taboption("advanced", ListValue, "ipv4v6", translate("IP Type"))
ipv4v6:value("IP", "IPV4")
ipv4v6:value("IPV4V6", "IPV4V6")

metric = peers:taboption("physical", Value, "metric", translate("Metric"))
metric.placeholder="50"

mtu = peers:taboption("physical", Value, "mtu", translate("Override MTU"))
mtu.default='1500'
mtu.datatype = "max(9200)"
--add end

local apply = luci.http.formvalue("cbi.apply")
if apply then
    io.popen("/etc/init.d/modeminit restart &")
end

return m,m2
