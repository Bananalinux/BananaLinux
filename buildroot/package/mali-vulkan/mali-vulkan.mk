################################################################################
#
# mali-vulkan: Arm's Vulkan library for the RK3566's Mali-G52, a prebuilt file under Arm's own licence (LES-PRE-20769:
# only for use on a Mali GPU, its licence passed on with it; no source). From Rockchip's libmali as JeffyCN mirrors it,
# the commit ROCKNIX builds its RK3566 images with. Not in the library path: only the Vulkan loader opens it, through
# mali.json, for a program that asks for Vulkan. No GPL program may link to it.
#
################################################################################

MALI_VULKAN_VERSION = 4233031d818e97a19e8a9cdbbd5c15795ededd93
MALI_VULKAN_SITE = https://raw.githubusercontent.com/JeffyCN/mirrors/$(MALI_VULKAN_VERSION)/lib/aarch64-linux-gnu
MALI_VULKAN_SOURCE = libmali-bifrost-g52-g29p1.so
MALI_VULKAN_EXTRA_DOWNLOADS = https://raw.githubusercontent.com/JeffyCN/mirrors/$(MALI_VULKAN_VERSION)/END_USER_LICENCE_AGREEMENT.txt
MALI_VULKAN_LICENSE = Arm Mali userspace driver EULA (LES-PRE-20769), proprietary
MALI_VULKAN_LICENSE_FILES = END_USER_LICENCE_AGREEMENT.txt
MALI_VULKAN_REDISTRIBUTE = NO
# (what it is linked to, the module it talks to: mali-kbase.mk's release, and the loader that opens it)
MALI_VULKAN_DEPENDENCIES = libdrm mali-kbase vulkan-loader
MALI_VULKAN_DIR_TARGET = $(TARGET_DIR)/usr/lib/banana/mali

define MALI_VULKAN_EXTRACT_CMDS
	cp $(MALI_VULKAN_DL_DIR)/$(MALI_VULKAN_SOURCE) $(MALI_VULKAN_DL_DIR)/END_USER_LICENCE_AGREEMENT.txt $(@D)/
endef

# (libmali.so.1: its SONAME. The defconfigs keep Buildroot's strip off this folder: the file stays Arm's own)
define MALI_VULKAN_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/$(MALI_VULKAN_SOURCE) $(MALI_VULKAN_DIR_TARGET)/libmali.so.1
	$(INSTALL) -D -m 0644 $(MALI_VULKAN_PKGDIR)/mali.json $(MALI_VULKAN_DIR_TARGET)/mali.json
	$(INSTALL) -D -m 0644 $(@D)/END_USER_LICENCE_AGREEMENT.txt $(TARGET_DIR)/usr/share/licenses/mali-vulkan/END_USER_LICENCE_AGREEMENT.txt
	$(INSTALL) -D -m 0644 $(VULKAN_LOADER_DIR)/LICENSE.txt $(TARGET_DIR)/usr/share/licenses/vulkan-loader/LICENSE.txt
endef

$(eval $(generic-package))
