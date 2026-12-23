#!/bin/sh
# The RG DDS image's shelf: board/rgdds/post-build.sh rewrites the shared systems.conf for what this image carries.
#   sh system/tests/rgdds-shelf-test.sh
cd "$(dirname "$0")/../.." || exit 1
T=$(mktemp -d) || exit 1
trap 'rm -rf "$T"' EXIT
passed=0 failed=0
check() {
    if [ "$1" = "$2" ]; then
        passed=$((passed + 1)); echo "ok: $3"
    else
        failed=$((failed + 1)); echo "FAIL: $3: got '$1', want '$2'"
    fi
}
# value <section> <key>
value() {
    awk -v s="[$1]" -v k="$2" '
        /^\[/ { on = ($0 == s) }
        on && $1 == k && $2 == "=" { sub(/^[^=]*= */, ""); print }
    ' "$T/etc/banana/systems.conf"
}
mkdir -p "$T/etc/banana" "$T/usr/libexec/banana" "$T/usr/bin"
for f in usr/libexec/banana/run-ps1-swan usr/libexec/banana/run-azahar usr/libexec/banana/run-bananads usr/bin/bananads; do
    : > "$T/$f"; chmod +x "$T/$f"
done
cp system/rootfs/etc/banana/systems.conf "$T/etc/banana/systems.conf"

sh buildroot/board/rgdds/post-build.sh "$T" rgdds
check $? 0 "post-build.sh takes the shared systems.conf"
check "$(value 3ds run)" "/usr/libexec/banana/run-azahar %ROM%" "3DS games start Azahar RF"
check "$(value 3ds perf)" superdrastic "with the profile that holds full speed"
check "$(value nds perf)" steady "DS games keep theirs"

echo "rgdds-shelf-test: $passed passed, $failed failed"
[ $failed = 0 ]
