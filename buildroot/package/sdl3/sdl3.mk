################################################################################
#
# sdl3
#
################################################################################

SDL3_VERSION = 3.4.22
SDL3_SOURCE = SDL3-$(SDL3_VERSION).tar.gz
SDL3_SITE = https://github.com/libsdl-org/SDL/releases/download/release-$(SDL3_VERSION)
SDL3_LICENSE = Zlib
SDL3_LICENSE_FILES = LICENSE.txt
SDL3_INSTALL_STAGING = YES
SDL3_DEPENDENCIES = host-pkgconf alsa-lib
# no window system: the offscreen driver only (SDL_UNIX_CONSOLE_BUILD: X11 and Wayland missing is no error)
SDL3_CONF_OPTS = \
	-DSDL_UNIX_CONSOLE_BUILD=ON \
	-DSDL_SHARED=ON \
	-DSDL_STATIC=OFF \
	-DSDL_TEST_LIBRARY=OFF \
	-DSDL_TESTS=OFF \
	-DSDL_EXAMPLES=OFF \
	-DSDL_INSTALL_DOCS=OFF \
	-DSDL_RPATH=OFF \
	-DSDL_ALSA=ON \
	-DSDL_OFFSCREEN=ON \
	-DSDL_VULKAN=ON \
	-DSDL_X11=OFF \
	-DSDL_WAYLAND=OFF \
	-DSDL_KMSDRM=OFF \
	-DSDL_RPI=OFF \
	-DSDL_ROCKCHIP=OFF \
	-DSDL_CAMERA=OFF \
	-DSDL_PIPEWIRE=OFF \
	-DSDL_PULSEAUDIO=OFF \
	-DSDL_JACK=OFF \
	-DSDL_SNDIO=OFF \
	-DSDL_OSS=OFF \
	-DSDL_DBUS=OFF \
	-DSDL_IBUS=OFF \
	-DSDL_LIBURING=OFF \
	-DSDL_LIBUDEV=OFF \
	-DSDL_HIDAPI_LIBUSB=OFF

$(eval $(cmake-package))
