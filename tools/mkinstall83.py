"""mkinstall83.py <Globe83-Ordner> : Installer-Skripte Install (Englisch) und Installieren (Deutsch)
fuer amigaglobe83.lha. Prueft 68020 und Kickstart 3.1 (sonst Abbruch), warnt ohne AGA, bei wenig
Chip-/Fast-RAM und zu wenig Platz; Zielordner AmigaGlobe; Programme nach CPU/FPU vorgeschlagen,
RTG-Fassungen waehlbar (vorgewaehlt, wenn Picasso96 da ist); Detailstufen immer alle."""
import sys, os
pkg = sys.argv[1]
size = 0
for r, ds, fs in os.walk(pkg):
    if os.path.relpath(r, pkg).split(os.sep)[0] in ('Geodata', 'Backgrounds', 'Fonts'):
        for f in fs: size += os.path.getsize(os.path.join(r, f)) + (5000 if 'Fonts' in r else 0)
for f in ('globe', 'globe_fpu', 'globeRTG', 'globeRTG_fpu', 'readme.txt', 'liesmich.txt'):
    size += os.path.getsize(os.path.join(pkg, f)) + 5000
need = size + 1048576
mb = (need + 524288) // 1048576

T = {
 'en': dict(
  cpu='Amiga Globe needs a 68020 or better.\\n\\n68000 and 68010 are not supported.',
  ks='Amiga Globe needs Kickstart 3.1 or better.',
  noaga='- no AGA chipset: only the RTG versions (graphics card) can run\\n',
  chip='- less than 2 MB Chip RAM (free: ', fast='- less than 5.5 MB Fast RAM (free: ', kb=' KB)\\n',
  req='Minimum requirements of Amiga Globe:\\n68020, Kickstart 3.1, AGA chipset or graphics card,\\n2 MB Chip RAM and 5.5 MB Fast RAM (8 MB recommended).\\n\\nOn this Amiga:\\n',
  anyway='\\nAmiga Globe may not start, or not with all features.\\nInstall anyway?',
  where='Where should the drawer \\"AmigaGlobe\\" be created?',
  space1='Only ', space2=' MB are free on the destination,\\nAmiga Globe needs about %d MB.\\n\\nInstall anyway?' % mb,
  progs='Which programs should be installed?\\n(suggested to match your CPU)',
  p=('globe          full screen, 68020 without FPU', 'globe_fpu      full screen, 68020+ with FPU',
     'globeRTG       graphics card, without FPU', 'globeRTG_fpu   graphics card, with FPU'),
  none='No program selected.', data='Copying map data (about 40 MB) ...',
  done1='Amiga Globe has been installed in\\n', done2='\\n\\nStart it with a double-click on its icon.'),
 'de': dict(
  cpu='Amiga Globe braucht einen 68020 oder besser.\\n\\n68000 und 68010 werden nicht unterst\xfctzt.',
  ks='Amiga Globe braucht Kickstart 3.1 oder besser.',
  noaga='- kein AGA-Chipsatz: nur die RTG-Fassungen (Grafikkarte) laufen\\n',
  chip='- weniger als 2 MB Chip-RAM (frei: ', fast='- weniger als 5,5 MB Fast-RAM (frei: ', kb=' KB)\\n',
  req='Mindestanforderungen von Amiga Globe:\\n68020, Kickstart 3.1, AGA-Chipsatz oder Grafikkarte,\\n2 MB Chip-RAM und 5,5 MB Fast-RAM (empfohlen 8 MB).\\n\\nAuf diesem Amiga:\\n',
  anyway='\\nAmiga Globe startet vielleicht nicht oder nicht mit allem.\\nTrotzdem installieren?',
  where='Wo soll der Ordner \\"AmigaGlobe\\" angelegt werden?',
  space1='Auf dem Ziel sind nur ', space2=' MB frei,\\nAmiga Globe braucht etwa %d MB.\\n\\nTrotzdem installieren?' % mb,
  progs='Welche Programme sollen installiert werden?\\n(vorgeschlagen passend zur CPU)',
  p=('globe          Vollbild, 68020 ohne FPU', 'globe_fpu      Vollbild, 68020+ mit FPU',
     'globeRTG       Grafikkarte, ohne FPU', 'globeRTG_fpu   Grafikkarte, mit FPU'),
  none='Kein Programm ausgew\xe4hlt.', data='Kopiere die Kartendaten (etwa 40 MB) ...',
  done1='Amiga Globe ist installiert in\\n', done2='\\n\\nGestartet wird mit Doppelklick auf das Icon.')}

