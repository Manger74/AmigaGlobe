"""mkicons83.py <icons81-ordner> <paket-ordner> : Icons fuer das Paket amigaglobe83.lha (Amiga Globe 0.83).
Paket (Ordner Globe83): Schubladen-Icon Globe83.info (nur Icons, nach Symbolen, 3 Reihen: Programme,
Install/Installieren, Texte), Programm-Icons (aus 0.81, mit Position und Tooltype SCREENMODE), Install-Icons (Projekt, Default Tool
Installer), Text-Icons. In <paket>/Globe83/Icons die Fassungen fuer den installierten Ordner AmigaGlobe
(ohne Installer, 2 Reihen). Bilder: klassisch 2 Bitplanes (WB-Stifte) + OS3.5-Farbbild (FORM ICON)."""
import sys, os, struct
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from infoparse import parse
from PIL import Image, ImageDraw

src, dst = sys.argv[1], sys.argv[2]
pkg = os.path.join(dst, 'Globe83'); ico = os.path.join(pkg, 'Icons')
os.makedirs(ico, exist_ok=True)

def rle(data):                                  # ByteRun1
    o, i, n = bytearray(), 0, len(data)
    while i < n:
        j = i
        while j < n and j - i < 128 and data[j] == data[i]: j += 1
        if j - i >= 3:
            o += bytes([257 - (j - i), data[i]]); i = j; continue
        j = i
        while j < n and j - i < 128 and not (j + 2 < n and data[j] == data[j + 1] == data[j + 2]): j += 1
        o += bytes([j - i - 1]) + bytes(data[i:j]); i = j
    return bytes(o)

def imag(pixels, palette):
    data = rle(bytes(pixels)); palb = bytes(v for c in palette for v in c)
    return struct.pack('>BBBBBBHH', 0, len(palette) - 1, 1 | 2, 1, 0, 8, len(data) - 1, len(palb) - 1) + data + palb

def chunk(cid, body):
    return cid + struct.pack('>L', len(body)) + body + (b'\0' if len(body) & 1 else b'')

