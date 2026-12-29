# The RG DDS's Wi-Fi power saving in the dimmed menu, sourced by sleep-test.sh: iw is a stand-in that writes down what
# it was asked, the traffic a FIFO (BANANAD_TEST_TRAFFIC)
WS=/run/test/ws; mkdir -p $WS/bin
printf '#!/bin/sh\nW=%s\n[ "$5" = off ] && [ -e $W/fail ] && { echo failed >> $W/iw.log; exit 1; }\necho "$5" >> $W/iw.log\n' $WS > $WS/bin/iw; chmod +x $WS/bin/iw
mkfifo $WS/traffic; exec 5<>$WS/traffic
cp /etc/banana/board $WS/board 2>/dev/null || : > $WS/board
OLDPATH=$PATH; PATH=$WS/bin:$PATH; export BANANAD_TEST_TRAFFIC=$WS/traffic
ws_last() { tail -n 1 $WS/iw.log 2>/dev/null; }
ws_is() { for i in $(seq 50); do [ "$(ws_last)" = "$1" ] && return 0; sleep 0.1; done; return 1; }

echo "wifi saving 1. the RG DDS's dimmed menu"
echo rgdds > /etc/banana/board; : > $WS/iw.log
start "autosleep_minutes = 0" "dim_minutes = 0.01"
ws_is on && ok "on in the dimmed menu" || bad "not turned on ($(ws_last))"
printf x >&5; ws_is off && ok "off at a packet" || bad "still on after a packet"
timeout 1 head -c 1 <&5 >/dev/null
sleep 5; [ "$(ws_last)" = off ] && ok "not on again at once" || bad "on again within 5 s"
sleep 26; ws_is on && ok "on again half a minute later" || bad "never on again"
ev $EV_KEY $KEY_POWER 0; ev $EV_KEY 304 1; ev $EV_KEY 304 0
sleep 0.4; grep -c off $WS/iw.log | grep -qx 2 && ok "off at a button" || bad "a button left it on"
ws_is on && ok "on at the next dim" || bad "not on at the next dim"
: > $WS/fail; ev $EV_KEY 304 1; ev $EV_KEY 304 0
ws_is failed || bad "no off at a button"
rm $WS/fail; for i in 1 2; do ws_is off && break; done
grep -A9 failed $WS/iw.log | grep -qx off && ok "an off that failed is asked again" || bad "left on after a failed off"
for i in 1 2 3 4 5 6 7; do ws_is on && break; done	# (half a minute after that)
: > /run/banana/powering-off; ws_is off && ok "off while shutting down" || bad "on while shutting down"
sleep 4; [ "$(ws_last)" = off ] && ok "and not on again" || bad "on again while shutting down"
rm /run/banana/powering-off; ws_is on || bad "not on for the stop"
stop; [ "$(ws_last)" = off ] && ok "off when bananad stops" || bad "left on at the stop"

echo "wifi saving 2. a job holds it off, and ends it"
setsid sleep 600 & JOB=$!
echo $JOB > /run/banana/files.pid; : > $WS/iw.log
start "autosleep_minutes = 0" "dim_minutes = 0.01"
sleep 5; [ ! -s $WS/iw.log ] && ok "untouched during a job" || bad "iw during a job: $(xargs < $WS/iw.log)"
rm -f /run/banana/files.pid
for i in 1 2; do ws_is on && break; done; [ "$(ws_last)" = on ] && ok "on once it is over" || bad "not on after the job"
echo $JOB > /run/banana/files.pid
for i in 1 2; do ws_is off && break; done; [ "$(ws_last)" = off ] && ok "off when one starts" || bad "on during a job"
rm -f /run/banana/files.pid; kill $JOB 2>/dev/null || true
stop

echo "wifi saving 3. off before a sleep; other handhelds never"
: > $WS/iw.log
start "autosleep_minutes = 0.12" "dim_minutes = 0.01"
ws_is on || bad "not on before the sleep"
asleep || asleep || bad "no idle sleep"	# (up to 3 s more: it isn't due until 7 s after the start)
[ "$(ws_last)" = off ] && ok "off before the sleep" || bad "asleep with it on"
wake; stop
echo rgds > /etc/banana/board; : > $WS/iw.log
start "autosleep_minutes = 0" "dim_minutes = 0.01"
sleep 5; [ ! -s $WS/iw.log ] && ok "another handheld: untouched" || bad "iw on another handheld"
stop
cp $WS/board /etc/banana/board; exec 5>&-; PATH=$OLDPATH; unset BANANAD_TEST_TRAFFIC
