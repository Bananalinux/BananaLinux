# Sourced by tools/ab/e0.sh ... e8.sh: what the A/B runs on the handheld share. POSIX sh for busybox ash (and dash,
# which the PC's selftest also runs it under). Nothing here starts or writes anything until a script calls ab_begin.
#
# A run's folder: $AB_OUT_ROOT/<experiment>/<arm>-<run>-<date>/ (on the handheld /data/banana/ab/...), holding
#   meta.txt       who, what build, which board, the pre-flight's readings, whether the run finished and is valid
#   preflight.txt  the checks, one line each (ok, WARN, FAIL)
#   console.txt    what the script printed
#   markers.txt    each phase's start and end: the kit's clock (ms), /proc/uptime, the logs' line counts
#   samples.csv    one line a second from a sampler in the background: temperatures, clocks, battery, phase
#   snap/<phase>.start, snap/<phase>.end   the counters at each phase's ends (threads' context switches, schedstat,
#                  utime/stime, smaps_rollup, cpuidle, /proc/interrupts, time_in_state, the GPU's trans_stat)
#   metrics.txt    phase.what=value lines: what ab-compare.py reads
#   summary.txt    the key numbers for a person
#
# The places it reads are overridable so the PC can run it against a fake tree (selftest.sh): SYS, PROC, ETC, RUN
# (the session's /run/banana), DATA (/data) and LAUNCHERS (/usr/libexec/banana). DRY=1 shortens every wait to a second,
# asks nothing, launches and quits nothing, signals nothing and leaves the menu, bananad and the panels alone; it also
# changes no file outside the run's folder unless AB_CHANGES=1 (the selftest: the settings files a run changes, changed
# and put back in the fake tree). AB_FAKE_PIDS="banana-ui=123 bananad=456" stands in for pidof (the selftest's sleeping
# processes).
#
# Every file a run changes outside its folder is first copied to $AB_OUT_ROOT/.pending.d and named in the journal
# $AB_OUT_ROOT/.pending (on the card, so it outlives a power cut). The run's end puts everything back from it and only
# then deletes it; a run that finds a journal left by one that never ended (the battery out, kill -9) replays it before
# anything else, and so does restore.sh. Replaying is safe to repeat.
SYS=${SYS:-/sys}
PROC=${PROC:-/proc}
ETC=${ETC:-/etc}
RUN=${RUN:-/run/banana}
DATA=${DATA:-/data}
LAUNCHERS=${LAUNCHERS:-/usr/libexec/banana}
AB_OUT_ROOT=${AB_OUT_ROOT:-$DATA/banana/ab}
DRY=${DRY:-0}
FORCE=${FORCE:-0}
if [ -z "${AB_CHANGES:-}" ]; then if [ "$DRY" = 1 ]; then AB_CHANGES=0; else AB_CHANGES=1; fi; fi
AB_J=$AB_OUT_ROOT/.pending
AB_JD=$AB_OUT_ROOT/.pending.d
# the battery band in which battery figures count (and outside which the pre-flight fails), the hottest a run may
# start at, and the temperature above which a clock under the pinned one counts as throttling
BAT_LO=${BAT_LO:-50}
BAT_HI=${BAT_HI:-70}
START_MAX_C=${START_MAX_C:-50}
HOT_C=${HOT_C:-70}
AB_KIT_VERSION=1
AB_PROCS=${AB_PROCS:-"banana-ui bananad bananafront bananads retroarch"}
CPUF=$SYS/devices/system/cpu/cpufreq/policy0
[ -d "$CPUF" ] || CPUF=$SYS/devices/system/cpu/cpu0/cpufreq
AB_EXIT_FNS=
AB_PIN_KHZ=0
AB_SAMPLER=
AB_DIR=

# ---- small helpers -------------------------------------------------------------------------------------------------

# ab_rd <var> <file>: the file's first line into var, or NA (a missing file, or one that can't be read: never an error)
ab_rd() {
    _ab_v=NA
    if [ -r "$2" ]; then { read -r _ab_v < "$2"; } 2>/dev/null || [ -n "$_ab_v" ] || _ab_v=NA; fi
    [ -n "$_ab_v" ] || _ab_v=NA
    eval "$1=\$_ab_v"
}

# the kit's clock in ms, into AB_NOW: CLOCK_MONOTONIC from /proc/timer_list's "now at" (ns; root only), the clock
# BananaFront's stats and banana-ui's companion log use, else /proc/uptime (10 ms steps, CLOCK_BOOTTIME: the same
# as monotonic while the handheld hasn't slept since the boot). Only builtins: no fork per reading.
ab_clock_init() {
    AB_CLOCK=uptime
    if [ -r "$PROC/timer_list" ]; then
        while read -r _ck1 _ck2 _ck3 _ck4; do
            if [ "$_ck1 $_ck2" = "now at" ]; then
                case $_ck3 in *[!0-9]*|'') ;; *) AB_CLOCK=timer_list ;; esac
                break
            fi
        done < "$PROC/timer_list" 2>/dev/null
    fi
}
# (its variables are its own, _ck*: it is called from the middle of other functions)
ab_now_ms() {
    if [ "$AB_CLOCK" = timer_list ]; then
        while read -r _ck1 _ck2 _ck3 _ck4; do
            [ "$_ck1 $_ck2" = "now at" ] && { AB_NOW=$((_ck3 / 1000000)); return 0; }
        done < "$PROC/timer_list"
    fi
    read -r _ckup _ckrest < "$PROC/uptime"
    _cks=${_ckup%.*}; _ckf=${_ckup#*.}
    # (two decimals: "08" would be read as octal)
    case $_ckf in ?) _ckf=${_ckf}0 ;; ???*) _ckf=${_ckf%"${_ckf#??}"} ;; esac
    case $_ckf in 0?) _ckf=${_ckf#0} ;; esac
    AB_NOW=$((_cks * 1000 + _ckf * 10))
}

# ab_out <text>: a line on the terminal, or nowhere once it is gone (an SSH session dropped: SIGPIPE is ignored from
# ab_begin on, so a write to the broken pipe fails instead of killing the script in the middle of putting things back)
ab_out() { printf '%s\n' "$*" 2>/dev/null; return 0; }
ab_say() {
    _m="[ab $(date +%H:%M:%S 2>/dev/null)] $*"
    [ -n "$AB_DIR" ] && printf '%s\n' "$_m" >> "$AB_DIR/console.txt" 2>/dev/null
    ab_out "$_m"
}
ab_die() { ab_say "STOPPED: $*"; exit 2; }

