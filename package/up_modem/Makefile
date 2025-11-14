include $(TOPDIR)/rules.mk

PKG_NAME:=up_modem
PKG_VERSION:=1.0
PKG_BUILD_DIR:= $(BUILD_DIR)/$(PKG_NAME)


include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/nls.mk

define Package/up_modem
  CATEGORY:=Examples
  TITLE:=up_modem sdk
  DEPENDS:=+libcurl
endef

define Package/up_modem/description
	If you can't figure out what this program does, you're probably  
	brain-dead and need immediate medical attention.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Package/up_modem/install
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/up_modeminit $(1)/etc/init.d/up_modeminit
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/up_modem $(1)/usr/sbin/
endef

$(eval $(call BuildPackage,up_modem))
