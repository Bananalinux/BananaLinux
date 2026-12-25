#!/usr/bin/env python3
# Reads the A/B kit's result folders (tools/ab: <experiment>/<arm>-<run>-<date>/ with meta.txt and metrics.txt),
# copied from the card to a PC, and prints per experiment and handheld the arms' medians, the noise floor and a verdict
# per metric. Run with python3 -I (stdlib only):
#   python3 -I tools/ab/ab-compare.py <folder>...     (the card's banana/ab folder, or experiment or run folders)
#     --exp e3      only that experiment        --all   every numeric metric, not only the experiment's own
#
# The noise floor of a metric is the larger of the two arms' ranges (A B B A gives two runs of each: the A/A pair and
# the B/B pair, on the same day). With only one run of an arm it falls back on E0's spread for the same process and
# metric (relative to its median), and says so; with neither there is no floor and the verdict says that too.
# Verdicts: PASS / FAIL by the experiment's acceptance rule, INSIDE-NOISE when the arms differ by no more than the
# floor, INFO for numbers without a rule, NO-DATA when an arm has none. A run that didn't finish, was thrown out as
# throttled or (for battery figures) ran outside the band or on the charger is left out and counted.
import os
import re
import sys
from statistics import median

# the experiments' own metrics: (key, rule, what it is). Rules:
#   lower          B below A by more than the floor
#   drop:N         B at least N% below A (and outside the floor)
#   notup          B not above A by more than the floor (INSIDE-NOISE counts as no worse)
#   max:V          the worst B run at or under V
#   zero           every B run 0
#   equal          every run, A and B, the same value
#   true           every B run answered 1 (yes)
#   rise<=:KEY     B's rise in this metric no more than B's drop in KEY
#   info           shown, no verdict
RULES = {
    "e0": [
        ("menu.banana-ui.wakes_per_s", "info", "menu idle: banana-ui wake-ups/s"),
        ("menu.bananad.wakes_per_s", "info", "menu idle: bananad wake-ups/s"),
        ("menu.banana-ui.cpu_s", "info", "menu idle: banana-ui CPU s"),
        ("menu.sys.irq_per_s", "info", "menu idle: interrupts/s"),
        ("menu.sys.busy_pct", "info", "menu idle: CPU busy %"),
        ("menu.batt.mean_mw", "info", "menu idle: battery mW (indicative)"),
        ("game.banana-ui.wakes_per_s", "info", "game: banana-ui wake-ups/s"),
        ("game.bananafront.wakes_per_s", "info", "game: BananaFront wake-ups/s"),
        ("game.bananafront.cpu_s", "info", "game: BananaFront CPU s"),
        ("game.sys.cpu_mean_mhz", "info", "game: mean CPU clock"),
        ("game.sys.gpu_mean_mhz", "info", "game: mean GPU clock"),
        ("game.temp.max_c", "info", "game: hottest zone"),
        ("game.batt.mean_mw", "info", "game: battery mW (indicative)"),
    ],
    "e1": [
        ("idle.banana-ui.wakes_per_s", "lower", "idle: banana-ui wake-ups/s"),
        ("nav.banana-ui.wakes_per_s", "info", "navigating: banana-ui wake-ups/s"),
        ("idle.sys.irq_per_s", "info", "idle: interrupts/s"),
        ("idle.batt.mean_mw", "info", "idle: battery mW (indicative)"),
        ("check.sounds_ok", "true", "every press made its whole sound"),
        ("check.amp_first_sound", "true", "first sound after idle played whole"),
    ],
    "e2": [
        ("game.banana-ui.wakes_per_s", "lower", "game: banana-ui wake-ups/s"),
        ("idle.banana-ui.wakes_per_s", "lower", "menu idle: banana-ui wake-ups/s"),
        ("game.banana-ui.cpu_s", "info", "game: banana-ui CPU s"),
        ("game.batt.mean_mw", "info", "game: battery mW (indicative)"),
    ],
    "e3": [
        ("dimmed.bananad.wakes_per_min_net", "max:2", "dimmed: bananad wake-ups/min less touches"),
        ("dimmed.bananad.wakes_per_min", "lower", "dimmed: bananad wake-ups/min"),
        ("dimmed.stayed", "true", "stayed dimmed the whole phase"),
        ("lat.undim_ms_max", "max:16.7", "touch to undim, worst (ms)"),
        ("lat.undim_ms_median", "info", "touch to undim, median (ms)"),
        ("dimmed.batt.mean_mw", "info", "dimmed: battery mW (indicative)"),
    ],
    "e4": [
        ("launch.median_ms", "drop:50", "run-bananafront launch, median ms"),
        ("launch.argv_md5", "equal", "the arguments BananaFront gets"),
        ("boot.rcs_data_partition_ready_s", "lower", "boot: data partition ready (s)"),
        ("boot.slot_to_data_s", "lower", "boot: slot booted to data ready (s)"),
        ("boot.banana_ui_the_menu_s", "info", "boot: the menu (s)"),
    ],
    "e5": [
        ("closed.banana-ui.wakes_per_s", "drop:90", "overlay closed: banana-ui wake-ups/s"),
        ("closed.bananads.wakes_per_s", "rise<=:closed.banana-ui.wakes_per_s", "overlay closed: BananaDS wake-ups/s"),
        ("open.banana-ui.wakes_per_s", "info", "overlay open: banana-ui wake-ups/s"),
        ("open.touch.age_ms_p95", "notup", "touch age when read, p95 (ms)"),
        ("open.touch.bds_downs", "info", "touches BananaDS saw"),
        ("closed.batt.mean_mw", "info", "overlay closed: battery mW (indicative)"),
    ],
    "e6": [
        ("game.banana-ui.cpu_s", "lower", "banana-ui CPU s at the pinned clock"),
        ("game.pinned_ok", "true", "the clock stayed pinned"),
        ("game.bananafront.cpu_s", "info", "BananaFront CPU s"),
    ],
    "e7": [
        ("game.bananafront.cpu_pct_x_mhz", "info", "BananaFront CPU % x MHz"),
        ("game.bananafront.cpu_pct", "info", "BananaFront CPU %"),
        ("game.bf.copy_ms", "info", "copy ms a frame"),
        ("game.bf.commit_ms", "info", "commit ms a frame"),
        ("game.sys.gpu_mean_mhz", "info", "mean GPU clock"),
    ],
    "e8": [
        ("saves.repeats", "zero", "refreshes without a new frame around saves"),
        ("saves.dropped", "zero", "frames dropped around saves"),
        ("saves.not_saved", "zero", "saves that failed"),
        ("saves.tmp_left", "zero", ".tmp files left"),
        ("saves.state_bytes", "equal", "the slot file's size"),
        ("saves.count", "info", "saves made"),
        ("base.repeats_per_window", "info", "repeats in other windows"),
    ],
}


