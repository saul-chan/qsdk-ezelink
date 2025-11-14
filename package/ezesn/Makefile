#
# Copyright (C) 2006-2012 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=ezesn
PKG_RELEASE:=1

include $(INCLUDE_DIR)/package.mk

define Package/ezesn
  CATEGORY:=Examples
  TITLE:=set sn
endef

define Package/ezesn/description
 SET SN.
endef

# ifeq ($(CONFIG_TARGET_ipq_ipq40xx),)
  # MAKE_CFLAGS += IPQ40XX
# endif

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Package/ezesn/install
	$(INSTALL_DIR) $(1)/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/ezesn $(1)/sbin/
endef

$(eval $(call BuildPackage,ezesn))
