#!/usr/bin/env bash
# DCSS-Korean: start the simulator build on an iPhone and an iPad simulator,
# take a screenshot of each and print it (small JPEG, base64) into the log.
set -uo pipefail
APP="$1"; SHOTS="$2"; mkdir -p "$SHOTS"
BUNDLE=org.develz.crawl.ko
pick() {  # newest available device whose name starts with $1
    xcrun simctl list devices available -j | python3 -c '
import json,sys
want=sys.argv[1]
devs=[d for rt,ds in json.load(sys.stdin)["devices"].items() if "iOS" in rt
      for d in ds if d["name"].startswith(want)]
print(devs[-1]["udid"] if devs else "")' "$1"
}
for kind in iPhone iPad; do
    udid="$(pick "$kind")"
    [ -n "$udid" ] || { echo "no $kind simulator"; continue; }
    echo "== $kind $udid"
    xcrun simctl boot "$udid" || true
    xcrun simctl bootstatus "$udid" -b || true
    xcrun simctl install "$udid" "$APP"
    rm -f ~/Library/Logs/DiagnosticReports/crawl* 2>/dev/null
    xcrun simctl launch --console-pty "$udid" "$BUNDLE" > "$SHOTS/$kind-out.txt" 2>&1 &
    lpid=$!
    sleep 100
    xcrun simctl io "$udid" screenshot "$SHOTS/$kind.png" || true
    if [ -f "$SHOTS/$kind.png" ]; then
        sips -s format jpeg -s formatOptions 60 -Z 900 "$SHOTS/$kind.png" \
            --out "$SHOTS/$kind.jpg" >/dev/null
        echo "SHOT-BEGIN $kind"; base64 -i "$SHOTS/$kind.jpg" | tr -d '\n'; echo; echo "SHOT-END $kind"
    fi
    kill "$lpid" 2>/dev/null
    echo "-- app output"; tail -60 "$SHOTS/$kind-out.txt" 2>/dev/null
    echo "-- crash reports"
    for f in ~/Library/Logs/DiagnosticReports/crawl*; do
        [ -f "$f" ] || continue
        echo "## $f"; head -c 6000 "$f"; echo
        cp "$f" "$SHOTS/" 2>/dev/null
    done
    xcrun simctl spawn "$udid" log show --last 3m --style compact \
        --predicate 'process == "crawl" OR eventMessage CONTAINS "crawl"' 2>/dev/null | tail -60
    xcrun simctl shutdown "$udid" || true
done
exit 0