def read_kv(path):
    out = {}
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            for line in f:
                line = line.rstrip("\n")
                if "=" in line:
                    k, v = line.split("=", 1)
                    out[k.strip()] = v.strip()
    except OSError:
        pass
    return out


CHECK_KEY = re.compile(r"^[a-z_0-9]+$")


def find_runs(paths):
    runs = []
    for top in paths:
        for root, dirs, files in os.walk(top):
            dirs.sort()
            if "meta.txt" in files and "metrics.txt" in files:
                meta = read_kv(os.path.join(root, "meta.txt"))
                metrics = read_kv(os.path.join(root, "metrics.txt"))
                # checks.txt as it is now: the answers a person filled in by hand after the run (a detached run, no
                # terminal) override the "unknown" copied into metrics.txt at the run's end
                if "checks.txt" in files:
                    for k, v in read_kv(os.path.join(root, "checks.txt")).items():
                        if CHECK_KEY.match(k):
                            metrics["check." + k] = v
                runs.append({"dir": root, "meta": meta, "m": metrics})
    return runs


def num(v):
    try:
        return float(v)
    except (TypeError, ValueError):
        return None


def fmt(v):
    if v is None:
        return "-"
    if isinstance(v, str):
        return v
    if abs(v) >= 100:
        return "%.0f" % v
    if abs(v) >= 10:
        return "%.1f" % v
    return "%.3g" % v


def usable(run, key):
    """whether a run counts for this metric, and why not"""
    meta = run["meta"]
    if meta.get("complete") != "1":
        return False, "unfinished"
    if meta.get("valid", "1") != "1":
        return False, "throttled"
    if ".batt." in key:
        phase = key.split(".", 1)[0]
        if run["m"].get(phase + ".batt.valid") != "1":
            return False, "battery outside band or charging"
    return True, ""


def e0_floor(e0runs, key):
    """E0's relative spread for the same process and metric (any phase), or None"""
    parts = key.split(".", 1)
    if len(parts) < 2:
        return None
    tail = parts[1]
    best = None
    for k in set(k for r in e0runs for k in r["m"]):
        if k.split(".", 1)[-1] != tail:
            continue
        vals = [num(r["m"].get(k)) for r in e0runs if usable(r, k)[0]]
        vals = [v for v in vals if v is not None]
        if len(vals) >= 2 and median(vals) != 0:
            rel = (max(vals) - min(vals)) / abs(median(vals))
            best = rel if best is None else max(best, rel)
    return best


