#!/bin/sh
# The home menu's music and sounds, made again from synth.c into ui/assets/rnds (needs cc and ffmpeg with libvorbis).
set -eu
cd "$(dirname "$0")"
out=../../ui/assets/rnds
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
cc -O2 -Wall -Wextra -o "$t/synth" synth.c -lm
mkdir -p "$out/music" "$out/sounds/home"
for i in a:slow-peel b:under-the-leaves c:pocket-sunshine; do
	"$t/synth" "${i%%:*}" "$t/t.wav"
	ffmpeg -v error -y -i "$t/t.wav" -c:a libvorbis -q:a 4 "$out/music/${i#*:}.ogg"
done
"$t/synth" cues "$t/cues.wav"
# name, start in cues.wav, length, peak in dB
while read -r name from len peak; do
	cut="atrim=$from:$(echo "$from $len" | awk '{ print $1 + $2 }'),asetpts=PTS-STARTPTS,pan=mono|c0=0.5*c0+0.5*c1"
	max=$(ffmpeg -hide_banner -nostats -i "$t/cues.wav" -af "$cut,volumedetect" -f null - </dev/null 2>&1 | sed -n 's/.*max_volume: \(.*\) dB/\1/p')
	gain=$(echo "$peak $max" | awk '{ print $1 - $2 }')
	fade=$(echo "$len" | awk '{ print $1 / 2 }')
	ffmpeg -v error -y -i "$t/cues.wav" -af "$cut,volume=${gain}dB,afade=t=out:st=$fade:d=$fade" -ar 48000 -c:a pcm_s16le \
		-map_metadata -1 -fflags +bitexact -flags:a +bitexact "$out/sounds/home/$name.wav" </dev/null
done <<'L'
scroll 0.2 0.25 -17
select 1.5 0.6 -13
back 2.7 0.5 -14
pickup 3.9 0.5 -14
drop 5.1 0.4 -11
folder 6.2 0.8 -14
ready 7.4 1.2 -9
L