# the power LED blinked twice (as bananad's marker does) and a banner: the person's cue for a step. No sound: a beep
# would be one more ALSA stream in the experiments that count the menu's sound wake-ups.
ab_led() {
    for _l in "$SYS"/class/leds/*:power; do [ -w "$_l/brightness" ] && { printf '%s' "$_l"; return 0; }; done
    return 1
}
ab_cue() {
    ab_out ""
    ab_say "==== NOW: $* ===="
    _led=$(ab_led) || return 0
    ab_rd _old "$_led/brightness"
    [ "$_old" = NA ] && return 0
    for _i in 1 2; do echo 0 > "$_led/brightness"; sleep 0.15 2>/dev/null || sleep 1; echo 255 > "$_led/brightness"; sleep 0.15 2>/dev/null || sleep 1; done
    echo "$_old" > "$_led/brightness"
}

# ab_wait <seconds>: the time a phase lasts, a line every 30 s (a second in DRY mode)
ab_wait() {
    _left=$1
    if [ "$DRY" = 1 ]; then sleep 1; return 0; fi
    while [ "$_left" -gt 0 ]; do
        _step=10; [ "$_left" -lt 10 ] && _step=$_left
        sleep "$_step"
        _left=$((_left - _step))
        [ $((_left % 30)) -eq 0 ] && [ "$_left" -gt 0 ] && ab_say "  ... ${_left} s left"
    done
    return 0
}

# ab_ask <key> <question>: y/n from the person when there is one at a terminal, into checks.txt (1, 0, or unknown to
# be filled in by hand: "key=1")
ab_ask() {
    _ans=unknown
    if [ "$DRY" != 1 ] && [ -t 0 ]; then
        printf '%s [y/n] ' "$2" 2>/dev/null
        read -r _r || _r=
        case $_r in y*|Y*) _ans=1 ;; n*|N*) _ans=0 ;; esac
    else
        ab_say "question for later (put 1 or 0 after $1= in checks.txt): $2"
    fi
    printf '%s=%s\n' "$1" "$_ans" >> "$AB_DIR/checks.txt"
}

# the pids for a process name: AB_FAKE_PIDS first (the selftest), nothing in DRY mode, else pidof
ab_pids() {
    for _fp in $AB_FAKE_PIDS; do [ "${_fp%%=*}" = "$1" ] && { printf '%s\n' "${_fp#*=}"; return 0; }; done
    [ "$DRY" = 1 ] && return 0
    pidof "$1" 2>/dev/null | tr ' ' '\n'
}
# the first of these names that is running ("bananafront retroarch"), or nothing
ab_running() { for _rn in $1; do [ -n "$(ab_pids "$_rn")" ] && { echo "$_rn"; return 0; }; done; return 1; }
# ab_wait_proc <names> <seconds>: until one of them runs (0) or the time is up (1); ab_wait_gone: until none does
ab_wait_proc() {
    [ "$DRY" = 1 ] && return 0
    _wn=$(($2 * 2))
    while [ "$_wn" -gt 0 ]; do
        ab_running "$1" >/dev/null && return 0
        sleep 0.5 2>/dev/null || sleep 1
        _wn=$((_wn - 1))
    done
    return 1
}
ab_wait_gone() {
    [ "$DRY" = 1 ] && return 0
    _wn=$(($2 * 2))
    while [ "$_wn" -gt 0 ]; do
        ab_running "$1" >/dev/null || return 0
        sleep 0.5 2>/dev/null || sleep 1
        _wn=$((_wn - 1))
    done
    return 1
}

# ab_on_exit <function>: run at the end however the script ends (in the reverse order)
ab_on_exit() { AB_EXIT_FNS="$1 $AB_EXIT_FNS"; }

# ---- the journal: what a run changed, and how to put it back --------------------------------------------------------

# Lines of $AB_J, each written whole (one printf) and synced before the change it covers; a line cut short by a power
# cut has no newline, and read leaves it out (its change hadn't started):
#   owner <pid>            the script that writes it (another run refuses to start while that one is alive)
#   file <n> <path>        <path> was there: its copy is $AB_JD/<n>, copied back
#   none <n> <path>        <path> wasn't there: deleted
#   rmdir <n> <path>       a folder the run made: removed if empty (after the files)
#   pin <gov> <min> <max>  the CPU clock's governor and limits before ab_pin
#   post <what>            after the files: hup-bananad (it reads its settings again), menu (restarted: it reads
#                          systems.conf only at its start), wifi-up (DETACH=1 WIFI_DOWN=1)
# Only paths under $DATA and $RUN are touched: a damaged journal can't make it delete anything else.
ab_sync() { sync "$@" 2>/dev/null || sync; }
ab_j_open() {
    [ -f "$AB_J" ] && return 0
    # (copies left by a replay cut short after it deleted the journal: stale)
    rm -rf "$AB_JD"
    mkdir -p "$AB_JD" || ab_die "can't make $AB_JD"
    printf 'owner %s\n' "${AB_PARENT:-$$}" > "$AB_J.tmp" && mv -f "$AB_J.tmp" "$AB_J" || ab_die "can't write $AB_J"
    ab_sync "$AB_J"
}
# ab_j_line <kind> <arg> <path>: one line (n: the next number for a copy)
ab_j_line() { printf '%s %s %s\n' "$1" "$2" "$3" >> "$AB_J" || ab_die "can't write $AB_J"; ab_sync "$AB_J"; }
ab_j_next() { _jnn=0; while read -r _x _y _z; do _jnn=$((_jnn + 1)); done < "$AB_J"; }
# ab_j_file <path>: before a run changes, makes or deletes the file: copied aside (or noted as absent) and journaled.
# A path journaled already keeps its first copy (the one from before the run).
ab_j_file() {
    case $1 in "$DATA"/*|"$RUN"/*) ;; *) ab_die "tools/ab won't change $1 (only under $DATA and $RUN)" ;; esac
    ab_j_open
    while read -r _jk _jn _jt; do
        case $_jk in file|none) [ "$_jt" = "$1" ] && return 0 ;; esac
    done < "$AB_J"
    ab_j_next
    if [ -e "$1" ]; then
        cp -p "$1" "$AB_JD/$_jnn" || ab_die "can't copy $1 aside"
        ab_sync "$AB_JD/$_jnn"
        ab_j_line file "$_jnn" "$1"
    else
        ab_j_line none "$_jnn" "$1"
    fi
}
# ab_j_mkdir <folder>: made if missing, and then removed at the end if empty
ab_j_mkdir() {
    [ -d "$1" ] && return 0
    case $1 in "$DATA"/*|"$RUN"/*) ;; *) ab_die "tools/ab won't make $1" ;; esac
    ab_j_open
    ab_j_mkdir "${1%/*}"
    ab_j_next
    ab_j_line rmdir "$_jnn" "$1"
    mkdir "$1" || ab_die "can't make $1"
}
ab_j_post() {
    ab_j_open
    while read -r _jk _jn _jt; do [ "$_jk $_jn" = "post $1" ] && return 0; done < "$AB_J"
    ab_j_line post "$1" -
}

# ab_j_owner_alive: 0 when the journal's writer is another script that is still running (a run going on)
ab_j_owner_alive() {
    _jo=
    read -r _jk _jo _jt < "$AB_J" 2>/dev/null
    [ "$_jk" = owner ] || return 1
    case $_jo in ''|*[!0-9]*) return 1 ;; esac
    [ "$_jo" = "${AB_PARENT:-$$}" ] && return 1
    [ -r "$PROC/$_jo/cmdline" ] || return 1
    tr '\0' ' ' < "$PROC/$_jo/cmdline" 2>/dev/null | grep -q 'e[0-9][0-9]*\.sh'
}

# ab_journal_replay: everything in the journal put back, then the journal deleted. 0 when there was none or all went
# back; 1 when something couldn't (the journal is kept, for the next try or for a person). Each step is the same when
# repeated, so a replay cut short by a power cut is simply replayed again.
ab_journal_replay() {
    [ -f "$AB_J" ] || return 0
    if ab_j_owner_alive && [ "${FORCE:-0}" != 1 ]; then
        ab_say "the journal $AB_J belongs to a run still going (pid $_jo): not touched (FORCE=1 replays it anyway)"
        return 2
    fi
    _jfail=0; _jdirs=; _jposts=
    while read -r _jk _jn _jt; do
        case $_jk in
        file|none|rmdir)
            case $_jt in "$DATA"/*|"$RUN"/*) ;; *) ab_say "journal: $_jt is outside $DATA and $RUN: left alone"; continue ;; esac ;;
        esac
        case $_jk in
        file)
            # (a copy first, then a rename: a power cut here leaves the old file or the whole copy, never half)
            if [ -f "$AB_JD/$_jn" ] && cp -p "$AB_JD/$_jn" "$_jt.ab-tmp" 2>/dev/null && mv -f "$_jt.ab-tmp" "$_jt"; then
                ab_say "put back: $_jt"
            else
                rm -f "$_jt.ab-tmp" 2>/dev/null
                ab_say "COULD NOT put back $_jt (its copy: $AB_JD/$_jn)"; _jfail=1
            fi ;;
        none)
            rm -f "$_jt.ab-tmp" 2>/dev/null
            if [ -e "$_jt" ] || [ -L "$_jt" ]; then
                if rm -f "$_jt"; then ab_say "removed: $_jt"; else ab_say "COULD NOT remove $_jt"; _jfail=1; fi
            fi ;;
        rmdir) _jdirs="$_jt $_jdirs" ;;
        pin) ab_unpin_to "$_jn" $_jt ;;
        post) _jposts="$_jposts $_jn" ;;
        esac
    done < "$AB_J"
    # (the folders the run made, the deepest first: the journal has them in the order they were made)
    for _jt in $_jdirs; do [ -d "$_jt" ] && rmdir "$_jt" 2>/dev/null; done
    for _jn in $_jposts; do
        case $_jn in
        hup-bananad)
            if [ "$DRY" = 1 ]; then ab_say "(DRY) would tell bananad to read its settings again"
            else kill -HUP $(ab_pids bananad) 2>/dev/null; ab_say "bananad told to read its settings again"; fi ;;
        menu) ab_menu_restart ;;
        wifi-up) [ "$DRY" = 1 ] || { "$LAUNCHERS/wifi" up >/dev/null 2>&1 & } ;;
        esac
    done
    if [ "$_jfail" = 0 ]; then
        rm -f "$AB_J" && rm -rf "$AB_JD"
        return 0
    fi
    ab_say "some changes could not be put back: the journal stays at $AB_J (sh restore.sh tries again)"
    return 1
}

# ---- the build, the board, the pre-flight ------------------------------------------------------------------------

ab_build_info() {
    {
        ab_rd v "$ETC/banana/version"; echo "version=$v"
        ab_rd v "$ETC/banana/build"; echo "build=$v"
        ab_rd v "$ETC/banana/board"; echo "board=$v"
        v=$(sed -n 's/^VERSION="\{0,1\}\([^"]*\)"\{0,1\}$/\1/p' "$ETC/os-release" 2>/dev/null | head -n 1); echo "os_release=${v:-NA}"
        echo "kernel=$(uname -r 2>/dev/null)"
        # the programs the experiments change: two builds with the same version still differ here
        for f in /usr/bin/banana-ui /usr/bin/bananad /usr/sbin/bananad /usr/bin/bananafront /usr/bin/bananads /bin/busybox \
            "$LAUNCHERS/run-bananafront" "$LAUNCHERS/run-retroarch" "$LAUNCHERS/data-layout"; do
            [ -f "$f" ] && echo "md5 $(md5sum "$f" 2>/dev/null | cut -d' ' -f1) $f"
        done
    } > "$AB_DIR/build.txt"
    AB_BUILD_ID=$(grep -v '^kernel=' "$AB_DIR/build.txt" | md5sum | cut -c1-12)
    AB_BOARD=$(sed -n 's/^board=//p' "$AB_DIR/build.txt")
}

# the battery's power_supply folder (type Battery, as bananad finds it), and whether a charger is online (the rk817's
# gauge says "Charging" only for a moment after the cable goes in: bananad looks at the supplies that are online)
ab_battery() {
    AB_BAT=
    for _bp in "$SYS"/class/power_supply/*; do
        ab_rd _bt "$_bp/type"
        [ "$_bt" = Battery ] && { AB_BAT=$_bp; break; }
    done
}
ab_charger_online() {
    for _bp in "$SYS"/class/power_supply/*; do
        ab_rd _bt "$_bp/type"
        [ "$_bt" = Battery ] && continue
        ab_rd _bo "$_bp/online"
        [ "$_bo" = 1 ] && return 0
    done
    [ -n "$AB_BAT" ] && { ab_rd _bs "$AB_BAT/status"; [ "$_bs" = Charging ] && return 0; }
    return 1
}
ab_max_temp_c() {
    _mx=-1000
    for _tz in "$SYS"/class/thermal/thermal_zone*; do
        ab_rd _tt "$_tz/temp"
        case $_tt in ''|NA|*[!0-9-]*) continue ;; esac
        _tt=$((_tt / 1000)); [ "$_tt" -gt "$_mx" ] && _mx=$_tt
    done
    echo "$_mx"
}

# ab_preflight: the method's conditions (R-review §5), each a line; a FAIL stops the run unless FORCE=1.
# AB_NEED_BATTERY=0 (E4's launches and boots) turns the battery's lines into warnings.
ab_preflight() {
    _fail=0
    _pf="$AB_DIR/preflight.txt"
    : > "$_pf"
    if [ "${AB_PREFLIGHT:-full}" = light ]; then
        echo "ok    light pre-flight (${AB_MODE:-}): only the build and the clock recorded" > "$_pf"
        echo "ok    build: $AB_BUILD_ID, clock $AB_CLOCK" >> "$_pf"
        AB_CAP=NA; AB_TEMP0=$(ab_max_temp_c); AB_WIFI=NA; AB_BT=NA; AB_BRIGHT=NA
        ab_battery
        return 0
    fi
    pf() { printf '%-5s %s\n' "$1" "$2" >> "$_pf"; printf '%-5s %s\n' "$1" "$2" 2>/dev/null; [ "$1" = FAIL ] && _fail=1; return 0; }
    _bl=FAIL; [ "${AB_NEED_BATTERY:-1}" = 0 ] && _bl=WARN
    ab_battery
    if [ -z "$AB_BAT" ]; then
        pf "$_bl" "battery: no power_supply of type Battery: battery figures not available"
        AB_CAP=NA
    else
        ab_rd AB_CAP "$AB_BAT/capacity"
        if ab_charger_online; then pf "$_bl" "battery: a charger is plugged in: unplug it (current_now means nothing while charging)"
        else pf ok "battery: not charging (${AB_BAT##*/})"; fi
        case $AB_CAP in
        NA) pf "$_bl" "battery: capacity not available" ;;
        *) if [ "$AB_CAP" -lt "$BAT_LO" ] || [ "$AB_CAP" -gt "$BAT_HI" ]; then
                pf "$_bl" "battery: ${AB_CAP}% is outside ${BAT_LO}-${BAT_HI}% (BAT_LO/BAT_HI): battery figures wouldn't compare"
            else pf ok "battery: ${AB_CAP}%"; fi ;;
        esac
    fi
    AB_TEMP0=$(ab_max_temp_c)
    if [ "$AB_TEMP0" -le -1000 ]; then pf WARN "temperature: no thermal_zone*/temp: throttling can't be told"
    elif [ "$AB_TEMP0" -ge "$START_MAX_C" ]; then pf FAIL "temperature: ${AB_TEMP0} C, a run starts under ${START_MAX_C} C (WAIT_COOL=1 waits)"
    else pf ok "temperature: ${AB_TEMP0} C"; fi
    AB_WIFI=off
    ab_rd _w "$SYS/class/net/wlan0/operstate"
    { [ "$_w" != NA ] && [ "$_w" != down ]; } || [ -n "$(ab_pids wpa_supplicant)" ] && AB_WIFI=on
    if [ "$AB_WIFI" = on ] && [ "${WIFI_OK:-0}" != 1 ]; then
        pf FAIL "Wi-Fi is on: turn it off (Settings > Network), or DETACH=1 WIFI_DOWN=1, or WIFI_OK=1 to run with it on in every arm"
    else pf ok "Wi-Fi: $AB_WIFI"; fi
    AB_BT=off
    { [ -d "$SYS/class/bluetooth/hci0" ] || [ -n "$(ab_pids bluetoothd)" ]; } && AB_BT=on
    if [ "$AB_BT" = on ]; then pf FAIL "Bluetooth is on: turn it off in Settings"; else pf ok "Bluetooth: off"; fi
    # the brightness: the same for every run of an experiment (the first run's is kept as the reference)
    AB_BRIGHT=; _ref=
    for _b in "$SYS"/class/backlight/*; do
        [ -d "$_b" ] || continue
        ab_rd _v "$_b/brightness"; ab_rd _m "$_b/max_brightness"
        AB_BRIGHT="$AB_BRIGHT ${_b##*/}=$_v/$_m"
    done
    AB_BRIGHT=${AB_BRIGHT# }
    if [ -e "$RUN/dim" ]; then pf FAIL "the panels are dimmed: press a button first, so the brightness read is the real one"
    elif [ -n "$AB_BRIGHT" ]; then
        _ref="$AB_OUT_ROOT/$AB_EXP/brightness.ref"
        if [ -f "$_ref" ] && [ "$(cat "$_ref")" != "$AB_BRIGHT" ]; then
            pf FAIL "brightness: $AB_BRIGHT, but this experiment's first run had $(cat "$_ref"): set it back"
        else
            pf ok "brightness: $AB_BRIGHT"
        fi
    else pf WARN "brightness: no backlight found"; fi
    if [ -e "$RUN/recording" ] && [ "${AB_RECORDER_OK:-0}" != 1 ]; then
        pf WARN "the flight recorder is on: it reads the touchscreen every 0.2 s (bananad's wake-ups); off is better"
    fi
    if [ "${AB_IN_MENU:-1}" = 1 ] && [ "$DRY" != 1 ]; then
        _g=
        for _n in bananafront bananads retroarch drastic; do [ -n "$(ab_pids "$_n")" ] && _g="$_g $_n"; done
        if [ -n "$_g" ]; then pf FAIL "a game is running ($_g ): start from the menu"; else pf ok "in the menu"; fi
    fi
    if [ -z "$AB_BUILD_ID" ]; then pf WARN "build: unknown"; else pf ok "build: $(sed -n 's/^version=//p' "$AB_DIR/build.txt") ($AB_BUILD_ID), board ${AB_BOARD:-NA}"; fi
    pf ok "clock: $AB_CLOCK"
    if [ "$_fail" = 1 ]; then
        if [ "$FORCE" = 1 ]; then ab_say "pre-flight failed: going on anyway (FORCE=1; the run is marked forced)"; AB_FORCED=1
        else ab_say "pre-flight failed: fix the FAIL lines above, or FORCE=1 to run anyway"; return 1; fi
    fi
    # (the first run's brightness becomes the reference only once its pre-flight passed: a run refused, or forced
    # through, doesn't set it)
    if [ "$_fail" = 0 ] && [ -n "$AB_BRIGHT" ] && [ -n "$_ref" ] && [ ! -f "$_ref" ]; then
        printf '%s\n' "$AB_BRIGHT" > "$_ref"
    fi
    return 0
}

