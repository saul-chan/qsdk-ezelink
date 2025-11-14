include $(TOPDIR)/rules.mk

PKG_NAME:=que_update
PKG_VERSION:=1.0
PKG_BUILD_DIR:= $(BUILD_DIR)/$(PKG_NAME)


include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/nls.mk

define Package/que_update
  CATEGORY:=Examples
  TITLE:=que_update sdk
  DEPENDS:=
endef

define Package/que_update/description
	If you can't figure out what this program does, you're probably  
	brain-dead and need immediate medical attention.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Package/que_update/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/QFirehose $(1)/usr/sbin/
endef


$(eval $(call BuildPackage,que_update))
