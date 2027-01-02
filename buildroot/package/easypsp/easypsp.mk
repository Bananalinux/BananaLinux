################################################################################
#
# easypsp: artmanul7's PSP emulator for the two handhelds (PPSSPP 1.20.4, by Henrik Rydgård and the PPSSPP
# contributors, with its own Vulkan presentation on the panels), from its release's source archive. Settings as its
# build-arm64.sh, but for three things: the GL library is Mesa's as for every program here (its release linked Arm's
# proprietary one, which the GPL does not allow), SDL 3 and FreeType are the image's, and its updater isn't installed.
#
################################################################################

EASYPSP_VERSION = 0.0.5
EASYPSP_SOURCE = easypsp-$(EASYPSP_VERSION)-gpl-sources.tar.gz
EASYPSP_SITE = https://github.com/artmanul7/easypsp/releases/download/v$(EASYPSP_VERSION)
EASYPSP_LICENSE = GPL-2.0+
EASYPSP_LICENSE_FILES = source/LICENSE.TXT
# (the archive has no top folder; SDL's sources in it are the sdl3 packages', the other archive the version before's)
EASYPSP_STRIP_COMPONENTS = 0
EASYPSP_EXCLUDES = easypsp-0.0.2-gpl-sources.tar.gz
EASYPSP_SUBDIR = source
EASYPSP_SUPPORTS_IN_SOURCE_BUILD = NO
EASYPSP_DEPENDENCIES = host-pkgconf sdl3 sdl3_ttf libgles libegl libdrm libcurl mali-vulkan
EASYPSP_DEST = $(TARGET_DIR)/usr/share/easypsp

EASYPSP_CONF_OPTS = \
	-DCMAKE_PROJECT_INCLUDE=$(EASYPSP_PKGDIR)/libdrm.cmake \
	-DCMAKE_C_FLAGS_RELEASE="-O3 -DNDEBUG" \
	-DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG" \
	-DBUILD_SHARED_LIBS=OFF \
	-DARM64=ON \
	-DVULKAN=ON \
	-DUSING_EGL=OFF \
	-DUSING_GLES2=ON \
	-DPPSSPP_NO_X11=ON \
	-DUSING_X11_VULKAN=OFF \
	-DUSE_WAYLAND_WSI=OFF \
	-DUSE_VULKAN_DISPLAY_KHR=OFF \
	-DHEADLESS=OFF \
	-DUNITTEST=OFF \
	-DATLAS_TOOL=OFF \
	-DUSE_CCACHE=OFF \
	-DUSE_FFMPEG=ON \
	-DUSE_SYSTEM_FFMPEG=OFF \
	-DUSE_DISCORD=OFF \
	-DUSE_MINIUPNPC=OFF \
	-DUSE_SYSTEM_LIBPNG=OFF \
	-DUSE_SYSTEM_ZSTD=OFF \
	-DUSE_SYSTEM_LIBZIP=OFF \
	-DUSE_SYSTEM_SNAPPY=OFF \
	-DUSE_SYSTEM_FREETYPE=OFF \
	-DUSE_SYSTEM_LIBCHDR=OFF \
	-DCMAKE_FIND_PACKAGE_PREFER_CONFIG=ON \
	-DCMAKE_DISABLE_FIND_PACKAGE_Fontconfig=ON \
	-DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON \
	-DCMAKE_DISABLE_FIND_PACKAGE_Wayland=ON \
	-DCMAKE_DISABLE_FIND_PACKAGE_ZLIB=ON

EASYPSP_MAKE_OPTS = PPSSPPSDL

# the PPSSPP version 0.0.5's own build shows and sends as its user agent (RetroAchievements); the archive has no git
# to read it from, and it would be "unknown". Read it from the release's program when moving to a new version
define EASYPSP_SET_VERSION
	$(SED) 's/^set(GIT_VERSION "unknown")/set(GIT_VERSION "v2.0-2-g52d7685")/' $(@D)/source/git-version.cmake
	grep -q '"v2.0-2-g52d7685"' $(@D)/source/git-version.cmake
endef
EASYPSP_POST_PATCH_HOOKS += EASYPSP_SET_VERSION

# PPSSPP finds libcurl at run time and, without its headers here, silently builds with no HTTPS (RetroAchievements,
# the store): no such program
define EASYPSP_CHECK_HTTPS
	! grep -q HTTPS_NOT_AVAILABLE $(EASYPSP_BUILDDIR)/CMakeFiles/PPSSPPSDL.dir/flags.make
endef
EASYPSP_POST_CONFIGURE_HOOKS += EASYPSP_CHECK_HTTPS

EASYPSP_RUNTIME = run.py compat.py ui.py factory-controls.ini factory-controls-rg-ds.ini

# the program beside its assets and its launcher, as in its release (which leaves the same assets out)
define EASYPSP_INSTALL_TARGET_CMDS
	rm -rf $(EASYPSP_DEST)
	$(INSTALL) -D -m 0755 $(EASYPSP_BUILDDIR)/PPSSPPSDL $(EASYPSP_DEST)/PPSSPPSDL
	cp -a $(@D)/source/assets $(EASYPSP_DEST)/assets
	cd $(EASYPSP_DEST)/assets && rm -rf cheats.json compatvr.ini knownfuncs.ini mime redump.csv ui_images/svg_sources.txt
	$(INSTALL) -m 0644 $(addprefix $(@D)/bananaos/runtime/,$(EASYPSP_RUNTIME)) $(EASYPSP_DEST)/
	echo $(EASYPSP_VERSION) > $(EASYPSP_DEST)/VERSION
	$(INSTALL) -D -m 0644 $(@D)/source/LICENSE.TXT $(TARGET_DIR)/usr/share/licenses/easypsp/LICENSE.TXT
endef

$(eval $(cmake-package))
