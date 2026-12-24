"""mkreadme83.py <readme82_utf8.txt> <liesmich82_utf8.txt> <outdir> : Texte fuer 0.83
(RTG-Fassung mit Picasso96-Modus, Tooltype SCREENMODE, Topaz Double)."""
import sys, os
def fix(t, pairs):
    for a, b in pairs:
        assert t.count(a) == 1, a
        t = t.replace(a, b)
    return t
en = fix(open(sys.argv[1], encoding='utf-8').read(), [
    ('v0.82 ', 'v0.83 '), ('amigaglobe82.lha contains the drawer Globe82', 'amigaglobe83.lha contains the drawer Globe83'),
    ('"lha x amigaglobe82.lha Work:"', '"lha x amigaglobe83.lha Work:"'), ('image Globe82.hdf', 'image Globe83.hdf'),
    ('stay. Save Settings keeps the mode for the next start (ScreenMode= in\nglobe.settings; delete the line to get the default mode back).',
     'stay. Save Settings keeps the mode for the next start (ScreenMode= in\nglobe.settings, RTGScreenMode= for the RTG versions, so both keep their\nown mode; delete the line to get the default mode back).'),
    ('''The RTG version (globeRTG) opens its own screen with 256 colours in
the size of the Workbench (e.g. 1024x768 with 8 bits instead of 16);
the same engine as the full screen version, with all effects. Screen
Mode chooses another resolution, Save Settings keeps it. Without a
graphics card it starts like globe.''',
     '''The RTG version (globeRTG) opens its own Picasso96 screen with 256
colours (8 bits); the same engine as the full screen version, with all
effects. Since 0.83 it always looks for an RTG mode, also when the
Workbench runs on the Amiga chipset: in the size from the icon's
tooltype (1024x768 in the supplied icons), without the tooltype in the
size of the Workbench if it is on the graphics card, otherwise
1024x768. Without Picasso96 it opens a screen like the Workbench.

Tooltype SCREENMODE (program icons; a saved mode takes precedence):
  SCREENMODE=1024x768     width x height, the best 8-bit mode of that size
  SCREENMODE=$50051000    a mode ID (also 0x50051000)
  SCREENMODE=WORKBENCH    like the Workbench, with 256 colours
The icons of globe and globe_fpu contain the switched-off example
(SCREENMODE=640x512); without it they open HiRes-Lace.

Font: on screens with square pixels (HiRes-Lace, RTG modes) the globe
uses "Topaz Double Sans" 16 (8x16 pixels, by Alex Limi, Aminet
text/bfont/TopazDouble.lha). It lies in the drawer Fonts next to the
program (or in FONTS:); without it the normal screen font is used,
whose letters are only half as high there.''')])
de = fix(open(sys.argv[2], encoding='utf-8').read(), [
    ('v0.82 ', 'v0.83 '), ('amigaglobe82.lha enthält den Ordner Globe82', 'amigaglobe83.lha enthält den Ordner Globe83'),
    ('"lha x amigaglobe82.lha Work:"', '"lha x amigaglobe83.lha Work:"'), ('Festplatten-Image Globe82.hdf', 'Festplatten-Image Globe83.hdf'),
    ('nächsten Start (ScreenMode= in globe.settings; Zeile löschen = wieder\nStandardmodus).',
     'nächsten Start (ScreenMode= in globe.settings, RTGScreenMode= für die\nRTG-Fassungen, damit beide ihren Modus behalten; Zeile löschen =\nwieder Standardmodus).'),
    ('''Die RTG-Fassung (globeRTG) öffnet einen eigenen Bildschirm mit 256
Farben in der Größe der Workbench (z. B. 1024x768 mit 8 statt 16 Bit);
dieselbe Engine wie im Vollbild, mit allen Effekten. Mit "Bildschirm-
modus" wählt man eine andere Auflösung, "Einstellungen speichern"
behält sie. Ohne Grafikkarte startet sie wie globe.''',
     '''Die RTG-Fassung (globeRTG) öffnet einen eigenen Picasso96-Bildschirm
mit 256 Farben (8 Bit); dieselbe Engine wie im Vollbild, mit allen
Effekten. Seit 0.83 sucht sie immer einen RTG-Modus, auch wenn die
Workbench auf dem Amiga-Chipsatz läuft: in der Größe aus dem Tooltype
des Icons (1024x768 in den mitgelieferten Icons), ohne Tooltype in der
Größe der Workbench, wenn diese auf der Grafikkarte liegt, sonst
1024x768. Ohne Picasso96 öffnet sie einen Bildschirm wie die Workbench.

Tooltype SCREENMODE (Programm-Icons; ein gespeicherter Modus geht vor):
  SCREENMODE=1024x768     Breite x Höhe, bester 8-Bit-Modus dieser Größe
  SCREENMODE=$50051000    eine Modus-ID (auch 0x50051000)
  SCREENMODE=WORKBENCH    wie die Workbench, mit 256 Farben
Die Icons von globe und globe_fpu enthalten das abgeschaltete Beispiel
(SCREENMODE=640x512); ohne Tooltype öffnen sie HiRes-Lace.

Schrift: Auf Bildschirmen mit quadratischen Pixeln (HiRes-Lace,
RTG-Modi) nimmt der Globus "Topaz Double Sans" 16 (8x16 Pixel, von Alex
Limi, Aminet text/bfont/TopazDouble.lha). Sie liegt im Ordner Fonts
neben dem Programm (oder in FONTS:); ohne sie wird die normale
Bildschirmschrift benutzt, deren Buchstaben dort nur halb so hoch sind.''')])
for name, txt in (('readme.txt', en), ('liesmich.txt', de)):
    open(os.path.join(sys.argv[3], name), 'w', encoding='latin-1').write(txt)
    open(os.path.join(sys.argv[3], name.replace('.txt', '_utf8.txt')), 'w', encoding='utf-8').write(txt)
print('ok')
