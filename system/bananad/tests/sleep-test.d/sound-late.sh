# A sound card that registers after bananad's first look (the RG DDS's DSP), sourced by sleep-test.sh: found within
# the 5 s look with nothing else waking bananad (no button, no uevent), not at the next minute's battery look.
echo "sound 1. a card that comes late: found without a press"
TEST_CARDS=/run/test/cards
echo '--- no soundcards ---' > $TEST_CARDS
rm -f /run/banana/asound.conf; : > /run/banana/boot-times
# (alsactl and alsaucm for this machine's own cards, if any: nothing here may touch them)
mkdir -p "$W/bin-late"; for t in alsactl alsaucm amixer; do printf '#!/bin/sh\n' > "$W/bin-late/$t"; chmod +x "$W/bin-late/$t"; done
P0=$PATH; PATH="$W/bin-late:$PATH"; start; PATH=$P0
soon grep -q 'sound ready' /run/banana/boot-times || bad "the sound's first setup didn't end"
sleep 1
echo ' 3 [AnbernicRGDDS  ]: sm8650 - Anbernic RG DDS' > $TEST_CARDS
late=1; for i in $(seq 80); do grep -q '^3 ' /run/banana/mixer 2>/dev/null && { late=0; break; }; sleep 0.1; done
[ $late = 0 ] && ok "the late card found within 8 s" || bad "the late card not found in 8 s (mixer: $(cat /run/banana/mixer 2>/dev/null))"
stop
TEST_CARDS=/proc/asound/cards
rm -f /run/test/cards /run/banana/asound.conf /run/banana/mixer
