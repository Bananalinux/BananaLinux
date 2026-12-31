#!/bin/sh
# rcS's check_data: a data partition left marked dirty by a power cut is checked and its flag cleared, and a clean one
# or one in another format is left alone. Needs exfatprogs (mkfs.exfat, fsck.exfat).
#   sh system/tests/data-check-test.sh
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
RCS=$HERE/../rootfs/etc/init.d/rcS
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
fail() { echo "FAIL data-check: $1" >&2; exit 1; }

sed -n '/^check_data() {$/,/^}$/p' "$RCS" > "$T/check_data"
[ -s "$T/check_data" ] || fail "check_data isn't in rcS"
. "$T/check_data"
mark() { echo "$1" >> "$T/marks"; }

DISK=$T/disk
flag() { dd if="${DISK}p4" bs=1 skip=106 count=1 2>/dev/null | od -An -tu1 | tr -d ' '; }
dirty() { printf '\002' | dd of="${DISK}p4" bs=1 seek=106 conv=notrunc 2>/dev/null; }

truncate -s 64M "${DISK}p4"
mkfs.exfat "${DISK}p4" >/dev/null
sum=$(sha256sum < "${DISK}p4")
: > "$T/marks"
check_data
[ ! -s "$T/marks" ] || fail "a clean partition was checked"
[ "$(sha256sum < "${DISK}p4")" = "$sum" ] || fail "a clean partition was written to"

dirty
check_data
[ "$(flag)" = 0 ] || fail "the flag is $(flag) after the check"
grep -q '(fsck [01])$' "$T/marks" || fail "the check wasn't recorded: $(cat "$T/marks")"

# FAT32 or anything else: byte 106 is no flag there
: > "$T/marks"
dirty; printf 'MSDOS5.0' | dd of="${DISK}p4" bs=1 seek=3 conv=notrunc 2>/dev/null
sum=$(sha256sum < "${DISK}p4")
check_data
[ ! -s "$T/marks" ] || fail "a partition that isn't exFAT was checked"
[ "$(sha256sum < "${DISK}p4")" = "$sum" ] || fail "a partition that isn't exFAT was written to"
echo "data-check: all passed"
