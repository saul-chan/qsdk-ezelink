#!/usr/bin/lua

local _chr = "/[^/]*$"
local _cwd = arg[0]:sub(1, arg[0]:find(_chr))

local opt_deamon = true

for i, v in pairs(arg) do
  if i > 0 then
    if v == "-i" then opt_deamon = false end
  end
end

package.path = package.path .. ';/etc/ezelink/ezemanage/?.lua'

local cjson = require "cjson"
local uci   = require "uci"
local posix = require "posix"
local vpn   = require "vpn"
local api   = require "api_client"
local lic   = require "license"

local xuci = uci.cursor()

local SLEEP_SEC = 60
local SECS_IN_DAY = 86400
local BASEURL = "https://ezeaccess.ezelink.net"
local FILE_PID = "/tmp/run/ezemanage.pid"
local UUID = nil

local ezemanage = 1
local counter = 0
local licenseLastUpdate = nil
local gotUpdated = false
local lastError = nil
local licenseVerifyStatus = -1
-- local FILE_VPN_PASSWD = "/etc/openvpn/passwd"

--
-- get uci by path
--
local function getUci(path)
  local handle = io.popen("uci get " .. path)
  local value = handle:read("*a")
  value = string.gsub(value, "^%s*(.-)%s*$", "%1")
  return value;
end

--
-- query and initialize the last license update time if
-- available
--
local function queryLicenseLastUpdate()
  local lu = getUci("ezemanage.licence.lastUpdated")
  if lu == '0' then
    licenseLastUpdate = "2000-01-01 00:00:00"
  else
    licenseLastUpdate = lu
  end
end

--
-- get mac address of the system
--
local function getMac()
  local handle = io.popen("ifconfig eth0 | grep Ethernet | awk '{print $5}'")
  local mac = handle:read("*a")
  mac = string.gsub(mac, "^%s*(.-)%s*$", "%1")
  return mac
end

--
-- check the installation status
--
local function getInstallStatus()
  local curCur = uci.cursor()
  local installStatus = curCur:get('ezemanage', 'install', 'complete')
  installStatus = tonumber(installStatus)
  return installStatus;
end

--
-- get server group id
--
local function getServerGroup()
  local serverGroup = getUci('ezemanage.licence.deployKey')
  return serverGroup;
end

--
-- get the license number which is set
--
local function getLicenseNum()
  local curCur = uci.cursor()
  local licenseNum = curCur:get('ezemanage', 'licence', 'licenseNumber')
  if not licenseNum then licenseNum = "" end
  return licenseNum;
end

--
-- get the UUID of the system
--
local function getUUID()
  if UUID then return UUID end
  handle = io.popen('/bin/getuuid')
  local _uuid = handle:read("*a")
  handle:close()
  _uuid = string.gsub(_uuid, "^%s*(.-)%s*$", "%1")
  UUID = _uuid
  return _uuid
end

--
-- configure ezemanage
--
local function configureEzemanage()
  local licenseNum = getLicenseNum()
  local _uuid = getUUID()
  local mac = getMac()
  local pid = getServerGroup()
  local params = {mac = mac, uuid = _uuid, licenseNum = licenseNum, pid = pid}
  -- local json = cjson.encode (params)
  -- print (json)
  local url = "https://ezeaccess.ezelink.net/push_install?mac=" .. mac .. "&sn=&pid=" .. pid .. "&uuid=" .. _uuid .. ""
  print ("Calling ezemanage push install for initializing the license pin")
  local result = api.api_call("GET", url, "")
  -- print (cjson.encode(result))
  print ("Pin installation was complete")
  os.execute("uci set ezemanage.install.complete='1'")
  os.execute("uci set ezemanage.licence.doUpdate='0'")
  os.execute("uci commit ezemanage")
end

--[[
local function updateVPN(username, password)
  local file = io.open(FILE_VPN_PASSWD, "w+")
  io.output(file)
  io.write(username .. "\n")
  io.write(password .. "\n")
  io.close(file)
end
]]

