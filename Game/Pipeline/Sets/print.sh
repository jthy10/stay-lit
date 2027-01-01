#!/bin/bash
# print.sh <name> <folder>   draws <name>.mjs and takes its picture, 4096 by 4096, with the browser that comes with Windows.
H=$(cd "$(dirname "$0")" && pwd); D=$(cygpath -m "$2"); mkdir -p "$D"; rm -f "$D/$1.png"; export MSYS_NO_PATHCONV=1; node "$(cygpath -m $H)/$1.mjs" "$D" || exit 1
"/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe" --headless=new --disable-gpu --hide-scrollbars --allow-file-access-from-files --user-data-dir="$D/browser" --force-device-scale-factor=2 --window-size=2048,2048 --virtual-time-budget=4000 --screenshot="$D/$1.png" "file:///$D/$1.html" 2>/dev/null
for i in $(seq 60); do [ -s "$D/$1.png" ] && break; sleep .5; done; sleep 1   # the browser hands over to a process of its own
ls -la "$D/$1.png"
