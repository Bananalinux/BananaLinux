################################################################################
#
# mali-kbase
#
################################################################################

# r54p2: the release EasyPSP's, EasyCast's and Peel 3DS's own modules are built from. Their Vulkan library talks to it
# over a versioned interface: move it only together with theirs.
MALI_KBASE_VERSION = 39da994bb6fc8819e5e8c1873907dd21d17e53c1
MALI_KBASE_SITE = $(call github,ROCKNIX,mali_kbase,$(MALI_KBASE_VERSION))
MALI_KBASE_LICENSE = GPL-2.0 WITH Linux-syscall-note
MALI_KBASE_LICENSE_FILES = product/kernel/license.txt
MALI_KBASE_DEPENDENCIES = linux
MALI_KBASE_SUBDIR = product/kernel/drivers/gpu/arm/midgard
MALI_KBASE_FILE = usr/lib/banana/mali/mali_kbase.ko

# Not Buildroot's kernel-module: that installs into /lib/modules, where depmod would list this driver for the same
# device-tree node as Panfrost, and either could then be loaded at boot.
define MALI_KBASE_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) $(LINUX_MAKE_FLAGS) -C $(@D)/$(MALI_KBASE_SUBDIR) \
		KDIR=$(LINUX_DIR) M=$(@D)/$(MALI_KBASE_SUBDIR) \
		CONFIG_MALI_MIDGARD=m CONFIG_MALI_PLATFORM_NAME=devicetree \
		CONFIG_MALI_REAL_HW=y CONFIG_MALI_DEVFREQ=y CONFIG_MALI_GATOR_SUPPORT=y \
		all
endef

define MALI_KBASE_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/$(MALI_KBASE_SUBDIR)/mali_kbase.ko $(TARGET_DIR)/$(MALI_KBASE_FILE)
	$(TARGET_STRIP) --strip-debug $(TARGET_DIR)/$(MALI_KBASE_FILE)
endef

# a build folder whose kernel changed under it keeps the module of the kernel before: no image with that
define MALI_KBASE_CHECK_KERNEL
	grep -aqF "vermagic=$(LINUX_VERSION_PROBED) " $(TARGET_DIR)/$(MALI_KBASE_FILE) || { \
		echo "mali-kbase: not built for this image's kernel: make mali-kbase-dirclean, then build again" >&2; \
		exit 1; \
	}
endef
ifeq ($(BR2_PACKAGE_MALI_KBASE),y)
TARGET_FINALIZE_HOOKS += MALI_KBASE_CHECK_KERNEL
endif

$(eval $(generic-package))
