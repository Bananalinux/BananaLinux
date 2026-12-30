################################################################################
#
# easycast: artmanul7's Dreamcast emulator for the RG DS Plus (Flycast, by flyinghead and the Flycast and Reicast
# contributors, with its own Vulkan presentation on the panels), from its release's source archive. SDL 2 is the
# image's (external.mk builds its Vulkan part), and its updater isn't installed.
#
################################################################################

EASYCAST_VERSION = 0.3.3
EASYCAST_SOURCE = easycast-$(EASYCAST_VERSION)-gpl-sources.tar.gz
EASYCAST_SITE = https://github.com/artmanul7/easycast/releases/download/v$(EASYCAST_VERSION)
EASYCAST_LICENSE = GPL-2.0+
EASYCAST_LICENSE_FILES = source/LICENSE
# (the archive has no top folder)
EASYCAST_STRIP_COMPONENTS = 0
EASYCAST_SUBDIR = source
EASYCAST_SUPPORTS_IN_SOURCE_BUILD = NO
EASYCAST_DEPENDENCIES = host-pkgconf sdl2 libgles libegl libdrm libcurl zlib mali-vulkan
EASYCAST_DEST = $(TARGET_DIR)/usr/share/easycast

EASYCAST_CONF_OPTS = \
	-DCMAKE_PROJECT_INCLUDE=$(EASYCAST_PKGDIR)/libdrm.cmake \
	-DCMAKE_C_FLAGS_RELEASE="-O3 -DNDEBUG" \
	-DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG" \
	-DBUILD_SHARED_LIBS=OFF \
	-DLIBRETRO=OFF \
	-DUSE_OPENGL=ON \
	-DUSE_GLES=ON \
	-DUSE_VULKAN=ON \
	-DUSE_HOST_SDL=ON \
	-DUSE_HOST_LIBZIP=OFF \
	-DUSE_OPENMP=OFF \
	-DUSE_ALSA=OFF \
	-DUSE_PULSEAUDIO=OFF \
	-DUSE_OSS=OFF \
	-DUSE_LIBAO=OFF \
	-DUSE_LUA=OFF \
	-DUSE_BREAKPAD=OFF \
	-DLIBUSB_ENABLE_UDEV=OFF

EASYCAST_MAKE_OPTS = flycast

EASYCAST_RUNTIME = run.py compat.py diagnostics.py logcapture.py ui.py

define EASYCAST_INSTALL_TARGET_CMDS
	rm -rf $(EASYCAST_DEST)
	$(INSTALL) -D -m 0755 $(EASYCAST_BUILDDIR)/flycast $(EASYCAST_DEST)/flycast
	$(INSTALL) -m 0644 $(addprefix $(@D)/bananaos/runtime/,$(EASYCAST_RUNTIME)) $(EASYCAST_DEST)/
	mkdir -p $(EASYCAST_DEST)/defaults
	$(INSTALL) -m 0644 $(@D)/bananaos/runtime/defaults/* $(EASYCAST_DEST)/defaults/
	echo $(EASYCAST_VERSION) > $(EASYCAST_DEST)/VERSION
	$(INSTALL) -D -m 0644 $(@D)/source/LICENSE $(TARGET_DIR)/usr/share/licenses/easycast/LICENSE
endef

$(eval $(cmake-package))
