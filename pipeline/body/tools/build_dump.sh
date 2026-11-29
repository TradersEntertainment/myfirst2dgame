#!/bin/sh
# Builds pipeline/body/tools/body_dump.cpp against the lab's sources (read-only) into a build folder of our own.
# One thread, nice 19. usage: sh pipeline/body/tools/build_dump.sh   ->   /tmp/sunturn_body_build/body_dump
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
SRC=$REPO/Sunturn/Source/Sunturn
OUT=${BODY_BUILD:-/tmp/sunturn_body_build}
mkdir -p "$OUT/obj"
FLAGS="-std=c++20 -O2 -fno-exceptions -fno-rtti -I$SRC -I$SRC/Shell/Demo"
OBJS=""
for f in "$SRC"/Shell/Demo/*.cpp "$SRC"/Core/st_math.cpp "$SRC"/Core/st_str.cpp "$SRC"/Core/st_json.cpp \
         "$SRC"/Core/st_feel.cpp "$SRC"/Core/st_body.cpp "$SRC"/Core/st_strike.cpp "$SRC"/Core/st_feedback.cpp \
         "$SRC"/Core/st_breath.cpp "$HERE/body_dump.cpp"; do
  o="$OUT/obj/$(basename "$f" .cpp).o"
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ]; then
    echo "  CXX $(basename "$f")"
    nice -n 19 g++ $FLAGS -c "$f" -o "$o"
  fi
  OBJS="$OBJS $o"
done
nice -n 19 g++ -std=c++20 -O2 $OBJS -o "$OUT/body_dump"
echo "$OUT/body_dump"
