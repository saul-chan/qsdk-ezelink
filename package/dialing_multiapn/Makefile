include $(TOPDIR)/rules.mk

PKG_NAME:=dialing_multiapn
PKG_VERSION:=3.1-multiapn
PKG_BUILD_DIR:= $(BUILD_DIR)/$(PKG_NAME)


include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/nls.mk

define Package/dialing_multiapn
  CATEGORY:=Examples
  TITLE:=dialing_multiapn sdk
  DEPENDS:=+libpthread 
endef

define Package/dialing_multiapn/description
	version 2.0 supports dial 4/5G within 2 modules, or 1 module via 2 different apns.
endef
define Package/dialing_multiapn/extra_provides
	echo 'libstdc++.so.6'; \
	echo 'libm.so.6'; \
    echo 'libc.so.6';
endef
define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Package/dialing_multiapn/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/dialing $(1)/usr/sbin/
endef


$(eval $(call BuildPackage,dialing_multiapn))