# ---- the clock pinned (CPU-time arms) ------------------------------------------------------------------------------

# ab_pin [kHz]: the "performance" governor with min = max = the highest available clock at or under PIN_KHZ (default
# 1416000: under the top clocks, so a 1-5 minute run doesn't heat into throttling). utime+stime only compare at a
# fixed clock: schedutil, banana-perf's game profiles and BananaDS's governor move it with the load. Put back at exit.
# A game's start runs banana-perf again, so pin after the game is up.
ab_pin() {
    _want=${1:-${PIN_KHZ:-1416000}}
    [ "$DRY" = 1 ] && [ "$SYS" = /sys ] && { ab_say "(DRY) would pin the CPU clock"; return 0; }
    [ -w "$CPUF/scaling_max_freq" ] || { ab_say "pin: $CPUF not writable: CPU clock not pinned"; return 1; }
    ab_rd _fr "$CPUF/scaling_available_frequencies"
    _best=0
    for _f in $_fr; do [ "$_f" -le "$_want" ] && [ "$_f" -gt "$_best" ] && _best=$_f; done
    [ "$_best" -gt 0 ] || _best=$_want
    if [ -z "$AB_PIN_SAVED" ]; then
        ab_rd _g "$CPUF/scaling_governor"; ab_rd _mn "$CPUF/scaling_min_freq"; ab_rd _mx "$CPUF/scaling_max_freq"
        AB_PIN_SAVED="$_g $_mn $_mx"
        # (journaled, so kill -9 doesn't leave the clock pinned until the next boot; the run's end replays it)
        ab_j_open
        ab_j_line pin "$_g" "$_mn $_mx"
    fi
    echo performance > "$CPUF/scaling_governor" 2>/dev/null
    # (min first down, then max, then min up: a max under the current min is refused)
    ab_rd _lo "$CPUF/cpuinfo_min_freq"
    [ "$_lo" != NA ] && echo "$_lo" > "$CPUF/scaling_min_freq" 2>/dev/null
    echo "$_best" > "$CPUF/scaling_max_freq" 2>/dev/null
    echo "$_best" > "$CPUF/scaling_min_freq" 2>/dev/null
    AB_PIN_KHZ=$_best
    echo "pinned_khz=$_best" >> "$AB_DIR/meta.txt"
    ab_say "CPU clock pinned at $((_best / 1000)) MHz"
}
# (in the middle of a run, E6 before quitting the game; the journal's pin line does it again at the end: the same)
ab_unpin() {
    [ -n "$AB_PIN_SAVED" ] || return 0
    ab_unpin_to $AB_PIN_SAVED
    AB_PIN_SAVED=
}
# ab_unpin_to <governor> <min kHz> <max kHz>
ab_unpin_to() {
    case "$2$3" in *[!0-9]*|'') ab_say "pin: bad limits '$2' '$3': the clock left as it is"; return 1 ;; esac
    ab_rd _lo "$CPUF/cpuinfo_min_freq"
    [ "$_lo" != NA ] && echo "$_lo" > "$CPUF/scaling_min_freq" 2>/dev/null
    echo "$3" > "$CPUF/scaling_max_freq" 2>/dev/null
    echo "$2" > "$CPUF/scaling_min_freq" 2>/dev/null
    echo "$1" > "$CPUF/scaling_governor" 2>/dev/null
    ab_say "CPU clock back to $1 $(($2 / 1000))-$(($3 / 1000)) MHz"
}

