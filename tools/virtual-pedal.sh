#!/usr/bin/env bash
# Builds the unified firmware as a program for this computer (tools/host/virtual_pedal.cpp),
# only when something changed. Run from the repo root; prints its path.
set -euo pipefail
OUT=build-host/virtual_pedal
mkdir -p build-host
if [ ! -x $OUT ] || [ -n "$(find pedals/unified pedals/chronotron3 pedals/nitrolab pedals/nitrotron3m pedals/nitrotron3 src/core tools/host/virtual_pedal.cpp tools/host/stub_nt3m -newer $OUT -type f | head -1)" ]; then
  printf '#define UNIFIED_VERSION "virtual"\n#define UNIFIED_GIT "virtual"\n' > build-host/unified_version.h
  g++ -O2 -std=c++17 -w -I build-host -I tools/host/stub_nt3m -I pedals/unified -I src/core/blocks -I src/core/util -I src/core/io \
    -o $OUT tools/host/virtual_pedal.cpp pedals/unified/registry.cpp pedals/unified/modules/*.cpp
fi
echo $OUT
