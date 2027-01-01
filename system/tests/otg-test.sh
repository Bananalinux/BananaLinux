#!/bin/sh
# The OTG port (docs/ARCHITECTURE.md, "Hardware support"): a host only with a host cable in, so its xHCI isn't there to
# fail a suspend, and its 5V on only then. This checks both device trees and that the kernel patches they need are
# there; a device on the port is a test on the handheld.
#   sh system/tests/otg-test.sh
cd "$(dirname "$0")/../.." || exit 1
B=buildroot/board/rgds
passed=0 failed=0
check() {
    if [ "$1" = "$2" ]; then
        passed=$((passed + 1)); echo "ok: $3"
    else
        failed=$((failed + 1)); echo "FAIL: $3: got '$1', want '$2'"
    fi
}
# prop <file> <the node's opening line> <property>: its value, from the node's own lines up to its closing brace
prop() {
    awk -v n="$2" -v p="$3" '
        !on { l = $0; sub(/^[ \t]+/, "", l); if (l == n) { on = 1; d = 1 }; next }
        d == 1 { l = $0; sub(/^[ \t]+/, "", l); if (l == p ";") print "yes"
                 if (index(l, p " = ") == 1) { l = substr(l, length(p) + 4); sub(/;$/, "", l); print l } }
        { d += gsub(/\{/, "{") - gsub(/\}/, "}"); if (d <= 0) exit }
    ' "$1"
}
for d in rk3568-anbernic-rg-ds rk3568-anbernic-rg-ds-plus; do
    f=$B/dts/$d.dts
    echo "$d"
    check "$(prop $f '&usb_host0_xhci {' dr_mode)" '"otg"' "the controller is dual-role"
    check "$(prop $f '&usb_host0_xhci {' extcon)" '<&usb2phy0>' "... its role the PHY's ID pin's"
    check "$(prop $f '&usb2phy0_otg {' vbus-supply)" '<&otg_switch>' "the port's 5V is the PMIC's OTG switch"
    check "$(prop $f '&usb2phy0_otg {' phy-supply)" '' "... and not on whenever the PHY is (it would stop charging)"
    check "$(prop $f 'otg_switch: OTG_SWITCH {' regulator-always-on)" '' "... nor always"
    check "$(prop $f 'dcdc_boost: BOOST {' regulator-min-microvolt)" '<5000000>' "the boost behind it gives 5V"
    check "$(prop $f '&usb_host0_ohci {' status)" '"okay"' "slow devices have their controller (OHCI)"
    check "$(prop $f '&usb_host0_ohci {' clocks | grep -c '<&usb2phy1>')" 1 "... with the PHY's clock, or it hangs in sleep"
done
echo "kernel"
check "$(grep -l '^+.*"vbus"' $B/linux-patches/*.patch | wc -l)" 1 "one patch has the PHY take vbus-supply"
check "$(grep -c '^+.*extcon_get_state(.*EXTCON_USB_HOST) != host' $B/linux-patches/5-mainline-rockchip-012-*.patch)" 1 \
    "... and tells of a role only when it changed (else its work queues itself every 2 s, for ever)"
check "$(grep -l '^+.*RK817_OTG_SWITCH_EN' $B/linux-patches/*.patch | wc -l)" 1 "one patch keeps that 5V from counting as a charger"
check "$(grep -l '^+.*PORT_OWNER) && wValue != USB_PORT_FEAT_POWER' $B/linux-patches/*.patch | wc -l)" 1 \
    "one patch turns a port's power back on while OHCI has the port"
for c in USB_DWC3_DUAL_ROLE USB_GADGET EXTCON; do
    check "$(grep -c "^CONFIG_$c=y" $B/linux-banana-otg.fragment)" 1 "CONFIG_$c=y"
done
echo "$passed passed, $failed failed"
[ $failed = 0 ]