# ---- the sampler (once a second, in the background) ---------------------------------------------------------------

ab_sampler() {
    _zones=; _hdr=
    for _z in "$SYS"/class/thermal/thermal_zone*; do
        [ -r "$_z/temp" ] || continue
        _zones="$_zones $_z"; ab_rd _t "$_z/type"; _hdr="$_hdr,temp_${_z##*zone}_${_t}"
    done
    _cools=
    for _c in "$SYS"/class/thermal/cooling_device*; do
        ab_rd _t "$_c/type"
        case $_t in *cpufreq*|*cpu*|*gpu*|*devfreq*) _cools="$_cools $_c" ;; esac
    done
    _gpu=
    for _g in "$SYS"/class/devfreq/*; do case $_g in *gpu*) _gpu=$_g; break ;; esac; done
    echo "mono_ms,uptime_s,phase,cpu_cur_khz,cpu_max_khz,gpu_cur_hz,cool_max,bat_cap,bat_ua,bat_uv,bat_status,charger$_hdr" > "$AB_DIR/samples.csv"
    while [ ! -e "$AB_DIR/.stop" ] && kill -0 "$AB_PARENT" 2>/dev/null; do
        ab_now_ms
        read -r _up _rest < "$PROC/uptime"
        ab_rd _ph "$AB_DIR/.phase"
        ab_rd _cur "$CPUF/scaling_cur_freq"; ab_rd _max "$CPUF/scaling_max_freq"
        _gf=NA; [ -n "$_gpu" ] && ab_rd _gf "$_gpu/cur_freq"
        _cm=0
        for _c in $_cools; do ab_rd _s "$_c/cur_state"; case $_s in *[!0-9]*|'') ;; *) [ "$_s" -gt "$_cm" ] && _cm=$_s ;; esac; done
        _cap=NA; _ua=NA; _uv=NA; _st=NA
        if [ -n "$AB_BAT" ]; then
            ab_rd _cap "$AB_BAT/capacity"
            # (the rk817's gauge may have only the averages: bananad reads _now and falls back to _avg)
            ab_rd _ua "$AB_BAT/current_now"; [ "$_ua" = NA ] && ab_rd _ua "$AB_BAT/current_avg"
            ab_rd _uv "$AB_BAT/voltage_now"; [ "$_uv" = NA ] && ab_rd _uv "$AB_BAT/voltage_avg"
            ab_rd _st "$AB_BAT/status"
        fi
        _ch=0; ab_charger_online && _ch=1
        _tl=
        for _z in $_zones; do ab_rd _t "$_z/temp"; _tl="$_tl,$_t"; done
        echo "$AB_NOW,$_up,$_ph,$_cur,$_max,$_gf,$_cm,$_cap,$_ua,$_uv,$_st,$_ch$_tl" >> "$AB_DIR/samples.csv"
        sleep "${AB_SAMPLE_S:-1}"
    done
}

# ab_word <var>: the thread name in var as one word (blanks to _, none at the ends), with builtins only (no fork per
# thread per snapshot)
ab_word() {
    eval "_aw=\$$1"
    while :; do case $_aw in [[:blank:]]*) _aw=${_aw#?} ;; *[[:blank:]]) _aw=${_aw%?} ;; *) break ;; esac; done
    _awo=
    while :; do
        case $_aw in
        *[[:blank:]]*) _awh=${_aw%%[[:blank:]]*}; _awo="$_awo${_awh}_"; _aw=${_aw#*[[:blank:]]}
                   while :; do case $_aw in [[:blank:]]*) _aw=${_aw#?} ;; *) break ;; esac; done ;;
        *) _awo="$_awo$_aw"; break ;;
        esac
    done
    [ -n "$_awo" ] || _awo=?
    eval "$1=\$_awo"
}

# ---- the counters at a phase's ends -------------------------------------------------------------------------------

# ab_snap <label>: per thread of each named process (tasks.txt: proc pid tid name vcsw nvcsw run_ns wait_ns slices),
# per process (stat.txt: utime stime in ticks, threads; mem.txt: smaps_rollup's Rss, Pss, Private_Dirty in kB), and
# the system's (cpuidle, time_in_state, the GPU's trans_stat, /proc/interrupts, /proc/stat)
ab_snap() {
    _d="$AB_DIR/snap/$1"
    mkdir -p "$_d"
    ab_now_ms; echo "$AB_NOW" > "$_d/t"
    # (the system's counters first, next to the time just read: the threads' loop below takes a while with many)
    : > "$_d/cpuidle.txt"
    for _c in "$SYS"/devices/system/cpu/cpu[0-9]*; do
        for _s in "$_c"/cpuidle/state*; do
            [ -r "$_s/usage" ] || continue
            ab_rd _n "$_s/name"; ab_rd _u "$_s/usage"; ab_rd _tm "$_s/time"
            echo "${_c##*/} ${_s##*/} $_n $_u $_tm" >> "$_d/cpuidle.txt"
        done
    done
    cat "$CPUF/stats/time_in_state" > "$_d/tis.txt" 2>/dev/null
    : > "$_d/gpu.txt"
    for _g in "$SYS"/class/devfreq/*; do case $_g in *gpu*) cat "$_g/trans_stat" > "$_d/gpu.txt" 2>/dev/null; break ;; esac; done
    cat "$PROC/interrupts" > "$_d/irq.txt" 2>/dev/null
    grep '^cpu ' "$PROC/stat" > "$_d/cpustat.txt" 2>/dev/null
    : > "$_d/tasks.txt"; : > "$_d/stat.txt"; : > "$_d/mem.txt"
    for _pn in $AB_PROCS; do
        for _pid in $(ab_pids "$_pn"); do
            [ -d "$PROC/$_pid" ] || continue
            for _t in "$PROC/$_pid"/task/*; do
                [ -r "$_t/status" ] || continue
                _nm=?; _vc=0; _nc=0
                while IFS= read -r _l; do
                    case $_l in
                    Name:*) _nm=${_l#Name:}; ab_word _nm ;;
                    voluntary_ctxt_switches:*) set -- $_l; _vc=$2 ;;
                    nonvoluntary_ctxt_switches:*) set -- $_l; _nc=$2 ;;
                    esac
                done < "$_t/status"
                _ss="NA NA NA"; [ -r "$_t/schedstat" ] && read -r _ss < "$_t/schedstat"
                echo "$_pn $_pid ${_t##*/} $_nm $_vc $_nc $_ss" >> "$_d/tasks.txt"
            done
            if read -r _l < "$PROC/$_pid/stat" 2>/dev/null; then
                set -- ${_l##*) }
                echo "$_pn $_pid ${12} ${13} ${18}" >> "$_d/stat.txt"
            fi
            _rss=NA; _pss=NA; _pd=NA
            if [ -r "$PROC/$_pid/smaps_rollup" ]; then
                while read -r _k _v _u; do
                    case $_k in Rss:) _rss=$_v ;; Pss:) _pss=$_v ;; Private_Dirty:) _pd=$_v ;; esac
                done < "$PROC/$_pid/smaps_rollup"
            fi
            echo "$_pn $_pid $_rss $_pss $_pd" >> "$_d/mem.txt"
        done
    done
    return 0
}

