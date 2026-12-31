#!/usr/bin/env bash
# What the modules do at each knob position, read from the real module code, for
# the editor's test (app/test/values.test.ts). Run from the repo root:
#   tools/app-facts.sh            write app/test/facts.json
#   tools/app-facts.sh --check    fail if the committed file no longer matches the modules
set -euo pipefail
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
build() { g++ -O1 -std=c++17 -w -I tools/host/stub_unified -I pedals/unified -I src/core/blocks -I src/core/util "$@" -o "$D/f" tools/host/app_facts.cpp; "$D/f"; }
{
  echo "["
  { build -DM_BORDUN; build -DM_BORDUN -DNT3_INSTRUMENT_GUITAR; for m in SCHISM SPRAWL ARMITAGE MNEMONIC VESTIGE; do build "-DM_$m"; done; } | sed '$ s/,$//'
  echo "]"
} > "$D/facts.json"
if [ "${1:-}" = --check ]; then
  cmp -s "$D/facts.json" app/test/facts.json || { echo "The modules changed: run tools/app-facts.sh, then the app's tests, and correct the texts in app/src/modules."; exit 1; }
else
  mkdir -p app/test; cp "$D/facts.json" app/test/facts.json; wc -l app/test/facts.json
fi