--
-- complete the installation process requirement by the 
-- ezemanage server
--
local function doInstall()
  local uuid = getUUID()
  local licenseNum = getLicenseNum()
  local mac = getMac()
  local depKey = getServerGroup()
  -- print (json)
  --[[ curl -i -H 'Content-Type: applicatio
      n/json'  'https://ezeaccess.ezelink.net/install/license/smart-gateway?depKey=970fc3ba-
      f142-4936-8957-73d34d4be33e&mac=44:D1:FA:1D:FE:06&license=5f9c-4811-af7c-88' ]]
      
  print ("Calling installation server..")
  local url = "https://ezeaccess.ezelink.net/install/license/smart-gateway?depKey=" .. depKey .. "&mac=" .. mac .. "&license=" .. licenseNum .. ""
  local result = api.api_call(
    "GET", url, ""
  )
  if result.result then
    if result.result == 1 then
      os.execute("uci set ezemanage.install.complete='1'")
      os.execute("uci commit ezemanage")
      print ("Installation of pin successfully completed")
    end
  end
end

local function setLastUpdatedDate()
  local dNow = os.date("%Y-%m-%d-%H-%M-%S")
  local cur = uci.cursor()
  cur:set("ezemanage", "licence", "lastUpdated", dNow)
  cur:commit("ezemanage")
end

local function setHostname(hostname)
  local x = uci.cursor()
  x:set("system", "info", "hostname", hostname)
  x:commit("system")
end

--
-- Validate the currently installed license against ezemange server
--
local function downloadLicense()
  local gotUpdates = false
  
  print ("Verifying the license")
  local uuid = getUUID()
  local url = BASEURL .. "/getLicense/" .. uuid
  local result = api.api_call(
    "GET", url, ""
  )
  
  local uciCur = uci.cursor()
  local licenseNum = uciCur:get("ezemanage", "licence", "licenseNumber")
  --print ("license number verification in order, result.pin => licenseNum")
  --print (result.pin)
  --print (licenseNum)
  --print ("-====-")
  if result.pin ~= licenseNum then
    gotUpdated = false
    local msg = "license number are not matching, license were not updated."
    print (msg)
    lastError = msg
    return
  end
  
  if result.client_id then
    os.execute("uci set ezemanage.client.clientId='" .. result.client_id .. "'")
  end
  if result.clients_name then
    os.execute("uci set ezemanage.client.clientName='" .. result.clients_name .. "'")
  end
  if result.client_accnum then
    os.execute("uci set ezemanage.client.accountNumber='" .. result.client_accnum .. "'")
  end
  if result.license_users then
    if tonumber(result.license_users) == 0 then
      os.execute("uci set ezemanage.licence.unlimitedUsers='1'")
    else
      os.execute("uci set ezemanage.licence.unlimitedUsers='0'")
    end
    os.execute("uci set ezemanage.licence.users='" .. result.license_users .. "'")
  end
  
  --if tonumber(result.license_period) == 0 then
  --  os.execute("uci set ezemanage.licence.unlimited='1'")
  if result.license_period then
    local days = tonumber(result.license_period)
    local started = result.started_at
    local expiry = started
    if started then
      os.execute("uci set ezemanage.licence.started='" .. result.started_at .. "'")
      dPattern = "(%d+)-(%d+)-(%d+) (%d+):(%d+):(%d+)"
      year, month, day, hour, min, sec = started:match(dPattern)
      local timestamp = os.time({year=year, month=month, day=day, hour=hour, min=min, sec=sec})
      if days > 0 then
        os.execute("uci set ezemanage.licence.unlimited='0'")
        timestamp = timestamp + (days * SECS_IN_DAY)
      else
        os.execute("uci set ezemanage.licence.unlimited='1'")
        timestamp = timestamp - SECS_IN_DAY
      end
      expiry = os.date("%Y-%m-%d %H:%M:%S", timestamp);
      os.execute("uci set ezemanage.licence.expiry='" .. expiry .. "'")
    end
  else
    print ("license was not found")
    return
  end
  
  if result.vpn then
    vpn.updateVPN(result.vpn, result.vpn)
  end
  
  if result.hostname then
    setHostname(result.hostname)
  end
  
  setLastUpdatedDate()
  
  os.execute("uci set ezemanage.licence.registered='1'")
  os.execute("uci commit ezemanage")
end

--
-- check if there are any updates for the license 
--
local function checkUpdate(doUpdate)
  local gotUpdates = false
  queryLicenseLastUpdate()
  
  if doUpdate == 1 then
    gotUpdates = true
    downloadLicense()
    return
  end
  
  print ("Check for license updates..")
  local _uuid = getUUID()
  local url = BASEURL .. "/license/updates/" .. _uuid .. "?lu=" .. licenseLastUpdate .. ""
  local result = api.api_call(
    "GET", url, ""
  )
  
  if result then
    if result.found == true then
      gotUpdated = true
      print ("Updates found. updating the license")
      downloadLicense()
    end
  end
end

--
-- license verifier
-- update the key to ezemanage if any license update found
-- or else verify current license with ezemanage
--
local function verifyLicense()
  local installStatus = getInstallStatus();
  local reDownloadLicense = 0
  if installStatus == 0 then
    print ("install status is 0")
    doInstall()
    configureEzemanage()
    installStatus = getInstallStatus();
    reDownloadLicense = 1
  end
  
  if installStatus == 1 then
    print ("install status: " .. installStatus)
    local curCur = uci.cursor()
    local updatePending = curCur:get('ezemanage', 'licence', 'doUpdate')
    print ("update pending : " .. updatePending)
    updatePending = tonumber(updatePending)
    if updatePending == 1 then
      configureEzemanage()
    end
    checkUpdate(reDownloadLicense)
  end
  
end

--local timestamp1 = os.time({year=2018, month=01, day=23, hour=3, min=34, sec=49})
--print ("now time is " .. os.date("%c", timestamp1))
--os.exit();




---
--- MAIN 
---

-- create daemon 
if opt_deamon then
  local pid = posix.fork();
  if pid == 0 then
    print(posix.getpid() .. ": process forked")
  else
    os.exit()
  end

  print ("Daemon created successfully..")
  pid = posix.getpid()
  local pidfile = io.open(FILE_PID, "w+")
  pidfile:write(pid)
  pidfile:close()
end

-- setup last updated value as a real date string
queryLicenseLastUpdate()
xuci:set("ezemanage", "install", "reboot", 0)
xuci:commit("ezemanage")


--
-- Do updateCheck
--
local function updateCheck()
  local licenseNumber = getLicenseNum()
  if not licenseNumber then return end
  if string.len(licenseNumber) < 10 then return end
  verifyLicense()
  -- the following was used to stop apcontrol.
  -- licenseVerifyStatus = lic.validateLicense(licenseVerifyStatus)
  if gotUpdated == true then
    local xCur1 = uci.cursor()
    xCur1:set("ezemanage", "install", "reboot", 1)
    xCur1:commit("ezemanage")
    print ("License got updated, going for reboot..")
    os.execute("reboot -f -d 3 &")
  end
end

-- start the loop
updateCheck()
while ezemanage == 1 
do
  lastError = nil
  posix.sleep(SLEEP_SEC)
  local xCur1 = uci.cursor()
  local rebootFlg = tonumber(xCur1:get("ezemanage", "install", "reboot"))
  if rebootFlg == 1 then os.execute("reboot -f -d 3") end
  
  local countDown = tonumber(xCur1:get("ezemanage", "licence", "intervalCountDown"))
  --print (countDown)
  if countDown < 1 then
    local interval = tonumber(xCur1:get("ezemanage", "licence", "updateInterval"))
    xCur1:set("ezemanage", "licence", "intervalCountDown", interval)
    xCur1:commit("ezemanage")
    updateCheck()
  else
    local newCountdown = countDown - 1
    xCur1:set("ezemanage", "licence", "intervalCountDown", newCountdown)
    xCur1:commit("ezemanage")
  end
  if not lastError then lastError = "" end
  xCur1:set("ezemanage", "licence", "lastError", lastError)
  xCur1:commit("ezemanage")
  --counter = counter + 1
  --if counter > 60 then break; end
  
end