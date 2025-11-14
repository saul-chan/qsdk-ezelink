include $(TOPDIR)/rules.mk

PKG_NAME:=diaggrabpro
PKG_VERSION:=1.0
PKG_BUILD_DIR:= $(BUILD_DIR)/$(PKG_NAME)


include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/nls.mk

define Package/diaggrabpro
  CATEGORY:=Examples
  TITLE:=diaggrabpro sdk
  DEPENDS:=+libpthread 
endef

define Package/diaggrabpro/description
	If you can't figure out what this program does, you're probably  
	brain-dead and need immediate medical attention.
endef
define Package/diaggrabpro/extra_provides
	echo 'libstdc++.so.6'; \
	echo 'libm.so.6'; \
    echo 'libc.so.6';
endef
define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Package/diaggrabpro/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/diaggrabpro $(1)/usr/sbin/
endef


$(eval $(call BuildPackage,diaggrabpro))
