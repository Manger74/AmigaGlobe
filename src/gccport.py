#!/usr/bin/env python3
"""gccport.py globeNN.c globeNNg.c - Aztec-Quelle des Globus fuer amiga-gcc (bebbo) umsetzen.
Keine Logik-Aenderung: NDK-Prototypen statt functions.h/#pragma amicall, K&R-Deklarationen
von OS-Funktionen entfernt (GCC bindet sie als Inline-Makros ein), LocaleBase-Typ,
bmhd ausgerichtet, Exit() -> exit(). fullscreen.inc/rtgwindow.inc werden mit umgesetzt."""
import sys, re, os, glob

import shutil
# ndk-include/inline/ of amiga-gcc: $NDK_INLINE or next to m68k-amigaos-gcc in $PATH
NDK = os.environ.get('NDK_INLINE') or os.path.join(os.path.dirname(os.path.dirname(
    os.path.realpath(shutil.which('m68k-amigaos-gcc')))), 'm68k-amigaos/ndk-include/inline/')
LIBS = ['exec', 'dos', 'graphics', 'intuition', 'locale', 'asl', 'layers', 'utility', 'icon', 'diskfont']
macros = set()
for l in LIBS:
    macros |= set(re.findall(r'^#define\s+(\w+)\(', open(NDK + l + '.h').read(), re.M))
macros.discard('__INLINE_MACROS_H')

HEADER = '''/* GCC-Port (gccport.py) */
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/locale.h>
#include <proto/asl.h>
#include <string.h>
#include <stdlib.h>
'''
FPUCHECK = r"""

#ifdef __HAVE_68881__
/* Ersetzt __fpucheck aus libnix: die prueft nur AFF_68881, das beim 68040 ohne
   68040.library (Start von Diskette) fehlt -> Abbruch mit Fehler 20. */
#include <exec/execbase.h>
void __fpucheck(void)
{
    ULONG fpcr;
    UWORD f = SysBase->AttnFlags;

    if (!(f & AFF_68020) || !(f & (AFF_68881 | AFF_FPU40))) exit(20);
    __asm__ volatile ("fmove.l fpcr,%0" : "=d" (fpcr));
    fpcr &= ~0x30;                          /* runden zur naechsten, extended */
    __asm__ volatile ("fmove.l %0,fpcr" : : "d" (fpcr));
}
#endif
"""
DECL = re.compile(r'^\s*(static\s+)?(extern\s+)?(VOID|void|long|LONG|ULONG|short|int|char|APTR|UBYTE|BPTR|double|float|struct\s+\w+\s*\*?)\s')

def port(text):
    out = []
    for line in text.split('\n'):
        if line.lstrip().startswith('#pragma amicall'):
            continue
        if DECL.match(line) and '(' in line and ';' in line and '{' not in line and '=' not in line.split('(')[0][-1:]:
            new = line
            for name in re.findall(r'\*?\s*(\w+)\(\)', line):
                if name in macros:
                    new = re.sub(r'\*?\s*\b%s\(\)\s*,?' % name, '', new, count=1)
            if new != line:
                new = re.sub(r',\s*;', ';', new)
                if re.fullmatch(r'\s*(static\s+)?[\w\s]+(\*)?\s*;\s*(/\*.*\*/)?\s*', new) and \
                   len(re.sub(r'/\*.*\*/', '', new).replace(';', '').split()) <= 2 and \
                   not re.search(r'\w+\s+\w+\s*;', re.sub(r'/\*.*\*/', '', new).replace('struct ', 'struct_')):
                    continue                    # nur noch Typ uebrig -> Zeile weg
                line = new
        line = re.sub(r'\bExit\(', 'exit(', line)
        out.append(line)
    return '\n'.join(out)

src, dst = sys.argv[1], sys.argv[2]
t = open(src, encoding='latin-1').read()
for inc in ('fullscreen.inc', 'rtgwindow.inc'):
    if '#include "%s"' % inc in t:
        g = inc.replace('.inc', '_g.inc')
        open(os.path.join(os.path.dirname(dst) or '.', g), 'w', encoding='latin-1').write(
            port(open(os.path.join(os.path.dirname(src) or '.', inc), encoding='latin-1').read()))
        t = t.replace('#include "%s"' % inc, '#include "%s"' % g)
t = t.replace('struct Library *LocaleBase;', 'struct LocaleBase *LocaleBase = NULL;')   # nicht COMMON -> keine Auto-Open
t = t.replace('struct Library *AslBase;', 'struct Library *AslBase = NULL;')
t = t.replace('static UBYTE cmap[3 * 256], bmhd[20];',
              'static UBYTE cmap[3 * 256], bmhd[20] __attribute__((aligned(4)));')
t = HEADER + port(t) + FPUCHECK
open(dst, 'w', encoding='latin-1').write(t)
print(dst, len(macros), 'Makros')
