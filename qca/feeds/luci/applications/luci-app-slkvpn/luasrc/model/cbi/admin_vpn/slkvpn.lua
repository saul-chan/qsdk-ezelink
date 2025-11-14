local names="SERIALLINK"
if string.find(luci.sys.exec("uci get luci.main.mediaurlbase"),"shenglu") then
	names="Shenglu"
end
m = Map("slkvpn", translate(""..names.." VPN"))
m:append(Template("slkvpn/status_header"))

local s = m:section( NamedSection, "sample", "slkvpn" )
s:tab("general", translate("General Settings"))
s:tab("advanced", translate("Advanced Settings"))
enabled = s:taboption("general",Flag, "enabled", translate("Enable"))
enabled.default="0"
mode = s:taboption("general",ListValue, "mode", translate("Service Mode"), translate("Select VPN mode."))
mode:value("server",translate("Server"))
mode:value("bridge",translate("Bridge"))
mode.default="bridge"
mode:depends("enabled","1")

----------server mode-------------
------------general---------------
server_hubname=s:taboption("general",Value, "server_hubname", translate("Hub Name"), translate("Specify the name of the virtual hub to create."))
server_hubname:depends("mode","server")

server_hubpwd=s:taboption("general",Value, "server_hubpwd", translate("Hub Password"), translate("Specify an administrator password for the virtual hub to be created."))
server_hubpwd:depends("mode","server")
server_hubpwd.password=true

server_username=s:taboption("general",Value, "server_username", translate("User Name"), translate("Specify the user name of the user to be newly created."))
server_username:depends("mode","server")

server_userpwd=s:taboption("general",Value, "server_userpwd", translate("User Password"), translate("Specify the password to be set for the user."))
server_userpwd.password=true
-- server_userpwd.rmempty=false
server_userpwd:depends("mode","server")

------------advanced---------------
server_server_pwd=s:taboption("advanced",Value, "server_server_pwd", translate("Admin Password"), translate("Set VPN Server administrator password."))
server_server_pwd:depends("mode","server")
server_server_pwd.default="admin"
server_server_pwd.password=true

server_snatenable=s:taboption("advanced",Flag, "server_snatenable", translate("SecureNat Enable"), translate("Enable the Virtual NAT Function (SecureNat Function)."))
server_snatenable:depends("mode","server")
server_snatenable.default="1"

server_snat_host=s:taboption("advanced",Value, "server_snat_host", translate("SecureNat Host"), translate("Specify the IP address to assign for the virtual interface of virtual host of SecureNAT Function."))
server_snat_host.datatype = "ip4addr"
server_snat_host.default = "192.168.30.1"
server_snat_host:depends("server_snatenable","1")

server_snat_netmask=s:taboption("advanced",Value,"server_snat_netmask",translate("SecureNat Netmask"), translate("Specify the subnet mask to assign for the virtual interface of virtual host of SecureNAT Function."))
server_snat_netmask.datatype = "ip4addr"
-- server_snat_netmask.rmempty=false
server_snat_netmask:value("255.255.255.0")
server_snat_netmask:value("255.255.0.0")
server_snat_netmask:value("255.0.0.0")
server_snat_netmask.default="255.255.255.0"
server_snat_netmask:depends("server_snatenable","1")

server_dhcpenable=s:taboption("advanced",Flag, "server_dhcpenable", translate("DHCP Enable"), translate("Enable the Virtual DHCP Server of SecureNAT Function."))
server_dhcpenable:depends("server_snatenable","1")
server_dhcpenable.default="1"

server_dhcp_startpoint=s:taboption("advanced",Value, "server_dhcp_startpoint", translate("Start Point"), translate("Specify the start point of the address band to be distributed to the client. (Example: 192.168.30.10)"))
server_dhcp_startpoint.datatype = "ip4addr"
server_dhcp_startpoint.default = "192.168.30.10"
server_dhcp_startpoint:depends("server_dhcpenable","1")

server_dhcp_endpoint=s:taboption("advanced",Value, "server_dhcp_endpoint", translate("End Point"), translate("Specify the end point of the address band to be distributed to the client. (Example: 192.168.30.200)"))
server_dhcp_endpoint.datatype = "ip4addr"
server_dhcp_endpoint.default = "192.168.30.200"
server_dhcp_endpoint:depends("server_dhcpenable","1")

