################################################################################
#
# rgdds-ps1-swanstation
#
################################################################################

# PlayStation for the RG DDS image: SwanStation, where the shared run-ps1 runs PCSX-ReArmed. The RG DDS image
# carries no PCSX-ReArmed, so run-ps1 would refuse to start ("PCSX-ReArmed isn't installed"); this package adds a
# launcher of its own and points the PlayStation shelf entry at it in the target, which leaves the shared
# etc/banana/systems.conf and run-ps1 (the RG DS and RG DS Plus images) as they are.

RGDDS_PS1_SWANSTATION_VERSION = 1
RGDDS_PS1_SWANSTATION_SITE = $(RGDDS_PS1_SWANSTATION_PKGDIR)
RGDDS_PS1_SWANSTATION_SITE_METHOD = local
RGDDS_PS1_SWANSTATION_LICENSE = GPL-2.0-or-later

define RGDDS_PS1_SWANSTATION_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(RGDDS_PS1_SWANSTATION_PKGDIR)/run-ps1-swan \
		$(TARGET_DIR)/usr/libexec/banana/run-ps1-swan
endef

# The PlayStation shelf entry is pointed at this launcher by board/rgdds/post-build.sh, not here: Buildroot copies the
# root filesystem overlay (the shared etc/banana/systems.conf) over the target after every package is installed, so
# an edit made from a post-install hook is overwritten again. That script fails the build when the line is not found.

$(eval $(generic-package))
