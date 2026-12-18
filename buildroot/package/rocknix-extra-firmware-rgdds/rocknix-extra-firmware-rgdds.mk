################################################################################
#
# rocknix-extra-firmware-rgdds
#
################################################################################

# The commit (and archive hash) ROCKNIX's extra-firmware package pins for the RG DDS (SM7675): the GPU ZAP/SQE/GMU,
# ADSP/CDSP/WPSS/WPSS firmware and JSON, the aw88166 ACF, the AnbernicRGDDS audio topology and the WCN6750 ath11k/QCA
# blobs. The blobs are proprietary; they come from ROCKNIX's repository at build time, not from this tree.
ROCKNIX_EXTRA_FIRMWARE_RGDDS_VERSION = c7345cf08a5761988a280c1151ed418c496cf891
ROCKNIX_EXTRA_FIRMWARE_RGDDS_SITE = https://github.com/ROCKNIX/extra-firmware/archive
ROCKNIX_EXTRA_FIRMWARE_RGDDS_SOURCE = $(ROCKNIX_EXTRA_FIRMWARE_RGDDS_VERSION).tar.gz
ROCKNIX_EXTRA_FIRMWARE_RGDDS_LICENSE = PROPRIETARY
ROCKNIX_EXTRA_FIRMWARE_RGDDS_LICENSE_FILES = LICENSE

define ROCKNIX_EXTRA_FIRMWARE_RGDDS_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/lib/firmware
	cp -a $(@D)/SM7675/. $(TARGET_DIR)/lib/firmware/
endef

$(eval $(generic-package))