server_dhcp_netmask=s:taboption("advanced",Value,"server_dhcp_netmask",translate("DHCP Netmask"), translate("Specify the subnet mask to be specified for the client. (Example: 255.255.255.0)"))
server_dhcp_netmask.datatype = "ip4addr"
-- server_dhcp_netmask.rmempty=false
server_dhcp_netmask:value("255.255.255.0")
server_dhcp_netmask:value("255.255.0.0")
server_dhcp_netmask:value("255.0.0.0")
server_dhcp_netmask.default="255.255.255.0"
server_dhcp_netmask:depends("server_dhcpenable","1")

server_dhcp_ltime = s:taboption("advanced", Value, "server_dhcp_ltime", translate("Lease Time"), translate("Specify the expiration date in second units for leasing an IP address to a client.(s)"))
server_dhcp_ltime.default = "7200"
server_dhcp_ltime:depends("server_dhcpenable","1")

server_dhcp_gw = s:taboption("advanced", Value, "server_dhcp_gw", translate("Gateway"), translate("Specify the IP address of the default gateway to be notified to the client."))
server_dhcp_gw.default = "192.168.30.1"
server_dhcp_gw.datatype = "ip4addr"
server_dhcp_gw:depends("server_dhcpenable","1")

server_dhcp_dns = s:taboption("advanced", Value, "server_dhcp_dns", translate("DNS"), translate("Specify the IP address of the Primary DNS Server to be notified to the client."))
server_dhcp_dns.datatype = "ip4addr"
server_dhcp_dns.default="192.168.30.1"
server_dhcp_dns:depends("server_dhcpenable","1")

----------------------------------

----------bridge mode-------------
------------general---------------
cascade_name=s:taboption("general",Value, "cascade_name", translate("Cascade Name"), translate("Specify the name of Cascade Connection."))
cascade_name:depends("mode","bridge")

cascade_host_name=s:taboption("general",Value, "cascade_host_name", translate("Host Name"), translate("Specify the host name of destination VPN."))
cascade_host_name:depends("mode","bridge")

cascade_port=s:taboption("general",Value, "cascade_port", translate("Port"), translate("Specify the port number of destination VPN."))
cascade_port:depends("mode","bridge")

cascade_hubname=s:taboption("general",Value, "cascade_hubname", translate("Hub Name"), translate("Specify the virtual hub on destination VPN Server."))
cascade_hubname:depends("mode","bridge")

cascade_username=s:taboption("general",Value, "cascade_username", translate("User Name"), translate("Specify the user name for user authentication connecting to destination VPN Server."))
cascade_username:depends("mode","bridge")

cascade_userpwd=s:taboption("general",Value, "cascade_userpwd", translate("User Password"), translate("Specify the password to use for password authentication."))
cascade_userpwd.password=true
-- cascade_userpwd.rmempty=false
cascade_userpwd:depends("mode","bridge")

------------advanced---------------
cascade_serverpwd=s:taboption("advanced",Value, "cascade_serverpwd", translate("Admin Password"), translate("Set VPN Bridge administrator password."))
cascade_serverpwd:depends("mode","bridge")
cascade_serverpwd.default="admin"
cascade_serverpwd.password=true
----------------------------------

-- logenabled=s:taboption("advanced",Flag, "log_enable", translate("Log"), translate("Enable configuration log."))
-- logenabled:depends("enabled","1")

localbridge=s:taboption("advanced",Value, "localbridge", translate("LocalBridge"), translate("Enable to create a local bridge connection."))
localbridge:depends("enabled","1")
localbridge.template = "cbi/network_ifacelist"
localbridge.default="br-lan"

istap=s:taboption("advanced",Flag, "tap", translate("Tap"), translate("Specify using a tap device rather than a network adapter for the bridge destination."))
istap:depends("enabled","1")
istap.default="0"

serviceonly=s:taboption("advanced",Flag, "serviceonly", translate("Enable Service Only"), translate("Enable VPN Service only."))
serviceonly.default="0"
serviceonly:depends("enabled","1")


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

function m.on_commit(map)
	local commits=luci.sys.exec("uci commit network")
	if commits then
		--fork_exec("/etc/init.d/slkvpn stop &,sleep 4")
		fork_exec("/etc/init.d/slkvpn start &")
	end
end
return m