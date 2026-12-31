#!/usr/bin/env bash
# Builds the unified firmware and puts it into the editor (app/public/firmware) as the newest version.
# Publishes nothing: review, commit, push. Run from the repo root:
#   tools/editor-firmware.sh v1.0-beta1 "First change" "Second change" ...
set -euo pipefail
[ $# -ge 2 ] || { sed -n 2,5p "$0"; exit 1; }
V=$1; shift
[ -z "$(git status --porcelain -uno)" ] || { echo "Uncommitted changes: commit first, so the version can be found again."; exit 1; }
make PEDAL=unified VERSION="$V" -j6 > /dev/null
grep -q "$V" build/NitroTron3.bin || { echo "The version is not in the firmware."; exit 1; }
cp build/NitroTron3.bin "app/public/firmware/nitrotron3-$V.bin"
python3 - "$V" "$@" <<'PY'
import sys, json, hashlib, datetime
v, *changes = sys.argv[1:]
p = "app/public/firmware/manifest.json"; m = json.load(open(p)); f = f"nitrotron3-{v}.bin"
m["firmware"] = [r for r in m["firmware"] if r["version"] != v]
m["firmware"].insert(0, dict(version=v, file=f, sha256=hashlib.sha256(open("app/public/firmware/" + f, "rb").read()).hexdigest(),
                             date=datetime.date.today().isoformat(), changes=changes))
json.dump(m, open(p, "w"), indent=2, ensure_ascii=False); print(p, "->", v)
PY
