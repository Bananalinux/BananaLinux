#!/bin/sh
set -eu
echo "$1" >> "$FAKE_TS/log"
case $1 in
up) echo waiting > "$FAKE_TS/state"; echo '{"BackendState":"Starting"}' ;;
down|logout) echo off > "$FAKE_TS/state"; echo '{"BackendState":"Off"}' ;;
status)
    case $(cat "$FAKE_TS/state") in
    off) echo '{"BackendState":"Off"}' ;;
    waiting)
        echo online > "$FAKE_TS/state"
        echo '{"BackendState":"NeedsLogin","AuthURL":"https://login.tailscale.com/a/banana-test"}' ;;
    online) echo '{"BackendState":"Running","TailscaleIPs":["fd7a:115c:a1e0::1","100.64.0.42"],"Self":{"Online":true}}' ;;
    esac ;;
esac
