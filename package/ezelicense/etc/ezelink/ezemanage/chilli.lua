
local M = {}

local cmdChilli = "/usr/sbin/chilli_query"

function M.getUserCount()
  local cmd = cmdChilli .. " list | grep pass | wc -l"
  local handle = io.popen(cmd)
  local result = handle:read("*a")
  handle:close()
  result = string.gsub(result, "^%s*(.-)%s*$", "%1")
  return tonumber(result)
end


return M