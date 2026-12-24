################################################################################
#
# libretro-ppsspp: PPSSPP's own libretro core (its source has it: LIBRETRO=ON), drawing with GLES, for the RG DDS: in
# RetroArch the PSP has the turned panels, the game panel, the states and the Banana Companion of the other systems.
# The same release (keep the two versions alike) and FFmpeg build as the standalone program (package/ppsspp, which says why they are built this way).
#
################################################################################

LIBRETRO_PPSSPP_VERSION = 1.20.4
LIBRETRO_PPSSPP_SOURCE = ppsspp-$(LIBRETRO_PPSSPP_VERSION).tar.xz
LIBRETRO_PPSSPP_SITE = https://github.com/hrydgard/ppsspp/releases/download/v$(LIBRETRO_PPSSPP_VERSION)
LIBRETRO_PPSSPP_DL_SUBDIR = ppsspp
LIBRETRO_PPSSPP_LICENSE = GPL-2.0+
LIBRETRO_PPSSPP_LICENSE_FILES = LICENSE.TXT
LIBRETRO_PPSSPP_DEPENDENCIES = libgles libegl zlib host-pkgconf
LIBRETRO_PPSSPP_SUPPORTS_IN_SOURCE_BUILD = NO
LIBRETRO_PPSSPP_PRE_CONFIGURE_HOOKS += PPSSPP_BUILD_FFMPEG

LIBRETRO_PPSSPP_CONF_OPTS = \
	-DCMAKE_BUILD_TYPE=Release \
	-DLIBRETRO=ON \
	-DUSING_EGL=OFF \
	-DUSING_GLES2=ON \
	-DVULKAN=OFF \
	-DUSE_VULKAN_DISPLAY_KHR=OFF \
	-DUSE_WAYLAND_WSI=OFF \
	-DUSING_X11_VULKAN=OFF \
	-DUSE_SYSTEM_FFMPEG=OFF \
	-DUSE_SYSTEM_LIBPNG=OFF \
	-DUSE_DISCORD=OFF \
	-DHEADLESS=OFF \
	-DUNITTEST=OFF \
	-DBUILD_SHARED_LIBS=OFF

LIBRETRO_PPSSPP_MAKE_OPTS = ppsspp_libretro

# the core and what it reads from RetroArch's system folder (run-retroarch copies it to the card's bios/PPSSPP): the
# PSP's fonts (flash0), the games' compatibility list, its drawing atlases and its languages
LIBRETRO_PPSSPP_ASSETS = compat.ini compatvr.ini knownfuncs.ini langregion.ini infra-dns.json font_atlas.meta \
	font_atlas.zim ppge_atlas.meta ppge_atlas.zim asciifont_atlas.meta asciifont_atlas.zim flash0 lang shaders vfpu
define LIBRETRO_PPSSPP_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(LIBRETRO_PPSSPP_BUILDDIR)/lib/ppsspp_libretro.so $(TARGET_DIR)/usr/lib/libretro/ppsspp_libretro.so
	rm -rf $(TARGET_DIR)/usr/share/ppsspp-libretro
	mkdir -p $(TARGET_DIR)/usr/share/ppsspp-libretro/assets
	cd $(@D)/assets && cp -a $(LIBRETRO_PPSSPP_ASSETS) $(TARGET_DIR)/usr/share/ppsspp-libretro/assets/
	echo $(LIBRETRO_PPSSPP_VERSION) > $(TARGET_DIR)/usr/share/ppsspp-libretro/banana-version
endef

$(eval $(cmake-package))
