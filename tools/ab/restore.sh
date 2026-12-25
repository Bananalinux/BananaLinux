#!/bin/sh
# Puts back what an A/B run changed and never put back (the battery ran out, the script was killed): every file named
# in the journal $AB_OUT_ROOT/.pending (on the handheld /data/banana/ab/.pending) copied back from .pending.d, the files
# the run made deleted, the CPU clock's governor and limits back, then bananad told to read its settings again and the
# menu restarted when the run had changed theirs. The next run does the same by itself before it starts; this is for
# putting the handheld back without starting one.
#   sh restore.sh          (FORCE=1 replays a journal whose run looks alive; DRY=1 signals and restarts nothing)
# Exits 0 when there was nothing to put back or all of it went back, 1 when something couldn't (the journal stays),
# 2 when the journal belongs to a run that is still going.
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
trap '' PIPE INT TERM HUP
AB_PARENT=$$
if [ ! -f "$AB_J" ]; then
    ab_say "nothing to put back ($AB_J isn't there)"
    rm -rf "$AB_JD"
    exit 0
fi
ab_journal_replay
rc=$?
[ "$rc" = 0 ] && ab_say "all put back"
exit "$rc"
