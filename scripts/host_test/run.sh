#!/bin/sh
# Plays Space Cab on this computer (not the board): an autopilot through every
# screen, saving frames to scripts/host_test/shots/*.png (or .ppm, if python3
# has no Pillow).
#
#     sh scripts/host_test/run.sh              (from anywhere)
#     sh scripts/host_test/run.sh fly editor   only these parts
#
# The parts (title, fly, levels, editor) do not depend on each other, so they
# are run at the same time. inc/ stands in for the CHGame library.
set -e
cd "$(dirname "$0")"
[ $# -gt 0 ] || set -- title fly levels editor
rm -rf shots obj; mkdir -p shots obj

{ echo main.cpp; find ../../src -name '*.cpp'; } | xargs -P 4 -I{} sh -c \
    'clang++ -std=c++17 -O1 -g -fsanitize=undefined -fno-sanitize-recover=undefined -Wno-everything \
     -Iinc -I../.. -c "$1" -o "obj/o$(echo "$1" | tr / _).o"' _ {}
clang++ -fsanitize=undefined obj/*.o -o obj/spacecab_host

pids=""
for part in "$@"; do ./obj/spacecab_host "$part" > "obj/$part.log" 2>&1 & pids="$pids $part:$!"; done
bad=0
for p in $pids; do
  part=${p%%:*}
  if wait "${p#*:}"; then echo "== $part: passed"; else echo "== $part: FAILED"; bad=1; fi
  cat "obj/$part.log"
done

python3 -c "
import glob, os
from PIL import Image
for p in glob.glob('shots/*.ppm'): Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + '.png'); os.remove(p)
" 2>/dev/null || true
exit $bad
