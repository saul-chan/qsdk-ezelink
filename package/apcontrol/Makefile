include $(TOPDIR)/rules.mk

# Name and release number of this package
PKG_NAME:=apcontrol
PKG_RELEASE:=EZEAP
PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk
# The variables defined here should be self explanatory.
define Package/apcontrol
	SECTION:=net
	CATEGORY:=EZELINK
	DEPENDS:= +libc +USE_EGLIBC:librt +USE_EGLIBC:libpthread +curl
	MAINTAINER:= eZeLink Telecom, Dubai, UAE <muneer@ezelink.net>
	TITLE:=Accesspoint Controller
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
	$(CP) ./etc $(PKG_BUILD_DIR)/
	$(CP) ./lib $(PKG_BUILD_DIR)/
	$(CP) ./sbin $(PKG_BUILD_DIR)/
endef

define Package/apcontrol/install
	$(INSTALL_DIR) $(1)/bin
	mkdir -p $(1)/etc/usb
	mkdir -p $(1)/bin
	mkdir -p $(1)/lib
	mkdir -p $(1)/sbin
	$(CP) $(PKG_BUILD_DIR)/etc/* $(1)/etc/
	$(CP) -r $(PKG_BUILD_DIR)/lib/* $(1)/lib/
	$(CP) $(PKG_BUILD_DIR)/hook.sh $(1)/bin/
	$(CP) -r $(PKG_BUILD_DIR)/sbin/* $(1)/sbin/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/apcontrol $(1)/bin/
endef
$(eval $(call BuildPackage,apcontrol))
