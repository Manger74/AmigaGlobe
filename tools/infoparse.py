"""infoparse.py: klassische .info-Dateien zerlegen/zusammensetzen (fuer mkicons82)."""
import struct
def parse(d):
    r = {}
    r['gadget'] = d[4:48]; g = struct.unpack('>LhhhhHHHLLLlLHL', d[4:48])
    o = struct.unpack('>BBLLllLLl', d[48:78]); p = 78
    r['type'], r['pos'], r['stack'] = o[0], (o[4], o[5]), o[8]
    if o[6]: r['dd'] = d[p:p + 56]; p += 56
    imgs = []
    for present in (g[8], g[9]):
        if not present: continue
        im = struct.unpack('>hhhhhLBBL', d[p:p + 20]); w, h, dep = im[2], im[3], im[4]
        n = (w + 15) // 16 * 2 * h * dep; imgs.append(d[p:p + 20 + n]); p += 20 + n
    r['imgs'] = imgs
    def rdstr():
        nonlocal p
        n = struct.unpack('>L', d[p:p + 4])[0]; s = d[p + 4:p + 4 + n]; p += 4 + n; return s.rstrip(b'\0')
    r['tool'] = rdstr() if o[2] else None
    tts = []
    if o[3]:
        n = struct.unpack('>L', d[p:p + 4])[0] // 4 - 1; p += 4
        for _ in range(n): tts.append(rdstr())
    r['tts'] = tts
    if o[7]: r['toolwin'] = rdstr()
    if o[6] and (g[14] & 0xff) >= 1: r['dd2'] = d[p:p + 6]; p += 6
    r['rest'] = d[p:]
    return r

def render(img, pal=((170,170,170),(0,0,0),(255,255,255),(102,136,187),(153,153,153),(187,187,187),(187,170,153),(255,170,153))):
    import numpy as np
    im = struct.unpack('>hhhhhLBBL', img[:20]); w, h, dep = im[2], im[3], im[4]
    rb = (w + 15) // 16 * 2; data = img[20:]
    a = np.zeros((h, w), int)
    for pl in range(dep):
        for y in range(h):
            row = data[(pl * h + y) * rb:(pl * h + y + 1) * rb]
            bits = ''.join(format(b, '08b') for b in row)[:w]
            a[y] |= np.array([int(c) << pl for c in bits])
    return np.array(pal, np.uint8)[a % len(pal)]

def render_form(rest):
    """erstes IMAG eines FORM ICON als RGB (transparent = weiss)"""
    import numpy as np
    p = 12; face = None; out = []
    while p < len(rest) - 8:
        cid = rest[p:p + 4]; n = struct.unpack('>L', rest[p + 4:p + 8])[0]; body = rest[p + 8:p + 8 + n]
        if cid == b'FACE': face = struct.unpack('>BBBBH', body[:6])
        if cid == b'IMAG':
            W, H = face[0] + 1, face[1] + 1
            tr, nc, fl, ic, pc, dep, il, pl = struct.unpack('>BBBBBBHH', body[:10])
            data = body[10:10 + il + 1]
            def unrle(src, bits, count):
                vals, acc, nb, i = [], 0, 0, 0
                bitsrc = ''.join(format(b, '08b') for b in src)
                pos = 0
                def get(k):
                    nonlocal pos
                    v = int(bitsrc[pos:pos + k], 2); pos += k; return v
                res = []
                while len(res) < count and pos + 8 <= len(bitsrc):
                    c = get(8)
                    if c > 128: v = get(bits); res += [v] * (257 - c)
                    elif c < 128: res += [get(bits) for _ in range(c + 1)]
                return res[:count]
            pix = unrle(data, dep, W * H) if ic else list(data[:W * H])
            pal = body[10 + il + 1:10 + il + 1 + pl + 1] if fl & 2 else None
            if pal is None and out: pal = out[0][1]
            out.append((pix, pal, W, H, tr if fl & 1 else -1))
        p += 8 + n + (n & 1)
    pix, pal, W, H, tr = out[0]
    a = np.full((H, W, 3), 255, np.uint8)
    for i, v in enumerate(pix):
        if v != tr: a[i // W, i % W] = list(pal[3 * v:3 * v + 3])
    return a
