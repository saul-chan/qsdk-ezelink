
local _chr = "/[^/]*$"
local _cwd = arg[0]:sub(1, arg[0]:find(_chr))

-- loadfile assert((_cwd .. "api_client.lua"))

local cjson = require ("cjson")
local uci   = require ("uci")
local api   = require "api_client"

local FILE_VPN_PASSWD = "/etc/openvpn/passwd"

local M = {}

M.version = "0.0.1"
M.vpnBaseUrl = "https://ezeaccess.ezelink.net"
M.vpnGroup = "SMART-GATEWAY"

local function getUUID()
  handle = io.popen('/bin/getuuid')
  local uuid = handle:read("*a")
  uuid = string.gsub(uuid, "^%s*(.-)%s*$", "%1")
  return uuid
end

local function updateVPNServer(username, password)
  print ("Updating vpn server..")
  
  local uuid = getUUID()
  local url = M.vpnBaseUrl .. "/vpn/remote?uuid=" .. uuid .. "&g=" .. M.vpnGroup .. "&h=" .. username
  local result = api.api_call(
    "POST", url, ""
  )
end

function M.updateVPN(username, password)
  local file = io.open(FILE_VPN_PASSWD, "w+")
  io.output(file)
  io.write(username .. "\n")
  io.write(password .. "\n")
  io.close(file)
  updateVPNServer(username, password)
end

return M