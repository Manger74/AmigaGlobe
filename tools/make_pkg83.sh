#!/bin/bash
# make_pkg83.sh : Installationspaket amigaglobe83.lha (Ordner Globe83 + Globe83.info) aus dem Build.
# Braucht LHa for UNIX (github.com/jca02266/lha, gebaut nach /tmp/lha-src/src/lha). Level-1-Kopf, -lh5-.
set -e
B=/home/claude/globe/build; T=/home/claude/tools83; P=/tmp/pkg83; G=$P/Globe83
rm -rf $P; mkdir -p $G/Geodata $G/Backgrounds
python3 $T/mkicons83.py $B/hdf81/Globe $P
cp $B/hdf81/Globe/Geodata/* $G/Geodata/; cp $B/hdf81/Globe/Backgrounds/* $G/Backgrounds/
for n in "" _fpu RTG RTG_fpu; do cp $B/gcc/globe83$n $G/globe$n; done
mkdir -p $G/Fonts; cp -r "$T/Fonts/Topaz Double Sans" "$T/Fonts/Topaz Double Sans.font" $G/Fonts/; cp $T/Fonts/TopazDouble.readme $G/Fonts/TopazDouble.readme
cp $B/out83/readme.txt $B/out83/liesmich.txt $G/
python3 $T/mkinstall83.py $G
rm -f $B/out83/amigaglobe83.lha
(cd $P && /tmp/lha-src/src/lha a1o5q $B/out83/amigaglobe83.lha Globe83.info Globe83)
ls -l $B/out83/amigaglobe83.lha
