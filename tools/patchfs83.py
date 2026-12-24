"""patchfs83.py <fullscreen82.inc> <fullscreen.inc> : Amiga Globe 0.83
- Startmodus (startMode): Tooltype SCREENMODE im Programm-Icon (WxH, $ID/0xID oder WORKBENCH);
  RTG-Version: Picasso96-Modus (p96BestModeIDTagList, 8 Bit CLUT) in Tooltype-Groesse, ohne Tooltype
  Workbench-Groesse falls die Workbench RTG ist, sonst 1024x768; ohne Picasso96 wie bisher (wbMode8).
  Bisher nahm die RTG-Fassung den Modus der Workbench in 8 Bit -> auf einer PAL-Workbench PAL-HiRes-Lace.
- Gespeicherter Modus (Settings) hat Vorrang; der Startmodus wird nicht gespeichert.
- Bildschirme mit quadratischen Pixeln: Schrift Topaz Double Sans 16 (FONTS: oder PROGDIR:Fonts), SA_Font;
  die Schrift wird mit LoadSeg/AddFont geladen (diskfont.library nicht noetig)."""
import sys
t = open(sys.argv[1], encoding='latin-1').read()
def rep(a, b, n=1):
    global t
    assert t.count(a) == n, (t.count(a), a[:70])
    t = t.replace(a, b)

rep('''ULONG modeID;                   /* Bildschirmmodus (globe70, Settings), 0 = HiRes-Lace */
short openDisplay();

#ifdef RTGSCREEN
ULONG wbMode8()''', '''ULONG modeID;                   /* Bildschirmmodus (globe70, Settings), 0 = HiRes-Lace */
ULONG modeStart;                /* 0.83: Startmodus aus Tooltype/RTG, wird nicht gespeichert */
short openDisplay();

ULONG wbMode8()''')
rep('''    UnlockPubScreen(NULL, wb);
    return id == INVALID_ID ? 0 : id;
}
#endif
''', '''    UnlockPubScreen(NULL, wb);
    return id == INVALID_ID ? 0 : id;
}

/* --- 0.83: Tooltypes, Picasso96, Topaz Double --- */
#include <workbench/startup.h>
#include <proto/icon.h>
struct Library *IconBase = NULL;
extern struct WBStartup *_WBenchMsg;

static ULONG p96BestMode(struct Library *base, ULONG *tags)     /* p96BestModeIDTagList, LVO -60 */
{
    register ULONG res __asm("d0");
    register struct Library *a6 __asm("a6") = base;
    register ULONG *a0 __asm("a0") = tags;

    __asm volatile ("jsr a6@(-60:W)" : "=r" (res), "+r" (a0) : "r" (a6) : "d1", "a1", "cc", "memory");
    return res;
}

static ULONG p96BitMapAttr(struct Library *base, struct BitMap *bm, ULONG attr)   /* LVO -42 */
{
    register ULONG res __asm("d0") = attr;
    register struct Library *a6 __asm("a6") = base;
    register struct BitMap *a0 __asm("a0") = bm;

    __asm volatile ("jsr a6@(-42:W)" : "+r" (res), "+r" (a0) : "r" (a6) : "d1", "a1", "cc", "memory");
    return res;
}

void toolMode(id, w, h, wb)             /* SCREENMODE= aus dem eigenen Icon */
ULONG *id;
long *w, *h;
short *wb;
{
    char name[108], path[120], *v, *p;
    struct DiskObject *d;

    *id = 0; *w = *h = 0; *wb = 0;
    if (!(IconBase = OpenLibrary("icon.library", 36L))) return;
    name[0] = 0;
    if (_WBenchMsg && _WBenchMsg->sm_NumArgs) strncpy(name, (char *)_WBenchMsg->sm_ArgList[0].wa_Name, 100);
    else if (!GetProgramName(name, 100L)) name[0] = 0;
    name[100] = 0;
    strcpy(path, "PROGDIR:"); strcat(path, (char *)FilePart(name));
    if (name[0] && (d = GetDiskObject(path)))
    {
        if ((v = (char *)FindToolType(d->do_ToolTypes, "SCREENMODE")))
        {
            if ((v[0] | 32) == 'w') *wb = 1;                    /* WORKBENCH */
            else if (v[0] == '$' || (v[0] == '0' && (v[1] | 32) == 'x'))
            {
                for (p = v + (v[0] == '$' ? 1 : 2); ; p++)
                    if (*p >= '0' && *p <= '9') *id = *id * 16 + *p - '0';
                    else if ((*p | 32) >= 'a' && (*p | 32) <= 'f') *id = *id * 16 + (*p | 32) - 'a' + 10;
                    else break;
            }
            else
            {
                *w = atol(v);
                for (p = v; *p && (*p | 32) != 'x'; p++) ;
                if (*p) *h = atol(p + 1);
                if (*w < 320 || *h < 200) *w = *h = 0;
            }
        }
        FreeDiskObject(d);
    }
    CloseLibrary(IconBase); IconBase = NULL;
}

ULONG p96Mode(w, h)                     /* 8-Bit-Modus von Picasso96, 0 = kein Picasso96 */
long w, h;
{
    static ULONG tg[] = { 0x80000063L, 0, 0x80000064L, 0, 0x80000065L, 8, 0x80000061L, 2 /*RGBFF_CLUT*/, 0 };
    struct Library *P96 = OpenLibrary("Picasso96API.library", 2L);
    struct Screen *wb;
    ULONG id;

    if (!P96) return 0;
    if (!w && (wb = LockPubScreen(NULL)))   /* ohne Tooltype: Groesse der Workbench, wenn sie RTG ist */
    {
        if (p96BitMapAttr(P96, wb->RastPort.BitMap, 8L /*P96BMA_ISP96*/)) w = wb->Width, h = wb->Height;
        UnlockPubScreen(NULL, wb);
    }
    if (!w) w = 1024, h = 768;
    tg[1] = w; tg[3] = h;
    id = p96BestMode(P96, tg);
    CloseLibrary(P96);
    return id == INVALID_ID ? 0 : id;
}

ULONG startMode()                       /* Modus ohne gespeicherte Einstellung */
{
    ULONG id;
    long w, h;
    short wbm;

    toolMode(&id, &w, &h, &wbm);
    if (id) return id;
    if (wbm) return wbMode8();
#ifdef RTGSCREEN
    if ((id = p96Mode(w, h))) return id;
    return wbMode8();                   /* ohne Picasso96 */
#else
    if (w && GfxBase->LibNode.lib_Version >= 39)
    {
        static ULONG bt[] = { BIDTAG_NominalWidth, 0, BIDTAG_NominalHeight, 0, BIDTAG_Depth, 8, TAG_DONE };

        bt[1] = w; bt[3] = h;
        id = BestModeIDA((struct TagItem *)bt);
        return id == INVALID_ID ? 0 : id;
    }
    return 0;
#endif
}

static struct TextAttr tdAttr = { (STRPTR)"globe_tdsans.font", 16, 0, 0 };
struct TextFont *tdFont;
BPTR tdSeg;

short tdOpen()                          /* Topaz Double Sans 16 selbst laden (ohne diskfont.library) */
{
    static short tried;
    struct TextFont *tf;

    if (tdFont || tried) return tdFont != NULL;
    tried = 1;
    if (!(tdSeg = LoadSeg("FONTS:Topaz Double Sans/16")) &&
        !(tdSeg = LoadSeg("PROGDIR:Fonts/Topaz Double Sans/16"))) return 0;
    tf = (struct TextFont *)((UBYTE *)BADDR(tdSeg) + 8 + 54);     /* moveq/rts, DiskFontHeader */
    if (tf->tf_YSize != 16 || tf->tf_LoChar > 32 || tf->tf_HiChar < 0xBF)
    {
        UnLoadSeg(tdSeg); tdSeg = 0;
        return 0;
    }
    tf->tf_Message.mn_Node.ln_Name = (char *)tdAttr.ta_Name;    /* eigener Name, kein Konflikt */
    tf->tf_Message.mn_Node.ln_Type = NT_FONT;
    tf->tf_Flags |= FPF_DISKFONT;
    tf->tf_Accessors = 0;
    AddFont(tf);
    if (!(tdFont = OpenFont(&tdAttr))) RemFont(tf), UnLoadSeg(tdSeg), tdSeg = 0;
    return tdFont != NULL;
}

void tdClose()
{
    if (tdFont) CloseFont(tdFont), RemFont(tdFont), tdFont = NULL;
    if (tdSeg) UnLoadSeg(tdSeg), tdSeg = 0;
}

short squareMode(id)                    /* quadratische Pixel (wie aspY 240..272) */
ULONG id;
{
    struct DisplayInfo di;
    long a;

    if (GfxBase->LibNode.lib_Version < 36 ||
        !GetDisplayInfoData(NULL, (APTR)&di, (long)sizeof(di), DTAG_DISP, id) ||
        di.Resolution.x <= 0 || di.Resolution.y <= 0) return 0;
    a = 256L * di.Resolution.x / di.Resolution.y;
    return a >= 240 && a <= 272;
}
''')
rep('''          0x80000036L /*SA_ShowTitle*/, 0L, 0L };''',
    '''          0x80000036L /*SA_ShowTitle*/, 0L, 1L /*TAG_IGNORE / SA_Font*/, 0L, 0L };''')
