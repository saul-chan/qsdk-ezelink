include $(TOPDIR)/rules.mk

PKG_NAME:=slktool
PKG_VERSION:=1.0
PKG_BUILD_DIR:= $(BUILD_DIR)/$(PKG_NAME)


include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/nls.mk

define Package/slktool
  CATEGORY:=Examples
  TITLE:=slktool sdk
  DEPENDS:=+libstdcpp
endef

define Package/slktool/description
	If you can't figure out what this program does, you're probably  
	brain-dead and need immediate medical attention.
endef

# define Build/Prepare
	# mkdir -p $(PKG_BUILD_DIR)
	# $(CP) ./src/* $(PKG_BUILD_DIR)/
# endef

define Build/Compile
endef

define Package/slktool/install
	$(INSTALL_DIR) $(1)/usr/sbin/
	$(CP) ./src/slktool $(1)/usr/sbin/
	$(INSTALL_BIN) ./src/write_bin.sh $(1)/usr/sbin/write_bin

endef


$(eval $(call BuildPackage,slktool))