# the logs whose lines a phase is cut out of by line number: banana-ui's (no times on its lines)
ab_ui_log() {
    if [ -f "$DATA/banana/logs/banana-ui.log" ]; then echo "$DATA/banana/logs/banana-ui.log"; else echo "$RUN/banana-ui.log"; fi
}
ab_lines() { if [ -f "$1" ]; then wc -l < "$1" | tr -d ' '; else echo 0; fi; }

# ab_mark <phase> start|end: the counters, the time on both clocks and banana-ui's log length; the sampler's lines
# carry the phase in between
ab_mark() {
    ab_snap "$1.$2"
    read -r _up _rest < "$PROC/uptime"
    echo "$1 $2 $AB_NOW $_up $(ab_lines "$(ab_ui_log)")" >> "$AB_DIR/markers.txt"
    if [ "$2" = start ]; then echo "$1" > "$AB_DIR/.phase"; else echo - > "$AB_DIR/.phase"; fi
}

# ab_win <phase> <column>: the phase's start and end on one clock (3: the kit's ms, 4: /proc/uptime's seconds)
ab_win() {
    awk -v p="$1" -v c="$2" '$1 == p && $2 == "start" { s = $c } $1 == p && $2 == "end" { e = $c } END { if (s != "" && e != "") print s, e }' \
        "$AB_DIR/markers.txt"
}

# ab_phase <name> <seconds> <instruction>: the cue, then the phase measured for that long
ab_phase() {
    ab_cue "$3 ($2 s)"
    ab_mark "$1" start
    ab_wait "$2"
    ab_mark "$1" end
}

# ---- games, launched and quit through the menu's own testing files -----------------------------------------------

# ab_launch <rom> <process name> <system words>: the game started as A on it in the library would start it (banana-ui
# reads /run/banana/launch, main.cpp), or the person asked to start it; 0 once the process runs
ab_launch() {
    if [ "$DRY" = 1 ]; then ab_say "(DRY) would start $1"; return 0; fi
    if [ -n "$1" ]; then
        [ -f "$1" ] || ab_die "no file $1"
        printf '%s\n' "$1" > "$RUN/launch.ab.tmp" && mv -f "$RUN/launch.ab.tmp" "$RUN/launch"
        ab_say "starting $1 through the menu"
    else
        ab_cue "start the $3 game from the menu now (the same game and the same spot every run)"
    fi
    if ab_wait_proc "$2" 120; then AB_GAME=$(ab_running "$2"); ab_say "$AB_GAME is running"; echo "game_process=$AB_GAME" >> "$AB_DIR/meta.txt"; return 0; fi
    ab_die "none of $2 started within 2 minutes"
}
# ab_quit_game: BananaFront and RetroArch through the game panel's pipe (QUIT, as tools/stress-roms' devrun does),
# BananaDS by SIGTERM (it writes its resume state and the save, docs/SETTINGS.md); else the person asked
ab_quit_game() {
    [ "$DRY" = 1 ] && { ab_say "(DRY) would quit the game"; return 0; }
    for _n in bananafront retroarch; do
        if [ -n "$(ab_pids $_n)" ] && [ -p "$RUN/retroarch.cmd" ]; then
            timeout 3 sh -c "echo QUIT > '$RUN/retroarch.cmd'" 2>/dev/null
            ab_wait_gone $_n 20 && { ab_say "$_n quit"; return 0; }
        fi
    done
    if [ -n "$(ab_pids bananads)" ]; then
        kill -TERM $(ab_pids bananads) 2>/dev/null
        ab_wait_gone bananads 30 && { ab_say "bananads quit"; return 0; }
    fi
    ab_cue "quit the game now (back to the menu)"
    for _n in bananafront retroarch bananads; do ab_wait_gone $_n 120; done
}

# ab_bananad_conf <key = value lines>: bananad's settings for this run only (/data/banana/bananad.conf, read after
# /etc's: later lines win), bananad told to read them again (SIGHUP); journaled, so the card's file goes back at the
# run's end, or at the next run or restore.sh after a power cut (bananad told again then)
ab_bananad_conf() {
    _bc="$DATA/banana/bananad.conf"
    if [ "$AB_CHANGES" = 1 ]; then
        ab_j_file "$_bc"
        ab_j_post hup-bananad
        { [ -f "$_bc" ] && cat "$_bc"; printf '\n# tools/ab (this run only; put back at its end)\n%s\n' "$1"; } > "$_bc.ab-tmp" && mv -f "$_bc.ab-tmp" "$_bc"
        [ "$DRY" = 1 ] || kill -HUP $(ab_pids bananad) 2>/dev/null
    fi
    ab_say "bananad for this run: $(printf '%s' "$1" | tr '\n' ';')"
}

# ab_bananads_env <KEY=value lines>: BananaDS's settings for this run only, through the file run-bananads exports
# (/data/banana/bananads.env, kv_export BANANADS_); journaled as above. (A BANANADS_KMS_INPUT left behind would have
# every later BananaDS game play E8's script: the journal is what stops that surviving a power cut.)
ab_bananads_env() {
    _be="$DATA/banana/bananads.env"
    if [ "$AB_CHANGES" = 1 ]; then
        ab_j_file "$_be"
        { [ -f "$_be" ] && cat "$_be"; printf '%s\n' "$1"; } > "$_be.ab-tmp" && mv -f "$_be.ab-tmp" "$_be"
    fi
    ab_say "BananaDS for this run: $(printf '%s' "$1" | tr '\n' ' ')"
}

