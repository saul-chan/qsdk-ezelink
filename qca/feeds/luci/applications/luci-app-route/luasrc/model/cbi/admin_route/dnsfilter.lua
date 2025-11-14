

local wa = require "luci.tools.webadmin"
m = Map("dnsfilter", translate("DNS Filter"),translate("Simple DNS-based content filtering."))
main = m:section(
  TypedSection,
  "main",
  translate("Mode Configuration")
  
)

main.addremove = false
main.anonymous = true

o = main:option(ListValue, "mode", translate("Mode"), translate("White List:Allows devices to access only domains in the list.<br />")..
translate("Black List:Devices are not allowed to access the domain name in the list."))
o:value("", translate("Disable"))
o:value("white", translate("White List"))
o:value("black", translate("Black List"))

server = m:section(
  TypedSection,
  "server",
  translate("Domain List")
  
)
server.template = "cbi/tblsection"
server.anonymous = true
server.addremove = true
server.sortable  = true

enable = server:option(
  Flag,
  "enable",
  translate("Enable")
)
enable.default="1"

domain = server:option(
  Value,
  "domain",
  translate("Domain name")
)
domain.placeholder="example.com"
domain.datatype = "host"

remarks = server:option(
	Value,
	"remarks",
	translate("Remarks")
)

function fork_exec(command)
	local pid = nixio.fork()
	if pid > 0 then
		return
	elseif pid == 0 then
		-- change to root dir
		nixio.chdir("/")

		-- patch stdin, out, err to /dev/null
		local null = nixio.open("/dev/null", "w+")
		if null then
			nixio.dup(null, nixio.stderr)
			nixio.dup(null, nixio.stdout)
			nixio.dup(null, nixio.stdin)
			if null:fileno() > 2 then
				null:close()
			end
		end

		-- replace with target command
		nixio.exec("/bin/sh", "-c", command)
	end
end

local apply=luci.http.formvalue("cbi.apply")
if apply then
	fork_exec("/etc/init.d/dnsfilter restart &")
end

return m
