include $(TOPDIR)/rules.mk

# Name and release number of this package
PKG_NAME:=ezemon
PKG_RELEASE:=1.2
PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk
# The variables defined here should be self explanatory.
define Package/ezemon
    SECTION:=net
    CATEGORY:=EZELINK
    DEPENDS:= +uci +libstdcpp +libjson-c +libmbedtls
    MAINTAINER:= eZeLink Telecom, Dubai, UAE
    TITLE:=utility to send monitoring info to central server
endef

PKG_BUILD_DEPENDS:=

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef
define Package/ezemon/install
	$(INSTALL_DIR)  $(1)/etc/config
	$(INSTALL_DIR)  $(1)/etc/hotplug.d/iface
	$(INSTALL_DIR)  $(1)/etc/init.d
	$(INSTALL_DIR) $(1)/bin
	$(INSTALL_DIR) $(1)/lib
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/ezemon $(1)/bin/
	$(INSTALL_DATA) ./init.d/ezemon $(1)/etc/init.d
	$(INSTALL_DATA) ./init.d/gpsonextra $(1)/etc/init.d
	$(INSTALL_DATA) ./hook_in.sh $(1)/bin
	chmod +x $(1)/bin/hook_in.sh
	chmod +x $(1)/etc/init.d/ezemon
	chmod +x $(1)/etc/init.d/gpsonextra
endef
$(eval $(call BuildPackage,ezemon))