# ab_menu_restart: the menu started again (SIGINT: it quits without the shutdown animation; init starts
# banana-ui-session again, which merges systems.conf anew), waited for
ab_menu_restart() {
    [ "$DRY" = 1 ] && { ab_say "(DRY) would restart the menu"; return 0; }
    _old=$(ab_pids banana-ui | head -n 1)
    kill -INT $_old 2>/dev/null
    _n=60
    while [ "$_n" -gt 0 ]; do
        _new=$(ab_pids banana-ui | head -n 1)
        [ -n "$_new" ] && [ "$_new" != "$_old" ] && break
        sleep 0.5 2>/dev/null || sleep 1; _n=$((_n - 1))
    done
    sleep 8
    ab_say "menu restarted"
}

# ---- the metrics ----------------------------------------------------------------------------------------------------

# one phase's numbers from its two snapshots: phase.<proc>.<what> and phase.sys/idle/irq.<what>
AB_AWK_SNAP='
function base(f,   n, a) { n = split(f, a, "/"); return a[n] }
function side(f) { return index(f, S "/") == 1 ? 0 : 1 }
FNR == 1 { fb = base(FILENAME); sd = side(FILENAME); hdr = 1 }
fb == "tasks.txt" {
    k = $1 " " $2 " " $3
    if (sd == 0) { v0[k] = $5; n0[k] = $6; r0[k] = $7; s0[k] = $9; seen0[k] = 1; next }
    p = $1; seen1[k] = 1
    dv = $5 - (k in seen0 ? v0[k] : 0); dn = $6 - (k in seen0 ? n0[k] : 0)
    dr = ($7 ~ /^[0-9]+$/) ? $7 - (k in seen0 ? r0[k] : 0) : 0
    ds = ($9 ~ /^[0-9]+$/) ? $9 - (k in seen0 ? s0[k] : 0) : 0
    V[p] += dv; N[p] += dn; R[p] += dr; SL[p] += ds; TH[p]++; procs[p] = 1
    if (dv > TOPV[p]) { TOPV[p] = dv; TOPN[p] = $4 }
    next
}
fb == "stat.txt" {
    k = $1 " " $2
    if (sd == 0) { u0[k] = $3 + $4; st0[k] = 1; next }
    C[$1] += $3 + $4 - (k in st0 ? u0[k] : 0); procs[$1] = 1; next
}
fb == "mem.txt" { if (sd == 1) { if ($4 ~ /^[0-9]+$/) PSS[$1] += $4; if ($5 ~ /^[0-9]+$/) PD[$1] += $5 }; next }
fb == "cpuidle.txt" {
    k = $3; cpus[$1] = 1
    if (sd == 0) { iu[k] -= $4; it[k] -= $5 } else { iu[k] += $4; it[k] += $5; inames[k] = 1 }
    next
}
fb == "tis.txt" { if (sd == 0) t0[$1] = $2; else { dt = $2 - t0[$1]; TW += dt * $1; TT += dt }; next }
fb == "gpu.txt" {
    l = $0; gsub(/\*/, " ", l); m = split(l, a, " ")
    if (m < 2 || a[1] !~ /^[0-9]+:$/) next
    f = a[1]; sub(/:$/, "", f); tm = a[m]
    if (sd == 0) g0[f] = tm; else { dt = tm - g0[f]; GW += dt * f; GT += dt }
    next
}
fb == "irq.txt" {
    if (hdr) { ncol = NF; hdr = 0; next }
    k = $1; sub(/:$/, "", k); s = 0
    for (i = 2; i <= ncol + 1 && i <= NF; i++) { if ($i ~ /^[0-9]+$/) s += $i; else break }
    nm = ""; for (j = i; j <= NF; j++) nm = nm (nm == "" ? "" : "_") $j
    if (sd == 0) q0[k] = s; else { d = s - q0[k]; if (d > 0) { Q[k] = d; QN[k] = nm; QT += d } }
    next
}
fb == "cpustat.txt" {
    t = 0; for (i = 2; i <= NF; i++) t += $i; idl = $5 + $6
    if (sd == 0) { ct0 = t; ci0 = idl } else { ct1 = t; ci1 = idl }
    next
}
END {
    if (dur <= 0) dur = 1
    printf "%s.duration_s=%.1f\n", P, dur
    # threads there at the start and gone at the end: their wake-ups in the phase are lost (the counters of a thread go with
    # it), so the numbers of the process are low by that much; ab-compare.py flags such a run
    for (k in seen0) if (!(k in seen1)) { split(k, kp, " "); GONE[kp[1]]++; procs_g[kp[1]] = 1 }
    for (p in procs_g) if (!(p in procs)) printf "%s.%s.threads_gone=%d\n", P, p, GONE[p]
    for (p in procs) {
        printf "%s.%s.wakes_per_s=%.3f\n", P, p, V[p] / dur
        printf "%s.%s.nvcsw_per_s=%.3f\n", P, p, N[p] / dur
        printf "%s.%s.cpu_s=%.3f\n", P, p, C[p] / tck
        printf "%s.%s.cpu_pct=%.2f\n", P, p, C[p] / tck / dur * 100
        printf "%s.%s.run_ms=%.1f\n", P, p, R[p] / 1e6
        printf "%s.%s.slices_per_s=%.2f\n", P, p, SL[p] / dur
        printf "%s.%s.threads=%d\n", P, p, TH[p]
        printf "%s.%s.threads_gone=%d\n", P, p, GONE[p] + 0
        if (p in PSS) printf "%s.%s.pss_kb=%d\n", P, p, PSS[p]
        if (p in PD) printf "%s.%s.private_dirty_kb=%d\n", P, p, PD[p]
        if (TOPN[p] != "") printf "%s.%s.top_thread=%s:%.2f/s\n", P, p, TOPN[p], TOPV[p] / dur
    }
    nc = 0; for (c in cpus) nc++
    for (k in inames) {
        nm = k; gsub(/[^A-Za-z0-9_-]/, "_", nm)
        printf "%s.idle.%s.usage_per_s=%.2f\n", P, nm, iu[k] / dur
        if (nc > 0) printf "%s.idle.%s.time_pct=%.2f\n", P, nm, it[k] / (dur * 1e6 * nc) * 100
    }
    if (TT > 0) printf "%s.sys.cpu_mean_mhz=%.0f\n", P, TW / TT / 1000
    if (GT > 0) printf "%s.sys.gpu_mean_mhz=%.0f\n", P, GW / GT / 1e6
    printf "%s.sys.irq_per_s=%.1f\n", P, QT / dur
    if (ct1 > ct0) printf "%s.sys.busy_pct=%.2f\n", P, 100 - (ci1 - ci0) * 100 / (ct1 - ct0)
    # the five busiest interrupt lines
    for (r = 0; r < 5; r++) {
        best = ""; bv = 0
        for (k in Q) if (!(k in done) && Q[k] > bv) { bv = Q[k]; best = k }
        if (best == "") break
        done[best] = 1
        printf "%s.irq.%s_%s.per_s=%.1f\n", P, best, QN[best], bv / dur
    }
}'

