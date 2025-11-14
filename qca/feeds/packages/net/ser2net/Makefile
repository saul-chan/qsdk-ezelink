#
# Copyright (C) 2006-2016 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=ser2net
PKG_RELEASE:=5


##############################################################################
PKG_VERSION:=3.5.4-slk
PKG_HASH:=9e0c9e4d4da2f6a881eede2508db78a07ab07de6cca0b94e14d0a88c7e819b5c

# PKG_VERSION:=3.2-udp3
# PKG_HASH:=5b8377cbbdfe93f8d5e1d7af0809ef2e708e80e5492a78307a246d6d524c7113
##############################################################################


PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=@SF/ser2net

PKG_LICENSE:=GPL-2.0-or-later
PKG_LICENSE_FILES:=COPYING
PKG_MAINTAINER:=Michael Heimpold <mhei@heimpold.de>

PKG_FIXUP:=autoreconf
PKG_INSTALL:=1

include $(INCLUDE_DIR)/package.mk

define Package/ser2net
  SECTION:=net
  CATEGORY:=Network
  TITLE:=Serial to Network Proxy
  URL:=https://sourceforge.net/projects/ser2net/
endef

define Package/ser2net/description
  This project provides a proxy that allows telnet/tcp connections to be made to
  serial ports on a machine.
endef

define Package/ser2net/conffiles
/etc/config/ser2net
/etc/ser2net.conf
endef

define Package/ser2net/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_INSTALL_DIR)/usr/sbin/ser2net $(1)/usr/sbin/

	# $(INSTALL_DIR) $(1)/etc
	# $(INSTALL_CONF) ./files/ser2net.conf $(1)/etc/

	# $(INSTALL_DIR) $(1)/etc/config
	# $(INSTALL_CONF) ./files/ser2net.config $(1)/etc/config/ser2net

	# $(INSTALL_DIR) $(1)/etc/init.d
	# $(INSTALL_BIN) ./files/ser2net.init $(1)/etc/init.d/ser2net
endef

$(eval $(call BuildPackage,ser2net))
