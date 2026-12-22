#!/bin/sh
# The player script (Settings > System > Players) with real bind mounts, on a made-up card in a mount namespace of its own
# (as root, or as a user where user namespaces are allowed; skipped, and said, where neither is)
cd "$(dirname "$0")/../.." || exit 1
if [ -z "$PLAYER_TEST_NS" ]; then
    export PLAYER_TEST_NS=1
    if unshare -m true 2>/dev/null; then exec unshare -m sh "$0"; fi
    if unshare -rm true 2>/dev/null; then exec unshare -rm sh "$0"; fi
    echo "player-test: SKIPPED (no mount namespaces here)"; exit 0
fi
mount --make-rprivate / 2>/dev/null
T=$(mktemp -d); passed=0 failed=0
trap 'umount "$T"/data/saves "$T"/data/states "$T"/data/drastic/* "$T"/data/banana/nds-saves 2>/dev/null; rm -rf "$T"' EXIT
check() { if [ "$1" = "$2" ]; then passed=$((passed + 1)); echo "  ok: $3"; else failed=$((failed + 1)); echo "  FAIL: $3 (got '$1', want '$2')"; fi; }
D=$T/data; mkdir -p "$D/banana" "$D/saves/nds" "$D/states" "$D/drastic/backup" "$T/bin" "$T/run"
printf '#!/bin/sh\n[ -e %s/syncing ]\n' "$T" > "$T/bin/pidof"; chmod +x "$T/bin/pidof"
pl() { PATH="$T/bin:$PATH" PLAYER_DATA=$D PLAYER_RUN=$T/run sh system/rootfs/usr/libexec/banana/player "$@" 2>&1; echo "$?"; }
echo owner > "$D/saves/nds/Game.sav"; echo ownerdsv > "$D/drastic/backup/Game.dsv"

echo "player: each one's saves are their own, the owner's never touched"
check "$(pl add Anna)" 0 "a player added"
check "$(pl add anna | head -n 1)" "There is a player anna already." "one name for the card's file system"
for n in "../x" "a/b" "" ".hid" "removed-x" " a" "a name too long"; do
    check "$(pl add "$n" | head -n 1)" "Letters, digits, spaces, - and _ only, 12 at most." "refused: '$n'"
done
check "$(pl use Anna) $(cat "$T/run/player") $(cat "$D/banana/player")" "0 Anna Anna" "picked"
check "$(ls "$D/saves") $(ls "$D/drastic/backup")" " " "Anna starts with no saves"
mkdir -p "$D/saves/nds"; echo anna > "$D/saves/nds/Game.sav"; echo st > "$D/states/Game.state"
check "$(pl use "") $(cat "$D/saves/nds/Game.sav") $(cat "$D/drastic/backup/Game.dsv") $(ls "$D/states")" "0 owner ownerdsv " "the owner's again, as they were"
check "$(ls "$T/run/player" "$D/banana/player" 2>/dev/null)" "" "nobody picked: no file says so"
check "$(cat "$D/players/Anna/saves/nds/Game.sav")" anna "Anna's in Anna's folder on the card"

echo "player: over a restart, and a shutdown"
pl use Anna >/dev/null; check "$(pl off) $(cat "$D/saves/nds/Game.sav") $(cat "$D/banana/player")" "0 owner Anna" "off: uncovered, the choice kept"
check "$(pl boot) $(cat "$D/saves/nds/Game.sav") $(cat "$T/run/player")" "0 anna Anna" "boot: Anna's again"
check "$(pl use Anna; pl use Anna) $(grep -c " $D/saves " /proc/mounts)" "0
0 1" "picked twice: one mount"
pl off >/dev/null; mv "$D/players/Anna" "$T/away"
check "$(pl boot | tail -n 1) $(cat "$D/saves/nds/Game.sav") $(ls "$D/banana/player" 2>/dev/null)" "0 owner " "their folder taken off the card: the owner's"
mv "$T/away" "$D/players/Anna"

echo "player: not under a game or a sync, and a removed one's saves stay"
# (as banana-ui writes it: the pid and when it started)
sleep 30 & echo "$! $(awk '{ print $22 }' /proc/$!/stat)" > "$T/run/game.pid"
check "$(pl use Anna | head -n 1) $(cat "$D/saves/nds/Game.sav")" "A game is running: close it first. owner" "a game running"
kill $!; rm "$T/run/game.pid"; : > "$T/syncing"
check "$(pl use Anna | head -n 1)" "The home server's sync is running: try again when it is done." "a sync running"
rm "$T/syncing"; pl use Anna >/dev/null
check "$(pl remove Anna) $(cat "$D/saves/nds/Game.sav") $(cat "$D"/players/removed-Anna-*/saves/nds/Game.sav)" "0 owner anna" "removed while picked: the owner's back, Anna's kept"
check "$(pl use Anna | head -n 1)" "There is no player Anna on the card." "and can't be picked any more"
# a folder that can't be covered (here states is a file): nothing half done
pl add Ben >/dev/null; rmdir "$D/states"; : > "$D/states"
check "$(pl use Ben | head -n 1) $(cat "$D/saves/nds/Game.sav") $(ls "$T/run")" "Ben's folders couldn't be opened: the owner's saves are in use. owner " "one folder failing: all the owner's"
echo "player-test: $passed passed, $failed failed"
[ $failed = 0 ]