# one phase's numbers from the sampler's lines: temperatures, clocks, throttling, the battery (secondary: only with
# no charger and inside the band)
AB_AWK_SAMPLES='
BEGIN { FS = "," }
NR == 1 { for (i = 1; i <= NF; i++) { col[$i] = i; if ($i ~ /^temp_/) tc[++nt] = i }; next }
$col["phase"] != P { next }
{
    n++
    mx = -1000; for (j = 1; j <= nt; j++) { v = $tc[j]; if (v ~ /^-?[0-9]+$/ && v / 1000 > mx) mx = v / 1000 }
    if (mx > tmax) tmax = mx; if (n == 1) tstart = mx
    cur = $col["cpu_cur_khz"]
    if (cur ~ /^[0-9]+$/) { cs += cur; cn++; if (cmin == "" || cur < cmin) cmin = cur; if (pin > 0 && cur == pin) pinok++ }
    if ($col["cool_max"] > 0) cool = 1
    if (pin > 0 && cur ~ /^[0-9]+$/ && cur < pin && mx >= hot) hotlow = 1
    # the max of the policy lowered within the phase: the cpufreq cooling of thermal works through it, also on a cooling
    # device the sampler does not watch, and in the runs that leave the governor alone
    mxk = $col["cpu_max_khz"]
    if (mxk ~ /^[0-9]+$/) { if (mx0 == "") mx0 = mxk; else if (mxk + 0 < mx0 + 0) maxdrop = 1 }
    if ($col["charger"] == 1 || $col["bat_status"] == "Charging") chg = 1
    cap = $col["bat_cap"]; if (n == 1) cap0 = cap
    ua = $col["bat_ua"]; uv = $col["bat_uv"]
    if (ua ~ /^-?[0-9]+$/ && uv ~ /^[0-9]+$/) { if (ua < 0) ua = -ua; bi += ua; bp += ua * uv; bn++ }
}
END {
    if (n == 0) { printf "%s.samples=0\n", P; exit }
    printf "%s.samples=%d\n", P, n
    printf "%s.temp.start_c=%.1f\n%s.temp.max_c=%.1f\n", P, tstart, P, tmax
    if (cn) printf "%s.sys.cpu_cur_mean_mhz=%.0f\n%s.sys.cpu_cur_min_mhz=%.0f\n", P, cs / cn / 1000, P, cmin / 1000
    th = (cool || hotlow || maxdrop) ? 1 : 0
    printf "%s.throttled=%d\n", P, th
    if (maxdrop) printf "%s.cpu_max_dropped=1\n", P
    if (pin > 0) printf "%s.pinned_ok=%d\n", P, (cn > 0 && pinok == cn) ? 1 : 0
    bv = (!chg && bn > 0 && cap0 ~ /^[0-9]+$/ && cap0 >= lo && cap0 <= hi) ? 1 : 0
    printf "%s.batt.valid=%d\n", P, bv
    if (bn > 0) {
        printf "%s.batt.mean_ma=%.1f\n", P, bi / bn / 1000
        printf "%s.batt.mean_mw=%.1f\n", P, bp / bn / 1e9
    }
}'

# ab_phase_metrics <phase>: both of the above for one phase, appended to metrics.txt
ab_phase_metrics() {
    _s=$(awk -v p="$1" '$1 == p && $2 == "start" { print $3 }' "$AB_DIR/markers.txt" | tail -n 1)
    _e=$(awk -v p="$1" '$1 == p && $2 == "end" { print $3 }' "$AB_DIR/markers.txt" | tail -n 1)
    [ -n "$_s" ] && [ -n "$_e" ] || return 0
    _dur=$(awk -v a="$_s" -v b="$_e" 'BEGIN { printf "%.3f", (b - a) / 1000 }')
    _tck=$(getconf CLK_TCK 2>/dev/null); [ -n "$_tck" ] || _tck=100
    _sd="$AB_DIR/snap/$1.start"; _ed="$AB_DIR/snap/$1.end"
    _files=
    for _f in tasks.txt stat.txt mem.txt cpuidle.txt tis.txt gpu.txt irq.txt cpustat.txt; do
        [ -f "$_sd/$_f" ] && [ -f "$_ed/$_f" ] && _files="$_files $_sd/$_f $_ed/$_f"
    done
    # shellcheck disable=SC2086
    awk -v P="$1" -v S="$_sd" -v dur="$_dur" -v tck="$_tck" "$AB_AWK_SNAP" $_files >> "$AB_DIR/metrics.txt"
    awk -v P="$1" -v pin="$AB_PIN_KHZ" -v hot="$HOT_C" -v lo="$BAT_LO" -v hi="$BAT_HI" "$AB_AWK_SAMPLES" \
        "$AB_DIR/samples.csv" >> "$AB_DIR/metrics.txt"
}

# a phase's lines of banana-ui's log (BANANA_FRAME_STATS: "frames: ... gaps ...", "press: X ms to the panels"), cut
# by the line counts at its marks. The image has no switch for BANANA_FRAME_STATS: these lines are only there when the
# menu was started with it (a developer's deploy); otherwise nothing is written.
ab_ui_frame_metrics() {
    _a=$(awk -v p="$1" '$1 == p && $2 == "start" { print $5 }' "$AB_DIR/markers.txt" | tail -n 1)
    _b=$(awk -v p="$1" '$1 == p && $2 == "end" { print $5 }' "$AB_DIR/markers.txt" | tail -n 1)
    [ -n "$_a" ] && [ -n "$_b" ] && [ "$_b" -gt "$_a" ] || return 0
    sed -n "$((_a + 1)),${_b}p" "$(ab_ui_log)" 2>/dev/null | awk -v P="$1" '
        / frames: [0-9]+ in / { for (i = 1; i <= NF; i++) { if ($i == "frames:") fr += $(i + 1); if ($i ~ /^[1-4]\+?:[0-9]+/) { split($i, g, ":"); G[g[1]] += g[2] } } ; n++ }
        / press: [0-9.]+ ms to the panels/ { for (i = 1; i <= NF; i++) if ($i == "press:") { ps += $(i + 1); pn++ } }
        END {
            if (n) { printf "%s.ui.frames=%d\n", P, fr; printf "%s.ui.gaps_2plus=%d\n", P, G["2"] + G["3"] + G["4+"] }
            if (pn) printf "%s.ui.press_ms_mean=%.1f\n", P, ps / pn
        }' >> "$AB_DIR/metrics.txt"
}

# BananaFront's --stats file (BANANAFRONT_STATS): "<mono ms> stats fps ... cpu X% dupes D late L ... missed M ...
# (copy c audio a commit m) mhz avg/min", the lines inside a phase (by the kit's clock, if it is the monotonic one)
ab_bf_stats_metrics() {
    [ -f "$2" ] || return 0
    _s=; _e=
    # (the stats' times are CLOCK_MONOTONIC: a phase is cut by them only when the kit's clock is that one too)
    if [ "$AB_CLOCK" = timer_list ]; then
        _s=$(awk -v p="$1" '$1 == p && $2 == "start" { print $3 }' "$AB_DIR/markers.txt" | tail -n 1)
        _e=$(awk -v p="$1" '$1 == p && $2 == "end" { print $3 }' "$AB_DIR/markers.txt" | tail -n 1)
    fi
    awk -v P="$1" -v s="$_s" -v e="$_e" '
        $2 != "stats" { next }
        s != "" && ($1 < s || $1 > e) { next }
        {
            n++
            for (i = 3; i < NF; i++) {
                v = $(i + 1)
                if ($i == "fps") fps += v
                else if ($i == "cpu") { sub(/%/, "", v); cpu += v }
                else if ($i == "dupes") du += v
                else if ($i == "late") la += v
                else if ($i == "underruns") un += v
                else if ($i == "missed") mi += v
                else if ($i == "(copy") co += v
                else if ($i == "commit") { sub(/\)/, "", v); cm += v }
                else if ($i == "mhz") { split(v, m, "/"); mh += m[1] }
            }
        }
        END {
            if (!n) exit
            printf "%s.bf.windows=%d\n%s.bf.fps=%.2f\n%s.bf.cpu_pct=%.1f\n", P, n, P, fps / n, P, cpu / n
            printf "%s.bf.dupes=%d\n%s.bf.late=%d\n%s.bf.missed=%d\n%s.bf.underruns=%d\n", P, du, P, la, P, mi, P, un
            printf "%s.bf.copy_ms=%.3f\n%s.bf.commit_ms=%.3f\n%s.bf.mhz=%.0f\n", P, co / n, P, cm / n, P, mh / n
        }' "$2" >> "$AB_DIR/metrics.txt"
}

# ---- a run's start and end -----------------------------------------------------------------------------------------

