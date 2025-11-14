
local uci   = require ("uci")
local xuci = uci.cursor()

local M = {}

local function initializeLicense()
  local license = {}
  
  license.unlimited = false
  license.unlimitedUsers = false
  license.licenseNumber = ""
  license.users = 0
  license.started = ""
  license.registered = false
  license.expiry = ""
  license.lastUpdated = ""
  license.clientName = ""
  license.accountNumber = ""
  license.reboot = 0
  
  return license
end

--
-- Fetch the license from config
--
function M.getLicense()
  local license = initializeLicense()
  
  local elu = tonumber(xuci:get("ezemanage", "licence", "unlimited"))
  if elu == 1 then license.unlimited = true end
  
  local eluu = tonumber(xuci:get("ezemanage", "licence", "unlimitedUsers"))
  if eluu == 1 then license.unlimitedUsers = true end
  
  local eln = xuci:get("ezemanage", "licence", "licenseNumber")
  if eln then license.licenseNumber = eln end
  
  local lu = tonumber(xuci:get("ezemanage", "licence", "users"))
  if lu > 0 then license.users = lu end
  
  local lsd = xuci:get("ezemanage", "licence", "started")
  if lsd then license.started = lsd end
  
  local lr = tonumber(xuci:get("ezemanage", "licence", "registered"))
  if lr == 1 then license.registered = true end
  
  local lxd = xuci:get("ezemanage", "licence", "expiry")
  if lxd then license.expiry = lxd end
  
  local llu = xuci:get("ezemanage", "licence", "lastUpdated")
  if string.len(llu) > 15 then
    year, month, day, hour, min, sec = llu:match("(%d+)-(%d+)-(%d+)-(%d+)-(%d+)-(%d+)")
    if year and month and day and hour and min and sec then
      license.lastUpdated = year .. "-" .. month .. "-" .. day .. " " .. hour .. ":" .. min .. ":" .. sec
    end
  end
  
  local lcn = xuci:get("ezemanage", "client", "clientName")
  if lcn then license.clientName = lcn end
  
  local lcan = xuci:get("ezemanage", "client", "accountNumber")
  if lcan then license.accountNumber = lcan end
  
  local eir = tonumber(xuci:get("ezemanage", "install", "reboot"))
  if eir == 1 then license.reboot = 1 end
  
  return license
end

--
-- Check if the license expiry is still valid
--
function M.isValid()
  local isUnlimited = xuci:get("ezemanage", "licence", "unlimited")
  if tonumber(isUnlimited) == 1 then return 1 end
  
  local expiryStr = xuci:get("ezemanage", "licence", "expiry")
  if expiryStr == "0" then
    return 0
  end
    
  local dPattern = "(%d+)-(%d+)-(%d+) (%d+):(%d+):(%d+)"
  year, month, day, hour, min, sec = expiryStr:match(dPattern)
  local timestampExp = os.time({year=year, month=month, day=day, hour=hour, min=min, sec=sec})
  local timestampNow = os.time()
  if timestampNow <= timestampExp then
    return 1
  end
  
  return 0
end

--
-- Validate license
-- 
function M.validateLicense(previouseState)
  local isValid = M.isValid()
  if isValid ~= previouseState then
    if isValid == 1 then
      os.execute("chmod +x /etc/init.d/apcontrol")
      os.execute("killall -9 apcontrol")
      os.execute("/bin/apcontrol")
    else
      os.execute("killall -9 apcontrol")
      os.execute("chmod -x /etc/init.d/apcontrol")
    end
  end
  
  return isValid
end

return M