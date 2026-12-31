#!/bin/bash
# monkey.sh [PRESSES]: random buttons with memory checking: two in the whole game, two in duels only. About a minute.
cd "$(dirname "$0")/.." || exit 1; O=${TMPDIR:-/tmp}/dx-monkey; mkdir -p "$O"; n=${1:-40000}
gcc -std=gnu99 -g -O1 -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -Wno-format-truncation src/{game,ai,ui,table,deck,world,main,plat_test}.c -o "$O/test" || exit 1
for i in 1 2 3 4; do mkdir -p "$O/h$i"; ([ $i -gt 2 ] && export DX_DUELS=1; DX_HOME=$O/h$i DX_SEED=$i DX_MSEED=${M:-0}$i DX_MONKEY=$n DX_SHOTS=$O/h$i DX_EVERY=${E:-0} timeout 75 "$O/test" > "$O/m$i.txt" 2>&1; echo "rc=$?" >> "$O/m$i.txt")& done; wait
for i in 1 2 3 4; do echo "== $i"; grep -vE "^$" "$O/m$i.txt" | head -14 | cut -c1-200; done
