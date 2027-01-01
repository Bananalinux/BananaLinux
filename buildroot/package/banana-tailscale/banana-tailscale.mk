################################################################################
#
# banana-tailscale
#
################################################################################

# Buildroot's own package enables netfilter and builds TUN into the kernel.
# Keep Banana's on-demand tun.ko and run the client with --netfilter-mode=off.
BANANA_TAILSCALE_VERSION = 1.106.6
BANANA_TAILSCALE_SITE = https://pkgs.tailscale.com/stable
BANANA_TAILSCALE_SOURCE = tailscale_$(BANANA_TAILSCALE_VERSION)_arm64.tgz
BANANA_TAILSCALE_LICENSE = BSD-3-Clause

define BANANA_TAILSCALE_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/tailscale $(TARGET_DIR)/usr/bin/tailscale
	$(INSTALL) -D -m 0755 $(@D)/tailscaled $(TARGET_DIR)/usr/sbin/tailscaled
	$(INSTALL) -D -m 0644 $(BANANA_TAILSCALE_PKGDIR)/LICENSE $(TARGET_DIR)/usr/share/licenses/tailscale/LICENSE
endef

$(eval $(generic-package))
