module("luci.controller.hostname", package.seeall)

function index()
	page=entry({"admin", "system", "name"}, cbi("admin_system/name"), _("Host Name"), 1)
end
