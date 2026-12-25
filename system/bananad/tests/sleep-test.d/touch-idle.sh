# sleep-test.sh scenario: the touchscreen counts for the idle timers, the flight recorder on or off
# (sourced by sleep-test.sh, after its own: its helpers start, stop, ev, wake, asleep, ok and bad)

# tev <type> <code> <value>...: events on the stand-in touchscreen, with the monotonic time (as the real one stamps them)
tev() { python3 -c "
import struct, sys, time
t = time.clock_gettime(time.CLOCK_MONOTONIC); s = int(t); u = int((t - s) * 1e6)
a = [int(x) for x in sys.argv[1:]]
sys.stdout.buffer.write(b''.join(struct.pack('llHHi', s, u, a[i], a[i + 1], a[i + 2]) for i in range(0, len(a), 3)))" "$@" >&4; }
rm -f /run/banana/game.pid
for R in off on; do
    echo "touch-idle ($R). the menu used by touch alone, recorder $R: no dim while touched, and a touch undims"
    echo 200 > /sys/class/backlight/backlight1/brightness; echo 200 > /sys/class/backlight/backlight0/brightness
    start "dim_minutes = 0.02" "dim_percent = 30" "recorder = $R"      # 1.2 s
    for i in $(seq 10); do tev 3 57 $i  3 53 100  3 54 200  0 0 0; tev 3 57 -1  0 0 0; sleep 0.3; done
    b=$(cat /sys/class/backlight/backlight1/brightness)
    [ "$b" = 200 ] && ok "recorder $R: not dimmed while being touched" || bad "recorder $R: dimmed to $b while being touched"
    sleep 1.8
    b=$(cat /sys/class/backlight/backlight1/brightness)
    [ "$b" = 60 ] && ok "recorder $R: dimmed once the touches stopped" || bad "recorder $R: not dimmed when idle ($b)"
    if [ $R = off ]; then
        # dimmed, nothing due for a minute: bananad waits for the touch itself, not on a 0.2 s timer (about 15 wakes
        # in 3 s, each a voluntary switch out of its ppoll; all night long on the charger)
        sw() { awk '/^voluntary_ctxt_switches/ { print $2 }' /proc/$BD/status; }
        s0=$(sw); sleep 3; s1=$(sw)
        [ $((s1 - s0)) -le 3 ] && ok "dimmed: no timer wakes ($((s1 - s0)) in 3 s)" || bad "dimmed: bananad woke $((s1 - s0)) times in 3 s"
        # a touch wakes bananad itself and undims at once; the 0.2 s timer took 0-200 ms, under 50 ms one time in
        # four, so 5 touches all under 50 ms (dimmed again before each) tell the two apart. Times from the touch's
        # write to the panel's new level, in ms; 999: not undimmed in 0.5 s, -1: not dimmed again in 3 s
        ms=$(python3 -c "
import os, struct, time
def level(): return open('/sys/class/backlight/backlight1/brightness').read().strip()
def ev(*a):
    t = time.clock_gettime(time.CLOCK_MONOTONIC); s = int(t); u = int((t - s) * 1e6)
    return b''.join(struct.pack('llHHi', s, u, a[i], a[i + 1], a[i + 2]) for i in range(0, len(a), 3))
out = []
for i in range(5):
    end = time.monotonic() + 3
    while level() != '60' and time.monotonic() < end: time.sleep(0.01)
    if level() != '60': out.append(-1); break
    t0 = time.monotonic()
    os.write(4, ev(3, 57, 20 + i, 3, 53, 100, 3, 54, 200, 0, 0, 0) + ev(3, 57, -1, 0, 0, 0))
    while level() != '200' and time.monotonic() - t0 < 0.5: time.sleep(0.001)
    out.append(round((time.monotonic() - t0) * 1000) if level() == '200' else 999)
print(' '.join(map(str, out)))")
        worst=999
        if [ "$(echo $ms | wc -w)" = 5 ]; then
            worst=0
            for m in $ms; do if [ "$m" -lt 0 ]; then worst=999; break; elif [ "$m" -gt $worst ]; then worst=$m; fi; done
        fi
        [ $worst -lt 50 ] && ok "recorder off: 5 touches undim at once ($ms ms)" || bad "recorder off: touches undimmed in $ms ms, not under 50 each"
    else
        tev 3 57 20  3 53 100  3 54 200  0 0 0; tev 3 57 -1  0 0 0; sleep 0.5
        b=$(cat /sys/class/backlight/backlight1/brightness)
        [ "$b" = 200 ] && ok "recorder $R: a touch undims" || bad "recorder $R: still $b after a touch"
    fi
    stop
done

echo "touch-idle (noise). a device that keeps waking the dimmed menu for nothing is read every 2 s instead, and a touch still undims"
# (a stick that drifts outside its dead zone, a pad that streams motion: in the wait, it woke bananad at every report.
# Here: reports stamped long before the last input, so none of them counts as a touch. 150 of them: reports that
# pile up between two wakes, on a busy machine, count once, and 50 wakes must still come)
echo 200 > /sys/class/backlight/backlight1/brightness; echo 200 > /sys/class/backlight/backlight0/brightness
start "dim_minutes = 0.05" "dim_percent = 30"      # 3 s: longer than the 2 s timer, so the touch's undim is still seen
sleep 4
python3 -c "
import os, struct, time
for i in range(150):
    os.write(4, struct.pack('llHHi', 1, 0, 3, 53, i) + struct.pack('llHHi', 1, 0, 0, 0, 0)); time.sleep(0.02)"
sleep 0.5
s0=$(awk '/^voluntary_ctxt_switches/ { print $2 }' /proc/$BD/status); sleep 4.1
s1=$(awk '/^voluntary_ctxt_switches/ { print $2 }' /proc/$BD/status)
b=$(cat /sys/class/backlight/backlight1/brightness)
[ "$b" = 60 ] && ok "the old reports didn't undim" || bad "undimmed by reports from before the last input ($b)"
[ $((s1 - s0)) -ge 1 ] && [ $((s1 - s0)) -le 4 ] && ok "left out of the wait: read on the 2 s timer ($((s1 - s0)) wakes in 4 s)" || bad "$((s1 - s0)) wakes in 4 s, not the 2 s timer's"
tev 3 57 30  3 53 100  3 54 200  0 0 0; tev 3 57 -1  0 0 0; sleep 2.3
b=$(cat /sys/class/backlight/backlight1/brightness)
[ "$b" = 200 ] && ok "a touch undims within the 2 s" || bad "still $b 2 s after a touch"
stop
