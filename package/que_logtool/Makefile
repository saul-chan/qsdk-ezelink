include $(TOPDIR)/rules.mk

PKG_NAME:=que_logtool
PKG_VERSION:=1.0
PKG_BUILD_DIR:= $(BUILD_DIR)/$(PKG_NAME)


include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/nls.mk

define Package/que_logtool
  CATEGORY:=Examples
  TITLE:=que_logtool sdk
  DEPENDS:=
endef

define Package/que_logtool/description
	If you can't figure out what this program does, you're probably  
	brain-dead and need immediate medical attention.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Package/que_logtool/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/QLog $(1)/usr/sbin/
endef


$(eval $(call BuildPackage,que_logtool))
