################################################################################
#
# banana-ui
#
################################################################################

BANANA_UI_VERSION = local
BANANA_UI_SITE = $(BR2_EXTERNAL_BANANA_PATH)/../ui
BANANA_UI_SITE_METHOD = local
BANANA_UI_LICENSE = MIT
BANANA_UI_LICENSE_FILES = ../LICENSE
BANANA_UI_DEPENDENCIES = freetype libdrm alsa-lib zlib host-pkgconf libcurl openssl libssh2 libsmb2
# not the objects a `make` in ui/ left there: a cross build's folder there has the same name as this one's, whatever
# flags and libraries it was made with, and make would take its objects as built. Nor what the tests and the fuzzers
# wrote, which can be gigabytes
BANANA_UI_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = --exclude=/obj --exclude=/rc-obj --exclude=/tests/out --exclude=/fuzz/out
BANANA_UI_PRE_RSYNC_HOOKS += BANANA_SOURCES_ANEW

define BANANA_UI_BUILD_CMDS
	# remove any host-built binaries copied by rsync without forcing a full -B recompile of target objects
	# (objects live under obj/<compiler>/, so host and target objects never collide)
	rm -f $(@D)/banana-ui $(@D)/banana-scrape $(@D)/banana-sync $(@D)/banana-bshare $(@D)/banana-fetch \
		$(@D)/banana-leaseshim.so $(@D)/libasound_module_pcm_banana_eq.so
	# (CC too: banana-ui links rcheevos' rhash, C built with CC - the host's cc otherwise)
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) CXX="$(TARGET_CXX)" CC="$(TARGET_CC)" CFLAGS="$(TARGET_CFLAGS)" PKG_CONFIG="$(PKG_CONFIG_HOST_BINARY)" \
		CXXFLAGS="$(TARGET_CXXFLAGS) -O2" LDFLAGS="$(TARGET_LDFLAGS)" banana-ui banana-scrape banana-sync banana-bshare banana-fetch
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) CC="$(TARGET_CC)" PKG_CONFIG="$(PKG_CONFIG_HOST_BINARY)" CFLAGS="$(TARGET_CFLAGS)" \
		LDFLAGS="$(TARGET_LDFLAGS)" banana-leaseshim.so libasound_module_pcm_banana_eq.so
	# Activity (store/apps/activity, #213): built here from its source, not the prebuilt binary beside it. Compiled and
	# linked in two steps: ccache keeps nothing of a command that does both
	$(TARGET_CXX) $(TARGET_CXXFLAGS) -O2 -std=c++17 -c -o $(@D)/banana-activity.o \
		$(BR2_EXTERNAL_BANANA_PATH)/../store/apps/activity/banana-activity.cpp
	$(TARGET_CXX) $(TARGET_CXXFLAGS) $(TARGET_LDFLAGS) -o $(@D)/banana-activity $(@D)/banana-activity.o
	# Randomizer (store/apps/randomizer): the same, one C++ file with its font atlas and stb_image
	$(TARGET_CXX) $(TARGET_CXXFLAGS) -O2 -std=c++17 -c -o $(@D)/banana-randomizer.o \
		$(BR2_EXTERNAL_BANANA_PATH)/../store/apps/randomizer/banana-randomizer.cpp
	$(TARGET_CXX) $(TARGET_CXXFLAGS) $(TARGET_LDFLAGS) -o $(@D)/banana-randomizer $(@D)/banana-randomizer.o
endef

define BANANA_UI_INSTALL_TARGET_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) DESTDIR=$(TARGET_DIR) install
	$(INSTALL) -D -m 0755 $(@D)/banana-activity $(TARGET_DIR)/usr/bin/banana-activity
	mkdir -p $(TARGET_DIR)/usr/share/banana/apps/activity
	touch $(TARGET_DIR)/usr/share/banana/apps/activity/Activity.app
	$(INSTALL) -D -m 0755 $(@D)/banana-randomizer $(TARGET_DIR)/usr/bin/banana-randomizer
	mkdir -p $(TARGET_DIR)/usr/share/banana/apps/randomizer
	touch $(TARGET_DIR)/usr/share/banana/apps/randomizer/Randomizer.app
endef

$(eval $(generic-package))
