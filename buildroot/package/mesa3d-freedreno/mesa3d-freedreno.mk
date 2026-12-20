################################################################################
#
# mesa3d-freedreno
#
################################################################################

# Mesa 26.2.4 with the freedreno (Adreno 735) Gallium driver and Turnip Vulkan driver: the GPU for the RG DDS
# (SM7675, A735). ROCKNIX's SM7675 patch adds the masked 0xffff43030b00 chip id the board reports. No LLVM and no
# window system: EGL on DRM, OpenGL ES, GBM and Vulkan/ICD.
#
# Mesa 26.2.4 removed gallium-vdpau, gallium-xa, gallium-nine and gallium-opencl from meson.options; passing them
# failed configure with "Unknown option: gallium-vdpau" on the first build that reached this package (2026-12-20).
MESA3D_FREEDRENO_VERSION = 26.2.4
MESA3D_FREEDRENO_SOURCE = mesa-mesa-$(MESA3D_FREEDRENO_VERSION).tar.gz
MESA3D_FREEDRENO_SITE = https://gitlab.freedesktop.org/mesa/mesa/-/archive/mesa-$(MESA3D_FREEDRENO_VERSION)
MESA3D_FREEDRENO_LICENSE = MIT, SGI, Khronos
MESA3D_FREEDRENO_LICENSE_FILES = docs/license.rst licenses/MIT licenses/SGI-B-2.0
MESA3D_FREEDRENO_INSTALL_STAGING = YES
MESA3D_FREEDRENO_PROVIDES = libegl libgles libgbm
MESA3D_FREEDRENO_DEPENDENCIES = host-bison host-flex host-python-mako host-python-packaging host-python-pyyaml libdrm zlib

MESA3D_FREEDRENO_CONF_OPTS = \
	-Dgallium-drivers=freedreno \
	-Dvulkan-drivers=freedreno \
	-Dplatforms= \
	-Dllvm=disabled \
	-Dglx=disabled \
	-Dglvnd=disabled \
	-Degl=enabled \
	-Dgbm=enabled \
	-Dopengl=true \
	-Dgles1=disabled \
	-Dgles2=enabled \
	-Dshared-glapi=enabled \
	-Dgallium-va=disabled \
	-Dgallium-rusticl=false \
	-Dmicrosoft-clc=disabled \
	-Dvideo-codecs= \
	-Dxmlconfig=disabled \
	-Dexpat=disabled \
	-Dzstd=disabled \
	-Dvalgrind=disabled \
	-Dlibunwind=disabled \
	-Dlmsensors=disabled \
	-Dbuild-tests=false \
	-Dtools=

$(eval $(meson-package))