# ab_begin <experiment> <arm> <run> <minutes> <title>: the arguments checked, the folder made, the pre-flight, the
# sampler started. Prints how long the run takes first.
ab_begin() {
    AB_EXP=$1; AB_ARM=$2; AB_RUN=$3
    case $AB_ARM in A|B) ;; *) echo "usage: sh ${0##*/} A|B <run number>   (A: the main build, B: the experimental one)" >&2; exit 1 ;; esac
    case $AB_RUN in ''|*[!0-9]*) echo "usage: sh ${0##*/} A|B <run number>" >&2; exit 1 ;; esac
    printf '\n%s %s, arm %s, run %s: takes about %s minutes\n%s\n\n' "$AB_EXP" "$5" "$AB_ARM" "$AB_RUN" "$4" "${AB_PLAN:-}" 2>/dev/null
    # DETACH=1: the rest runs on with the SSH session gone (Wi-Fi off for the measurement): started again in the
    # background with hangups ignored, after START_DELAY seconds (default 60) to put the handheld down
    if [ "${DETACH:-0}" = 1 ] && [ -z "$AB_DETACHED" ] && [ "$DRY" != 1 ]; then
        mkdir -p "$AB_OUT_ROOT/$AB_EXP"
        _log="$AB_OUT_ROOT/$AB_EXP/detached-$AB_ARM-$AB_RUN.log"
        echo "detached: starting in ${START_DELAY:-60} s; the log is $_log (the run's folder holds the rest)"
        [ "${WIFI_DOWN:-0}" = 1 ] && echo "Wi-Fi goes off before the run and comes back on after it (WIFI_DOWN=1)"
        AB_DETACHED=1 nohup sh "$0" "$AB_ARM" "$AB_RUN" ${AB_MODE:+"$AB_MODE"} > "$_log" 2>&1 < /dev/null &
        exit 0
    fi
    # (an SSH session that drops while the run puts things back must not kill it on the next line it prints)
    trap '' PIPE
    AB_PARENT=$$
    # what a run before this one changed and never put back (the battery out, kill -9): put back first
    if [ -f "$AB_J" ]; then
        ab_say "a run before this one didn't end and left changes: putting them back first ($AB_J)"
        ab_journal_replay
        case $? in
        0) ;;
        2) ab_die "another A/B run is going (pid $_jo): one at a time" ;;
        *) ab_die "the changes of a run before this one couldn't all be put back: see above, then sh restore.sh" ;;
        esac
        AB_REPLAYED=1
    fi
    if [ -n "$AB_DETACHED" ]; then
        export AB_DETACHED
        sleep "${START_DELAY:-60}"
        if [ "${WIFI_DOWN:-0}" = 1 ] && [ -x "$LAUNCHERS/wifi" ]; then
            ab_j_post wifi-up
            "$LAUNCHERS/wifi" down >/dev/null 2>&1
            sleep 3
        fi
    fi
    AB_DIR="$AB_OUT_ROOT/$AB_EXP/$AB_ARM-$AB_RUN-$(date +%Y%m%d-%H%M%S)"
    mkdir -p "$AB_DIR/snap" || { echo "can't make $AB_DIR" >&2; exit 2; }
    : > "$AB_DIR/console.txt"; : > "$AB_DIR/markers.txt"; : > "$AB_DIR/metrics.txt"; : > "$AB_DIR/checks.txt"
    echo - > "$AB_DIR/.phase"
    ab_clock_init
    ab_build_info
    trap 'ab_end_trap' EXIT
    trap 'AB_ABORTED=1; exit 130' INT TERM
    [ -z "$AB_DETACHED" ] && trap 'AB_ABORTED=1; exit 129' HUP
    ab_say "results: $AB_DIR"
    if [ "${WAIT_COOL:-0}" = 1 ]; then
        _n=0
        while [ "$(ab_max_temp_c)" -ge "$START_MAX_C" ] && [ "$_n" -lt 90 ]; do
            [ $((_n % 6)) -eq 0 ] && ab_say "waiting to cool under ${START_MAX_C} C: $(ab_max_temp_c) C"
            sleep 10; _n=$((_n + 1))
        done
    fi
    ab_preflight || { AB_PREFLIGHT_FAILED=1; exit 3; }
    {
        echo "exp=$AB_EXP"; echo "arm=$AB_ARM"; echo "run=$AB_RUN"; echo "mode=${AB_MODE:-}"
        echo "started=$(date +%Y-%m-%dT%H:%M:%S)"; echo "board=${AB_BOARD:-NA}"; echo "build_id=$AB_BUILD_ID"
        echo "clock=$AB_CLOCK"; echo "kit=$AB_KIT_VERSION"; echo "dry=$DRY"; echo "forced=${AB_FORCED:-0}"
        echo "wifi=$AB_WIFI"; echo "bt=$AB_BT"; echo "brightness=$AB_BRIGHT"; echo "capacity_start=$AB_CAP"
        echo "temp_start_c=$AB_TEMP0"; echo "replayed_journal=${AB_REPLAYED:-0}"
    } >> "$AB_DIR/meta.txt"
    ab_sampler &
    AB_SAMPLER=$!
    return 0
}

ab_end_trap() {
    _rc=$?
    # (a second Ctrl-C, a TERM or the SSH session's hangup while things are put back would end the script half way)
    trap '' INT TERM HUP
    [ -n "$AB_SAMPLER" ] && { : > "$AB_DIR/.stop"; kill "$AB_SAMPLER" 2>/dev/null; wait "$AB_SAMPLER" 2>/dev/null; AB_SAMPLER=; }
    for _fn in $AB_EXIT_FNS; do "$_fn"; done
    AB_EXIT_FNS=
    # every file the run changed, the clock, the menu, Wi-Fi: from the journal
    if [ -f "$AB_J" ]; then
        if ab_journal_replay; then [ -n "$AB_DIR" ] && echo "restored=1" >> "$AB_DIR/meta.txt" 2>/dev/null
        else [ -n "$AB_DIR" ] && echo "restored=0" >> "$AB_DIR/meta.txt" 2>/dev/null; [ "$_rc" = 0 ] && _rc=4; fi
    fi
    if [ -n "$AB_DIR" ] && [ -f "$AB_DIR/meta.txt" ]; then
        if [ -n "$AB_ABORTED" ] || [ -z "$AB_FINISHED" ]; then
            echo "complete=0" >> "$AB_DIR/meta.txt"
            [ -z "$AB_PREFLIGHT_FAILED" ] && ab_say "the run did not finish: ab-compare.py leaves it out"
        fi
    fi
    rm -f "$AB_DIR/.stop" "$AB_DIR/.phase" 2>/dev/null
    exit $_rc
}

# ab_finish: the sampler stopped, every phase's metrics, the script's own (ab_extra, if it defines one), validity,
# summary.txt printed
ab_finish() {
    : > "$AB_DIR/.stop"
    [ -n "$AB_SAMPLER" ] && { wait "$AB_SAMPLER" 2>/dev/null; AB_SAMPLER=; }
    for _p in $(awk '$2 == "start" { print $1 }' "$AB_DIR/markers.txt"); do
        ab_phase_metrics "$_p"
        ab_ui_frame_metrics "$_p"
    done
    command -v ab_extra >/dev/null 2>&1 && ab_extra
    sed -n 's/^\([a-z_0-9]*\)=\(.*\)$/check.\1=\2/p' "$AB_DIR/checks.txt" >> "$AB_DIR/metrics.txt"
    _th=$(grep -c '\.throttled=1$' "$AB_DIR/metrics.txt")
    _valid=1; _why=
    [ "$_th" -gt 0 ] && { _valid=0; _why="throttled"; }
    [ "${AB_FORCED:-0}" = 1 ] && _why="${_why:+$_why, }forced"
    { echo "throttled_phases=$_th"; echo "valid=$_valid"; echo "complete=1"; echo "ended=$(date +%Y-%m-%dT%H:%M:%S)"; } >> "$AB_DIR/meta.txt"
    {
        echo "$AB_EXP arm $AB_ARM run $AB_RUN  $(sed -n 's/^version=//p' "$AB_DIR/build.txt") build $AB_BUILD_ID  board ${AB_BOARD:-NA}"
        if [ "$_valid" = 1 ]; then echo "valid${_why:+ ($_why)}"; else echo "NOT VALID: $_why (thrown out by ab-compare.py; let it cool and run it again)"; fi
        # (per phase: its length, each running process's wake-ups, CPU and PSS, the system's, then the experiment's own)
        grep -E '\.(duration_s|wakes_per_s|cpu_s|pss_kb|busy_pct|cpu_mean_mhz|gpu_mean_mhz|irq_per_s|max_c|mean_mw|valid|throttled|pinned_ok|cpu_pct_x_mhz|wakes_per_min|wakes_per_min_net|stayed)=|^(launch|boot|saves|base|lat|check)\.|\.(bf|bds|touch|ui)\.' \
            "$AB_DIR/metrics.txt" | sort -u
    } > "$AB_DIR/summary.txt"
    AB_FINISHED=1
    ab_out ""
    cat "$AB_DIR/summary.txt" 2>/dev/null
    ab_out ""
    ab_out "results: $AB_DIR"
}