def order_of(runs):
    rs = sorted(runs, key=lambda r: r["meta"].get("started", ""))
    return " ".join(r["meta"].get("arm", "?") + r["meta"].get("run", "") for r in rs)


def verdict(rule, a, b, noise, bvals_all, allvals, other):
    """rule, A values, B values (numbers), noise floor, B values as text, every value as text, other metric's (a, b)"""
    if rule == "info":
        return "INFO"
    if rule == "equal":
        if not allvals:
            return "NO-DATA"
        return "PASS" if len(set(allvals)) == 1 else "FAIL"
    if rule == "true":
        if not bvals_all:
            return "NO-DATA"
        if any(v in ("0", "n", "no") for v in bvals_all):
            return "FAIL"
        if all(v in ("1", "y", "yes") for v in bvals_all):
            return "PASS"
        return "NO-DATA"
    if rule == "zero":
        if not b:
            return "NO-DATA"
        return "PASS" if all(v == 0 for v in b) else "FAIL"
    if rule.startswith("max:"):
        if not b:
            return "NO-DATA"
        return "PASS" if max(b) <= float(rule[4:]) else "FAIL"
    if not a or not b:
        return "NO-DATA"
    ma, mb = median(a), median(b)
    d = mb - ma
    inside = noise is not None and abs(d) <= noise
    tag = "" if noise is not None else " (no floor)"
    if rule == "lower":
        if inside:
            return "INSIDE-NOISE"
        return ("PASS" if d < 0 else "FAIL") + tag
    if rule == "notup":
        # (no worse is the rule: a difference inside the floor passes)
        if inside:
            return "PASS (inside noise)"
        if d <= 0:
            return "PASS"
        return "FAIL" + tag
    if rule.startswith("drop:"):
        if inside:
            return "INSIDE-NOISE"
        if ma == 0:
            return "NO-DATA"
        drop = (ma - mb) / ma * 100
        return ("PASS" if drop >= float(rule[5:]) else "FAIL") + tag
    if rule.startswith("rise<="):
        if other is None or not other[0] or not other[1]:
            return "NO-DATA"
        odrop = median(other[0]) - median(other[1])
        if inside or d <= 0:
            return "PASS"
        return "PASS" if d <= odrop else "FAIL"
    return "INFO"


def compare(group, e0runs, keys_extra, show_all):
    exp = group[0]["meta"].get("exp", "?")
    rules = list(RULES.get(exp, []))
    known = set(k for k, _, _ in rules)
    if show_all or not rules:
        allkeys = sorted(set(k for r in group for k in r["m"]) - known)
        for k in allkeys:
            if any(num(r["m"].get(k)) is not None for r in group):
                rules.append((k, "info", ""))
    for k in keys_extra:
        if k not in known:
            rules.append((k, "info", ""))
    aa = exp == "e0"
    lines = []
    left_out = {}
    for key, rule, what in rules:
        A, B, Atxt, Btxt = [], [], [], []
        for r in group:
            ok, why = usable(r, key)
            if key not in r["m"]:
                continue
            if not ok:
                left_out[why] = left_out.get(why, 0) + 1
                continue
            arm = "A" if aa else r["meta"].get("arm")
            v = r["m"][key]
            (Atxt if arm == "A" else Btxt).append(v)
            n = num(v)
            if n is not None:
                (A if arm == "A" else B).append(n)
        if not A and not B and not Atxt and not Btxt:
            continue
        if aa:
            if len(A) >= 2:
                rng = max(A) - min(A)
                rel = rng / abs(median(A)) * 100 if median(A) else 0
                lines.append((key, fmt(median(A)), "-", "-", fmt(rng), "NOISE %.1f%%" % rel, what))
            else:
                lines.append((key, fmt(A[0]) if A else (Atxt[0] if Atxt else "-"), "-", "-", "-", "NO-DATA (one run)", what))
            continue
        noise, nsrc = None, ""
        if len(A) >= 2 and len(B) >= 2:
            noise = max(max(A) - min(A), max(B) - min(B))
        elif A and e0runs:
            rel = e0_floor(e0runs, key)
            if rel is not None:
                noise, nsrc = rel * abs(median(A)), " (E0)"
        other = None
        if rule.startswith("rise<="):
            ok_ = rule.split(":", 1)[1]
            oa = [num(r["m"].get(ok_)) for r in group if r["meta"].get("arm") == "A" and usable(r, ok_)[0]]
            ob = [num(r["m"].get(ok_)) for r in group if r["meta"].get("arm") == "B" and usable(r, ok_)[0]]
            other = ([v for v in oa if v is not None], [v for v in ob if v is not None])
        v = verdict(rule, A, B, noise, Btxt, Atxt + Btxt, other)
        if rule == "equal":
            ma = Atxt[0] if Atxt else "-"
            mb = Btxt[0] if Btxt else "-"
            dl = "same" if v == "PASS" else "differ"
        else:
            ma = fmt(median(A)) if A else (Atxt[0] if Atxt else "-")
            mb = fmt(median(B)) if B else (Btxt[0] if Btxt else "-")
            dl = "-"
            if A and B:
                d = median(B) - median(A)
                dl = fmt(d) + (" (%+.0f%%)" % (d / median(A) * 100) if median(A) else "")
        rr = "" if rule == "info" else " [" + rule + "]"
        lines.append((key, ma, mb, dl, (fmt(noise) + nsrc) if noise is not None else "-", v + rr, what))
    return lines, left_out