def script(L, lang):
    s = T[L]
    return '''; Amiga Globe 0.83 - Installer-Skript (%(lang)s)
; Gerald Riedhofer. Kann auch ohne Installation direkt aus dem Ordner gestartet werden.

(set @app-name "Amiga Globe 0.83")
(set #need %(need)d)

; --- Mindestanforderungen: 68020 und Kickstart 3.1 zwingend, sonst Hinweise
(set #cpu (database "cpu"))
(if (or (= #cpu "68000") (= #cpu "68010")) (abort "%(cpu)s"))
(if (< (/ (getversion) 65536) 40) (abort "%(ks)s"))
(set #warn "")
(set #chiprev (database "chiprev"))
(if (not (or (= #chiprev "AGA") (= #chiprev "AA"))) (set #warn (cat #warn "%(noaga)s")))
(set #cm (database "graphics-mem"))
(set #fm (- (database "total-mem") #cm))
(if (< #cm 1000000) (set #warn (cat #warn "%(chip)s" (/ #cm 1024) "%(kb)s")))
(if (< #fm 4000000) (set #warn (cat #warn "%(fast)s" (/ #fm 1024) "%(kb)s")))
(if (<> #warn "") (message "%(req)s" #warn "%(anyway)s"))

; --- Ziel: Ordner AmigaGlobe
(set #base (if (exists "Work:" (noreq)) "Work:" "SYS:"))
(set #base (askdir (prompt "%(where)s") (help @askdir-help) (default #base)))
(set #dest (tackon #base "AmigaGlobe"))
(set @default-dest #dest)
(set #free (getdiskspace #base))
(if (and (> #free 0) (< #free #need)) (message "%(space1)s" (/ #free 1048576) "%(space2)s"))

; --- Programme: Vorschlag nach FPU, RTG-Fassung dazu, wenn Picasso96 installiert ist
(set #def (if (= (database "fpu") "NOFPU") 1 2))
(if (exists "LIBS:Picasso96API.library" (noreq)) (set #def (+ #def (* #def 4))))
(set #progs (askoptions (prompt "%(progs)s") (help @askoptions-help)
  (choices "%(p0)s" "%(p1)s" "%(p2)s" "%(p3)s") (default #def)))
(if (= #progs 0) (abort "%(none)s"))

; --- Kopieren
(complete 0)
(if (= (exists #dest) 0) (makedir #dest))
(if (exists "Icons/AmigaGlobe.info" (noreq)) (copyfiles (source "Icons/AmigaGlobe.info") (dest #base)))
(if (in #progs 0) (copyfiles (source "globe") (dest #dest) (infos)))
(if (in #progs 1) (copyfiles (source "globe_fpu") (dest #dest) (infos)))
(if (in #progs 2) (copyfiles (source "globeRTG") (dest #dest) (infos)))
(if (in #progs 3) (copyfiles (source "globeRTG_fpu") (dest #dest) (infos)))
(complete 5)
(copyfiles (source "readme.txt") (dest #dest))
(copyfiles (source "liesmich.txt") (dest #dest))
(copyfiles (source "Icons/readme.txt.info") (dest #dest))
(copyfiles (source "Icons/liesmich.txt.info") (dest #dest))
(set #d (tackon #dest "Fonts"))
(if (= (exists #d) 0) (makedir #d))
(copyfiles (source "Fonts") (dest #d) (all))
(set #d (tackon #dest "Backgrounds"))
(if (= (exists #d) 0) (makedir #d))
(copyfiles (source "Backgrounds") (dest #d) (all))
(complete 20)
(set #d (tackon #dest "Geodata"))
(if (= (exists #d) 0) (makedir #d))
(copyfiles (prompt "%(data)s") (help @copyfiles-help) (source "Geodata") (dest #d) (all))
(complete 100)
(exit "%(done1)s" #dest "%(done2)s")
''' % dict(s, lang=lang, need=need, p0=s['p'][0], p1=s['p'][1], p2=s['p'][2], p3=s['p'][3])

for f, L, lang in (('Install', 'en', 'English'), ('Installieren', 'de', 'Deutsch')):
    open(os.path.join(pkg, f), 'w', encoding='latin-1', newline='\n').write(script(L, lang))
print('Installer-Skripte ok, Bedarf %d Bytes (%d MB)' % (need, mb))