rep('''#ifdef RTGSCREEN
      {   static short tried;           /* RTG-Version: ohne Einstellung 8 Bit wie die Workbench (0.77) */
          if (!modeID && !tried) tried = 1, modeID = wbMode8();
      }
#endif
      stags[1] = modeID ? modeID : 0x8004L;   /* gewaehlter Modus (Settings) oder HiRes-Lace */
      if (modeID && GfxBase->LibNode.lib_Version >= 39)   /* Modus mit 256 Farben (auch RTG): 8 Bit (globe71) */''',
'''      {   static short tried;           /* 0.83: Startmodus aus Tooltype bzw. Picasso96 (RTG-Version) */
          if (!modeID && !tried) tried = 1, modeStart = startMode();
      }
      stags[1] = modeID ? modeID : modeStart ? modeStart : 0x8004L;   /* Settings, Start oder HiRes-Lace */
      stags[18] = 1L; stags[19] = 0L;
      if (squareMode(stags[1]) && tdOpen())     /* 0.83: quadratische Pixel -> Topaz Double */
          stags[18] = 0x8000002BL /*SA_Font*/, stags[19] = (ULONG)&tdAttr;
      if (stags[1] != 0x8004L && GfxBase->LibNode.lib_Version >= 39)   /* Modus mit 256 Farben (auch RTG): 8 Bit (globe71) */''')
rep('''          if (GetDisplayInfoData(NULL, (APTR)&dm, (long)sizeof(dm), DTAG_DIMS, modeID) &&''',
    '''          if (GetDisplayInfoData(NULL, (APTR)&dm, (long)sizeof(dm), DTAG_DIMS, stags[1]) &&''')
rep('''      if (Bildschirm == NULL && modeID)          /* Modus geht nicht: Standard */
      {
          modeID = 0; return openDisplay();
      }''', '''      if (Bildschirm == NULL && (modeID || modeStart))   /* Modus geht nicht: Standard */
      {
          modeID = modeStart = 0; return openDisplay();
      }''')
open(sys.argv[2], 'w', encoding='latin-1').write(t)
print('ok')
