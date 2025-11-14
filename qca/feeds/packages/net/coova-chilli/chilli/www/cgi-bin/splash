#!/usr/bin/lua

print ("Content-type: Text/html\n")

package.path = package.path .. ';/etc/ezelink/ezemanage/?.lua'

local chilli = require ("chilli")
local lic = require ("license")


local qs = os.getenv("QUERY_STRING")
local license = lic.getLicense()

local htmlInvalidLicense = [[
<!DOCTYPE html><html lang="en"><head><title>EZELINK</title>
<meta http-equiv="Cache-Control" content="no-cache" />
<meta http-equiv="refresh" content="0; URL=/cgi-bin/inactive" />
</head>
<body style="background-color: white">
</body>
</html>
]]

if not license.registered then
  print (htmlInvalidLicense)
  os.exit()
end

-- current stats
local currentUsers = chilli.getUserCount()
local userExceeded = false
local licenseExpired = false
local hasValidLicense = true
if not license.unlimitedUsers and license.users > 0 and currentUsers >= license.users then
  userExceeded = true
end


local isLicValid = lic.isValid()
if isLicValid == 0 then
  licenseExpired = true
end
if userExceeded or licenseExpired then hasValidLicense = false end
--


function fileGetContents(file)
    local f = assert(io.open(file, "rb"))
    local content = f:read("*all")
    f:close()
    return content
end


local script = [[
<script type="text/javascript" language="Javascript">
//<!--
function getURLParam(n) {
  var s = "";
  var href = window.location.href;
  var idx = href.indexOf("?");
  if (idx > -1) {
    var qs = href.substr(idx + 1);
    idx = qs.indexOf(n + "=");
    if (idx > -1) {
      s = qs.substr(idx + n.length + 1);
      if (s.charAt(4) == '%' || s.charAt(5) == '%') {
        s = s.replace(/%3a/g, ":");
        s = s.replace(/%2f/g, "/");
        s = s.replace(/%3f/g, "?");
        s = s.replace(/%3d/g, "=");
        s = s.replace(/%26/g, "&");
        s = s.replace(/%25/g, "%");
        s = s.replace(/\+/g, " ");
      }
      return s;
    }
  }
}

var loginUrl;
function redirect() {
	var url = window.location.href;
	var arr = url.split("/");
	var urlBase = arr[0] + "//" + arr[2];
	loginUrl = loginUrl;
	window.location = loginUrl + "&socialauth=" + encodeURIComponent(urlBase + "/social-auth.php");
	return false;
}
window.onload = function() {
  loginUrl = getURLParam("loginurl");
  redirect()
}
//-->
</script>
]]

local htmlExpired = fileGetContents("/etc/ezelink/ezemanage/html/expired.html")
local htmlUserExceed = fileGetContents("/etc/ezelink/ezemanage/html/user-exceed.html")


local header1 = [[
<!DOCTYPE html>
<html lang="en"><head><title>EZELINK</title>
<meta http-equiv="X-UA-Compatible" content="IE=edge">
<meta content="width=device-width, initial-scale=1.0" name="viewport"/>
<meta http-equiv="Content-type" content="text/html; charset=utf-8">
]]

local header2 = [[
</head>
<body style="margin: 0pt auto; height:100%;">
]]

local footer = [[
  </body>
  </html>
]]

print (header1)
if hasValidLicense then
  print (script)
end
print (header2)
if not hasValidLicense then
  if licenseExpired then
    print (htmlExpired)
  elseif userExceeded then
    print (htmlUserExceed)
  end
end
print (footer)
