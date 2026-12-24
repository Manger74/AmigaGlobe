#!/bin/sh
# build.sh - build Amiga Globe with amiga-gcc (bebbo 6.5.0b). Output: build/
#   build/globe, build/globe_fpu (full screen), build/globeRTG, build/globeRTG_fpu (RTG screen)
# The builds without FPU need libsf68.a (soft-float for 68020, see README); set SF68 to its folder.
set -e
cd "$(dirname "$0")"
F="-O2 -noixemul -std=gnu89 -fomit-frame-pointer -fno-strict-aliasing -w"
mkdir -p build
cp src/shade.inc src/title.inc src/lblfont.inc src/lang80.inc build/
python3 src/gccport.py src/globe.c build/globeg.c
for X in globe globeRTG; do
  D=""; [ $X = globeRTG ] && D="-DRTGSCREEN=1"
  m68k-amigaos-gcc $F $D -m68020 -DFPU040 build/globeg.c -o build/$X -L${SF68:-.} -lsf68
  m68k-amigaos-gcc $F $D -m68020-60 -m68881 -fno-math-errno -DFPU040 build/globeg.c -o build/${X}_fpu
done
ls -l build/globe build/globe_fpu build/globeRTG build/globeRTG_fpu
