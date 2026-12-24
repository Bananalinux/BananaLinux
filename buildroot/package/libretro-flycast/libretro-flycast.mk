################################################################################
#
# libretro-flycast: the Dreamcast emulator Flycast's own libretro core (its source has it: LIBRETRO=ON), drawing with
# GLES 3. GitHub's archive has no submodules: the four this build uses (tinygettext has one of its own) are fetched beside it, the others are for the
# standalone program, Vulkan and other platforms.
#
################################################################################

LIBRETRO_FLYCAST_VERSION = 5aa091fde632fb332c8d8c34e280d62dc951954c
LIBRETRO_FLYCAST_SITE = $(call github,flyinghead,flycast,$(LIBRETRO_FLYCAST_VERSION))
LIBRETRO_FLYCAST_LICENSE = GPL-2.0, BSL-1.0 (asio), BSD-3-Clause (libchdr), Zlib (tinygettext)
LIBRETRO_FLYCAST_LICENSE_FILES = LICENSE core/deps/asio/asio/LICENSE_1_0.txt core/deps/libchdr/LICENSE.txt \
	core/deps/tinygettext/LICENSE.md
LIBRETRO_FLYCAST_DEPENDENCIES = libgles zlib host-pkgconf
LIBRETRO_FLYCAST_SUPPORTS_IN_SOURCE_BUILD = NO

# the submodules' commits at that version
LIBRETRO_FLYCAST_ASIO_VERSION = d3402006e84efb6114ff93e4f2b8508412ed80d5
LIBRETRO_FLYCAST_LIBCHDR_VERSION = 5f82799f2c8cad1e9cd26d39a0f8d36369a5534b
LIBRETRO_FLYCAST_TINYGETTEXT_VERSION = 41572a67f96013691685a38f0032f3c97aa34f79
LIBRETRO_FLYCAST_TINYCMMC_VERSION = 9a51e13802d930feb7261ba8876940659b258cb7
LIBRETRO_FLYCAST_EXTRA_DOWNLOADS = \
	https://github.com/flyinghead/asio/archive/$(LIBRETRO_FLYCAST_ASIO_VERSION).tar.gz \
	https://github.com/flyinghead/libchdr/archive/$(LIBRETRO_FLYCAST_LIBCHDR_VERSION).tar.gz \
	https://github.com/flyinghead/tinygettext/archive/$(LIBRETRO_FLYCAST_TINYGETTEXT_VERSION).tar.gz \
	https://github.com/Grumbel/tinycmmc/archive/$(LIBRETRO_FLYCAST_TINYCMMC_VERSION).tar.gz

# libretro-flycast-submodule <commit> <its folder>: one of the archives above where the submodule would be
LIBRETRO_FLYCAST_SUBMODULE = mkdir -p $(@D)/$(2) && $(call suitable-extractor,$(1).tar.gz) $(LIBRETRO_FLYCAST_DL_DIR)/$(1).tar.gz | \
	$(TAR) --strip-components=1 -C $(@D)/$(2) $(TAR_OPTIONS) -

define LIBRETRO_FLYCAST_SUBMODULES_EXTRACT
	$(call LIBRETRO_FLYCAST_SUBMODULE,$(LIBRETRO_FLYCAST_ASIO_VERSION),core/deps/asio)
	$(call LIBRETRO_FLYCAST_SUBMODULE,$(LIBRETRO_FLYCAST_LIBCHDR_VERSION),core/deps/libchdr)
	$(call LIBRETRO_FLYCAST_SUBMODULE,$(LIBRETRO_FLYCAST_TINYGETTEXT_VERSION),core/deps/tinygettext)
	$(call LIBRETRO_FLYCAST_SUBMODULE,$(LIBRETRO_FLYCAST_TINYCMMC_VERSION),core/deps/tinygettext/external/tinycmmc)
endef
LIBRETRO_FLYCAST_POST_EXTRACT_HOOKS += LIBRETRO_FLYCAST_SUBMODULES_EXTRACT

LIBRETRO_FLYCAST_CONF_OPTS = \
	-DCMAKE_BUILD_TYPE=Release \
	-DLIBRETRO=ON \
	-DBUILD_SHARED_LIBS=OFF \
	-DUSE_GLES=ON \
	-DUSE_VULKAN=OFF \
	-DUSE_HOST_LIBZIP=OFF \
	-DUSE_OPENMP=OFF \
	-DWITH_SYSTEM_ZSTD=OFF

define LIBRETRO_FLYCAST_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(LIBRETRO_FLYCAST_BUILDDIR)/flycast_libretro.so $(TARGET_DIR)/usr/lib/libretro/flycast_libretro.so
endef

$(eval $(cmake-package))
