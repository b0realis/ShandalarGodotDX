#!/bin/bash
# build.sh: the PC version and the Miyoo Mini version (ZIG=path to zig for the second).
# build/miyoo/App/ShandalarGodotDX is the folder for the memory card. build/art.bin goes along if it is there.
cd "$(dirname "$0")/.." || exit 1; set -e
python3 tools/gen.py; SRC="src/game.c src/ai.c src/ui.c src/table.c src/deck.c src/world.c src/main.c"; W="-std=gnu99 -Wall -Wextra -Wno-misleading-indentation -Wno-format-truncation"
mkdir -p build/pc; gcc $W -O2 $SRC src/plat_sdl.c $(sdl2-config --cflags --libs) -o build/pc/shandalargodot-dx & pc=$!
if [ -n "${ZIG:-}" ]; then
	A=build/miyoo/App/ShandalarGodotDX; mkdir -p $A
	"$ZIG" cc -target arm-linux-musleabihf -mcpu=cortex_a7 $W -O2 -static -s $SRC src/plat_miyoo.c -o $A/shandalargodot-dx
	cp package/config.json package/launch.sh package/icon.png README.md LICENSE $A/; chmod +x $A/launch.sh $A/shandalargodot-dx
	[ -f build/art.bin ] && cp build/art.bin $A/
fi
wait $pc; [ -f build/art.bin ] && cp build/art.bin build/pc/; ls -la build/pc ${A:-}
