################################################################################
#
# libretro-scummvm: ScummVM's libretro core (libretro's fork, backends/platform/libretro), drawing in software. Its
# makefile clones two repositories while it builds (dependencies.mk names their commits): they are fetched as archives
# with the source here, and its clone script does nothing.
#
################################################################################

LIBRETRO_SCUMMVM_VERSION = 9ca99835452ed8a1c2ef22d6e30a4795e5417877
LIBRETRO_SCUMMVM_SITE = $(call github,libretro,scummvm,$(LIBRETRO_SCUMMVM_VERSION))
LIBRETRO_SCUMMVM_LICENSE = GPL-3.0+
LIBRETRO_SCUMMVM_LICENSE_FILES = COPYING
LIBRETRO_SCUMMVM_DEPENDENCIES = host-zip
LIBRETRO_SCUMMVM_DIR_LR = $(@D)/backends/platform/libretro

LIBRETRO_SCUMMVM_DEPS_VERSION = e639e0c26fdbbacd7a9ab70a831c4def406a4e3e
LIBRETRO_SCUMMVM_COMMON_VERSION = 879c8d507b0b52e77e27d759239c2b5df1e26dfd
LIBRETRO_SCUMMVM_EXTRA_DOWNLOADS = \
	https://github.com/libretro/libretro-deps/archive/$(LIBRETRO_SCUMMVM_DEPS_VERSION).tar.gz \
	https://github.com/libretro/libretro-common/archive/$(LIBRETRO_SCUMMVM_COMMON_VERSION).tar.gz

# (a build with other commits than the makefile's stops here)
define LIBRETRO_SCUMMVM_DEPS_EXTRACT
	grep -q '^DEPS_COMMIT_libretro-deps *:= $(LIBRETRO_SCUMMVM_DEPS_VERSION)$$' $(LIBRETRO_SCUMMVM_DIR_LR)/dependencies.mk
	grep -q '^DEPS_COMMIT_libretro-common *:= $(LIBRETRO_SCUMMVM_COMMON_VERSION)$$' $(LIBRETRO_SCUMMVM_DIR_LR)/dependencies.mk
	mkdir -p $(LIBRETRO_SCUMMVM_DIR_LR)/deps/libretro-deps $(LIBRETRO_SCUMMVM_DIR_LR)/deps/libretro-common
	$(call suitable-extractor,x.tar.gz) $(LIBRETRO_SCUMMVM_DL_DIR)/$(LIBRETRO_SCUMMVM_DEPS_VERSION).tar.gz | \
		$(TAR) --strip-components=1 -C $(LIBRETRO_SCUMMVM_DIR_LR)/deps/libretro-deps $(TAR_OPTIONS) -
	$(call suitable-extractor,x.tar.gz) $(LIBRETRO_SCUMMVM_DL_DIR)/$(LIBRETRO_SCUMMVM_COMMON_VERSION).tar.gz | \
		$(TAR) --strip-components=1 -C $(LIBRETRO_SCUMMVM_DIR_LR)/deps/libretro-common $(TAR_OPTIONS) -
	printf '#!/bin/sh\necho 0\n' > $(LIBRETRO_SCUMMVM_DIR_LR)/scripts/configure_submodules.sh
endef
LIBRETRO_SCUMMVM_POST_EXTRACT_HOOKS += LIBRETRO_SCUMMVM_DEPS_EXTRACT

# FORCE_OPENGLNONE: ScummVM's own drawing into a plain picture; NO_WIP: only the engines ScummVM calls ready
LIBRETRO_SCUMMVM_MAKE_OPTS = platform=unix TARGET_64BIT=1 FORCE_OPENGLNONE=1 NO_WIP=1 \
	CC="$(TARGET_CC)" CXX="$(TARGET_CXX)" AR="$(TARGET_AR) cru" RANLIB="$(TARGET_RANLIB)"

define LIBRETRO_SCUMMVM_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(LIBRETRO_SCUMMVM_DIR_LR) $(LIBRETRO_SCUMMVM_MAKE_OPTS) core
	rm -f $(LIBRETRO_SCUMMVM_DIR_LR)/scummvm.zip
	$(TARGET_MAKE_ENV) $(MAKE) -C $(LIBRETRO_SCUMMVM_DIR_LR) $(LIBRETRO_SCUMMVM_MAKE_OPTS) datafiles
	$(TARGET_MAKE_ENV) zip -q -d $(LIBRETRO_SCUMMVM_DIR_LR)/scummvm.zip scummvm/extra/fonts-cjk.dat scummvm/extra/fonts-imgui.dat
endef

# scummvm.zip: ScummVM's themes and its engines' data, of the same version as the core (run-retroarch unpacks it into
# the card's bios/scummvm), without the Chinese, Japanese and Korean fonts and the debugger's (41 MB of a 256 MB root
# slot): games that draw such text with ScummVM's own fonts need fonts-cjk.dat put into bios/scummvm/extra
define LIBRETRO_SCUMMVM_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(LIBRETRO_SCUMMVM_DIR_LR)/scummvm_libretro.so $(TARGET_DIR)/usr/lib/libretro/scummvm_libretro.so
	$(INSTALL) -D -m 0644 $(LIBRETRO_SCUMMVM_DIR_LR)/scummvm.zip $(TARGET_DIR)/usr/share/scummvm-libretro/scummvm.zip
	echo $(LIBRETRO_SCUMMVM_VERSION) > $(TARGET_DIR)/usr/share/scummvm-libretro/banana-version
endef

$(eval $(generic-package))
