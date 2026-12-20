################################################################################
#
# azahar-rf
#
################################################################################

# Azahar RF: rfandango's Adreno-only experimental fork of Azahar (the 3DS emulator). No Linux binaries exist
# (its releases are Android APKs), so it is built from source, the way its own CI does (.ci/linux.sh on
# ubuntu-24.04-arm): Qt frontend, no precompiled headers.
#
# Games and console data are not distributed with the emulator.
AZAHAR_RF_VERSION = c6b535df8e9e157a91fa0f82ff7ab5872749cd73
# a git URL, not $(call github,...): with no version argument that macro expands to the archive tarball path,
# and Buildroot refuses it ("cannot have a trailing slash") for a git package
AZAHAR_RF_SITE = https://github.com/rfandango/azahar-rf.git
AZAHAR_RF_SITE_METHOD = git
# boost, soundtouch, cubeb, dynarmic (the fork's own), fmt, enet, inih, libressl, zstd, cryptopp and the rest
# come from the submodules; there is no AZAHAR_GIT_SUBMODULES option to turn that off
AZAHAR_RF_GIT_SUBMODULES = YES
AZAHAR_RF_LICENSE = GPL-3.0-or-later
AZAHAR_RF_LICENSE_FILES = LICENSE.txt
AZAHAR_RF_DEPENDENCIES = qt6base qt6multimedia sdl2 libegl libgles zlib
# Buildroot builds in the source directory unless told otherwise, and externals/oaknut refuses that
# ("In-source builds are not allowed", then configure_file "into a source directory")
AZAHAR_RF_SUPPORTS_IN_SOURCE_BUILD = NO

# Qt on EGLFS with OpenGL ES; no FFmpeg (the Qt frontend only needs it for video), no room, no web service,
# no scripting, no OpenAL (cubeb and SDL2 do the audio), no libusb (no GameCube adapter here).
# The fork's own Linux CI passes -DENABLE_ROOM_STANDALONE=OFF and -DCITRA_USE_PRECOMPILED_HEADERS=OFF.
# Vulkan is off for now: on Linux the Qt frontend presents through OpenGL, and there is no X11 or Wayland
# surface here for the Vulkan renderer to present to.
AZAHAR_RF_CONF_OPTS = \
	-DCMAKE_BUILD_TYPE=Release \
	-DCITRA_USE_PRECOMPILED_HEADERS=OFF \
	-DCITRA_WARNINGS_AS_ERRORS=OFF \
	-DENABLE_CCACHE=OFF \
	-DENABLE_LTO=OFF \
	-DENABLE_QT=ON \
	-DENABLE_QT_TRANSLATION=OFF \
	-DENABLE_QT_UPDATE_CHECKER=OFF \
	-DENABLE_FFMPEG=OFF \
	-DENABLE_TESTS=OFF \
	-DENABLE_ROOM=OFF \
	-DENABLE_ROOM_STANDALONE=OFF \
	-DENABLE_WEB_SERVICE=OFF \
	-DENABLE_SCRIPTING=OFF \
	-DENABLE_GDBSTUB=OFF \
	-DENABLE_LIBUSB=OFF \
	-DENABLE_OPENAL=OFF \
	-DENABLE_CUBEB=ON \
	-DENABLE_SDL2=ON \
	-DUSE_SYSTEM_SDL2=ON \
	-DENABLE_OPENGL=ON \
	-DENABLE_VULKAN=OFF \
	-DENABLE_DISCORD_RPC=OFF

# Keep the shared RG DS and RG DS Plus launcher untouched.
define AZAHAR_RF_INSTALL_EXTRA
	$(INSTALL) -D -m 0755 $(AZAHAR_RF_PKGDIR)/run-azahar $(TARGET_DIR)/usr/libexec/banana/run-azahar
endef
AZAHAR_RF_POST_INSTALL_TARGET_HOOKS += AZAHAR_RF_INSTALL_EXTRA

# 0001-aarch64-shader-jit-vector-call-absolute-address.patch is ROCKNIX's
# (projects/ROCKNIX/packages/emulators/standalone/azahar-sa/patches/999-...), applied as is.

$(eval $(cmake-package))
