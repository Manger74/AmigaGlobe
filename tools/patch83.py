"""patch83.py <globe82.c> <globe83.c> : Amiga Globe 0.83 (Gerry, 24.12.2026)
- RTG-Fassung speichert ihren Modus unter RTGScreenMode=, die Vollbild-Fassung unter ScreenMode=;
  beim Speichern bleibt der Eintrag der anderen Fassung erhalten (gemeinsame globe.settings).
- About: Zeilenabstand aus der Schrifthoehe (Topaz Double 16 Pixel auf quadratischen Pixeln).
- Topaz Double beim Beenden schliessen. (Startmodus/Tooltypes/Schrift: patchfs83.py)"""
import sys
t = open(sys.argv[1], encoding='latin-1').read()
def rep(a, b, n=1):
    global t
    assert t.count(a) == n, (t.count(a), a[:70])
    t = t.replace(a, b)

rep('/**              v0.82               **/', '/**              v0.83               **/')
rep('"Amiga Globe 0.82"', '"Amiga Globe 0.83"')
# --- Modus-Schluessel je Fassung
rep('''    sprintf(buf + len, "ScreenMode=%lx\\n", modeID);
    return len + strlen(buf + len);
}''', '''    sprintf(buf + len, "%s%lx\\n", SMKEY, modeID);
    len += strlen(buf + len);
    if ((k = readModeKey(SMOTHER)))     /* Modus der anderen Fassung behalten (0.83) */
        sprintf(buf + len, "%s%lx\\n", SMOTHER, (ULONG)k), len += strlen(buf + len);
    return len;
}''')
rep('''ULONG readModeID()                      /* ScreenMode aus globe.settings, vor dem Oeffnen */
{''', '''ULONG readModeKey();

ULONG readModeID()                      /* ScreenMode bzw. RTGScreenMode aus globe.settings (0.83) */
{
    return readModeKey(SMKEY);
}

ULONG readModeKey(key)
char *key;
{''')
rep('''        if ((p == buf || p[-1] == '\\n') && !strncmp(p, "ScreenMode=", 11))
        {
            for (p += 11; ; p++)''', '''        if ((p == buf || p[-1] == '\\n') && !strncmp(p, key, (long)strlen(key)))
        {
            for (p += strlen(key); ; p++)''')
rep('''long settingsText(buf)                  /* "Name=Wert" je Zeile, Laenge */''',
    '''#ifdef RTGSCREEN                        /* 0.83: eigener Modus-Eintrag je Fassung */
#define SMKEY "RTGScreenMode="
#define SMOTHER "ScreenMode="
#else
#define SMKEY "ScreenMode="
#define SMOTHER "RTGScreenMode="
#endif
ULONG readModeKey();

long settingsText(buf)                  /* "Name=Wert" je Zeile, Laenge */''')
# k in settingsText ist short -> eigener long fuer den Modus
rep('''    long len;
    short k, v;

    for (k = len = 0; k < NSET; k++)''', '''    long len;
    short k, v;
    ULONG o;

    for (k = len = 0; k < NSET; k++)''')
rep('''    if ((k = readModeKey(SMOTHER)))     /* Modus der anderen Fassung behalten (0.83) */
        sprintf(buf + len, "%s%lx\\n", SMOTHER, (ULONG)k), len += strlen(buf + len);''',
    '''    if ((o = readModeKey(SMOTHER)))     /* Modus der anderen Fassung behalten (0.83) */
        sprintf(buf + len, "%s%lx\\n", SMOTHER, o), len += strlen(buf + len);''')
# --- About: Zeilenabstand nach Schrift
rep('''        long w = 340, x;
''', '''        long w = 340, x, L = Fenster->WScreen->RastPort.TxHeight + 3, y;   /* 0.83: Zeilenabstand */
''')
rep('''        for (it = &b2; it; it = it->NextText)
        {''', '''        for (it = &b1, y = 6; it; it = it->NextText, y += L)
        {
            if (it == &b5) y += L;          /* Leerzeile */
            it->TopEdge = y;
            if (it == &b1) continue;''')
rep('''            struct Window *rw = BuildSysRequest(Fenster, &b1, NULL, &ok, 0L, w, 161L);''',
    '''            struct Window *rw = BuildSysRequest(Fenster, &b1, NULL, &ok, 0L, w, 10 * L + 51);''')
rep('''        else AutoRequest(Fenster, &b1, NULL, &ok, 0L, 0L, w, 161L);''',
    '''        else AutoRequest(Fenster, &b1, NULL, &ok, 0L, 0L, w, 10 * L + 51);''')
# --- Schrift schliessen
rep(''' if (Bildschirm) CloseScreen(Bildschirm);
 CloseLibrary(GfxBase);''', ''' if (Bildschirm) CloseScreen(Bildschirm);
 tdClose();                              /* Topaz Double (0.83) */
 CloseLibrary(GfxBase);''')
rep('''    b3.IText = (UBYTE *)T(M_ABOUT3);
    b4.IText = (UBYTE *)T(M_ABOUT4);''', '''    b3.IText = (UBYTE *)T(M_ABOUT4);       /* 0.83: Autor vor Compiler */
    b4.IText = (UBYTE *)T(M_ABOUT3);''')
open(sys.argv[2], 'w', encoding='latin-1').write(t)
print('ok')
