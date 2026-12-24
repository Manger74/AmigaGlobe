#!/bin/bash
# build83.sh : globe83 aus globe82 (RTG-Modus ueber Picasso96, Tooltype SCREENMODE, Topaz Double), bauen
set -e
cd /home/claude/globe/build
python3 /home/claude/tools80/mklang80.py lang80.inc
python3 /home/claude/tools83/patchfs83.py fullscreen82.inc fullscreen.inc
python3 /home/claude/tools83/patch83.py globe82.c globe83.c
python3 - <<'PY'
t=open('globe83.c',encoding='latin-1').read()
i=t.index('#include "fullscreen.inc"')
t=t[:i]+'#define RTGSCREEN 1                /* RTG-Version: eigener 8-Bit-Schirm (0.77, 0.83 Picasso96) */\n'+t[i:]
open('globe83RTG.c','w',encoding='latin-1').write(t)
PY
mkdir -p gcc; cp title.inc lblfont.inc lang80.inc gcc/
bash /home/claude/tools81/build_gcc020.sh globe83 globe83RTG 2>&1 | tail -6
[ -d hdf83 ] && for n in "" _fpu RTG RTG_fpu; do cp gcc/globe83$n hdf83/Globe/globe$n; done
true
