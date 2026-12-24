VOID				CloseLibrary();
VOID				CloseScreen();
VOID				CloseWindow();
VOID				Draw();
VOID				Exit();
struct Message *		GetMsg();
VOID				Move();
struct Library *		OpenLibrary();
struct Screen *			OpenScreen();
struct Window *			OpenWindow();
VOID				RectFill();
VOID				ReplyMsg();
VOID				SetAPen();
VOID				SetDrMd();
LONG				Text();
VOID				Flood();
LONG				Wait();
VOID				WritePixel();

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct IntuiMessage *message;
struct Screen	*Bildschirm;
struct Window	*Fenster;
struct ViewPort *vp; 
struct RastPort *rp;

#pragma amicall(IntuitionBase, 0x1da, QueryOverscan(a0,a1,d0))
#pragma amicall(GfxBase, 0x318, GetVPModeID(a0))
ULONG GetVPModeID();
#pragma amicall(GfxBase, 0x378, SetChipRev(d0))
ULONG SetChipRev();

struct NewScreen NewScreenStructure = {
	0,0,	           /* screen XY origin relative to View */
//	724,566,           /* screen width and height */
        640,512,           /* screen width and height */
	2,                 /* screen depth (number of bitplanes) */
	0,1,	           /* detail and block pens */
	LACE+HIRES,        /* display modes for this screen */
	CUSTOMSCREEN,	   /* screen type */
	NULL,              /* pointer to default screen font */
	NULL,              /* screen title */
	NULL,              /* first in list of custom screen gadgets */
	NULL	           /* pointer to custom BitMap structure */
};

#define NEWSCREENSTRUCTURE NewScreenStructure



struct NewWindow NewWindowStructure1 = {
	0,0,	                              /* window XY origin relative to TopLeft of screen */
//	724,566,                              /* window width and height */
	640,512,                              /* window width and height */
	0,1,	                              /* detail and block pens */
	MOUSEBUTTONS | RAWKEY | CLOSEWINDOW,  /* IDCMP flags */
	BORDERLESS+ACTIVATE+NOCAREREFRESH+RMBTRAP,    /* other window flags */
	NULL,                                 /* first gadget in gadget list */
	NULL,                                 /* custom CHECKMARK imagery */
	NULL,                                 /* window title */
	NULL,                                 /* custom screen pointer */
	NULL,                                 /* custom bitmap */
	5,5,	                              /* minimum width and height */
	-1,-1,	                              /* maximum width and height */
	CUSTOMSCREEN,	                      /* destination screen type */
};

ULONG modeID;                   /* Bildschirmmodus (globe70, Settings), 0 = HiRes-Lace */
ULONG modeStart;                /* 0.83: Startmodus aus Tooltype/RTG, wird nicht gespeichert */
short openDisplay();

