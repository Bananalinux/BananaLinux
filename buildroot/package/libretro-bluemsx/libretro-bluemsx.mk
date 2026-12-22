################################################################################
#
# libretro-bluemsx
#
################################################################################

# MSX and MSX2: blueMSX. It wants its Machines and Databases folders in the BIOS folder: run-retroarch copies them there
# from /usr/share/bluemsx. Only the machines on C-BIOS (free, BSD) are installed: the source's others hold the makers'
# own BIOS ROMs, which aren't free.
LIBRETRO_BLUEMSX_VERSION = 75de53a3c851e1e951f09add6b59314cdf06b46b
LIBRETRO_BLUEMSX_SITE = $(call github,libretro,bluemsx-libretro,$(LIBRETRO_BLUEMSX_VERSION))
LIBRETRO_BLUEMSX_LICENSE = GPL-2.0, BSD-2-Clause (C-BIOS)
LIBRETRO_BLUEMSX_LICENSE_FILES = license.txt

define LIBRETRO_BLUEMSX_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) -f Makefile.libretro platform=unix CC="$(TARGET_CC)" CXX="$(TARGET_CXX)" AR="$(TARGET_AR)"
endef

define LIBRETRO_BLUEMSX_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/bluemsx_libretro.so $(TARGET_DIR)/usr/lib/libretro/bluemsx_libretro.so
	for m in "MSX - C-BIOS" "MSX2 - C-BIOS" "MSX2+ - C-BIOS"; do \
		$(INSTALL) -d "$(TARGET_DIR)/usr/share/bluemsx/Machines/$$m" && \
		$(INSTALL) -m 0644 "$(@D)/system/bluemsx/Machines/$$m"/* "$(TARGET_DIR)/usr/share/bluemsx/Machines/$$m/" || exit 1; \
	done
	$(INSTALL) -d $(TARGET_DIR)/usr/share/bluemsx/Databases
	$(INSTALL) -m 0644 $(addprefix $(@D)/system/bluemsx/Databases/,msxromdb.xml msxsysromdb.xml msxcaswavdb.xml) \
		$(TARGET_DIR)/usr/share/bluemsx/Databases/
endef

$(eval $(generic-package))
