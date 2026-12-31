#!/bin/bash
# soak.sh [DUELS]: the computer against itself; half the runs with memory checking. About a minute.
cd "$(dirname "$0")/.." || exit 1; O=${TMPDIR:-/tmp}/dx-soak; mkdir -p "$O"; n=${1:-400}
F="-std=gnu99 -Wall -Wextra -Wno-misleading-indentation"
gcc $F -g -O1 -fsanitize=address,undefined src/game.c src/ai.c src/soak.c -o "$O/san" & gcc $F -O2 src/game.c src/ai.c src/soak.c -o "$O/fast" & wait
for s in 1 2; do (timeout 55 "$O/san" $s $((n/4)) > "$O/san$s.txt" 2>&1; echo "rc=$?" >> "$O/san$s.txt")& (timeout 55 "$O/fast" 1$s "$n" names > "$O/fast$s.txt" 2>&1; echo "rc=$?" >> "$O/fast$s.txt")& done; wait
for f in "$O"/san1.txt "$O"/san2.txt "$O"/fast1.txt "$O"/fast2.txt; do echo "== $(basename $f)"; tail -c 1100 "$f"; done
