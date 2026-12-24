# sleep-test.sh scenario: an event that comes while the suspend is under way (/sys/power/wakeup_count), and the charger
# plugged in while asleep
# (sourced by sleep-test.sh, after its own: its helpers start, stop, ev, wake, asleep, ok and bad)
WE=/sys/power/wakeup_count
we_new() { L0=$(wc -l < /data/banana/logs/sleep.log); echo "s2idle [deep]" > /sys/power/mem_sleep; echo 7 > $WE; }
we_log() { tail -n +$((L0 + 1)) /data/banana/logs/sleep.log; }
we_has() { we_log | grep -q "$1"; }
we_start() { LD_PRELOAD=$W/event-in-suspend.so start; }
we_deep() { we_has 'suspend failed' && bad "$1: counted as a failed suspend" || ok "$1: not counted as a failed suspend"; }
rm -f /run/banana/game.pid

echo "wakeup-events 1. the lid opened after the last look at it: the kernel breaks the suspend off, awake"
we_new; printf 'echo 0 > /run/test/lid; echo 8 > %s\n' $WE > /run/test/event
we_start
echo 1 > /run/test/lid; ev $EV_SW $SW_LID 1
timeout 10 cat /sys/power/state > /dev/null || true
soon we_has 'awake (lid opened)' && ok "awake with the lid open" || { bad "not awake: $(bd_state)"; asleep && wake; }
we_deep "lid opened"
stop

echo "wakeup-events 2. an event that is nothing to wake for: the sleep goes on, still deep"
we_new; printf 'echo 8 > %s\n' $WE > /run/test/event
we_start
echo 1 > /run/test/lid; ev $EV_SW $SW_LID 1
timeout 10 cat /sys/power/state > /dev/null || true
soon we_has 'stopped by an event'; asleep && ok "asleep after it" || bad "no sleep after it: $(bd_state)"
[ "$(cat /sys/power/pm_async)" = 1 ] && ok "devices still in parallel" || bad "one at a time"
we_deep "an event"
echo 0 > /run/test/lid; wake; stop

echo "wakeup-events 3. the power button pressed as it goes to sleep, the lid open: awake"
we_new
python3 -c "
import struct, sys
sys.stdout.buffer.write(b''.join(struct.pack('llHHi', 0, 0, t, c, v) for t, c, v in ((1, 116, 1), (0, 0, 0), (1, 116, 0), (0, 0, 0))))" > /run/test/press
echo 'cat /run/test/press > /dev/input/event0' > /run/test/event
we_start
ev $EV_KEY $KEY_POWER 1; ev $EV_KEY $KEY_POWER 0
timeout 10 cat /sys/power/state > /dev/null || true
soon we_has 'awake (power button)' && ok "awake on the press" || { bad "press lost: $(bd_state)"; asleep && wake; }
stop

echo "wakeup-events 4. the count refused (an event since it was read): looked at again, then asleep"
we_new; rm -f $WE; mkfifo $WE
start
echo 1 > /run/test/lid; ev $EV_SW $SW_LID 1
( exec > $WE; rm -f $WE; echo 7 )     # (read, then gone: the write back fails)
soon we_has 'stopped by an event'; asleep && ok "asleep at the second try" || bad "no sleep: $(bd_state)"
we_deep "a refused count"
echo 0 > /run/test/lid; wake; stop

echo "wakeup-events 5. a count that can't be read (an event never finished): asleep all the same, after 2 s"
we_new; rm -f $WE; mkfifo $WE
start
echo 1 > /run/test/lid; ev $EV_SW $SW_LID 1
sleep 2.5
asleep && we_has 'ms to suspend' && ok "asleep without the count" || bad "kept awake: $(bd_state)"
rm -f $WE; echo 0 > /run/test/lid; wake; stop

echo "wakeup-events 6. the charger plugged in during a power-button sleep, the lid open: dark, not awake; a press wakes it"
we_new; rm -f $WE
start
ev $EV_KEY $KEY_POWER 1; ev $EV_KEY $KEY_POWER 0
asleep && ok "asleep" || bad "no sleep"
mkdir -p /sys/class/power_supply/charger
echo USB > /sys/class/power_supply/charger/type; echo 1 > /sys/class/power_supply/charger/online
wake
we_has 'while charging: dark and awake' && ! we_has ': awake\|awake (' && ok "dark on the charger" || bad "woke up: $(bd_state)"
[ "$(cat /sys/class/backlight/backlight0/bl_power)" = 4 ] && ok "panels dark" || bad "panels on"
ev $EV_KEY $KEY_POWER 1; ev $EV_KEY $KEY_POWER 0
soon we_has 'awake (power button)' && ok "a press wakes it" || bad "still dark: $(bd_state)"
rm -rf /sys/class/power_supply/charger
stop
