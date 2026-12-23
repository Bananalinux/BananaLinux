################################################################################
#
# turnip-a22
#
################################################################################

# https://github.com/marlupatrocinio/turnip-a22, release v26.3.1-a22.6: Mesa 26.3.1 with patches for the Adreno
# with chip id 43030b00. The releases are Android libraries (bionic, KGSL) that Linux cannot load, so the driver is
# built here from the same Mesa and the patches that are not about Android:
#   0001 = 0001-freedreno-add-A22-device-id, 0002 = 0004-tu-a7xx-RB-static-regs-on-BR-only,
#   0003 = 0014-tu-lrz-fs-depth-skip-in-fresh-pass
# 0004 is BananaOS's own, the same as mesa3d-freedreno's 0002: both panels need a plane of their own.
TURNIP_A22_VERSION = 26.3.1
TURNIP_A22_SOURCE = mesa-$(TURNIP_A22_VERSION).tar.xz
TURNIP_A22_SITE = https://archive.mesa3d.org
TURNIP_A22_LICENSE = MIT
TURNIP_A22_LICENSE_FILES = docs/license.rst licenses/MIT
TURNIP_A22_DEPENDENCIES = host-bison host-flex host-python-mako host-python-packaging host-python-pyyaml libdrm zlib

TURNIP_A22_CONF_OPTS = \
	-Dgallium-drivers= \
	-Dvulkan-drivers=freedreno \
	-Dfreedreno-kmds=msm \
	-Dplatforms= \
	-Dllvm=disabled \
	-Dglx=disabled \
	-Dglvnd=disabled \
	-Degl=disabled \
	-Dgbm=disabled \
	-Dopengl=false \
	-Dgles1=disabled \
	-Dgles2=disabled \
	-Dvideo-codecs= \
	-Dxmlconfig=disabled \
	-Dexpat=disabled \
	-Dzstd=disabled \
	-Dvalgrind=disabled \
	-Dlibunwind=disabled \
	-Dbuild-tests=false \
	-Dtools=

# Beside the system's driver, not over it: no ICD file, so no Vulkan loader picks it up by itself
define TURNIP_A22_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/buildroot-build/src/freedreno/vulkan/libvulkan_freedreno.so \
		$(TARGET_DIR)/usr/lib/turnip-a22/libvulkan_freedreno.so
endef

$(eval $(meson-package))
