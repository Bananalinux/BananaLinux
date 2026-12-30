include $(sort $(wildcard $(BR2_EXTERNAL_BANANA_PATH)/package/*/*.mk))

# SDL2 with its dummy video driver (Buildroot leaves it out): SuperDrastic runs DraStic with SDL_VIDEODRIVER=dummy and
# draws to the panels itself. Without the driver SDL_Init(VIDEO) fails and DraStic crashes a second in (its benchmark
# table indexed with garbage). The last --enable/--disable wins in configure.
SDL2_CONF_OPTS += --enable-video-dummy
# and its offscreen driver: GL apps made for one window over both panels draw there, and Banana's SDL patch
# (patches/sdl2) puts each frame on the panels (SDL_BANANA_PANELS)
SDL2_CONF_OPTS += --enable-video-offscreen
# and Vulkan windows, which Buildroot turns off: EasyCast (it loads the Vulkan loader itself; no other program does)
SDL2_CONF_OPTS += --enable-video-vulkan

# the packages built from this repository (banana-ui, bananad) are copied into an empty folder each time. Buildroot
# copies over the last build's files and goes by their dates: a file older than the copy there (another checkout with
# the same output folder) stayed out, one removed here stayed in, and one saved while the last build ran came along
# but wasn't compiled. (Its stamps are dot files, which * leaves; ccache makes the compiling again short. -reinstall
# copies too, but builds nothing: what is built stays for it)
define BANANA_SOURCES_ANEW
	test -e $(@D)/.stamp_built || rm -rf $(@D)/*
endef

# Cython is here for PyYAML alone, which Mesa's build scripts import: run as plain Python it does that one small file as
# well, and compiling Cython itself to C first takes a minute and a half without a ccache (9 s with a full one)
HOST_PYTHON_CYTHON_ENV += NO_CYTHON_COMPILE=true

# gesftpserver's --chroot and --user (File sharing's SFTP sessions: usr/libexec/banana/sftp-session), which only its
# daemon mode builds
GESFTPSERVER_CONF_OPTS += --enable-daemon

# The RG DS's drivers that mainline doesn't have, built into the kernel (no module loading before the menu): the
# generic DSI panel driver both panels use, and the ADC joypad driver for the sticks and buttons. Plus the two
# handhelds' device trees, from ROCKNIX (tools/sync-rocknix-hw.sh), with Banana's changes to them (dts-patches: the
# RG DS's panels at 60 Hz). And the RG DS's ICM-42607P IMU (3-axis gyroscope and accelerometer, i2c2 at 0x68), whose
# driver mainline merged in v7.3 and v7.2 doesn't have (imu/inv_icm42607): copied in and wired into the IIO tree.
# The RK3568 kernels use the rgds board's patches; the SM7675 RG DDS board uses board/rgdds instead.
ifeq ($(filter rgdds,$(call qstrip,$(BR2_ROOTFS_POST_SCRIPT_ARGS))),)
BANANA_RGDS = $(BR2_EXTERNAL_BANANA_PATH)/board/rgds
# ROCKNIX's kernel patches, applied as ROCKNIX applies them (patch -p1, fuzz allowed): a few of them were written
# against a slightly different kernel and only fit with fuzz, which Buildroot's own patch step (-F0) refuses.
# Then backports: mainline's fixes that v7.2's last stable release doesn't have, each naming its commit (their own
# folder: tools/sync-rocknix-hw.sh writes linux-patches anew). They go when the kernel moves to a series with them.
define BANANA_LINUX_ROCKNIX_PATCHES
	for p in $(sort $(wildcard $(BANANA_RGDS)/linux-patches/*.patch)) $(sort $(wildcard $(BANANA_RGDS)/backports/*.patch)); do \
		echo "Applying $$(basename $$p)"; \
		patch -p1 -N --no-backup-if-mismatch -d $(LINUX_DIR) < $$p || exit 1; \
	done
endef
LINUX_POST_PATCH_HOOKS += BANANA_LINUX_ROCKNIX_PATCHES
define BANANA_LINUX_RGDS_DRIVERS
	patch -p1 -F0 -N -d $(LINUX_DIR) < $(BANANA_RGDS)/kernel/rgds-cubic.patch
	cp $(BANANA_RGDS)/kernel/rgds-cubic.h $(LINUX_DIR)/drivers/gpu/drm/rockchip/
	cp $(BANANA_RGDS)/kernel/panel-generic-dsi.c $(LINUX_DIR)/drivers/gpu/drm/panel/
	grep -q panel-generic-dsi.o $(LINUX_DIR)/drivers/gpu/drm/panel/Makefile || \
		echo 'obj-$$(CONFIG_DRM_MIPI_DSI) += panel-generic-dsi.o' >> $(LINUX_DIR)/drivers/gpu/drm/panel/Makefile
	cp $(BANANA_RGDS)/kernel/rocknix-singleadc-joypad.c $(BANANA_RGDS)/kernel/rocknix-joypad.h $(BANANA_RGDS)/kernel/rocknix-joypad-cal.h $(LINUX_DIR)/drivers/input/joystick/
	grep -q rocknix-singleadc-joypad.o $(LINUX_DIR)/drivers/input/joystick/Makefile || \
		echo 'obj-$$(CONFIG_INPUT_JOYSTICK) += rocknix-singleadc-joypad.o' >> $(LINUX_DIR)/drivers/input/joystick/Makefile
	# the IMU (drivers/iio/imu/inv_icm42607): mainline's v7.3 driver, for the v7.2 Banana builds
	cp -r $(BANANA_RGDS)/imu/inv_icm42607 $(LINUX_DIR)/drivers/iio/imu/
	grep -q 'drivers/iio/imu/inv_icm42607/Kconfig' $(LINUX_DIR)/drivers/iio/imu/Kconfig || \
		echo 'source "drivers/iio/imu/inv_icm42607/Kconfig"' >> $(LINUX_DIR)/drivers/iio/imu/Kconfig
	grep -q 'obj-y += inv_icm42607/' $(LINUX_DIR)/drivers/iio/imu/Makefile || \
		echo 'obj-y += inv_icm42607/' >> $(LINUX_DIR)/drivers/iio/imu/Makefile
	cp $(BANANA_RGDS)/dts/*.dts $(LINUX_DIR)/arch/arm64/boot/dts/rockchip/
	for p in $(sort $(wildcard $(BANANA_RGDS)/dts-patches/*.patch)); do \
		patch -p1 -N -d $(LINUX_DIR)/arch/arm64/boot/dts/rockchip < $$p || exit 1; \
	done
	for d in $(notdir $(basename $(wildcard $(BANANA_RGDS)/dts/*.dts))); do \
		grep -q "$$d.dtb" $(LINUX_DIR)/arch/arm64/boot/dts/rockchip/Makefile || \
			echo "dtb-\$$(CONFIG_ARCH_ROCKCHIP) += $$d.dtb" >> $(LINUX_DIR)/arch/arm64/boot/dts/rockchip/Makefile; \
	done
endef
LINUX_POST_PATCH_HOOKS += BANANA_LINUX_RGDS_DRIVERS
else
BANANA_RGDDS = $(BR2_EXTERNAL_BANANA_PATH)/board/rgdds
# ROCKNIX's SM7675 RG DDS series (0001..0106) followed by the Campaign 4/5 upstream backports (9001..9007), applied
# in order with patch -p1. The board DTS is copied in after the patches, as ROCKNIX does.
define BANANA_LINUX_RGDDS_PATCHES
	for p in $(sort $(wildcard $(BANANA_RGDDS)/linux-patches/*.patch)); do \
		echo "Applying $$(basename $$p)"; \
		patch -p1 -N --no-backup-if-mismatch -d $(LINUX_DIR) < $$p || exit 1; \
	done
	cp $(BANANA_RGDDS)/dts/qcom/sm7675-anbernic-rg-dds.dts $(LINUX_DIR)/arch/arm64/boot/dts/qcom/
	for p in $(sort $(wildcard $(BANANA_RGDDS)/dts-patches/*.patch)); do \
		[ -f "$$p" ] || continue; \
		patch -p1 -N -d $(LINUX_DIR) < $$p || exit 1; \
	done
endef
LINUX_POST_PATCH_HOOKS += BANANA_LINUX_RGDDS_PATCHES
endif

# The RTL8821CS's Bluetooth firmware (btrtl, through hci_uart's H5): rtl_bt/rtl8821cs_fw.bin and the config it needs
# for the UART (1.5 Mbaud, flow control), which linux-firmware ships as a link to rtl8761b_config.bin (WHENCE: Link
# rtl_bt/rtl8821cs_config.bin -> rtl8761b_config.bin; Buildroot makes the link once its target is installed).
# Buildroot's Realtek BT options would bring every 87xx/88xx file instead of these two.
ifeq ($(BR2_PACKAGE_BLUEZ5_UTILS)$(BR2_PACKAGE_LINUX_FIRMWARE),yy)
LINUX_FIRMWARE_FILES += rtl_bt/rtl8821cs_fw.bin rtl_bt/rtl8761b_config.bin
LINUX_FIRMWARE_ALL_LICENSE_FILES += LICENCE.rtlwifi_firmware.txt
endif

# bluez-alsa's codecs beyond Buildroot's options (aptX and aptX HD come with BR2_PACKAGE_LIBOPENAPTX through
# bluez-alsa.mk): LDAC (Sony's encoder, package/ldacbt) and FastStream (SBC-based, no library). Which ones a
# connection may use is the bluetooth script's (Settings > Network > Bluetooth audio: bluealsa -c ...).
ifeq ($(BR2_PACKAGE_BLUEZ_ALSA)$(BR2_PACKAGE_LDACBT),yy)
BLUEZ_ALSA_DEPENDENCIES += ldacbt
BLUEZ_ALSA_CONF_OPTS += --enable-ldac
# Buildroot reads this file after bluez-alsa.mk has been evaluated, so the line above no longer orders the build (the
# CONF_OPTS still apply: they're read when configure runs): ldacbt's staging install made a prerequisite of
# bluez-alsa's configure step directly, or configure didn't find ldacBT-abr.pc
$(BLUEZ_ALSA_TARGET_CONFIGURE): | $(LDACBT_TARGET_INSTALL_STAGING)
endif
ifeq ($(BR2_PACKAGE_BLUEZ_ALSA),y)
BLUEZ_ALSA_CONF_OPTS += --enable-faststream
endif
