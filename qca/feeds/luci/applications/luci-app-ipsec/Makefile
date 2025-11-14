#
# Copyright 2019 Xingwang Liao <kuoruan@gmail.com>
# Licensed to the public under the MIT License.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=luci-app-ipsec
PKG_VERSION:=1.0
PKG_RELEASE:=1

PKG_LICENSE:=MIT
PKG_MAINTAINER:=Saul

LUCI_TITLE:=LuCI support for IPSec
LUCI_DEPENDS:=
LUCI_PKGARCH:=all

include $(TOPDIR)/feeds/luci/luci.mk

define Package/$(PKG_NAME)/postinst
#!/bin/sh
if [ -z "$${IPKG_INSTROOT}" ]; then
	( . /etc/uci-defaults/41_luci-ipsec ) && rm -f /etc/uci-defaults/41_luci-ipsec
fi

ln -sf "../init.d/ipsec" \
	"$${IPKG_INSTROOT}/etc/rc.d/S90ipsec" >/dev/null 2>&1

exit 0
endef

# call BuildPackage - OpenWrt buildroot signature