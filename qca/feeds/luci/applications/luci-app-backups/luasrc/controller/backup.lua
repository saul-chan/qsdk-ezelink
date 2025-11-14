module("luci.controller.backup", package.seeall)

function index()
	entry({"admin", "network", "backups"}, cbi("admin_network/backup"), _("Network Backup"), 11) 
end
