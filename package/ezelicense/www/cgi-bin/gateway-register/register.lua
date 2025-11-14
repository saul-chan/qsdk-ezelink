#!/usr/bin/lua

print ("Content-type: Text/html\n")

package.path = package.path .. ';/etc/ezelink/ezemanage/?.lua'

local _chr = "/[^/]*$"
local _cwd = arg[0]:sub(1, arg[0]:find(_chr))

local uci = require("uci")
local url = (loadfile (_cwd .. "url.lua"))()
local lic = require "license"

local uciCur = uci.cursor()
local license = lic.getLicense()

local function processQs(qs)
  params = url.parseQuery(qs)
  return params
end

local function getLicenseNum()
  local licenseNum = uciCur:get("ezemanage", "licence", "licenseNumber")
  if not licenseNum then licenseNum = "" end
  licenseNum = string.gsub(licenseNum, "^%s*(.-)%s*$", "%1")
  return licenseNum;
end

-- opkg install luasocket_3.0-rc1-20130909-3_mipsel_24kc.ipk
-- opkg install luasec_0.6-1_mipsel_24kc.ipk
-- opkg install lua-cjson_2.1.0-2_mipse
-- opkg install luaposix_v33.2.1-5_mipsel_24kc.ipk


local isRegistered = ""
local licenseNum = getLicenseNum()

local params = processQs(io.read("*all"))
if params.reboot then
  if params.reboot == 1 and license.reboot == 1 then os.execute("reboot -f") end
end
if params.license then
  if string.len(params.license) > 0 then
    os.execute("uci set ezemanage.licence.licenseNumber=" .. params.license)
    os.execute("uci set ezemanage.licence.doUpdate='1'")
    os.execute("uci set ezemanage.install.complete='0'")
    os.execute("uci set ezemanage.licence.lastUpdated='2000-01-01-12-00-00'")
    os.execute("uci set ezemanage.licence.intervalCountDown='0'")
    os.execute("uci commit ezemanage")
    licenseNum = params.license
  end
end

-- READ THE EZEMANAGE CONFIG TO CHECK IF THE DEVICE IS ALREADY REGISTERED
--local handle = io.popen('uci get ezemanage.licence.registered')
local isRegisteredFlg = tonumber(uciCur.get("ezemanage", "licence", "registered"))
local routerModel = uciCur:get("ezelink", "updater", "router") -- handle:read("*a")


if isRegisteredFlg == 0 then
  isRegistered = "<span style='color:red'>NOT REGISTERED</span>"
elseif isRegisteredFlg == 1 then
  isRegistered = "<span style='color:green'>REGISTERED</span>"
end

if licenseNum == "" then
  licenseNum = "-"
end


local xCur = uci.cursor()
local updatePending = tonumber(xCur:get("ezemanage", "licence", "doUpdate"))
local countdown = tonumber(xCur:get("ezemanage", "licence", "intervalCountDown"))
local lastError = xCur:get("ezemanage", "licence", "lastError")

metaRefresh = ""

if updatePending == 1 and countdown < 2 then
  metaRefresh = [[
  <meta http-equiv="refresh" content="5; URL=/cgi-bin/gateway-register/register" />
  ]]
end



pagetop = [[<html><head><title>Register Device</title>
<meta http-equiv="X-UA-Compatible" content="IE=edge">
<meta content="width=device-width, initial-scale=1.0" name="viewport"/>
<meta http-equiv="Content-type" content="text/html; charset=utf-8">
<meta http-equiv="Cache-Control" content="no-cache" />
]] .. metaRefresh .. [[
<style>
body {font-size: 14px; margin:0;}
input {padding: 2px 5px; font-size: 12px;}
.header {padding: 10px;background-color: #9ec1ff;color: #333;}
form {margin-top: 20px; padding: 10px;}
.footer {padding: 10px; padding-top: 30px;}
</style>
</head>
<body>
<div class="header">
<h1>EZELINK Telecom</h1>
<h2>EZE-SME101 Business Pro Gateway</h2></div>]]

if not lastError then lastError = "" end

formActivationImage = ""
tmplFormActivationImage = [[
<tr><td>Activating...</td><td align="center" style="text-align: center"><img src="/statics/loading.gif" width="64" height="32" /></td></tr>
]]

if updatePending == 1 and countdown < 2 then
  formActivationImage = tmplFormActivationImage
end

formRegisterTop = [[
<form method="post" action="">
<table cellpadding="5" cellspacing="5"> ]] .. formActivationImage .. [[
<tr><td>Device Model</td><td>]] .. routerModel .. [[</td></tr>
<tr><td>License Number</td><td>]] .. licenseNum .. [[</td></tr>
<tr><td>Status</td><td>]] .. isRegistered .. [[</td></tr>
<tr><td>Last Updated</td><td>]] .. license.lastUpdated .. [[</td></tr>
<tr><td>Last Error</td><td><span style="color:red;">]] .. lastError .. [[</span></td></tr>
]]

formRegisterPart = [[
<tr><td>License Number</td>
<td><input type="text" value="" name="license" placeholder="License number" autofocus /></td></tr>
<tr><td>&nbsp;</td>
<td><input type=submit value="REGISTER" style="padding: 5px 10px; font-size: 14px; font-weight: bold;"></td></tr>
]]

formRebootButton = [[
<tr><td>Reboot</td>
<td><label><input type="checkbox" value="1" name="reboot" /> Confirm reboot</label> <input type="submit" value="Reboot" /></td></tr>
]]

formRegisterBottom = [[
</table>

</form>
]]

if license.reboot ~= 1 then
  formRebootButton = ""
end

-- setting up the page middle part
pagemiddle = formRegisterTop
if isRegisteredFlg == 0 then
  pagemiddle = pagemiddle .. formRegisterPart
end
pagemiddle = pagemiddle .. formRebootButton .. formRegisterBottom

local thisYear = os.date("%Y")
pagebase = [[<div class="footer">
Powered by: 
<a href=http://www.ezelink.com target="_blank">EZELINK</a> &copy; ]] .. thisYear .. [[
</div></body></html>
]]


print (pagetop)
print (pagemiddle)
if params.license and string.len(params.license) > 0 then
  print("<span style='color:red;'>The license number <strong><em>" .. params.license .. "</em></strong> has been submitted.</span>")
end

-- PAGE FOOTER
print (pagebase)
