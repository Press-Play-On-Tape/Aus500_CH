#!/bin/sh
# Plays Aus 500 on this computer (not the board): an autopilot through every
# screen and whole games, saving a frame of each screen to
# scripts/host_test/shots/*.png (2x).
#
#     sh scripts/host_test/run.sh [games]     (from anywhere; default 3, the last without Player Assist)
#
# inc/ stands in for the CHGame library, enough to see the layout.
set -e
cd "$(dirname "$0")"
rm -rf shots; mkdir -p shots
clang++ -std=c++17 -O1 -g -fsanitize=undefined -fno-sanitize-recover=undefined -Wno-everything \
    -Iinc -I../.. $EXTRA main.cpp ../../src/platform/Platform.cpp ../../src/images/Sprites.cpp -o aus500_host
./aus500_host "${1:-3}"
python3 -c "
import glob, os
from PIL import Image
for p in glob.glob('shots/*.ppm'):
    Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + '.png'); os.remove(p)
"
