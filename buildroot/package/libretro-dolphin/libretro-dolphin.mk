################################################################################
#
# libretro-dolphin
#
################################################################################

LIBRETRO_DOLPHIN_VERSION = d53ba41be239378f32b449d3afb28ce0bd1baf8b
LIBRETRO_DOLPHIN_SITE = https://github.com/libretro/dolphin.git
LIBRETRO_DOLPHIN_SITE_METHOD = git
LIBRETRO_DOLPHIN_GIT_SUBMODULES = YES
# Dolphin's bzip2 submodule is hosted on GitLab; use Buildroot's target bzip2 instead.
LIBRETRO_DOLPHIN_DL_ENV = GIT_CONFIG_COUNT=1 \
	GIT_CONFIG_KEY_0=submodule.Externals/bzip2/bzip2.update GIT_CONFIG_VALUE_0=none
LIBRETRO_DOLPHIN_LICENSE = GPL-2.0+, Apache-2.0
LIBRETRO_DOLPHIN_LICENSE_FILES = LICENSES/GPL-2.0-or-later.txt Data/Sys/GC/font-licenses.txt
LIBRETRO_DOLPHIN_DEPENDENCIES = host-pkgconf bzip2
LIBRETRO_DOLPHIN_CONF_OPTS = \
	-DLIBRETRO=ON \
	-DCMAKE_BUILD_TYPE=Release \
	-DENABLE_LTO=ON \
	-DENABLE_X11=OFF \
	-DENABLE_EGL=ON \
	-DENABLE_VULKAN=OFF \
	-DENABLE_HWDB=OFF

define LIBRETRO_DOLPHIN_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $$(find $(@D) -name dolphin_libretro.so -type f | head -n 1) \
		$(TARGET_DIR)/usr/lib/libretro/dolphin_libretro.so
	mkdir -p $(TARGET_DIR)/usr/share/dolphin-emu/Data
	cp -a $(@D)/Data/Sys $(TARGET_DIR)/usr/share/dolphin-emu/Data/Sys
endef

$(eval $(cmake-package))