def icon(path, kind, idx, pal, pen, pos, tool=None, tts=(), stack=4096, dd=None):
    """kind 2 Schublade, 3 Programm, 4 Projekt; idx Farbindizes (0 transparent), pen WB-Stift je Index"""
    H, W = idx.shape
    dark = [(0, 0, 0)] + [tuple(int(v * 0.6) for v in c) for c in pal[1:]]
    flat = idx.ravel().tolist()
    face = struct.pack('>BBBBH', W - 1, H - 1, 1, 0x11, 3 * len(pal) - 1)
    form = b'ICON' + chunk(b'FACE', face) + chunk(b'IMAG', imag(flat, pal)) + chunk(b'IMAG', imag(flat, dark))
    glow = b'FORM' + struct.pack('>L', len(form)) + form
    p = np.array(pen)[idx]; WW = (W + 15) // 16 * 16; planes = b''
    for b in range(2):
        for y in range(H):
            bits = ''.join('1' if x < W and (p[y, x] >> b) & 1 else '0' for x in range(WW))
            planes += int(bits, 2).to_bytes(WW // 8, 'big')
    gadget = struct.pack('>LhhhhHHHLLLlLHL', 0, 0, 0, W, H + 1, 0x0004, 0x0003, 0x0001, 1, 0, 0, 0, 0, 0, 1)
    dobj = struct.pack('>HH', 0xE310, 1) + gadget + struct.pack('>BBLLllLLl', kind, 0, 1 if tool else 0,
                       1 if tts else 0, pos[0], pos[1], 1 if dd else 0, 0, stack)
    out = dobj
    if dd:                                      # DrawerData: NewWindow + CurrentX/Y
        l, t, w, h = dd
        out += struct.pack('>hhhhBBLLLLLLLhhhhH', l, t, w, h, 255, 255, 0, 0x0200107F, 0, 0, 0, 0, 0,
                           96, 64, -1, -1, 1) + struct.pack('>ll', 0, 0)
    out += struct.pack('>hhhhhLBBL', 0, 0, W, H, 2, 1, 3, 0, 0) + planes
    if tool: out += struct.pack('>L', len(tool) + 1) + tool.encode('latin-1') + b'\0'
    if tts:
        out += struct.pack('>L', 4 * (len(tts) + 1))
        for s in tts: out += struct.pack('>L', len(s) + 1) + s.encode('latin-1') + b'\0'
    if dd: out += struct.pack('>LH', 1, 1)      # DrawerData2: nur Icons, nach Symbolen
    open(path, 'wb').write(out + glow)

def setpos(srcf, dstf, pos):                    # vorhandenes Icon kopieren, Position setzen
    d = bytearray(open(srcf, 'rb').read())
    d[58:66] = struct.pack('>ll', *pos)
    open(dstf, 'wb').write(bytes(d))

def rebuild(srcf, dstf, kind, pos, tool=None, tts=(), stack=4096, dd=None):
    """Gerrys Icon (Bilder, FORM ICON) mit unseren Werten neu schreiben"""
    r = parse(open(srcf, 'rb').read())
    g = bytearray(r['gadget']); g[40:44] = struct.pack('>L', 1)          # UserData: Revision 1
    out = struct.pack('>HH', 0xE310, 1) + bytes(g) + struct.pack('>BBLLllLLl', kind, 0, 1 if tool else 0,
          1 if tts else 0, pos[0], pos[1], 1 if dd else 0, 0, stack)
    if dd:
        l, t, w, h = dd
        out += struct.pack('>hhhhBBLLLLLLLhhhhH', l, t, w, h, 255, 255, 0, 0x0200107F, 0, 0, 0, 0, 0,
                           96, 64, -1, -1, 1) + struct.pack('>ll', 0, 0)
    out += b''.join(r['imgs'])
    if tool: out += struct.pack('>L', len(tool) + 1) + tool.encode('latin-1') + b'\0'
    if tts:
        out += struct.pack('>L', 4 * (len(tts) + 1))
        for t in tts: out += struct.pack('>L', len(t) + 1) + t.encode('latin-1') + b'\0'
    if dd: out += struct.pack('>LH', 1, 1)
    rest = bytearray(r['rest'])
    if rest[12:16] == b'FACE': rest[22] |= 1                          # rahmenlos wie die Globus-Icons
    open(dstf, 'wb').write(out + bytes(rest))

def size(f):
    d = open(f, 'rb').read(); return struct.unpack('>hh', d[12:16])

# --- Bilder
PAL = [(0, 0, 0), (40, 40, 40), (245, 245, 240), (185, 185, 180), (110, 110, 110),
       (34, 68, 204), (0, 136, 34), (238, 238, 238), (232, 122, 36), (226, 190, 92), (170, 130, 50)]
PEN = [0, 1, 2, 0, 1, 3, 3, 2, 3, 2, 1]

def canvas(W, H):
    img = Image.new('P', (W, H), 0)
    img.putpalette([v for c in PAL for v in c] + [0] * (768 - 3 * len(PAL)))
    return img, ImageDraw.Draw(img)

def globe(d, x, y, r):
    d.ellipse((x - r, y - r, x + r, y + r), fill=5, outline=1)
    d.polygon([(x - r // 3, y - r // 2), (x + r // 6, y - r * 2 // 3), (x + r // 3, y - r // 6),
               (x, y + r // 2), (x - r // 3, y + r // 6)], fill=6)

def install_img():                              # Karton mit Globus und Pfeil nach unten
    W, H = 40, 40
    img, d = canvas(W, H)
    d.polygon([(4, 14), (20, 8), (36, 14), (36, 34), (20, 39), (4, 34)], fill=9, outline=1)
    d.polygon([(4, 14), (20, 19), (36, 14), (20, 8)], fill=3, outline=1)
    d.line((20, 19, 20, 39), fill=10)
    globe(d, 12, 28, 6)
    d.polygon([(24, 0), (31, 0), (31, 6), (35, 6), (27, 14), (20, 6), (24, 6)], fill=8, outline=1)
    return np.array(img).astype(int)

def drawer_img():                               # Schublade mit Globus
    W, H = 48, 36
    img, d = canvas(W, H)
    d.rectangle((2, 8, 45, 35), fill=9, outline=1)
    d.polygon([(2, 8), (8, 1), (40, 1), (45, 8)], fill=3, outline=1)
    d.rectangle((6, 12, 41, 31), fill=10, outline=1)
    d.rectangle((17, 20, 30, 23), fill=4, outline=1)
    globe(d, 37, 9, 8)
    return np.array(img).astype(int)

# --- Anordnung (WB-Koordinaten im Fenster)
COL = [60, 170, 280, 390]                       # Spaltenmitten
ROW = [4, 70, 134]                              # Oberkanten der Reihen
progs = ['globe', 'globe_fpu', 'globeRTG', 'globeRTG_fpu']
for k, p in enumerate(progs):                   # 0.83: Tooltype SCREENMODE (RTG: 1024x768)
    s81 = os.path.join(src, p.replace('globe', 'globe81') + '.info')
    w, h = size(s81)
    rebuild(s81, os.path.join(pkg, p + '.info'), 3, (COL[k] - w // 2, ROW[0]), stack=20000,
            tts=('SCREENMODE=1024x768',) if 'RTG' in p else ('(SCREENMODE=640x512)',))
I = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'icons')   # Gerrys Icons (24.12.)
for k, name in enumerate(('Install', 'Installieren')):
    w, h = size(os.path.join(I, 'install.info'))
    rebuild(os.path.join(I, 'install.info'), os.path.join(pkg, name + '.info'), 4, (COL[1 + k] - w // 2, ROW[1]),
            tool='Installer', tts=('APPNAME=Amiga Globe', 'MINUSER=AVERAGE', 'DEFUSER=AVERAGE'), stack=20000)
for k, t in enumerate(('liesmich.txt', 'readme.txt')):
    w, h = size(os.path.join(I, 'ReadMe.info'))
    for d, row in ((pkg, ROW[2]), (ico, ROW[1])):
        rebuild(os.path.join(I, 'ReadMe.info'), os.path.join(d, t + '.info'), 4, (COL[1 + k] - w // 2, row),
                tool='SYS:Utilities/MultiView', stack=8000)
NOPOS = (-2147483648, -2147483648)
rebuild(os.path.join(I, 'drawer.info'), os.path.join(dst, 'Globe83.info'), 2, NOPOS, dd=(40, 15, 470, 238))
rebuild(os.path.join(I, 'drawer.info'), os.path.join(ico, 'AmigaGlobe.info'), 2, NOPOS, dd=(40, 15, 470, 168))
print('Icons ok')

