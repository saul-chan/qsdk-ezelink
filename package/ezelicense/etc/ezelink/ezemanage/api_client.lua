-- -*- coding: utf-8 -*-
--
-- HTTP API Client.
--
-- Copyright 2014 Alexander Tsirel
-- http://noma4i.com
--
-- This code is released under a Apache License Version 2.0:
-- https://www.apache.org/licenses/LICENSE-2.0.txt


http  = require ("socket.http")
https = require ("ssl.https")
cjson = require ("cjson")
--json = (loadfile "/www/cgi-bin/gateway-register/api-client/JSON.lua")()
--loadfile ("/www/cgi-bin/gateway-register/api-client/Utils.lua")()

local M = {}

function M.api_call(...)
  local args = {...}
  local reqbody = args[3] or ""

  local respbody = {}

  https.request {
  	method = args[1],
  	url = args[2],
  	source = ltn12.source.string(reqbody),
  	headers = {
  		["Content-Type"] = "Content-Type: application/json",
  		["Content-Length"] = #reqbody
  	},
  	sink = ltn12.sink.table(respbody)
  }

  if not respbody then 
    return {}
  elseif cjson.encode(respbody) ~= "{}" then
    print ("RESP: " .. cjson.encode(respbody))
    return cjson.decode(table.concat(respbody))
  else
    return {}
  end
end


return M