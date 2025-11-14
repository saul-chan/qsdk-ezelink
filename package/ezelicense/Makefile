include $(TOPDIR)/rules.mk

# Name and release number of this package
 PKG_NAME:=ezelicense
 PKG_RELEASE:=1
 PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk

# The variables defined here should be self explanatory.
define Package/ezelicense
 SECTION:= net
 CATEGORY:= EZELINK
 DEPENDS:=+libc +luaposix +luasec +lua-cjson 
 MAINTAINER:= EZELINK Telecom, Dubai, UAE <muneer@ezelink.net>
 TITLE:= EZEMANAGE -- Execute license service for ezemanage
endef

PKG_BUILD_DEPENDS:=

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Package/ezelicense/install
	$(CP) -fr ./etc $(1)/
	$(CP) -fr ./bin $(1)/
	$(CP) -fr ./www $(1)/
	chmod +x ./etc/init.d/ezemanage
	$(INSTALL_DIR) $(1)/bin
endef

$(eval $(call BuildPackage,ezelicense))

