################################################################################
#
# bananafront
#
################################################################################

# this repository's own bananafront/ (docs and history there). The version is the last commit that changed it, so a
# change is a new build directory and the program names its own source; BananaOS's version without the git history
BANANAFRONT_VERSION := $(or $(shell git -C $(BR2_EXTERNAL_BANANA_PATH)/../bananafront log -1 --format=%H -- . 2>/dev/null),$(shell cat $(BR2_EXTERNAL_BANANA_PATH)/../VERSION))
BANANAFRONT_SITE = $(BR2_EXTERNAL_BANANA_PATH)/../bananafront
BANANAFRONT_SITE_METHOD = local
BANANAFRONT_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = --exclude /build
BANANAFRONT_LICENSE = GPL-3.0+, MIT (libretro.h, rcheevos, bcomp), public domain/MIT (stb)
BANANAFRONT_LICENSE_FILES = LICENSE src/third_party/rcheevos/LICENSE
BANANAFRONT_DEPENDENCIES = libdrm alsa-lib zlib

ifeq ($(BR2_PACKAGE_AZAHAR_RF),y)
BANANAFRONT_INSTALL_STAGING = YES

define BANANAFRONT_BUILD_LEVEL
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) $(@D)/build/target/libbanana-level.so OUT=$(@D)/build/target \
		CC="$(TARGET_CC)" A55_CFLAGS="$(TARGET_CFLAGS) -mcpu=cortex-a55 -O2" A55_LDFLAGS="$(TARGET_LDFLAGS)"
endef

define BANANAFRONT_INSTALL_STAGING_CMDS
	$(INSTALL) -D -m 0755 $(@D)/build/target/libbanana-level.so $(STAGING_DIR)/usr/lib/libbanana-level.so
endef

define BANANAFRONT_INSTALL_LEVEL
	$(INSTALL) -D -m 0755 $(@D)/build/target/libbanana-level.so $(TARGET_DIR)/usr/lib/libbanana-level.so
endef
endif

# a board's own changes (<its patch directory>/bananafront/*.patch): Buildroot patches no local source, so here, on a
# fresh copy each time (rsync keeps a file newer than its own: a patched one would stay and be patched twice)
define BANANAFRONT_FRESH_COPY
	rm -rf $(@D)/* $(@D)/.applied_patches_list
endef
BANANAFRONT_PRE_RSYNC_HOOKS += BANANAFRONT_FRESH_COPY
define BANANAFRONT_BOARD_PATCHES
	$(foreach d,$(wildcard $(addsuffix /bananafront,$(call qstrip,$(BR2_GLOBAL_PATCH_DIR)))),
		$(APPLY_PATCHES) $(@D) $(d) \*.patch
	)
endef
BANANAFRONT_POST_RSYNC_HOOKS += BANANAFRONT_BOARD_PATCHES

define BANANAFRONT_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) device OUT=$(@D)/build/target \
		CC="$(TARGET_CC)" AR="$(TARGET_AR)" \
		A55_CFLAGS="$(TARGET_CFLAGS) -mcpu=cortex-a55 -O2" A55_LDFLAGS="$(TARGET_LDFLAGS)" \
		A55_DRM_CFLAGS="-I$(STAGING_DIR)/usr/include/libdrm" VERSION=$(BANANAFRONT_VERSION)
	$(BANANAFRONT_BUILD_LEVEL)
endef

define BANANAFRONT_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/build/target/bananafront $(TARGET_DIR)/usr/bin/bananafront
	$(BANANAFRONT_INSTALL_LEVEL)
endef

$(eval $(generic-package))
