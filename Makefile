#
# Copyright (C) 2025 Viettel Group
# 

include $(TOPDIR)/rules.mk

PKG_NAME:=status_manager
PKG_VERSION:=1.0
PKG_RELEASE:=$(AUTORELEASE)

PKG_LICENSE:=GPL-3.0
PKG_LICENSE_FILES:=

PKG_MAINTAINER:=Lam The Bui <lambt9@mail.viettel.vn>

PKG_BUILD_DIR:= $(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)
include $(INCLUDE_DIR)/package.mk

define Package/status_manager
  SECTION:=Viettel Properties
  CATEGORY:=Viettel
  TITLE:=Status Manager Daemon
  DEPENDS:=+libubus +libubox +libblobmsg-json +libuci +libnl-tiny +ubusd
endef

define Package/status_manager/description
	Status Manager Daemon for Viettel OpenWrt-based devices
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)
	$(Build/Patch)
endef

# define Build/Compile/build
# 	$(MAKE) -C $(PKG_BUILD_DIR)/src $(MAKE_FLAGS)
# endef

# define Build/Compile
# 	$(call Build/Compile/build)
# endef

define Package/status_manager/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/status_manager $(1)/usr/sbin/
endef

$(eval $(call BuildPackage,status_manager))