ULONG wbMode8()                 /* RTG-Version (0.77): 8-Bit-Modus wie die Workbench, 0 = keiner */
{
    static ULONG bt[] = { BIDTAG_SourceID, 0, BIDTAG_Depth, 8, BIDTAG_NominalWidth, 0,
                          BIDTAG_NominalHeight, 0, TAG_DONE };
    struct Screen *wb;
    ULONG id = INVALID_ID;

    if (GfxBase->LibNode.lib_Version < 39 || !(wb = LockPubScreen(NULL))) return 0;
    if ((bt[1] = GetVPModeID(&wb->ViewPort)) != INVALID_ID)
    {
        bt[5] = wb->Width; bt[7] = wb->Height;
        id = BestModeIDA((struct TagItem *)bt);
    }
    UnlockPubScreen(NULL, wb);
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

void openlibs()
{
	IntuitionBase =
	(struct IntuitionBase *)OpenLibrary("intuition.library",0L);
	if (IntuitionBase == NULL)  Exit(FALSE);

	GfxBase =
	(struct GfxBase *)OpenLibrary("graphics.library",0L);
	if (GfxBase == NULL)
	{
		CloseLibrary(IntuitionBase);
		Exit(FALSE);
	}
	if (!openDisplay())
	{
		CloseLibrary(GfxBase);
		CloseLibrary(IntuitionBase);
		printf("Bildschirm \366ffnen nicht m\366glich\n");
		Exit(FALSE);
	}
}

short openDisplay()             /* Schirm + Fenster; 0 = geht nicht (globe70: auch zum Wechseln) */
{
  Bildschirm = NULL; Fenster = NULL; safeL = safeT = safeR = safeB = 0;
  if (IntuitionBase->LibNode.lib_Version >= 36)
  {   /* HiRes-Interlace, Standardmonitor (PAL/NTSC), maximaler Overscan */
      static ULONG stags[] = { 0x80000032L /*SA_DisplayID*/, 0x8004L /*HIRESLACE_KEY*/,
          0x80000034L /*SA_Overscan*/, 3L /*OSCAN_MAX*/,
          0x80000023L /*SA_Width*/, ~0L, 0x80000024L /*SA_Height*/, ~0L,
          0x80000025L /*SA_Depth*/, 2L, 0x8000002DL /*SA_Type*/, CUSTOMSCREEN,
          0x80000026L /*SA_DetailPen*/, 0L, 0x80000027L /*SA_BlockPen*/, 1L,
          0x80000036L /*SA_ShowTitle*/, 0L, 1L /*TAG_IGNORE / SA_Font*/, 0L, 0L };
      struct Screen *OpenScreenTagList();

      if (GfxBase->LibNode.lib_Version >= 39)   /* AGA: 256 Farben */
      {
          if (!(GfxBase->ChipRevBits0 & 4))     /* ohne SetPatch ist AGA aus */
              SetChipRev(0xFFFFFFFFL);
          if (GfxBase->ChipRevBits0 & 4) stags[9] = 8L;
      }
      {   static short tried;           /* 0.83: Startmodus aus Tooltype bzw. Picasso96 (RTG-Version) */
          if (!modeID && !tried) tried = 1, modeStart = startMode();
      }
      stags[1] = modeID ? modeID : modeStart ? modeStart : 0x8004L;   /* Settings, Start oder HiRes-Lace */
      stags[18] = 1L; stags[19] = 0L;
      if (squareMode(stags[1]) && tdOpen())     /* 0.83: quadratische Pixel -> Topaz Double */
          stags[18] = 0x8000002BL /*SA_Font*/, stags[19] = (ULONG)&tdAttr;
      if (stags[1] != 0x8004L && GfxBase->LibNode.lib_Version >= 39)   /* Modus mit 256 Farben (auch RTG): 8 Bit (globe71) */
      {
          struct DimensionInfo dm;

          if (GetDisplayInfoData(NULL, (APTR)&dm, (long)sizeof(dm), DTAG_DIMS, stags[1]) &&
              dm.MaxDepth >= 8) stags[9] = 8L;
      }
      Bildschirm = OpenScreenTagList(0L, stags);
      if (Bildschirm == NULL && stags[9] == 8L)  /* sonst 4 Farben */
      {
          stags[9] = 2L;
          Bildschirm = OpenScreenTagList(0L, stags);
      }
      if (Bildschirm == NULL && (modeID || modeStart))   /* Modus geht nicht: Standard */
      {
          modeID = modeStart = 0; return openDisplay();
      }
  }
  else Bildschirm = 0;
  if (Bildschirm == NULL)        /* KS 1.x oder Modus nicht verfuegbar */
      Bildschirm = (struct Screen*)OpenScreen(&NewScreenStructure);
  if (Bildschirm == NULL) return 0;
  else {
  
   /* Farbpalette setzen: */
     for (i=0; i<4; i++)
      SetRGB4(&Bildschirm->ViewPort, i, palette[0][i][0], palette[0][i][1], palette[0][i][2]);
  
  }
  
  	NewWindowStructure1.Screen = Bildschirm;
	NewWindowStructure1.Width  = Bildschirm->Width;     /* Fenster = ganzer Screen */
	NewWindowStructure1.Height = Bildschirm->Height;

	Fenster =
	(struct Window *)OpenWindow(&NewWindowStructure1);
	if (Fenster == NULL)
	{
		CloseScreen(Bildschirm); Bildschirm = NULL;
		return 0;
	}

  if (IntuitionBase->LibNode.lib_Version >= 36)
  {   /* Texte im sicheren Bereich (Text-Overscan aus den Einstellungen) */
      struct Rectangle r;
      struct ViewPort *v = &Bildschirm->ViewPort;

      if (QueryOverscan(GetVPModeID(v), &r, 1L /*OSCAN_TEXT*/))
      {
          safeL = r.MinX - v->DxOffset;  safeT = r.MinY - v->DyOffset;
          safeR = Bildschirm->Width  - 1 - (r.MaxX - v->DxOffset);
          safeB = Bildschirm->Height - 1 - (r.MaxY - v->DyOffset);
          if (safeL < 0) safeL = 0; if (safeT < 0) safeT = 0;
          if (safeR < 0) safeR = 0; if (safeB < 0) safeB = 0;
      }
  }

  return 1;
}
