# Settings > System > Players, sourced by run.sh once per panel size ($size, $OUT, $HERE and $fail are its): the image's own
# player script on a card of its own, with mount and umount stood in for (system/tests/player-test.sh has the real ones).
# A player added, picked and removed; a name the script refuses; and Parental controls for the other players only.
PLR=$OUT/pl-$size; plog=$OUT/$size-players.log; : > "$plog"
"$HERE/tests/fixture.sh" "$PLR" >/dev/null
mkdir -p "$PLR/bin" "$PLR/run"
printf '#!/bin/sh\nexit 0\n' > "$PLR/bin/mount"; cp "$PLR/bin/mount" "$PLR/bin/umount"
printf '#!/bin/sh\nexit 1\n' > "$PLR/bin/pidof"
# (the card's root is beside data here, as /data is above banana on the handheld: data/.. holds players)
cat > "$PLR/player" <<EOS
#!/bin/sh
PATH="$PLR/bin:\$PATH" PLAYER_DATA="$PLR" PLAYER_RUN="$PLR/run" exec sh "$HERE/../system/rootfs/usr/libexec/banana/player" "\$@"
EOS
chmod +x "$PLR/player" "$PLR"/bin/*; mkdir -p "$PLR/banana"
run_pl() { BANANA_PLAYER="$PLR/player" BANANA_RUN="$PLR/run" "$HERE/banana-ui" --headless "$OUT/$size-" --size $size --assets "$HERE/assets/rnds" \
    --banana "$HERE/assets/banana" --systems "$HERE/../system/rootfs/etc/banana/systems.conf" --roms "$PLR/roms" \
    --data "$PLR/data" --script "$1" 2>> "$plog" || { echo "FAIL $size: banana-ui (players) exited $?"; fail=1; }; }
pis() { [ "$1" = "$2" ] || { echo "FAIL $size: players: $3: '$1', not '$2'"; fail=1; }; }
run_pl "home 0; press start; row Players player_add; press a; type Anna; press start; shot players-added; press right; wait 300; shot players-anna"
pis "$(cat "$PLR/run/player" 2>/dev/null) $(ls "$PLR/players")" "Anna Anna" "added, then picked"
run_pl "home 0; press start; row Players player_add; press a; type a/b; press start; shot players-refused; press select"
pis "$(ls "$PLR/players")" "Anna" "a name that is a path"
# the home server's sync keeps its hands off while Anna plays: said when asked for, not a word by itself
if [ -x "$HERE/banana-sync" ]; then
    rm -f "$PLR/run/sync.status"
    "$HERE/banana-sync" --root "$PLR" --run "$PLR/run" --status "$PLR/run/sync.status" sync --auto quit 2>/dev/null
    pis "$? $(cat "$PLR/run/sync.status" 2>/dev/null)" "2 " "a sync by itself"
    "$HERE/banana-sync" --root "$PLR" --run "$PLR/run" --status "$PLR/run/sync.status" sync 2>/dev/null
    pis "$? $(cut -c1-30 "$PLR/run/sync.status")" "2 error another player is picked:" "a sync asked for"
    pis "$("$HERE/banana-sync" --root "$PLR" --run "$PLR/run" restore x 2>/dev/null | cut -c1-30)" "error another player is picked:" "a kept save put back"
fi
# the controls for the other players: on with Anna, off with the owner
echo "parental = on" >> "$PLR/data/settings.conf"; echo "parental_for = players" >> "$PLR/data/settings.conf"
printf 'salt = ab\npin = %s\n' "$(printf 'ab1234' | sha256sum | cut -d' ' -f1)" > "$PLR/data/parental.conf"
run_pl "home 0; press start; shot players-locked"
grep -q "settings open (locked: the PIN first)" "$plog" || { echo "FAIL $size: players: Settings open without the PIN while Anna plays"; fail=1; }
rm "$PLR/run/player"; : > "$plog"
run_pl "home 0; press start"
grep -q "locked" "$plog" && { echo "FAIL $size: players: the owner asked for the PIN"; fail=1; }
echo Anna > "$PLR/run/player"
run_pl "home 0; press start; row Players player-remove-Anna; press a; press a; wait 300; shot players-removed"
pis "$(cat "$PLR/run/player" 2>/dev/null)$(ls "$PLR/players" | sed 's/-[0-9]*$//')" "removed-Anna" "removed while picked"
true
