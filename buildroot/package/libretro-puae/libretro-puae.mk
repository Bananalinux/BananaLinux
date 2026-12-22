################################################################################
#
# libretro-puae
#
################################################################################

# The Amiga: PUAE, libretro's port of UAE. With no Kickstart ROM in bios/ it starts AROS's free replacement, built in
# (many disk games run on it, not all).
LIBRETRO_PUAE_VERSION = cf9ae8b26fdb9a8c81f49cb4cc2345df9e758c53
LIBRETRO_PUAE_SITE = $(call github,libretro,libretro-uae,$(LIBRETRO_PUAE_VERSION))
LIBRETRO_PUAE_LICENSE = GPL-2.0
LIBRETRO_PUAE_LICENSE_FILES = COPYING

define LIBRETRO_PUAE_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) platform=unix CC="$(TARGET_CC)" CXX="$(TARGET_CXX)" AR="$(TARGET_AR)"
endef

define LIBRETRO_PUAE_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/puae_libretro.so $(TARGET_DIR)/usr/lib/libretro/puae_libretro.so
endef

$(eval $(generic-package))
