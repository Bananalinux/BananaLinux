#!/bin/sh
# clock: the time kept over a restart on a handheld whose hardware clock can't be set, against a made-up card and clock.
#   sh system/tests/clock-test.sh
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
CLOCK=$HERE/../rootfs/usr/libexec/banana/clock
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
fail() { echo "FAIL clock: $1" >&2; exit 1; }

export CLOCK_ROOT="$T" PATH="$T/bin:$PATH" T
mkdir -p "$T/bin" "$T/data/banana" "$T/sys/class/rtc/rtc0"
RTC=$T/sys/class/rtc/rtc0/since_epoch F=$T/data/banana/rtc-offset
printf '#!/bin/sh\n[ -e "$T/writable" ]\n' > "$T/bin/hwclock"
printf '#!/bin/sh\ncase $1 in +%%s) cat "$T/now" ;; -s) echo "${2#@}" > "$T/now" ;; esac\n' > "$T/bin/date"
chmod +x "$T/bin/hwclock" "$T/bin/date"
now() { cat "$T/now"; }

# never set: the time is the hardware clock's own, and stays so
echo 400000 > "$RTC"; echo 400000 > "$T/now"
sh "$CLOCK" save
[ ! -e "$F" ] || fail "a time that was never set was kept"
sh "$CLOCK" restore && fail "restored with nothing kept"
[ "$(now)" = 400000 ] || fail "the time changed with nothing kept"

# set by the network, then off for an hour
echo 1797990000 > "$T/now"
sh "$CLOCK" save
echo 403600 > "$RTC"; echo 403600 > "$T/now"
sh "$CLOCK" restore || fail "not restored"
[ "$(now)" = 1797993600 ] || fail "restored to $(now)"

# a second apart isn't written, more is
kept=$(cat "$F")
echo 1797993601 > "$T/now"; sh "$CLOCK" save
[ "$(cat "$F")" = "$kept" ] || fail "written for a second's difference"
echo 1797993590 > "$T/now"; sh "$CLOCK" save
[ "$(cat "$F")" = $((kept - 10)) ] || fail "a correction wasn't kept"

# a damaged file, and no hardware clock
echo '12x' > "$F"
sh "$CLOCK" restore && fail "restored from a damaged file"
sh "$CLOCK" save
[ "$(cat "$F")" = $((kept - 10)) ] || fail "a damaged file wasn't replaced"
mv "$RTC" "$RTC.gone"
sh "$CLOCK" restore && fail "restored without a hardware clock"
mv "$RTC.gone" "$RTC"

# a hardware clock that can be set needs no file
touch "$T/writable"
sh "$CLOCK" save
[ ! -e "$F" ] || fail "the difference was kept beside a clock that was set"
echo "clock: all passed"