def main(argv):
    exp_only, show_all, paths = None, False, []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == "--exp" and i + 1 < len(argv):
            exp_only = argv[i + 1].lower()
            i += 2
            continue
        if a == "--all":
            show_all = True
        elif a in ("-h", "--help"):
            print(__doc__ or "python3 -I ab-compare.py <folder>... [--exp eN] [--all]")
            return 0
        else:
            paths.append(a)
        i += 1
    if not paths:
        print("usage: python3 -I ab-compare.py <results folder>... [--exp eN] [--all]", file=sys.stderr)
        return 2
    runs = find_runs(paths)
    if not runs:
        print("no result folders (meta.txt + metrics.txt) under " + " ".join(paths), file=sys.stderr)
        return 1
    e0runs_by_board = {}
    for r in runs:
        if r["meta"].get("exp") == "e0":
            e0runs_by_board.setdefault(r["meta"].get("board", "NA"), []).append(r)
    groups = {}
    for r in runs:
        exp = r["meta"].get("exp", "?")
        if exp_only and exp != exp_only:
            continue
        groups.setdefault((exp, r["meta"].get("board", "NA")), []).append(r)
    counts = {}
    for (exp, board), group in sorted(groups.items()):
        builds = {}
        for r in group:
            builds.setdefault(r["meta"].get("arm"), set()).add(r["meta"].get("build_id"))
        print("\n== %s on %s: %d runs, order by start: %s" % (exp, board, len(group), order_of(group)))
        for arm in sorted(builds):
            print("   arm %s build %s" % (arm, ", ".join(sorted(b or "?" for b in builds[arm]))))
        if exp not in ("e0", "e7") and builds.get("A") and builds.get("A") == builds.get("B"):
            print("   WARN: A and B are the same build")
        if exp == "e7" and builds.get("A") != builds.get("B"):
            print("   WARN: E7 compares a setting: A and B should be the same build")
        for arm in builds:
            if len(builds[arm]) > 1:
                print("   WARN: arm %s ran on more than one build" % arm)
        # a thread that ended inside a phase took its wake-ups with it: that process's numbers are low in that run
        for r in sorted(group, key=lambda r: r["meta"].get("started", "")):
            gone = ["%s=%s" % (k[: -len(".threads_gone")], v) for k, v in sorted(r["m"].items())
                    if k.endswith(".threads_gone") and (num(v) or 0) > 0]
            if gone:
                print("   WARN: run %s%s lost threads mid-phase (their wake-ups aren't counted): %s"
                      % (r["meta"].get("arm", "?"), r["meta"].get("run", ""), ", ".join(gone)))
        for what in ("wifi", "brightness"):
            seen = set(r["meta"].get(what) for r in group)
            if len(seen) > 1:
                print("   WARN: %s differs between runs: %s" % (what, ", ".join(sorted(str(s) for s in seen))))
        lines, left_out = compare(group, e0runs_by_board.get(board, []), [], show_all)
        w = max([len(l[0]) for l in lines] + [6])
        print("   %-*s %10s %10s %16s %12s  %s" % (w, "metric", "A", "B", "B-A", "noise", "verdict"))
        for key, ma, mb, dl, noise, v, what in lines:
            print("   %-*s %10s %10s %16s %12s  %s%s" % (w, key, ma, mb, dl, noise, v, ("   " + what) if what else ""))
            word = v.split(" ")[0]
            counts[word] = counts.get(word, 0) + 1
        for why, n in sorted(left_out.items()):
            print("   (left out: %d values from runs %s)" % (n, why))
    print("\n" + ", ".join("%s %d" % (k, n) for k, n in sorted(counts.items())))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
