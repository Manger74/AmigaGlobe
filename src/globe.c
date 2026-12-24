/**************************************/
/**                                  **/
/**           Amiga Globe            **/
/**              v0.83               **/
/**                                  **/
/**        Gerald Riedhofer          **/
/**                                  **/
/**  compiled with GCC (amiga-gcc)   **/
/**                                  **/
/**************************************/

#include <exec/types.h>
#include <intuition/intuitionbase.h>
#include <intuition/intuition.h>
#include <graphics/gfxbase.h>
#include <stdio.h>
#include <math.h>
// #include <libraries/mathffp.h>
#include <graphics/gfxmacros.h>
#include <graphics/displayinfo.h>
#include <utility/hooks.h>
#include <exec/ports.h>
#include <exec/execbase.h>
#include <libraries/dos.h>
#include <libraries/dosextens.h>

/* Palettenfarben: */
#ifdef FPU040
double msin(), mcos(), matan();
#define sin(x) msin(x)
#define cos(x) mcos(x)
#define atan(x) matan(x)
#endif

long palette[4][4][3] =                 /* Hintergrund, Land, Meer, Linien */
   {
      { {2, 2, 2}, {0, 8, 2}, {2, 4,12}, {14,14,14} },   /* 1 Classic */
      { {1, 2, 4}, {12,10,6}, {4, 8,13}, {15,15,15} },   /* 2 Atlas   */
      { {15,15,15}, {13,14,15}, {7,10,13}, {14,15,15} }, /* 3 Marine (0.76: nach Gerrys Vorbild) */
      { {15,15,15}, {8,11, 4}, {2, 7,11}, {14,14,14} }   /* 4 Default (Foto) */
   };
#define NSCHEMES 4
short scheme = 4;                       /* aktuelles Farbschema (4 = Default) */
static short order[4] = { 4, 1, 2, 3 }; /* Menue/Tasten 1-4: Default, Classic, Atlas, Marine */
/* Hintergrund (Eintrag 0 der Paletten wird nicht mehr benutzt) */
static long bgRGB[3][3] = { {2,2,2}, {1,2,4}, {15,15,15} };  /* Schwarz, Dunkelblau, Weiss */
static long textDark[3] = { 1, 4, 7 };  /* Schrift/Linien auf Weiss */

short i;

short safeL = 0, safeT = 0, safeR = 0, safeB = 0;   /* Raender bis zum Text-Overscan */
#include "fullscreen.inc"    /* HiRes-Lace, max. Overscan */
//#include "rtgwindow.inc"    /* RTG: Workbench-Fenster mit Tags */
/* Einheitsvektoren x,y,z * 2^14, erzeugt mit mkvec.py --cull aus geodata/*.inc.
   Je Pfad 4 Header-Tripel: (V_POLY, n, tPoly) (Mittelpunkt) (tLine, id, dir)
   (cos r, sin r, 0), dir = Umlaufsinn des Pfads um seinen Mittelpunkt (+1/-1),
   id = Index in <tabelle>_n[] (Laendername, 0 = keiner), r = Winkelradius
   um den Mittelpunkt (NEVER: >= 90 Grad), dann n Punkte.
   Umriss-Tabellen sind in Stuecke zu 32 Punkten geteilt.
   Laender/Kuesten: Weltbank Admin0 10m (CC BY 4.0), mkworld.py vw 0.35 0.3 */
/* Die Tabellen stehen ab 0.64 in PROGDIR:Geodata/World0.geo (mkgeo.py), von
   allen Programmen gemeinsam genutzt; loadGeo() setzt die Zeiger. */
short *wbCountries_v, *wbCoast_v, *antarcticaLow_v, *antarcticaLine_v, *world0_v, *grid_v;
short *wbLakes_v, *wbLakeLine_v;        /* Seen (globe68): Flaechen, Uferlinien */
short *wbRivers_v;                      /* Fluesse (globe69) */
char **wbCountries_n, **antarcticaLow_n;
char **wbIslands_n, **wbLakeNames_n, **wbSea_n;  /* globe70: Inseln, Seen, Meere */
short *wbSea_v;                                  /* Meeresflaechen in Grad x 100 */
short *wbLandT_v, *wbLandP_v;                    /* globe71: Landfarben (Schnee+Wueste, Steppe+Wueste) */
short *wbCities_v, *wbGoto_v;                    /* Staedte, Ziele fuer "Gehe zu" */
char **wbCities_n;
#define V_END  32766
#define NEVER  (-32768)
#define VHEAD  12              /* Header-Laenge je Pfad (shorts) */
#define V_CHUNK 32765          /* Abschnittskopf in langen Ringen (globe66), wie ein Pfadkopf */
#define GRID_EQU (4*181*3)     /* Beginn Aequator in grid_v */

short m11,m12,m13,m21,m22,m23,m31,m32,m33;  /* Rotation * radius */
long deepZ;                                 /* = -radius/1.8 */
short fits;              /* ganzer Globus im Clip-Bereich -> nicht zuschneiden */
short zoomCull, capC, capS;  /* Globus groesser als das Bild: sichtbare Kappe cos/sin x 2^14 */
void makeRim();
#define OUTSIDE(x,y) ((x) < -1 || (x) > screenSizeX || (y) < -1 || (y) > screenSizeY)

short screenSizeX = 640,screenSizeY = 512,radius = 200;
short startR = 200;                         /* Radius beim Start (F1, Drehschritt) */
// short screenSizeX = 724,screenSizeY = 566,radius = 200;
//short screenSizeX = 1280,screenSizeY = 1024,radius = 400;
short centerX, centerY; 
/* Seitenverhaeltnis (globe71): Bildzeilen = Zeilen der runden Kugel x aspY / 256
   (z. B. 128 bei HiRes ohne Interlace). Projektion und Kugel rechnen "rund". */
short aspY = 256;
#define YS(d) (aspY == 256 ? (d) : (short)(((long)(d) * aspY) >> 8))
#define YV(d) (aspY == 256 ? (d) : (short)(((long)(d) << 8) / aspY))
short count = 0, move = 1, redraw, shift = 0;
short x_mouse,y_mouse,key;
float longitude, latitude, inclination = 0;       /* Bilddrehung; mit Ekliptik aus dem Sonnenstand (globe75) */
short mouseXold, mouseYold, mouseXnew, mouseYnew;

float rot_z, rot_x, rot_y;
float x,y,z;
float A,B,C,D,J,F,G,H,I;
float pi = 3.141592653589793;
float rad_a,rad_b,l;
float alpha;

long real_x,real_y,real_z,s1,s2;
long timeCount=0;
extern long atol();

struct DateStamp  MagicTime;
struct AreaInfo myAreaInfo; 
struct TmpRas myTmpRas; 

PLANEPTR workspace; 
short tmpRasX, tmpRasY;

#define AREAVECS 20000
short areaMax = AREAVECS;               /* 0.81: vor V47 nur 8000 (InitArea-Fehler) */
WORD areaArray[AREAVECS*5/2];   /* InitArea: 5 Bytes pro Vektor */ 

char timeBuffer[50];
char screenText[50];
char longLabel, latLabel;
short h,m,s,hs;

/* Stifte: Index wie palette1/2. Eigener Bildschirm: Stifte 0,3,2,1 (Weiss auf
   Stift 1, den Intuition fuer Menues nimmt), Farben per SetRGB4. Workbench (Bildschirm == NULL): Farben ab OS 3.0 per ObtainBestPen
   von der Workbench leihen, sonst bleiben deren Stifte 0..3. */
#pragma amicall(GfxBase, 0x348, ObtainBestPenA(a0,d1,d2,d3,a1))
#pragma amicall(GfxBase, 0x3b4, ReleasePen(a0,d0))
long ObtainBestPenA();
void ReleasePen();

short pens[4] = { 0, 1, 2, 3 };
short pensObtained;

void releasePens()
{
    short i;

    if (pensObtained)
        for (i = 0; i < 4; i++)
        {
            ReleasePen(Fenster->WScreen->ViewPort.ColorMap, (long)pens[i]);
            pens[i] = i;
        }
    pensObtained = 0;
}

void obtainPens(pal)
long pal[4][3];
{
    short i;

    releasePens();
    if (GfxBase->LibNode.lib_Version < 39) return;
    for (i = 0; i < 4; i++)
        pens[i] = ObtainBestPenA(Fenster->WScreen->ViewPort.ColorMap,
                      pal[i][0] * 0x11111111L, pal[i][1] * 0x11111111L,
                      pal[i][2] * 0x11111111L, 0L);
    pensObtained = 1;
}

void setPalette256();
short shade256, dayNight;               /* dayNight: 1 = Tag/Nacht an */
short showCities = 0, showLand = 0;     /* Staedte, Landfarben (globe71; ab 0.73 Vorgabe aus) */
short landOn;                           /* Landfarben in diesem Bild: 256 Farben, ohne Nacht */
short isRTG;                            /* Bildschirm-Bitmap nicht planar (RTG, globe71) */
short shadeOn = 1, glossOn = 1;         /* Effekte (nur 256 Farben) */
short bgColor = 0, imgMode;             /* Hintergrund: 0 Schwarz, 1 Dunkelblau, 2 Weiss, 3 Bild */

void setPalette(data)                   /* data = 1..NSCHEMES */
short data;
{
    short i;
    long (*pal)[3] = palette[data - 1], eff[4][3];
    short b = bgColor > 2 ? 0 : bgColor;

    scheme = data;
    landOn = shade256 && showLand && !dayNight && wbLandT_v && wbLandP_v;
    if (shade256) { setPalette256(data); return; }
    for (i = 0; i < 3; i++)             /* 4 Farben: Hintergrund, Land, Meer, Linien */
    {
        eff[0][i] = bgRGB[b][i]; eff[1][i] = pal[1][i]; eff[2][i] = pal[2][i];
        eff[3][i] = b == 2 ? textDark[i] : pal[3][i];   /* auf Weiss dunkle Linien */
    }
    if (Bildschirm == NULL)             /* Workbench: Stifte leihen */
        obtainPens(eff);
    else
        for (i = 0; i < 4; i++)
            SetRGB4(&Bildschirm->ViewPort, (long)pens[i], eff[i][0], eff[i][1], eff[i][2]);
}


/* 256 Farben (AGA, eigener Bildschirm): Planes 0-1 = Karte wie bisher
   (Stifte 0..3, Schreibmaske 0x03), Planes 2-7 = Helligkeitsstufe 0..63
   der beleuchteten Kugel. Farbe = Stift + 4 * Stufe. Die Stufen haengen nur
   von Mittelpunkt und Radius ab und werden nur beim Zoomen neu berechnet. */
#include "shade.inc"
#include "title.inc"      /* Titel fuer das Startbild (globe72) */
#include "lblfont.inc"    /* Schrift fuer Staedtenamen (globe72) */
#pragma amicall(GfxBase, 0x306, WritePixelLine8(a0,d0,d1,d2,a2,a1))
#pragma amicall(GfxBase, 0x372, LoadRGB32(a0,a1))
#pragma amicall(GfxBase, 0x384, GetRGB32(a0,d0,d1,a1))
#define HX (-215)                       /* Lichtrichtung x 1024 (oben links) */
#define HY (-307)
#define HZ 952

/* shade256: 1 = 256-Farben-Modus aktiv (oben deklariert) */
short sR = -1, sX, sY, sDone;           /* berechnete Schattierung */
UBYTE lvlTab[720], *shLine, *shLine2;   /* Stufe x 4 (Viertel fuer Dither) */
UBYTE dTab[256][4];                     /* Viertelstufe, Schwelle -> Farbnummer */
/* globe74: Chunky->Planar ueber Tabellen (nur planare Bitmaps): je Zeilenparitaet und dTab-Eintrag
   die Bytes der Planes 2-5 (ULONG, Plane 2 oben) und Plane 6 fuer ein Pixelpaar an Stelle q im Byte
   bzw. fuer ein ganzes Byte (8-Pixel-Bloecke) */
ULONG c2pA[2][4][256], c2pFA[2][256];
UBYTE c2pB[2][4][256], c2pFB[2][256];
UBYTE shThr[2][2] = { {0, 2}, {3, 1} };  /* 2x2-Dither-Schwellen [y & 1][x & 1] */
long shR, shR2, shStep;                 /* aus shadeGlobe fuer shadeRows */
short shSh, shY0, shY1, shBW = 2, shPlanar, shFlatE = -1, shForce, seaDone;
short cosT[360], sinT[360];             /* cos/sin x 2^14 */
short zTab[2050];
struct RastPort shRP;
struct BitMap shBM;
ULONG pal32[2 + 256*3], ptrRGB[9];   /* ptrRGB: Mauszeiger-Farben 17-19 */

long isqrt();                           /* weiter unten */

void fillMasked(mask, pen)              /* ganzes Fenster in ausgewaehlten Planes */
long mask, pen;
{
    UWORD fl = rp->Flags;

    rp->Mask = mask; rp->Flags &= ~AREAOUTLINE;
    SetAPen(rp, pen);
    RectFill(rp, 0L, 0L, (long)screenSizeX - 1, (long)screenSizeY - 1);
    rp->Flags = fl; rp->Mask = 0x03;
}


/* Dezenter Sternenhimmel (Farbschema 1 und 2): feste Pseudo-Zufallspositionen,
   1x2 Pixel (kein Interlace-Flimmern), helle Sterne 2x2. 256 Farben: einmal in
   die Planes 2-7 (Stufe 2/3/4 = Farbe 8/12/16), Palette macht sie sichtbar.
   4 Farben: bei jedem Bild nur die hellen Sterne in Linienfarbe. */
#define STARSEED 20261208L

void drawStars(all)
short all;
{
    ULONG s = STARSEED;
    long n, dx, dy, rr = (long)(radius + 3) * (radius + 3);
    short x, y, b;

    n = (long)screenSizeX * screenSizeY / 2500;
    if (all) { rp->Mask = 0x7C; }
    else if (bgColor > 2) return;       /* Sterne immer, ausser beim Bild (0.76) */
    else SetAPen(rp, (long)pens[3]);
    while (n--)
    {
        s = s * 1103515245L + 12345L; x = (s >> 16) % (screenSizeX - 1);
        s = s * 1103515245L + 12345L; y = (s >> 16) % (screenSizeY - 1);
        s = s * 1103515245L + 12345L; b = (s >> 16) % 100;
        b = b < 70 ? 2 : b < 92 ? 3 : 4;              /* schwach, mittel, hell */
        dx = x - centerX; dy = YV(y - centerY);
        if (dx * dx + dy * dy <= rr) continue;       /* hinter der Kugel */
        if (!all && b < 3) continue;
        if (all) SetAPen(rp, b == 2 ? 16L : b == 3 ? 120L : 124L);   /* Stufe 4/30/31 */
        WritePixel(rp, (long)x, (long)y); WritePixel(rp, (long)x, (long)y + 1);
        if (b == 4) { WritePixel(rp, (long)x + 1, (long)y); WritePixel(rp, (long)x + 1, (long)y + 1); }
    }
    if (all) rp->Mask = 0x03;
}

void discClear();

void clearRast()                        /* SetRast-Ersatz */
{
    if (imgMode) discClear();          /* Bild ausserhalb bleibt stehen */
    else if (shade256) fillMasked(0x83L, (long)pens[0]);   /* Karte + Nacht */
    else { SetRast(rp, (long)pens[0]); drawStars(0); }
}


/* Planes 0-1 Karte, 2-6 Stufe 0..31, 7 Nacht. Stufe 0 = Rand/aussen, 1 und 5.. =
   Verlauf, 2 = Weiss fuer Schrift (Linienstift, ab 0.73), 3 frei, 4 = Stern schwach (Farben 17-19
   Mauszeiger), 30/31 = Sterne mittel/hell. Mit Hintergrundbild Verlauf nur bis
   Stufe 23, Stufen 24-31 (62 Farben ohne 254/255) gehoeren dem Bild. */
short maxV;                             /* Verlaufsstufen: 26, mit Bild 20 */
UBYTE gOfV[32];                         /* Verlaufsstufe -> Helligkeit 1..63 */
UBYTE imgIdx[64];                       /* Bildfarbe -> Farbnummer */
void freeImage();

long uOf(t)                             /* t, u x 1024 */
long t;
{
    long p = t;
    short i;

    for (i = 0; i < 17; i++) p = p * t >> 10;
    return (85 * t + 43 * p) / 128;
}

void initLevels()
{
    short i, j;
    long d;

    maxV = imgMode ? 20 : 26;
    /* Stufen nicht linear verteilen: u = (0,85 t + 0,43 t^18) / 1,28 folgt der
       Helligkeit samt Glanz -> beim Glanzpunkt enger, sonst sichtbare Ringe */
    for (i = 0; i < 720; i++)           /* n.L -> Verlaufsstufe in Vierteln */
    {
        d = (i * 2L - 380L + 205L) * 1024L / 1229L;      /* t x 1024 */
        if (d < 0) d = 0; if (d > 1024) d = 1024;
        d = uOf(d) * (4L * (maxV - 1)) / 1024 + 4;
        lvlTab[i] = d < 4 ? 4 : d > 4 * maxV ? 4 * maxV : d;
    }
    for (i = 1, j = 0; i <= maxV; i++)  /* Umkehrung fuer die Palette */
    {
        d = (long)(i - 1) * 1024 / (maxV - 1);
        while (j < 1024 && uOf((long)j) < d) j += 4;
        gOfV[i] = 1 + j * 62L / 1024;
    }
    for (i = 0; i < 256; i++)           /* Viertelstufe, Dither-Schwelle -> Farbnummer */
        for (j = 0; j < 4; j++)
        {
            d = (i >> 2) + ((i & 3) > j);
            if (d > maxV) d = maxV;
            dTab[i][j] = (d > 1 ? d + 3 : d) << 2;
        }
    for (i = 0; i < 512; i++)           /* C2P-Tabellen (globe74) */
    {
        short p = i >> 8, e = i & 255, q, h, k, v, bit;
        ULONG fa = 0, a;
        UBYTE fb = 0, c;

        for (q = 0; q < 4; q++)
        {
            for (a = 0, c = 0, h = 0; h < 2; h++)   /* linkes (gerades) und rechtes Pixel */
            {
                v = dTab[e][shThr[p][h]]; bit = 7 - 2 * q - h;
                for (k = 2; k <= 5; k++) if (v >> k & 1) a |= 1UL << (bit + 8 * (5 - k));
                if (v >> 6 & 1) c |= 1 << bit;
            }
            c2pA[p][q][e] = a; c2pB[p][q][e] = c; fa |= a; fb |= c;
        }
        c2pFA[p][e] = fa; c2pFB[p][e] = fb;
    }
}

void freeShade();

short initShade()                       /* nach openlibs: 8 Planes? */
{
    short i, j, w;
    long d;

    struct BitMap *bm;

    if (!Bildschirm) return 0;
    bm = Bildschirm->RastPort.BitMap;
    isRTG = 0;
    if (GfxBase->LibNode.lib_Version >= 39)          /* RTG: keine Standard-Planes (globe71) */
    {
        if (GetBitMapAttr(bm, BMA_DEPTH) < 8) return 0;
        isRTG = !(GetBitMapAttr(bm, BMA_FLAGS) & BMF_STANDARD);
    }
    else if (bm->Depth < 8) return 0;
    w = ((screenSizeX + 15) >> 4) << 4;
    if (!(shLine = (UBYTE *)AllocMem((long)w + 16, 0x10000L /*MEMF_CLEAR*/))) return 0;
    InitBitMap(&shBM, 8L, (long)w, 1L);
    for (i = 0; i < 8; i++)
        if (!(shBM.Planes[i] = (PLANEPTR)AllocRaster((long)w, 1L))) { freeShade(); return 0; }
    shRP = *rp; shRP.Layer = NULL; shRP.BitMap = &shBM;
    if (!(shLine2 = (UBYTE *)AllocMem((long)w + 16, 0x10000L))) { freeShade(); return 0; }
    initLevels();
    for (i = j = 0; i < 256; i++)       /* Bildfarben: Stufe 24-31 ohne 254/255 */
        if (((i >> 2) & 31) >= 24 && i < 254) imgIdx[j++] = i;
    for (i = 0; i < 360; i++)           /* Kreistabelle fuer die Nachtgrenze */
    {
        cosT[i] = cos(i * pi / 180) * 16384; sinT[i] = sin(i * pi / 180) * 16384;
    }
    GetRGB32(Bildschirm->ViewPort.ColorMap, 17L, 3L, ptrRGB);
    rp->Mask = 0x03;
    return 1;
}

void freeLand();

void freeShade()
{
    short i;

    freeLand();
    for (i = 0; i < 8; i++)
        if (shBM.Planes[i]) FreeRaster(shBM.Planes[i], (long)shBM.BytesPerRow * 8, 1L), shBM.Planes[i] = 0;
    if (shLine) FreeMem(shLine, (long)(((screenSizeX + 15) >> 4) << 4) + 16), shLine = 0;
    if (shLine2) FreeMem(shLine2, (long)(((screenSizeX + 15) >> 4) << 4) + 16), shLine2 = 0;
    freeImage();
}



/* Zeile chunky -> planar (Schattierung ab 0.74 nur noch auf RTG, AGA ueber eigene Tabellen):
   ab OS 3.1 WriteChunkyPixels (alle Planes),
   sonst WritePixelLine8. Schreibt auch Planes 0,1,7 (dort ist an diesen Stellen
   ohnehin 0 bzw. das Bild wird ganz geschrieben). */
#pragma amicall(GfxBase, 0x420, WriteChunkyPixels(a0,d0,d1,d2,d3,a2,d4))

void writeLineRP(r, x, y, n, buf)
struct RastPort *r;
short x, y, n;
UBYTE *buf;
{
    if (GfxBase->LibNode.lib_Version >= 40)
        WriteChunkyPixels(r, (long)x, (long)y, (long)(x + n - 1), (long)y, buf, (long)n);
    else
        WritePixelLine8(r, (long)x, (long)y, (long)n, buf, &shRP);
}
#define writeLine(x, y, n, buf) writeLineRP(rp, x, y, n, buf)
/* Hintergrundbild (256 Farben): PROGDIR:Backgrounds/MilkyWay.glbg, Format "GLB2",
   Breite, Hoehe, Farbanzahl (je UWORD), Palette RGB, Zeilen mit 6 Bit je Pixel
   (4 Pixel in 3 Bytes). Wird beim Laden zeilenweise in eine Chip-Bitmap
   umgewandelt und bei jedem Zoom von dort kopiert. */
UBYTE imgPal[62][3];
short imgW, imgH, imgReady, imgDrawn;   /* imgDrawn: Bild in diesem Durchgang neu (globe72) */
struct BitMap imgBM;
struct RastPort imgRP;
static char imgFile[] = "PROGDIR:Backgrounds/MilkyWay.glbg";
static char imgFileL[] = "PROGDIR:Backgrounds/MilkyWayL.glbg";  /* Original 1152x864 (globe73) */
short axN;                              /* Achsenpunkte ueber dem Bild (s. drawAxis) */

void freeImage()
{
    short i;

    for (i = 0; i < 8; i++)
        if (imgBM.Planes[i])
            FreeRaster(imgBM.Planes[i], (long)screenSizeX, (long)screenSizeY), imgBM.Planes[i] = 0;
    imgReady = 0;
}

#pragma amicall(IntuitionBase, 0x330, SetWindowPointerA(a0,a1))

void busy(on)                           /* Warte-Mauszeiger (ab OS 3.0) */
short on;
{
    static ULONG tags[] = { 0x80000098L /*WA_BusyPointer*/, 0, 0 };

    if (IntuitionBase->LibNode.lib_Version < 39) return;
    tags[1] = on;
    SetWindowPointerA(Fenster, tags);
}

short loadImage()                       /* 1 = geladen und umgewandelt */
{
    long fh, f2, Open(), Read(), rb, s, r, sw, sh;
    UBYTE hdr[10 + 62 * 3], *row = NULL, *cbuf = NULL, *line = NULL, *src, *d;
    UWORD *cmap = NULL;
    ULONG v;
    short i, n, y, sy, dec, ox, oy, good, ok = 0;

    freeImage();
    if (!(fh = Open(imgFile, 1005L))) return 0;
    busy(1);
    good = Read(fh, hdr, 10L) == 10 && hdr[0] == 'G' && hdr[1] == 'L' && hdr[2] == 'B' && hdr[3] == '2';
    if (good && (((hdr[4] << 8) | hdr[5]) < screenSizeX || ((hdr[6] << 8) | hdr[7]) < screenSizeY) &&
        (f2 = Open(imgFileL, 1005L)))   /* Schirm groesser als das Bild: Original (globe73) */
    {
        Close(fh); fh = f2;
        good = Read(fh, hdr, 10L) == 10 && hdr[0] == 'G' && hdr[1] == 'L' && hdr[2] == 'B' && hdr[3] == '2';
    }
    if (good)
    {
        imgW = (hdr[4] << 8) | hdr[5]; imgH = (hdr[6] << 8) | hdr[7]; n = (hdr[8] << 8) | hdr[9];
        rb = (imgW + 3) / 4 * 3L;
        /* Massstab x 65536: Bild deckt den Schirm; groesseres Bild nicht verkleinern (Mitte) */
        s = ((long)screenSizeX << 16) / imgW; r = ((long)screenSizeY << 16) / imgH;
        if (r > s) s = r;
        if (s < 0x10000L) s = 0x10000L; else s++;
        sw = (imgW * s) >> 16; sh = (imgH * s) >> 16;
        ox = (sw - screenSizeX) / 2; oy = (sh - screenSizeY) / 2;
        InitBitMap(&imgBM, 8L, (long)screenSizeX, (long)screenSizeY);
        for (i = 0; i < 8; i++)
            if (!(imgBM.Planes[i] = (PLANEPTR)AllocRaster((long)screenSizeX, (long)screenSizeY))) break;
        if (i == 8 && n <= 62 && Read(fh, hdr + 10, n * 3L) == n * 3 &&
            (row = (UBYTE *)AllocMem(rb, 0L)) && (cbuf = (UBYTE *)AllocMem(imgW + 4L, 0L)) &&
            (s == 0x10000L || ((line = (UBYTE *)AllocMem(screenSizeX + 16L, 0L)) &&
                               (cmap = (UWORD *)AllocMem(screenSizeX * 2L, 0L)))))
        {
            for (i = 0; i < n * 3; i++) imgPal[i / 3][i % 3] = hdr[10 + i];
            InitRastPort(&imgRP); imgRP.BitMap = &imgBM;
            SetRast(&imgRP, 0L); WaitBlit();
            if (cmap) for (i = 0; i < screenSizeX; i++) cmap[i] = ((long)(i + ox) << 16) / s;
            for (y = 0, sy = dec = -1; y < screenSizeY; y++)
            {
                r = ((long)(y + oy) << 16) / s;           /* Bildzeile fuer Schirmzeile y */
                while (sy < r && Read(fh, row, rb) == rb) sy++;
                if (sy < r) break;
                if (dec != sy)
                {
                    for (src = row, d = cbuf, i = 0; i < imgW; i += 4, src += 3, d += 4)
                    {
                        v = ((ULONG)src[0] << 16) | ((ULONG)src[1] << 8) | src[2];
                        d[0] = imgIdx[(v >> 18) & 63]; d[1] = imgIdx[(v >> 12) & 63];
                        d[2] = imgIdx[(v >> 6) & 63];  d[3] = imgIdx[v & 63];
                    }
                    dec = sy;
                }
                if (cmap)
                {
                    for (i = 0; i < screenSizeX; i++) line[i] = cbuf[cmap[i]];
                    writeLineRP(&imgRP, 0, y, screenSizeX, line);
                }
                else writeLineRP(&imgRP, 0, y, screenSizeX, cbuf + ox);
            }
            ok = y == screenSizeY;
        }
    }
    if (cmap) FreeMem(cmap, screenSizeX * 2L);
    if (line) FreeMem(line, screenSizeX + 16L);
    if (cbuf) FreeMem(cbuf, imgW + 4L);
    if (row) FreeMem(row, rb);
    Close(fh);
    busy(0);
    if (ok) imgReady = 1; else freeImage();
    return ok;
}


void discFill();


void drawImage()                        /* Bild in alle Planes, Loch fuer die Kugel */
{
    if (!imgReady) return;
    rp->Mask = 0xFF;                    /* BltBitMapRastPort beachtet die Maske */
    BltBitMapRastPort(&imgBM, 0L, 0L, rp, 0L, 0L, (long)screenSizeX, (long)screenSizeY, 0xC0L);
    discFill((long)radius + 1, 0xFFL);
    axN = 0; imgDrawn = 1;
}

void seaDisc(), discPen();

/* globe74: Zeilen ylo..yhi, Spalten xlo..xhi der Schattierung neu berechnen und schreiben
   (ganz aus shadeGlobe, Ausschnitte fuer die Staedtenamen). Werte je Block von shBW Pixeln
   (2, bei Kugel ueber dem ganzen Schirm 8) und 2 Zeilen; Bloecke an geraden Spalten. */
void shadeRows(ylo, yhi, xlo, xhi)
short ylo, yhi, xlo, xhi;
{
    long rem, s2, acc, d, as, ic, off;
    short y, j, n, xa, xb, x0, x1, dx, dy, b, nb, bs, yr, k, i2, c, c0, c1, par;
    UBYTE *e, *q2, *q3, *q4, *q5, *q6, m, cb, *E = shLine2;
    ULONG av;
    struct BitMap *bm = rp->BitMap;
    struct Layer *ly = rp->Layer;

    if (ylo < shY0) ylo = shY0;
    if (yhi > shY1) yhi = shY1;
    if (xlo < 0) xlo = 0;
    if (xhi > screenSizeX - 1) xhi = screenSizeX - 1;
    i2 = 2 * shBW; ic = (long)shBW * shBW; as = shStep * (shBW >> 1);
    rp->Mask = 0x7C;
    WaitBlit();                         /* Blitter fertig, bevor die CPU schreibt */
    for (y = shY0 + ((ylo - shY0) & ~1); y <= yhi; y += 2)
    {
        dy = y - centerY;               /* Zeile naeher an der Mitte bestimmt die Breite */
        if (dy < 0 && y + 1 <= shY1) dy++;
        dy = YV(dy);
        rem = shR2 - (long)dy * dy;
        if (rem < 0) continue;
        n = isqrt(rem);
        xa = centerX - n; if (xa < xlo) xa = xlo;
        xb = centerX + n; if (xb > xhi) xb = xhi;
        if (xa > xb) continue;
        bs = xa & ~7;                   /* ganze Bytes */
        nb = ((xb | 7) - bs) / shBW + 1;
        if (shFlatE >= 0)               /* Schattierung und Glanzlicht aus: eine Stufe */
            for (b = 0; b < nb; b++) E[b] = shFlatE;
        else
        {
            dx = bs + (shBW == 8 ? 4 : 0) - centerX;
            s2 = rem - (long)dx * dx;
            acc = (((long)HX * dx + (long)HY * dy) << 8) / shR;
            for (b = 0; b < nb; b++)
            {
                d = (acc >> 8) + zTab[s2 > 0 ? s2 >> shSh : 0];
                k = (d + 380) >> 1; if (k < 0) k = 0; if (k > 719) k = 719;
                E[b] = lvlTab[k];
                s2 -= (long)i2 * dx + ic; acc += as; dx += shBW;
            }
        }
        if (shPlanar && ly) LockLayerRom(ly);   /* Menue nicht dazwischen */
        for (j = 0; j < 2; j++)         /* beide Zeilen mit eigener Breite */
        {
            yr = y + j;
            if (yr < ylo || yr > yhi) continue;
            dy = YV(yr - centerY); rem = shR2 - (long)dy * dy;
            n = rem > 0 ? isqrt(rem) : -1;
            x0 = centerX - n; if (x0 < xa) x0 = xa;
            x1 = centerX + n; if (x1 > xb) x1 = xb;
            if (x0 > x1) continue;
            par = yr & 1;
            if (shPlanar)
            {
                off = (long)yr * bm->BytesPerRow;
                q2 = bm->Planes[2] + off; q3 = bm->Planes[3] + off; q4 = bm->Planes[4] + off;
                q5 = bm->Planes[5] + off; q6 = bm->Planes[6] + off;
                c0 = x0 >> 3; c1 = x1 >> 3;
                for (c = c0; c <= c1; )
                {
                    if (!(c & 3) && c + 3 <= c1 && (c > c0 || !(x0 & 7)) && (c + 3 < c1 || (x1 & 7) == 7))
                    {                   /* 4 volle Bytes: je Plane ein Langwort (weniger Chip-Zugriffe) */
                        ULONG a0, a1, a2, a3, b4;
                        UBYTE *f = &E[((c << 3) - bs) >> 1];

                        if (shBW == 8)
                        {
                            e = &E[((c << 3) - bs) >> 3];
                            a0 = c2pFA[par][e[0]]; a1 = c2pFA[par][e[1]]; a2 = c2pFA[par][e[2]]; a3 = c2pFA[par][e[3]];
                            b4 = ((ULONG)c2pFB[par][e[0]] << 24) | ((ULONG)c2pFB[par][e[1]] << 16) |
                                 ((UWORD)c2pFB[par][e[2]] << 8) | c2pFB[par][e[3]];
                        }
                        else
                        {
#define C2PA(i) (c2pA[par][0][f[i]] | c2pA[par][1][f[i + 1]] | c2pA[par][2][f[i + 2]] | c2pA[par][3][f[i + 3]])
#define C2PB(i) (c2pB[par][0][f[i]] | c2pB[par][1][f[i + 1]] | c2pB[par][2][f[i + 2]] | c2pB[par][3][f[i + 3]])
                            a0 = C2PA(0); a1 = C2PA(4); a2 = C2PA(8); a3 = C2PA(12);
                            b4 = ((ULONG)C2PB(0) << 24) | ((ULONG)C2PB(4) << 16) | ((UWORD)C2PB(8) << 8) | C2PB(12);
                        }
                        *(ULONG *)(q2 + c) = (a0 & 0xFF000000) | ((a1 >> 8) & 0xFF0000) | ((a2 >> 16) & 0xFF00) | (a3 >> 24);
                        *(ULONG *)(q3 + c) = ((a0 << 8) & 0xFF000000) | (a1 & 0xFF0000) | ((a2 >> 8) & 0xFF00) | ((a3 >> 16) & 0xFF);
                        *(ULONG *)(q4 + c) = ((a0 << 16) & 0xFF000000) | ((a1 << 8) & 0xFF0000) | (a2 & 0xFF00) | ((a3 >> 8) & 0xFF);
                        *(ULONG *)(q5 + c) = (a0 << 24) | ((a1 << 16) & 0xFF0000) | ((a2 << 8) & 0xFF00) | (a3 & 0xFF);
                        *(ULONG *)(q6 + c) = b4;
                        c += 4;
                        continue;
                    }
                    if (shBW == 8) { e = &E[((c << 3) - bs) >> 3]; av = c2pFA[par][*e]; cb = c2pFB[par][*e]; }
                    else
                    {
                        e = &E[((c << 3) - bs) >> 1];
                        av = c2pA[par][0][e[0]] | c2pA[par][1][e[1]] | c2pA[par][2][e[2]] | c2pA[par][3][e[3]];
                        cb = c2pB[par][0][e[0]] | c2pB[par][1][e[1]] | c2pB[par][2][e[2]] | c2pB[par][3][e[3]];
                    }
                    m = 0xFF;
                    if (c == c0) m = 0xFF >> (x0 & 7);
                    if (c == c1) m &= (UBYTE)(0xFF << (7 - (x1 & 7)));
                    if (m == 0xFF)
                    {
                        q2[c] = av >> 24; q3[c] = av >> 16; q4[c] = av >> 8; q5[c] = av; q6[c] = cb;
                    }
                    else
                    {
                        q2[c] = (q2[c] & ~m) | ((UBYTE)(av >> 24) & m);
                        q3[c] = (q3[c] & ~m) | ((UBYTE)(av >> 16) & m);
                        q4[c] = (q4[c] & ~m) | ((UBYTE)(av >> 8) & m);
                        q5[c] = (q5[c] & ~m) | ((UBYTE)av & m);
                        q6[c] = (q6[c] & ~m) | (cb & m);
                    }
                    c++;
                }
            }
            else                        /* RTG/chunky: Zeile aufbauen, writeLine */
            {
                for (dx = x0; dx <= x1; dx++)
                    shLine[dx - x0] = dTab[E[(dx - bs) >> (shBW == 8 ? 3 : 1)]][shThr[par][dx & 1]];
                writeLine(x0, yr, x1 - x0 + 1, shLine);
            }
        }
        if (shPlanar && ly) UnlockLayerRom(ly);
    }
    rp->Mask = 0x03;
}

#ifdef SHTIME
long shT0; extern char msgText[]; extern short msgOn, nameDirty;
#endif

void aaRing();

void shadeGlobe(full)                   /* full = 0: nur alte Stufen loeschen */
short full;
{
    long R, R2, d;
    short y0, y1, sh, j, had;

    if (!shade256) return;
    if (sR == radius && sX == centerX && sY == centerY && !shForce && (sDone || !full)) return;
    if (!full && imgMode) return;       /* Bild erst beim vollen Neuzeichnen */
    had = sR >= 0;
    sR = radius; sX = centerX; sY = centerY; sDone = 0;
    if (zoomCull)                       /* Kugel deckt das ganze Bild: kein Hintergrund, */
    {                                   /* nur Planes 2-6 fuer die Schattierung leeren */
        if (!full || isRTG) fillMasked(0x7CL, 0L);   /* sonst schreibt shadeRows jede Zeile ganz */
        axN = 0;
    }
    else if (imgMode) drawImage();
    else
    {
        if (had) fillMasked(0x7CL, 0L);
        drawStars(1);
    }
    if (!full) return;
    shForce = 0;
#ifdef SHTIME
    { struct DateStamp _d; DateStamp(&_d); shT0 = (_d.ds_Minute * 60L * 50L) + _d.ds_Tick; }
#endif

    R = radius - 1; R2 = R * R;
    for (sh = 0; (R2 >> sh) >= 2048; sh++) ;
    for (j = 0; j <= (R2 >> sh); j++)   /* Hoehe der Kugel z x HZ */
        zTab[j] = (HZ * isqrt((R2 > 1048576L ? ((long)j << sh) / (R2 >> 10)
                                             : (((long)j << sh) << 10) / R2) << 10)) >> 10;
    shR = R; shR2 = R2; shSh = sh;
    shStep = ((long)HX << 9) / R;       /* je 2 Pixel */
    y0 = centerY - YS(R); if (y0 < 0) y0 = 0;
    y1 = centerY + YS(R); if (y1 > screenSizeY - 1) y1 = screenSizeY - 1;
    shY0 = y0; shY1 = y1;
    shBW = zoomCull ? 8 : 2;            /* fast flach: 8-Pixel-Bloecke (globe74) */
    shPlanar = !isRTG;
    shFlatE = -1;
    if (!shadeOn && !glossOn)           /* Verlauf unsichtbar: Stufe wie gCol ohne Schattierung (g = 44) */
    {
        for (j = 1, d = 1; j <= maxV; j++)
            if (abs(gOfV[j] - 44) < abs(gOfV[d] - 44)) d = j;
        shFlatE = 4 * d;
    }
    if (shPlanar && !seaDone) { rp->Mask = 0x03; seaDisc(); seaDone = 1; }   /* Meer zuerst */
    if (shFlatE >= 0)                   /* eine Stufe: per Blitter */
    {
        UWORD fl = rp->Flags;

        rp->Mask = 0x7C; rp->Flags &= ~AREAOUTLINE;
        if (zoomCull)
        {
            SetAPen(rp, (long)dTab[shFlatE][0]);
            RectFill(rp, 0L, 0L, (long)screenSizeX - 1, (long)screenSizeY - 1);
        }
        else discPen((long)dTab[shFlatE][0]);
        rp->Flags = fl;
    }
    else shadeRows(y0, y1, 0, screenSizeX - 1);
    aaRing(0, screenSizeY - 1, 0, screenSizeX - 1);   /* Kantenglaettung (0.76) */
    rp->Mask = 0x03;
    sDone = 1;
#ifdef SHTIME
    { struct DateStamp _d; DateStamp(&_d); sprintf(msgText, "Shade %ld ms R %d", ((_d.ds_Minute * 60L * 50L) + _d.ds_Tick - shT0) * 20, radius); msgOn = 1; nameDirty = 1; }
#endif
}

/* Marine (0.76, Gerrys Vorbild): eigener Verlauf vom Rand (g = 1) zur hellen Mitte (g = 52) */
static UBYTE marSea[2][3] = { { 62, 113, 167 }, { 142, 184, 226 } };
static UBYTE marLand[2][3] = { { 170, 200, 228 }, { 217, 236, 251 } };

long marCol(m, g, c)
UBYTE m[2][3];
short g, c;
{
    long v;

    if (!shadeOn) g = 44;
    if (!glossOn && g > 44) g = 44;
    v = m[0][c] + ((long)m[1][c] - m[0][c]) * ((g > 52 ? 52 + (g - 52) / 3 : g) - 1) / 51;
    return v + (glossOn ? shadeS[g] / 3 : 0);       /* Glanz schwach wie im Vorbild */
}

/* Kantenglaettung der Kugel (aus 0.72, ab 0.76 immer an): Viertelpixel-Abstand vom Mittelpunkt,
   (r-1,25; r-0,25] innen = Stufe 3, (r-0,25; r+0,75] aussen = Stufe 2; nur im Rechteck x0..x1, y0..y1. */
void aaRing(ylo, yhi, xlo, xhi)
short ylo, yhi, xlo, xhi;
{
    long r4 = (long)radius * 4, a2, m2, b2, d16, q;
    short dy, ox, ox0, ox1, x, y, pen, last = -1;

    if (zoomCull || !shade256) return;  /* Rand ausserhalb des Bildes */
    a2 = (r4 - 5) * (r4 - 5); m2 = (r4 - 1) * (r4 - 1); b2 = (r4 + 3) * (r4 + 3);
    rp->Mask = 0x7C;
    for (dy = -YS(radius) - 1; dy <= YS(radius) + 1; dy++)
    {
        y = centerY + dy;
        if (y < 0 || y >= screenSizeY || y < ylo || y > yhi) continue;
        q = aspY == 256 ? 4L * dy : (4L * dy << 8) / aspY;     /* Viertelpixel der runden Kugel */
        d16 = q * q;
        if (d16 > b2) continue;
        ox1 = isqrt((b2 - d16) >> 4) + 1;
        ox0 = d16 < a2 ? isqrt((a2 - d16) >> 4) - 1 : 0;
        if (ox0 < 0) ox0 = 0;
        for (ox = ox0; ox <= ox1; ox++)
        {
            q = 16L * ox * ox + d16;
            if (q <= a2 || q > b2) continue;
            pen = q <= m2 ? 12 : 8;
            x = centerX + ox;
            if (x >= 0 && x < screenSizeX && x >= xlo && x <= xhi)
            {
                if (pen != last) SetAPen(rp, (long)pen), last = pen;
                WritePixel(rp, (long)x, (long)y);
            }
            x = centerX - ox;
            if (ox && x >= 0 && x < screenSizeX && x >= xlo && x <= xhi)
            {
                if (pen != last) SetAPen(rp, (long)pen), last = pen;
                WritePixel(rp, (long)x, (long)y);
            }
        }
    }
    rp->Mask = 0x03;
}

long gCol(n, ty, g, c)                  /* Land 1, Meer 2, Linien 3 bei Verlaufsstufe g */
short n, ty, g, c;
{
    long v;

    if (n == 3 && ty < 3) return marCol(ty == 1 ? marLand : marSea, g, c);

    if (ty == 3)
    {
        v = n == 4 ? 238 : palette[n - 1][3][c] * 17;
        return v * (shadeOn ? 154 + 102 * g / 63 : 256) / 256 + (glossOn ? shadeS[g] : 0);
    }
    if (n == 4)                         /* Verlauf aus dem Foto */
    {
        if (!shadeOn) g = 44;
        if (!glossOn && g > 44) g = 44;
        return (ty == 1 ? fotoLand : fotoOcean)[3 * (g - 1) + c];
    }
    v = palette[n - 1][ty][c] * 17;
    return v * (shadeOn ? shadeF[g] : 256) / 256 + (glossOn ? shadeS[g] : 0);
}

/* Landfarben (globe71): Plane 7 ist ohne Tag/Nacht frei. Land (pens[1]) + 128 = Steppe,
   Linie/Eis (pens[3]) + 128 = Wueste, Schnee = Eisfarbe (pens[3]); Meer/Kueste + 128
   wie ohne. Standard folgt der Helligkeit des Foto-Verlaufs, sonst wie gCol. */
static UBYTE lndRGB[3][2][3] = { { {8,8,3}, {12,11,6} }, { {11,8,4}, {14,13,9} }, { {4,5,8}, {6,7,9} } };
static UBYTE lndFoto[2][3] = { {180,160,100}, {226,203,150} };

long fLum(g)
short g;
{
    UBYTE *p = &fotoLand[3 * (g - 1)];

    return (p[0] * 77L + p[1] * 150L + p[2] * 29L) >> 8;
}

long lCol(n, cls, g, c)                 /* Steppe 0, Wueste 1 bei Verlaufsstufe g */
short n, cls, g, c;
{
    long v;

    if (n == 4)
    {
        if (!shadeOn) g = 44;
        if (!glossOn && g > 44) g = 44;
        return lndFoto[cls][c] * fLum(g) / fLum(44);
    }
    if (n == 3)                         /* Marine: Land-Ton etwas dunkler / heller */
    {
        v = marCol(marLand, g, c) * (cls ? 268 : 228) >> 8;
        return v > 255 ? 255 : v;
    }
    v = lndRGB[n - 1][cls][c] * 17;
    return v * (shadeOn ? shadeF[g] : 256) / 256 + (glossOn ? shadeS[g] : 0);
}

void setPalette256(n)                   /* 256 Farben: Schema n mit Verlauf */
short n;
{
    short k, ty, c, nt, v, g, i, star, lc;
    long col, bg, out, e, maxk = imgMode ? 23 : 29;
    ULONG *p;
    static short starA[3] = { 40, 90, 170 };     /* Sternhelligkeit /256 */
    static short nightA[3] = { 4, 6, 14 };       /* Nachtseite: leicht blau */
    static short lightRGB[3] = { 178, 162, 126 };   /* Stadtlichter (0.76: dezenter, eine Farbe) */
    static short roadRGB[3] = { 232, 122, 36 };     /* Autobahnen (0.80) */
    short dm;
    static short darkBg[3] = { 6, 6, 14 };       /* Hintergrund bei Bild */
    static short navy[3] = { 17, 34, 68 };       /* Kuestenlinie auf Weiss/Bild */

    pal32[0] = 256L << 16;
    for (nt = 0; nt < 2; nt++)
    for (k = 0; k < 32; k++)
    for (ty = 0; ty < 4; ty++)
    {
        p = &pal32[1 + 3 * (pens[ty] + 4 * k + 128 * nt)];
        v = k >= 5 ? k - 3 : 1;
        g = gOfV[v > maxV ? maxV : v];
        star = k == 4 ? 0 : k == 30 && !imgMode ? 1 : k == 31 && !imgMode ? 2 : -1;
        for (c = 0; c < 3; c++)
        {
            bg = bgRGB[bgColor > 2 ? 0 : bgColor][c] * 17;
            out = imgMode ? darkBg[c] : bg;          /* Farbe ausserhalb der Kugel */
            dm = nt && !landOn;                      /* Nachthaelfte: gedimmt */
            if (ty == 0)
            {
                if (k == 0) col = out, dm = 0;       /* Hintergrund (Nachtrand bis r+1: ungedimmt) */
                else if (k == 2 || k == 3)           /* Kantenglaettung aussen (0.76 wieder) */
                {
                    e = gCol(n, 2, 1, c);
                    if (dm) e = e * 40 / 256 + nightA[c];
                    col = (out * (k == 2 ? 218 : 171) + e * (k == 2 ? 38 : 85)) / 256; dm = 0;
                }
                else if (star >= 0)
                    col = bgColor < 3 ? bg + (255 + (c == 2 ? 30 : 0) - bg) * starA[star] / 256 : out, dm = 0;
                else col = n == 4 ? fotoOcean[c] / 2 : n == 3 ? marSea[0][c] : bgColor < 2 ? bg : navy[c];   /* Kuestenlinie */
            }
            else
            {
                lc = nt && landOn && (ty == 1 || ty == 3);   /* Steppe / Wueste */
                e = lc ? lCol(n, ty == 3, 1, c) : gCol(n, ty, 1, c);   /* Kugelrand */
                if (k == 0) col = ty == 3 && !lc ? (bgColor == 2 ? textDark[c] * 17 : 225) : e;   /* Schrift */
                else if (k == 2 && ty == 3) col = 255, dm = 0;  /* reines Weiss: Staedtenamen, Titel (globe73) */
                else if (k == 2 || k == 3)           /* Kantenglaettung innen (0.76 wieder) */
                {
                    if (e > 255) e = 255;
                    if (dm) e = e * 40 / 256 + nightA[c];
                    col = (e * (k == 3 ? 171 : 85) + out * (k == 3 ? 85 : 171)) / 256; dm = 0;
                }
                else if (k == 4 && ty == 3)          /* Autobahnen (0.80): nachts 38 % */
                    { col = roadRGB[c]; if (dm) col = col * 96 / 256 + nightA[c], dm = 0; }
                else if (k == 4 && dm && ty != 3) col = lightRGB[c], dm = 0;   /* Stadtlichter (0.76) */
                else col = lc ? lCol(n, ty == 3, g, c) : gCol(n, ty, g, c);
            }
            if (col > 255) col = 255;
            if (col < 0) col = 0;
            if (dm) col = col * 40 / 256 + nightA[c];     /* Nacht: 16 % */
            p[c] = col * 0x01010101L;
        }
    }
    if (imgMode)
        for (i = 0; i < 62; i++)
            for (c = 0; c < 3; c++) pal32[1 + 3 * imgIdx[i] + c] = imgPal[i][c] * 0x01010101L;
    for (c = 0; c < 9; c++) pal32[1 + 3 * 17 + c] = ptrRGB[c];
    for (c = 0; c < 3; c++)             /* invertierte Menue-Eintraege: 1 -> 254, 0 -> 255 */
    {
        pal32[1 + 3 * 254 + c] = pal32[1 + 3 * pens[0] + c];
        pal32[1 + 3 * 255 + c] = pal32[1 + 3 * pens[3] + c];
    }
    pal32[1 + 256 * 3] = 0;
    LoadRGB32(&Bildschirm->ViewPort, pal32);
}

/* Sprache (globe67, neun Sprachen ab 0.76): 0 Englisch (Vorgabe), 1 Deutsch, 2 Italienisch,
   3 Franzoesisch, 4 Spanisch, 5 Polnisch, 6 Niederlaendisch, 7 Schwedisch, 8 Portugiesisch */
short lang;

/* Pull-down-Menue (klassische Intuition-Menues, ab Kickstart 1.2).
   Groessen richten sich nach dem Bildschirm-Font; Texte je Sprache. */
#define NMENUS 6
#define NITEMS 38
short showMeridians = 1, showBorders = 1, showOutline = 1, menuOn;
short showLakes = 0, showEcl = 0;       /* Seen, Ekliptik (globe68; ab 0.76 Seen aus) */
short showRivers = 0;                   /* Fluesse (globe69, ab 0.76 Vorgabe aus) */
short showRoads = 0;                    /* Autobahnen (0.80, Vorgabe aus) */

struct IntuiText mText[NITEMS], kText[NITEMS];
struct MenuItem mItem[NITEMS];
struct Menu mMenu[NMENUS];
#include "lang80.inc"      /* Menues und Meldungen, neun Sprachen (mklang80.py) */
static char **mTitle = mTitleL[0], **mName = mNameL[0];
static short mOf[NITEMS] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4,
                             5, 5, 5, 5, 5, 5, 5, 5, 5 };
/* Tasten neben den Menuepunkten (globe73) */
static char *mKey[NITEMS] = { 0, 0, 0, 0, 0, 0, "(M)", "(B)", "(O)", "(G)", "(A)", "(N)", "(C)", "(L)", "(R)",
      "(T)", "(V)", "(W)", "(S)", "(H)", "(E)", "(1)", "(2)", "(3)", "(4)", "(5)", "(6)", "(7)", "(8)" };
#define I_DAYNIGHT 11
#define I_CLOUDS 12
#define I_LAKES 13
#define I_RIVERS 14
#define I_CITIES 15
#define I_LAND 16
#define I_ROADS 17
#define I_SCHEME1 21
#define I_BG1 25
#define NBG 4                           /* Schwarz, Dunkelblau, Weiss, Bild */
#define I_LANG1 29
short showGrid, showAxis, showClouds;
void setClouds(), freeClouds(), saveSettings(), saveImage();
char msgText[40];                       /* Meldung statt Laendername (fps, Speichern) */
short msgOn, benchOn;
void ende();

/* globe76: Schrift fuer Polnisch (ISO-8859-2). Kopie der Fenster-Schrift, die 16 polnischen
   Buchstaben, die in Latin-1 anders belegt sind, aus Grundbuchstabe + Akzent zusammengesetzt
   (Akut, Punkt, Ogonek, Strich); O-Akut sind in beiden gleich. Mit AddFont angemeldet, damit
   Menue (ITextFont) und Requester sie per OpenFont finden; Namenszeile per SetFont. */
#define NPL 16
static UBYTE plCode[NPL] = { 0xA1, 0xB1, 0xC6, 0xE6, 0xCA, 0xEA, 0xA3, 0xB3,
                             0xD1, 0xF1, 0xA6, 0xB6, 0xAC, 0xBC, 0xAF, 0xBF };
static char plBase[] = "AaCcEeLlNnSsZzZz", plAcc[] = "oo''oo//''''''..";
static struct TextFont *l2Font, *baseFont;
static struct TextAttr l2Attr;
static char l2Name[] = "globe_pl.font";
static long l2Size;

static short fIdx(f, c)                 /* Glyphen-Index eines Zeichens */
struct TextFont *f;
short c;
{
    return c < f->tf_LoChar || c > f->tf_HiChar ? f->tf_HiChar - f->tf_LoChar + 1 : c - f->tf_LoChar;
}

static short fBit(f, x, y)              /* Pixel der Zeichendaten */
struct TextFont *f;
long x;
short y;
{
    return (((UBYTE *)f->tf_CharData)[(long)y * f->tf_Modulo + (x >> 3)] & (0x80 >> (x & 7))) != 0;
}

static void plGlyph(f, k, g, w)         /* polnischer Buchstabe k in g[] (Bit 31 = links) */
struct TextFont *f;
short k, w;
ULONG *g;
{
    short h = f->tf_YSize, bl = f->tf_Baseline, i, x, y, t, b, l, r, ah, need, cx, m;
    ULONG *loc = (ULONG *)f->tf_CharLoc, o = loc[fIdx(f, (UBYTE)plBase[k])] >> 16, all;
    char a = plAcc[k];

    for (y = 0; y < h; y++)
        for (g[y] = 0, x = 0; x < w; x++) if (fBit(f, o + x, y)) g[y] |= 0x80000000L >> x;
    for (t = 0; t < h && !g[t]; t++) ;  /* Tinte: Zeilen t..b, Spalten l..r */
    for (b = h - 1; b > 0 && !g[b]; b--) ;
    if (t >= h) return;
    for (all = 0, y = t; y <= b; y++) all |= g[y];
    for (l = 0; l < w && !(all & (0x80000000L >> l)); l++) ;
    for (r = w - 1; r > l && !(all & (0x80000000L >> r)); r--) ;
    cx = (l + r) / 2;
    if (a == '\'' || a == '.')          /* Akzent oben: Platz schaffen (Zeilen streichen) */
    {
        ah = h >= 11 ? 2 : 1; need = ah + 1;
        while (t < need && b - t > 3)
        {
            for (y = t + 1; y < b && g[y] != g[y+1]; y++) ;     /* doppelte Zeile, sonst die zweite */
            if (y >= b) y = t + 1;
            for (i = y; i > 0; i--) g[i] = g[i-1];
            g[0] = 0; t++;
        }
        y = t - need;
        if (y < 0) y = 0;
        if (a == '.') { for (i = 0; i < ah; i++) g[y+i] |= (0xC0000000L >> cx) & (0xFFFFFFFFL << (32 - w)); }
        else if (ah == 1) g[y] |= (0x60000000L >> cx) & (0xFFFFFFFFL << (32 - w));
        else { g[y] |= 0x30000000L >> cx; g[y+1] |= 0x60000000L >> cx; g[y] &= 0xFFFFFFFFL << (32 - w); g[y+1] &= 0xFFFFFFFFL << (32 - w); }
    }
    else if (a == 'o')                  /* Ogonek unten rechts */
    {
        y = b + 1 < h ? b + 1 : b;
        x = r - 1 > l ? r - 1 : r;
        g[y] |= 0x80000000L >> x;
        if (y + 1 < h) g[y+1] |= 0x80000000L >> (x + 1 < w ? x + 1 : x);
        else if (x + 1 <= r) g[y] |= 0x80000000L >> (x + 1);
    }
    else                                /* Strich durch den Stamm */
    {
        m = (t + b) / 2 + 1;
        for (cx = 0; cx < w && !(g[m] & (0x80000000L >> cx)); cx++) ;  /* Stamm cx..x-1 */
        for (x = cx; x < w && (g[m] & (0x80000000L >> x)); x++) ;
        if (cx > 0) g[m+1 <= b ? m+1 : m] |= 0x80000000L >> (cx - 1);
        if (x < w) g[m-1] |= 0x80000000L >> x;
    }
}

void freeL2()
{
    long n;

    if (!l2Font) return;
    RemFont(l2Font);
    if (GfxBase->LibNode.lib_Version >= 36) StripFont(l2Font);
    n = 256 - l2Font->tf_LoChar + 1;
    if (l2Font->tf_CharData) FreeMem(l2Font->tf_CharData, (long)l2Font->tf_Modulo * l2Font->tf_YSize);
    FreeMem(l2Font->tf_CharLoc, n * 4);
    if (l2Font->tf_CharSpace) FreeMem(l2Font->tf_CharSpace, n * 2);
    if (l2Font->tf_CharKern) FreeMem(l2Font->tf_CharKern, n * 2);
    FreeMem(l2Font, (long)sizeof(struct TextFont));
    l2Font = NULL;
}

void makeL2()                           /* nach dem Oeffnen des Fensters */
{
    struct TextFont *f = Fenster->RPort->Font, *n;
    short lo = f->tf_LoChar, h = f->tf_YSize, c, k, y, w, cnt = 256 - lo + 1, i;
    ULONG *loc = (ULONG *)f->tf_CharLoc, *nl, g[64], bits = 0, o, x;
    UBYTE *d;

    freeL2();
    baseFont = f;
    if (h > 64 || f->tf_HiChar < 0xBF) return;      /* ohne Latin-1-Zeichen: kein Polnisch */
    for (c = lo; c <= 256; c++) bits += loc[fIdx(f, c > 255 ? 256 : c)] & 0xFFFF;
    if (!(n = (struct TextFont *)AllocMem((long)sizeof(struct TextFont), MEMF_CLEAR))) return;
    *n = *f;
    n->tf_Message.mn_Node.ln_Name = l2Name; n->tf_Message.mn_Node.ln_Type = NT_FONT;
    n->tf_Message.mn_ReplyPort = NULL;
    n->tf_Flags = (f->tf_Flags & ~(FPF_ROMFONT | FPF_DISKFONT | FPF_REMOVED)) | FPF_DESIGNED;
    n->tf_Accessors = 0; n->tf_HiChar = 255;
    n->tf_Modulo = (bits + 15) / 16 * 2;
    n->tf_CharData = NULL; n->tf_CharSpace = n->tf_CharKern = NULL;
    l2Font = n;                         /* ab hier raeumt freeL2 auf */
    if (!(n->tf_CharLoc = (APTR)(nl = (ULONG *)AllocMem(cnt * 4L, MEMF_CLEAR)))) { FreeMem(n, (long)sizeof(*n)); l2Font = NULL; return; }
    if (!(n->tf_CharData = (APTR)AllocMem((long)n->tf_Modulo * h, MEMF_CHIP | MEMF_CLEAR)) ||
        (f->tf_CharSpace && !(n->tf_CharSpace = (APTR)AllocMem(cnt * 2L, 0L))) ||
        (f->tf_CharKern && !(n->tf_CharKern = (APTR)AllocMem(cnt * 2L, 0L))))
        goto fail;
    d = (UBYTE *)n->tf_CharData;
    for (c = lo, o = 0; c <= 256; c++)
    {
        i = fIdx(f, c > 255 ? 256 : c);
        w = loc[i] & 0xFFFF; x = loc[i] >> 16;
        for (k = 0; k < NPL && plCode[k] != c; k++) ;
        if (k < NPL)                    /* polnisch: Breite und Abstand des Grundbuchstabens */
        {
            i = fIdx(f, (UBYTE)plBase[k]); w = loc[i] & 0xFFFF;
            if (w > 32) w = 32;
            plGlyph(f, k, g, w);
        }
        else for (y = 0; y < h; y++)
        {
            short xx;
            for (g[y] = 0, xx = 0; xx < w && xx < 32; xx++) if (fBit(f, x + xx, y)) g[y] |= 0x80000000L >> xx;
        }
        if (w > 32) w = 32;
        for (y = 0; y < h; y++)
            for (k = 0; k < w; k++)
                if (g[y] & (0x80000000L >> k)) d[(long)y * n->tf_Modulo + ((o + k) >> 3)] |= 0x80 >> ((o + k) & 7);
        nl[c - lo] = (o << 16) | w;
        if (n->tf_CharSpace) ((WORD *)n->tf_CharSpace)[c - lo] = ((WORD *)f->tf_CharSpace)[i];
        if (n->tf_CharKern) ((WORD *)n->tf_CharKern)[c - lo] = ((WORD *)f->tf_CharKern)[i];
        o += w;
    }
    AddFont(n);
    l2Attr.ta_Name = (STRPTR)l2Name; l2Attr.ta_YSize = h;
    l2Attr.ta_Style = n->tf_Style; l2Attr.ta_Flags = n->tf_Flags;
    return;
fail:
    if (n->tf_CharData) FreeMem(n->tf_CharData, (long)n->tf_Modulo * h);
    if (n->tf_CharSpace) FreeMem(n->tf_CharSpace, cnt * 2L);
    if (n->tf_CharKern) FreeMem(n->tf_CharKern, cnt * 2L);
    FreeMem(n->tf_CharLoc, cnt * 4L);
    FreeMem(n, (long)sizeof(*n));
    l2Font = NULL;
}

void langFont()                         /* Schrift der Namenszeile zur Sprache */
{
    if (rp && baseFont) SetFont(rp, lang == LANG_PL && l2Font ? l2Font : baseFont);
}

void layoutMenus()                      /* Texte, Breiten, Positionen; Flags bleiben */
{
    struct Screen *scr = Fenster->WScreen;
    struct RastPort *srp = &scr->RastPort;
    struct DrawInfo *dri, *GetScreenDrawInfo();
    struct Image *img;
    short i, k, x = 4, w, h = srp->TxHeight + 2, first, maxw, maxk;
    short fp = scr->DetailPen, bp = scr->BlockPen, chkW = CHECKWIDTH, cmdW = COMMWIDTH;

    /* Workbench-Fenster ab OS 3.0: neuer Menue-Look -> Stifte, Haekchen- und
       Amiga-Taste-Breite aus der DrawInfo des Schirms (V39-Felder) */
    if (Bildschirm == NULL && IntuitionBase->LibNode.lib_Version >= 39 &&
        (dri = GetScreenDrawInfo(scr)))
    {
        if (dri->dri_NumPens > 10) { fp = dri->dri_Pens[9]; bp = dri->dri_Pens[10]; }
        if (dri->dri_Version >= 2)          /* dri_CheckMark, dri_AmigaKey */
        {
            if (img = (struct Image *)dri->dri_Reserved[0]) chkW = img->Width + 4;
            if (img = (struct Image *)dri->dri_Reserved[1])
                cmdW = img->Width + TextLength(srp, "W", 1L) + 8;
        }
        FreeScreenDrawInfo(scr, dri);
    }

    for (k = 0; k < NMENUS; k++)
    {
        w = TextLength(srp, mTitle[k], (long)strlen(mTitle[k]));
        mMenu[k].NextMenu = k < NMENUS - 1 ? &mMenu[k+1] : NULL;
        mMenu[k].LeftEdge = x; mMenu[k].Width = w + 16; mMenu[k].Height = h;
        mMenu[k].Flags = MENUENABLED; mMenu[k].MenuName = (BYTE *)mTitle[k];
        x += w + 16;
        for (i = 0, first = -1, maxw = maxk = 0; i < NITEMS; i++)    /* breitester Eintrag, Taste */
            if (mOf[i] == k)
            {
                if (first < 0) first = i;
                w = TextLength(srp, mName[i], (long)strlen(mName[i]));
                if (w > maxw) maxw = w;
                if (mKey[i] && (w = TextLength(srp, mKey[i], (long)strlen(mKey[i]))) > maxk) maxk = w;
            }
        mMenu[k].FirstItem = &mItem[first];
        for (i = first; i < NITEMS && mOf[i] == k; i++)
        {
            mText[i].FrontPen = fp; mText[i].BackPen = bp; mText[i].DrawMode = JAM1;
            mText[i].LeftEdge = chkW; mText[i].TopEdge = 1; mText[i].IText = (UBYTE *)mName[i];
            mText[i].NextText = NULL;
            mText[i].ITextFont = lang == LANG_PL && l2Font && i < I_LANG1 ? &l2Attr : NULL;
            if (mKey[i])
            {
                kText[i] = mText[i];
                kText[i].LeftEdge = chkW + maxw + 12; kText[i].IText = (UBYTE *)mKey[i];
                mText[i].NextText = &kText[i];
            }
            mItem[i].NextItem = (i+1 < NITEMS && mOf[i+1] == k) ? &mItem[i+1] : NULL;
            mItem[i].TopEdge = (i - first) * h; mItem[i].Height = h;
            mItem[i].Width = chkW + maxw + 4 + (i == 4 || i == 5 ? cmdW + 8 : 0) + (maxk ? maxk + 12 : 0);
            mItem[i].ItemFill = (APTR)&mText[i];
        }
    }
    for (i = k = 0; i < 6; i++) if (mItem[i].Width > k) k = mItem[i].Width;
    for (i = 0; i < 6; i++) mItem[i].Width = k;
}

void setupMenus()
{
    short i;

    for (i = 0; i < NITEMS; i++) mItem[i].Flags = ITEMTEXT | ITEMENABLED | HIGHCOMP;
    layoutMenus();
    mItem[4].Flags |= COMMSEQ; mItem[4].Command = 'G';  /* Gehe zu mit Amiga-G */
    mItem[5].Flags |= COMMSEQ; mItem[5].Command = 'Q';  /* Quit mit Amiga-Q */
    mItem[6].Flags |= CHECKIT | MENUTOGGLE | CHECKED;   /* Meridians */
    mItem[7].Flags |= CHECKIT | MENUTOGGLE | CHECKED;   /* Borders */
    mItem[8].Flags |= CHECKIT | MENUTOGGLE | CHECKED;   /* Outline (Kuesten) */
    for (i = 9; i <= 12; i++)                            /* Grid, Axis, Day/Night, Clouds (aus) */
        mItem[i].Flags |= CHECKIT | MENUTOGGLE;
    mItem[I_LAKES].Flags |= CHECKIT | MENUTOGGLE;            /* Seen (aus, 0.76) */
    mItem[I_RIVERS].Flags |= CHECKIT | MENUTOGGLE;           /* Fluesse (aus, 0.76) */
    mItem[I_CITIES].Flags |= CHECKIT | MENUTOGGLE;           /* Staedte (aus) */
    mItem[I_LAND].Flags |= CHECKIT | MENUTOGGLE;             /* Landfarben (aus) */
    mItem[I_ROADS].Flags |= CHECKIT | MENUTOGGLE;            /* Autobahnen (aus, 0.80) */
    for (i = 18; i <= 19; i++)                           /* Schattierung, Glanzlicht (an) */
        mItem[i].Flags |= CHECKIT | MENUTOGGLE | CHECKED;
    mItem[20].Flags |= CHECKIT | MENUTOGGLE;             /* Ekliptik (aus) */
    for (i = 0; i < NSCHEMES; i++)                       /* Farbschemata */
    {
        mItem[I_SCHEME1+i].Flags |= CHECKIT;
        mItem[I_SCHEME1+i].MutualExclude = ~(1L << i) & ((1L << NSCHEMES) - 1);
    }
    mItem[I_SCHEME1].Flags |= CHECKED;
    for (i = 0; i < NBG; i++)                            /* Hintergrund */
    {
        mItem[I_BG1+i].Flags |= CHECKIT;
        mItem[I_BG1+i].MutualExclude = ~(1L << i) & ((1L << NBG) - 1);
    }
    mItem[I_BG1].Flags |= CHECKED;                       /* Schwarz */
    for (i = 0; i < NLANG; i++)                          /* Sprache */
    {
        mItem[I_LANG1+i].Flags |= CHECKIT;
        if (i == lang) mItem[I_LANG1+i].Flags |= CHECKED;
        mItem[I_LANG1+i].MutualExclude = ~(1L << i) & ((1L << NLANG) - 1);
    }
    SetMenuStrip(Fenster, &mMenu[0]);
    menuOn = 1;
}

void setNames();

void setLanguage(l)                     /* Menue, Meldungen und Laendernamen umschalten */
short l;
{
    short i;

    lang = l; mTitle = mTitleL[l]; mName = mNameL[l];
    setNames();
    langFont();
    if (!menuOn) return;
    ClearMenuStrip(Fenster);
    layoutMenus();
    for (i = 0; i < NLANG; i++)
    {
        mItem[I_LANG1+i].Flags &= ~CHECKED;
        if (i == l) mItem[I_LANG1+i].Flags |= CHECKED;
    }
    SetMenuStrip(Fenster, &mMenu[0]);
}

void setScheme(n)                        /* Farbschema + Haekchen im Menue */
short n;
{
    short i;

    setPalette(n);
    if (!menuOn) return;
    ClearMenuStrip(Fenster);
    for (i = 0; i < NSCHEMES; i++)
        mItem[I_SCHEME1+i].Flags = (mItem[I_SCHEME1+i].Flags & ~CHECKED) | (n == order[i] ? CHECKED : 0);
    SetMenuStrip(Fenster, &mMenu[0]);
}

void about()
{
    static struct IntuiText b9 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 105, NULL,
                                   (UBYTE *)"Places: GeoNames, CC BY 4.0", NULL };
    static struct IntuiText b8 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 94, NULL,
                                   (UBYTE *)"Land colors: NASA Blue Marble", &b9 };
    static struct IntuiText b7 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 83, NULL,
                                   (UBYTE *)"Rivers, names, cities: Natural Earth", &b8 };
    static struct IntuiText b6 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 72, NULL,
                                   (UBYTE *)"Lakes: HydroLAKES, CC BY 4.0", &b7 };
    static struct IntuiText b5 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 61, NULL,
                                   (UBYTE *)"Borders: World Bank, CC BY 4.0", &b6 };
    static struct IntuiText b4 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 39, NULL,
                                   (UBYTE *)"by Gerald Riedhofer", &b5 };
    static struct IntuiText b3 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 28, NULL,
                                   (UBYTE *)"compiled with GCC", &b4 };
    static struct IntuiText b2 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 17, NULL,
                                   (UBYTE *)"A rotating globe of the Earth", &b3 };
    static struct IntuiText b1 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 6, NULL,
                                   (UBYTE *)"Amiga Globe 0.83", &b2 };
    static struct IntuiText ok = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, AUTOLEFTEDGE,
                                   AUTOTOPEDGE, NULL, (UBYTE *)"OK", NULL };

    b2.IText = (UBYTE *)T(M_ABOUT2);
    b3.IText = (UBYTE *)T(M_ABOUT4);       /* 0.83: Autor vor Compiler */
    b4.IText = (UBYTE *)T(M_ABOUT3);
    b5.IText = (UBYTE *)T(M_ABOUT5);
    b6.IText = (UBYTE *)T(M_ABOUT6);
    b7.IText = (UBYTE *)T(M_ABOUT7);
    b8.IText = (UBYTE *)T(M_ABOUT8);
    b9.IText = (UBYTE *)T(M_ABOUT9);
    {
        struct IntuiText *it;
        long w = 340, x, L = Fenster->WScreen->RastPort.TxHeight + 3, y;   /* 0.83: Zeilenabstand */

        for (it = &b1, y = 6; it; it = it->NextText, y += L)
        {
            if (it == &b5) y += L;          /* Leerzeile */
            it->TopEdge = y;
            if (it == &b1) continue;
            it->ITextFont = lang == LANG_PL && l2Font ? &l2Attr : NULL;
            if ((x = IntuiTextLength(it) + 40) > w) w = x;
        }
        if (IntuitionBase->LibNode.lib_Version >= 36)   /* 0.82: Fenster in die Mitte */
        {
            struct Window *rw = BuildSysRequest(Fenster, &b1, NULL, &ok, 0L, w, 10 * L + 51);

            if ((ULONG)rw > 1)
            {
                MoveWindow(rw, (long)(centerX - rw->Width / 2 - rw->LeftEdge),
                           (long)(centerY - rw->Height / 2 - rw->TopEdge));
                while (SysReqHandler(rw, NULL, TRUE) == -2) ;
                FreeSysRequest(rw);
            }
        }
        else AutoRequest(Fenster, &b1, NULL, &ok, 0L, 0L, w, 10 * L + 51);
    }
}

void checkGroup(first, n, sel)          /* Haekchen einer Gruppe setzen */
short first, n, sel;
{
    short i;

    if (!menuOn) return;
    ClearMenuStrip(Fenster);
    for (i = 0; i < n; i++)
        mItem[first+i].Flags = (mItem[first+i].Flags & ~CHECKED) | (i == sel ? CHECKED : 0);
    SetMenuStrip(Fenster, &mMenu[0]);
}

short setBackground(b)                  /* 0 Schwarz, 1 Dunkelblau, 2 Weiss, 3 Bild; 1 = neu zeichnen */
short b;
{
    short old = imgMode;

    if (b == 3 && !imgReady && (!shade256 || !loadImage()))
    {
        DisplayBeep(Bildschirm);        /* Bild fehlt: alter Hintergrund */
        b = bgColor;
    }
    if (b != 3) freeImage();
    bgColor = b; imgMode = b == 3;
    if (shade256 && imgMode != old)
    {
        initLevels();
        sDone = 0;                      /* Stufen, Sterne, Bild neu */
    }
    setPalette(scheme);
    checkGroup(I_BG1, NBG, b);
    return imgMode != old || !shade256;
}

short screenMode(), goTo();

short pickItem(m, i, it)                 /* ein Menuepunkt, Haken schon gesetzt; 1 = neu zeichnen */
short m, i;
struct MenuItem *it;
{
    short again = 0, on = (it->Flags & CHECKED) != 0;

    if (m == 0 && i == 0) about(), again = 1;     /* Requester hinterlaesst Spuren */
    if (m == 0 && i == 1) saveSettings();
    if (m == 0 && i == 2) saveImage();
    if (m == 0 && i == 3) { it->NextSelect = MENUNULL; again = screenMode(); }
    if (m == 0 && i == 4) again = goTo();
    if (m == 0 && i == 5) ende();
    if (m == 1 && i == 0) showMeridians = on, again = 1;
    if (m == 1 && i == 1) showBorders = on, again = 1;
    if (m == 1 && i == 2) showOutline = on, again = 1;
    if (m == 1 && i == 3) showGrid = on, again = 1;
    if (m == 1 && i == 4) showAxis = on, again = 1;
    if (m == 1 && i == 5) dayNight = on, again = 1, setPalette(scheme);   /* Nacht: ohne Landfarben */
    if (m == 1 && i == 6) setClouds(on), again = 1;
    if (m == 1 && i == 7) showLakes = on, again = 1;
    if (m == 1 && i == 8) showRivers = on, again = 1;
    if (m == 1 && i == 9) showCities = on, again = 1;
    if (m == 1 && i == 10) showLand = on, again = 1, setPalette(scheme);
    if (m == 1 && i == 11) showRoads = on, again = 1;
    if (m == 2 && i == 2)               /* Ekliptik: Achse 23,4 Grad geneigt */
    {
        showEcl = on;                   /* Kippung rechnet calc_matrix (globe75) */
        return 1;
    }
    if (m == 2)                         /* Effekte: nur Palette */
    {
        short fl = !shadeOn && !glossOn;

        if (i == 0) shadeOn = on;
        if (i == 1) glossOn = on;
        setPalette(scheme);
        if (fl != (!shadeOn && !glossOn)) shForce = 1, again = 1;   /* flach <-> Verlauf (globe74) */
    }
    if (m == 3 && order[i] != scheme) { setScheme(order[i]); if (Bildschirm == NULL || !shade256) again = 1; }
    if (m == 4 && i < NBG && i != bgColor) again = setBackground(i);
    if (m == 5 && i != lang) setLanguage(i), again = 1;  /* Sprache: Name, Koordinaten neu */
    return again;
}

short menuPick(code)                     /* liefert 1, wenn neu gezeichnet werden muss */
USHORT code;
{
    struct MenuItem *it, *ItemAddress();
    short again = 0;

    while (code != MENUNULL)
    {
        it = ItemAddress(&mMenu[0], (long)code);
        again |= pickItem(MENUNUM(code), ITEMNUM(code), it);
        code = it->NextSelect;
    }
    return again;
}

short keyItem(m, i)                      /* Taste wie Menuepunkt; gesperrter Punkt: nichts */
short m, i;
{
    struct MenuItem *it, *ItemAddress();

    if (!menuOn || !(mMenu[m].Flags & MENUENABLED)) return 0;
    it = ItemAddress(&mMenu[0], (long)(m | (i << 5) | (31 << 11)));
    if (!it || !(it->Flags & ITEMENABLED)) return 0;
    if (it->Flags & MENUTOGGLE)
    {
        ClearMenuStrip(Fenster);
        it->Flags ^= CHECKED;
        SetMenuStrip(Fenster, &mMenu[0]);
    }
    return pickItem(m, i, it);
}

#define NGEO 20
static char geoFile[] = "PROGDIR:Geodata/World0.geo";
static UBYTE *geoBuf;
static long geoSize, geoNames[6];
static char **geoN[6];

void setNames()                         /* Laendernamen der Sprache */
{
    if (geoN[0]) wbCountries_n = geoN[0] + lang * geoNames[0];
    if (geoN[1]) antarcticaLow_n = geoN[1] + lang * geoNames[1];
    if (geoN[2]) wbIslands_n = geoN[2] + lang * geoNames[2];
    if (geoN[3]) wbLakeNames_n = geoN[3] + lang * geoNames[3];
    if (geoN[4]) wbSea_n = geoN[4] + lang * geoNames[4];
    if (geoN[5]) wbCities_n = geoN[5] + lang * geoNames[5];
}

void freeGeo()
{
    short i;

    for (i = 0; i < 6; i++) if (geoN[i]) FreeMem(geoN[i], geoNames[i] * 4 * NLANG), geoN[i] = NULL;
    if (geoBuf) FreeMem(geoBuf, geoSize), geoBuf = NULL;
}

short geoMem;                           /* 0.81: Karte fehlt wegen Speicher */

short loadGeo()                         /* Datei ganz lesen, Tabellen in fester Reihenfolge */
{
    long fh, Open(), Read(), Seek(), n, k;
    UBYTE *p, *e;
    short i, j, nn = 0;
    void *tab[NGEO];

    if (!(fh = Open(geoFile, 1005L))) return 0;
    Seek(fh, 0L, 1L); geoSize = Seek(fh, 0L, -1L);
    if (geoSize > 6 && !(geoBuf = (UBYTE *)AllocMem(geoSize, 0L))) geoMem = 1;   /* 0.81 */
    else if (geoBuf && Read(fh, geoBuf, geoSize) != geoSize) freeGeo();
    Close(fh);
    if (!geoBuf) return 0;
    p = geoBuf + 6; e = geoBuf + geoSize;
    if (geoBuf[0] != 'G' || geoBuf[1] != 'L' || geoBuf[2] != 'G' || geoBuf[3] != '2' ||
        *(UWORD *)(geoBuf + 4) != NGEO) { freeGeo(); return 0; }
    for (i = 0; i < NGEO && p + 6 <= e; i++)
    {
        n = *(long *)(p + 2); tab[i] = (void *)(p + 6); p += 6;
        if (*(p - 6) == 'V') p += 2 * n;
        else                            /* Namen: Zeigerfeld anlegen */
        {
            if (nn >= 6 || !(geoN[nn] = (char **)AllocMem(n * 4 * NLANG, 0L))) { geoMem = nn < 6; break; }
            geoNames[nn] = n; tab[i] = (void *)geoN[nn];
            for (k = 0; k < n && p < e; k++)    /* "en|de|it|fr|es|pl|nl|sv|pt" (globe76) */
            {
                for (j = 0; j < NLANG; j++) geoN[nn][j * n + k] = (char *)p;    /* fehlt: Englisch */
                j = 1;
                while (p < e && *p)
                    if (*p++ == '|') { p[-1] = 0; if (j < NLANG) geoN[nn][j++ * n + k] = (char *)p; }
                p++;
            }
            if ((long)p & 1) p++;
            nn++;
        }
    }
    if (i < NGEO || p != e) { freeGeo(); return 0; }
    wbCountries_v = tab[0]; wbCoast_v = tab[2];
    antarcticaLow_v = tab[3]; antarcticaLine_v = tab[5];
    setNames();
    world0_v = tab[6]; grid_v = tab[7];
    wbLakes_v = tab[8]; wbLakeLine_v = tab[9]; wbRivers_v = tab[10]; wbSea_v = tab[13];
    wbLandT_v = tab[15]; wbLandP_v = tab[16]; wbCities_v = tab[17]; wbGoto_v = tab[19];
    return 1;
}

void freeLod(), initLod();

void freeLights(), freeRoads(), freePlaces();

void cleanup()
{
 if (menuOn && Fenster) ClearMenuStrip(Fenster);
 if (Fenster) releasePens();
 if (shade256) freeShade();
 freeClouds();
 freeLights();                           /* globe75 */
 freeRoads();                            /* 0.80 */
 freeGeo();
 freeLod();
 if (workspace) FreeRaster(workspace, tmpRasX, tmpRasY);
 if (Fenster) { if (baseFont) SetFont(Fenster->RPort, baseFont); CloseWindow(Fenster); }
 freeL2();
 freePlaces();
 if (Bildschirm) CloseScreen(Bildschirm);
 tdClose();                              /* Topaz Double (0.83) */
 CloseLibrary(GfxBase);
 CloseLibrary(IntuitionBase);
}

void ende()
{
 cleanup();
 exit(TRUE);
}

void sunPos();
double atan2g();
extern short showEcl;

/* globe75: Ekliptik = Bild so drehen, dass der Nordpol der Ekliptik (RA 18h, Dekl. 66,56 Grad)
   oben steht. Laenge des Pols auf der Erde = 270 Grad - RA der Sonne + Laenge der Sonne. */
float eclRoll()
{
    float decl, lon, L, a, ln, nx, ny, nz, px, py, se = 0.39777, ce = 0.91748;   /* sin/cos 23,44 */
    float rx = latitude * pi / 180, ry = longitude * pi / 180;
    long days;

    sunPos(&decl, &lon, &days);
    L = 1.5 * pi + 2 * pi * (days + 10) / 365.0;        /* ekliptikale Laenge der Sonne */
    a = atan2g(ce * sin(L), cos(L));                    /* Rektaszension der Sonne */
    ln = 1.5 * pi - a + lon;
    nx = se * sin(ln); ny = -ce; nz = se * cos(ln);     /* Pol als Einheitsvektor (Breite 66,56) */
    px = cos(ry) * nx - sin(ry) * nz;                   /* ungekippte Matrix, Zeilen 1 und 2 */
    py = sin(rx) * sin(ry) * nx + cos(rx) * ny + sin(rx) * cos(ry) * nz;
    if (px * px + py * py < 0.0025) return 0.0;         /* Blick fast entlang des Pols */
    return atan2g(px, -py) * 180 / pi;
}

void calc_matrix()
{
  inclination = showEcl ? eclRoll() : 0;               /* globe75 */
  rot_x = latitude *pi /180;
  rot_y = longitude *pi /180; 
  rot_z = inclination *pi /180;
  
  {
  float cz = cos(rot_z), sz = sin(rot_z);
  float A0 = cos(rot_y), C0 = -sin(rot_y);                /* ohne Kippung, B0 = 0 */
  float D0 = sin(rot_x)*sin(rot_y), J0 = cos(rot_x), F0 = sin(rot_x)*cos(rot_y);

  A = cz*A0 + sz*D0; B = sz*J0;  C = cz*C0 + sz*F0;      /* Zeilen 1, 2 im Bild kippen */
  D = cz*D0 - sz*A0; J = cz*J0;  F = cz*F0 - sz*C0;
  G = cos(rot_x)*sin(rot_y); H = -sin(rot_x); I = cos(rot_x)*cos(rot_y);
  }

  {
  float cs = cos(shift*pi/180), sn = sin(shift*pi/180);
  m11 = (A*cs - C*sn)*radius; m12 = B*radius; m13 = (A*sn + C*cs)*radius;
  m21 = (D*cs - F*sn)*radius; m22 = J*radius; m23 = (D*sn + F*cs)*radius;
  m31 = (G*cs - I*sn)*radius; m32 = H*radius; m33 = (G*sn + I*cs)*radius;
  deepZ = -radius/1.8;
  makeRim();
  fits = !OUTSIDE(centerX - radius - 2, centerY - YS(radius) - 2) &&
         !OUTSIDE(centerX + radius + 2, centerY + YS(radius) + 2);
  }
  {                       /* sichtbare Kappe: Bildpunkte bis D vom Mittelpunkt */
  long dx = centerX > screenSizeX - centerX ? centerX : screenSizeX - centerX;
  long dy = YV(centerY > screenSizeY - centerY ? centerY : screenSizeY - centerY);
  long d = isqrt(dx*dx + dy*dy) + 4;

  zoomCull = radius > d;
  if (zoomCull)
  {
      capS = d * 16384L / radius;
      capC = isqrt(268435456L - (long)capS*capS);
  }
  }
/*
  A = cos(rot_x);
  B = 0;
  C = -sin(rot_x);
  D = sin(rot_z) * sin(rot_x);
  J = cos(rot_z);
  F = sin(rot_z) * cos(rot_x);
  G = cos(rot_z) * sin(rot_x);
  H = -sin(rot_z);
  I = cos(rot_z) * cos(rot_x);*/
}

void transform()
{
    rad_a = rad_a *pi/180;
    rad_b = rad_b *pi/180;
    y = sin(rad_a) *radius;
    l = cos(rad_a) *radius;
    x = sin(rad_b) *l;
    z = cos(rad_b) *l;

    real_x =  x * A  +  y * B  +  z * C;
    real_y =  x * D  +  y * J  +  z * F;
    real_z =  x * G  +  y * H  +  z * I;

    if(real_z < 0)
    {
    if (real_x == 0) real_x = 1;   /* Division durch 0 vermeiden */
    alpha = atan((float)real_y/(float)real_x);
    
    if(real_x < 0)
        {real_x = -cos(alpha)*radius;}
    else
        {real_x = cos(alpha)*radius;}
    
    if(real_x < 0)
        {real_y = -sin(alpha)*radius; }
    else
        {real_y = sin(alpha)*radius; }
    }
    
    real_x = real_x + centerX;
    real_y = real_y + centerY;
}


#ifdef FPU040
/* 68040/060 haben fsin/fcos/fatan/fintrz nicht in Hardware (ohne 68040.library
   F-Line-Absturz). Float->Ganzzahl macht make.fp per Assembler-Nachbearbeitung
   (fintrz -> fmove.l mit Rundung zur Null). */
double msin(x)
double x;
{
    double k, r, r2, s;
    long q;

    k = x * 0.6366197723675814;                 /* 2/pi */
    q = k >= 0 ? k + 0.5 : k - 0.5;
    r = (x - q * 1.5707963267341256) - q * 6.077100506506192e-11;
    r2 = r * r;
    if (q & 1)
        s = 1 - r2/2*(1 - r2/12*(1 - r2/30*(1 - r2/56*(1 - r2/90*(1 - r2/132)))));
    else
        s = r*(1 - r2/6*(1 - r2/20*(1 - r2/42*(1 - r2/72*(1 - r2/110*(1 - r2/156))))));
    return (q & 2) ? -s : s;
}

double mcos(x)
double x;
{
    return msin(x + 1.5707963267948966);
}

double matan(x)
double x;
{
    double y, y2, s = 0, tm, nn = 1;
    short neg = 0, inv = 0, i;

    if (x < 0) x = -x, neg = 1;
    if (x > 1) x = 1 / x, inv = 1;
    y = x / (1 + sqrt(1 + x * x));              /* atan x = 2 atan y, y <= 0,4142 */
    y2 = y * y; tm = y;
    for (i = 0; i < 12; i++, nn += 2) { s += tm / nn; tm = -tm * y2; }
    s *= 2;
    if (inv) s = 1.5707963267948966 - s;
    return neg ? -s : s;
}
#endif

long isqrt(n)
long n;
{
    long root = 0, bit = 1L << 30;

    if (n <= 0) return 0;
    while (bit > n) bit >>= 2;
    while (bit)
    {
        if (n >= root + bit) { n -= root + bit; root = (root >> 1) + bit; }
        else root >>= 1;
        bit >>= 2;
    }
    return root;
}

void transform_v(v)
short *v;
{
    long len;

    real_x = ((long)v[0]*m11 + (long)v[1]*m12 + (long)v[2]*m13) >> 14;
    real_y = ((long)v[0]*m21 + (long)v[1]*m22 + (long)v[2]*m23) >> 14;
    real_z = ((long)v[0]*m31 + (long)v[1]*m32 + (long)v[2]*m33) >> 14;

    if (real_z < 0)
    {
        len = isqrt(real_x*real_x + real_y*real_y);
        if (len == 0) { real_x = radius; real_y = 0; }
        else { real_x = real_x*radius/len; real_y = real_y*radius/len; }
    }
    real_x = real_x + centerX;
    real_y = YS(real_y) + centerY;
}

/* Polygon erst ausgeben, wenn es 3 verschiedene Punkte hat: 1- und
   2-Punkt-Polygone (Flaeche 0) fuehren sonst zu Streifen in der Fuellung.
   Den Umriss der 2-Punkt-Polygone und 1-Pixel-Inseln zeichnet drawDegenerate()
   nach AreaEnd per Move/Draw, wie es AreaEnd im AREAOUTLINE-Modus taete. */
#define MAXDEG 1024
short nbuf, ndup, bx0, by0, bx1, by1;
short degN, degXY[MAXDEG*4];

void keepDegenerate()
{
    short *d = &degXY[4*degN];

    if (degN >= MAXDEG) return;
    if (nbuf == 2) { d[0] = bx0; d[1] = by0; d[2] = bx1; d[3] = by1; degN++; }
    /* 1 Punkt mehrfach (Insel auf 1 Pixel) = Punkt; nur AreaMove = nichts */
    if (nbuf == 1 && ndup) { d[0] = d[2] = bx0; d[1] = d[3] = by0; degN++; }
}

void drawDegenerate()
{
    short i, pen = rp->FgPen;

    if (degN)                     /* ohne Grenzen: winzige Inseln in Landfarbe */
    {
        if (rp->Flags & AREAOUTLINE) SetAPen(rp, rp->AOlPen);
        for (i = 0; i < 4*degN; i += 4)
            { Move(rp, degXY[i], degXY[i+1]); Draw(rp, degXY[i+2], degXY[i+3]); }
        SetAPen(rp, pen);
    }
    degN = 0;
}

/* Land unter dem Fadenkreuz: Kanten jedes Polygons zaehlen, die einen Strahl
   vom Fadenkreuz nach rechts kreuzen. Ungerade = Fadenkreuz liegt darin
   (dieselbe Gerade/Ungerade-Regel wie die Flaechenfuellung). */
char **curNames, **hitNames, *hitName = "", *hitIsl = "";
short curId, hitId, hitPar, hx0, hy0, hxp, hyp, nameDirty = 1, nameW;
short curIsl, hitIsN, curKind, hitKind, hitLakeId = -1;   /* globe70: Insel, Art (1 = See) */

void hitEdge(x1, y1, x2, y2)
short x1, y1, x2, y2;
{
    if (x1 + (long)(x2 - x1) * (centerY - y1) / (y2 - y1) > centerX) hitPar ^= 1;
}

void hitEnd()
{
    if (hitNames && (hyp > centerY) != (hy0 > centerY)) hitEdge(hxp, hyp, hx0, hy0);
    if (hitNames && hitPar)
    {
        if (hitKind) hitLakeId = hitLakeId == hitId ? -1 : hitId;   /* Insel im See: wieder aus */
        else { hitName = hitNames[hitId]; hitIsl = hitIsN && wbIslands_n ? wbIslands_n[hitIsN] : ""; }
    }
    hitNames = NULL;
}

short vOfs;                             /* Verschiebung beim Zeichnen in Hilfsplanes (globe71) */

void emitVertex(real_x, real_y, first)
short real_x, real_y, first;
{
       real_x += vOfs; real_y += vOfs;
       if (first)
           { hitEnd(); hitNames = curNames; hitId = curId; hitPar = 0; hitIsN = curIsl; hitKind = curKind;
             hx0 = hxp = real_x; hy0 = hyp = real_y; }
       else if (hitNames)
           { if ((hyp > centerY) != (real_y > centerY)) hitEdge(hxp, hyp, real_x, real_y);
             hxp = real_x; hyp = real_y; }

       if (first)
           {
            keepDegenerate();
            bx0 = real_x; by0 = real_y; nbuf = 1; ndup = 0;
           }
       else if (nbuf == 1)
           {
            if (real_x != bx0 || real_y != by0)
               { bx1 = real_x; by1 = real_y; nbuf = 2; }
            else ndup = 1;
           }
       else if (nbuf == 2)
           {
            if (real_x == bx1 && real_y == by1) return;    /* doppelt */
            if (real_x == bx0 && real_y == by0)            /* A,B,A: hin und zurueck */
               { keepDegenerate(); nbuf = 1; ndup = 0; }
            else
               {
                if (areaMax < AREAVECS && myAreaInfo.Count > 3500) AreaEnd(rp);   /* KS < 3.2 (0.81) */
                AreaMove(rp,bx0,by0); AreaDraw(rp,bx1,by1);
                AreaDraw(rp,real_x,real_y);
                nbuf = 3;
               }
           }
       else
           {    
            AreaDraw(rp,real_x,real_y);
           }
}

/* AreaEnd schneidet nicht ab: der TmpRas muss die ganze Umrandungsbox der
   Flaeche abdecken. Ragt ein Polygon ueber den Bildschirm hinaus, wird es
   deshalb vorher zugeschnitten (Sutherland-Hodgman), und zwar 1 Pixel
   ausserhalb (-1..Breite), damit die Schnittkante unsichtbar bleibt. */
#define PMAX 4096           /* Punkte pro Polygon (Stufe 1: max. 2089 + Randboegen) */
#define CMAX 8192
short pn, pout, px[PMAX], py[PMAX];
short cx1[CMAX], cy1[CMAX], cx2[CMAX], cy2[CMAX];

short inside(x, y, k)
short x, y, k;
{
    switch (k)
    {
        case 0:  return x >= -1;
        case 1:  return x <= screenSizeX;
        case 2:  return y >= -1;
        default: return y <= screenSizeY;
    }
}

short clipStage(n, ix, iy, ox, oy, k)    /* k: 0 links, 1 rechts, 2 oben, 3 unten */
short n, *ix, *iy, *ox, *oy, k;
{
    short i, m = 0, x1, y1, x2, y2, in1, in2, b;

    if (n == 0) return 0;
    x1 = ix[n-1]; y1 = iy[n-1]; in1 = inside(x1, y1, k);
    for (i = 0; i < n && m < CMAX - 1; i++)
    {
        x2 = ix[i]; y2 = iy[i]; in2 = inside(x2, y2, k);
        if (in1 != in2)
        {
            if (k < 2)
            {
                b = (k == 0) ? -1 : screenSizeX;
                ox[m] = b; oy[m] = y1 + (long)(y2 - y1) * (b - x1) / (x2 - x1);
            }
            else
            {
                b = (k == 2) ? -1 : screenSizeY;
                oy[m] = b; ox[m] = x1 + (long)(x2 - x1) * (b - y1) / (y2 - y1);
            }
            m++;
        }
        if (in2) { ox[m] = x2; oy[m] = y2; m++; }
        x1 = x2; y1 = y2; in1 = in2;
    }
    return m;
}

void flushPolygon()
{
    short i, n = pn, *x = px, *y = py;

    if (pout)
    {
        n = clipStage(n, px, py, cx1, cy1, 0);
        n = clipStage(n, cx1, cy1, cx2, cy2, 1);
        n = clipStage(n, cx2, cy2, cx1, cy1, 2);
        n = clipStage(n, cx1, cy1, cx2, cy2, 3);
        x = cx2; y = cy2;
    }
    for (i = 0; i < n; i++) emitVertex(x[i], y[i], i == 0);
    pn = 0; pout = 0;
}

void drawPolygon()
{
       if (real_z < deepZ) move = 1;
       if (fits) { emitVertex((short)real_x, (short)real_y, move); move = 0; return; }
       if (move == 1 || pn == PMAX) { flushPolygon(); move = 0; }
       if (OUTSIDE(real_x, real_y)) pout = 1;
       px[pn] = real_x; py[pn] = real_y; pn++;
}

/* Flaechen am Horizont (z = 0) schneiden und die Schnittpunkte entlang des
   Randkreises in Umlaufrichtung des Pfads verbinden. Ersetzt das Verlegen der
   Rueckseitenpunkte auf den Rand, das bei tief hinten liegenden Teilen gerade
   Sehnen (z. B. Antarktis bei gekippter Ansicht) und Randsicheln erzeugte. */
#define PANG 16384L         /* Pseudowinkel: 0..4*PANG fuer eine Umdrehung */
#define RIMN 90             /* Randpunkte fuer Boegen (alle 4 Grad) */
#define CHMAX 32            /* Horizont-Durchgaenge pro Ring (Daten: max. 7) */
short rx[PMAX], ry[PMAX], rz[PMAX];
short rimX[RIMN], rimY[RIMN];
long rimP[RIMN];
short chK[CHMAX], chSx[CHMAX], chSy[CHMAX], chEx[CHMAX], chEy[CHMAX], chUsed[CHMAX];
long chSp[CHMAX], chEp[CHMAX];
short ringSmall;                        /* Ring kleiner als 45 Grad (globePaths) */

long pang(x, y)              /* monoton im Winkel atan2(y,x), ohne Trigonometrie */
long x, y;
{
    if (y >= 0) return x >= 0 ? y * PANG / (x + y) : PANG - x * PANG / (y - x);
    return x < 0 ? 2*PANG - y * PANG / (-x - y) : 3*PANG + x * PANG / (x - y);
}

long angDist(from, to, dir)   /* Weg von from nach to in Richtung dir, 0..4*PANG */
long from, to;
short dir;
{
    long d = dir > 0 ? to - from : from - to;
    return d < 0 ? d + 4*PANG : d;
}

void makeRim()                /* Kreis aus der Aequatortabelle, Winkel steigend */
{
    short i, *v;

    for (i = 0; i < RIMN; i++)
    {
        v = &grid_v[GRID_EQU + 3*(4*(RIMN-1-i))];
        rimX[i] = ((long)v[0] * radius) >> 14;
        rimY[i] = ((long)v[2] * radius) >> 14;
        rimP[i] = pang((long)rimX[i], (long)rimY[i]);
    }
}

void toRim(x, y, ox, oy)      /* Punkt radial auf den Randkreis */
long x, y;
short *ox, *oy;
{
    long len = isqrt(x*x + y*y);

    if (len == 0) { *ox = radius; *oy = 0; }
    else { *ox = x * radius / len; *oy = y * radius / len; }
}

void crossing(a, b, ox, oy)   /* Schnittpunkt der Kante a->b mit z = 0, auf dem Rand */
short a, b, *ox, *oy;
{
    long za = rz[a], zb = rz[b];

    toRim(rx[a] + (long)(rx[b] - rx[a]) * za / (za - zb),
          ry[a] + (long)(ry[b] - ry[a]) * za / (za - zb), ox, oy);
}

void addPt(x, y)
short x, y;
{
    if (pn == PMAX) return;
    x += centerX; y = YS(y) + centerY;
    if (OUTSIDE(x, y)) pout = 1;
    px[pn] = x; py[pn] = y; pn++;
}

void addArc(ex, ey, sx, sy, dir)    /* Randpunkte strikt zwischen E und S */
short ex, ey, sx, sy, dir;
{
    long pe = pang((long)ex, (long)ey), span = angDist(pe, pang((long)sx, (long)sy), dir), d, best = 4*PANG;
    short i, j0 = -1, k;

    for (i = 0; i < RIMN; i++)
    {
        d = angDist(pe, rimP[i], dir);
        if (d > 0 && d < span && d < best) { best = d; j0 = i; }
    }
    for (k = 0, i = j0; j0 >= 0 && k < RIMN; k++)
    {
        d = angDist(pe, rimP[i], dir);
        if (d <= 0 || d >= span) break;
        addPt(rimX[i], rimY[i]);
        i = dir > 0 ? (i + 1) % RIMN : (i + RIMN - 1) % RIMN;
    }
}

void drawRing(n, dir)         /* Ring rx/ry/rz[0..n-1] am Horizont schneiden */
short n, dir;
{
    short k, k0, c, nc = 0, cur, best, i;
    long d, bd;

    for (k = 0; k < n && rz[k] >= 0; k++) ;
    if (k == n)                               /* ganz vorne */
    {
        for (k = 0; k < n; k++) addPt(rx[k], ry[k]);
        flushPolygon();
        return;
    }
    for (k0 = 0; k0 < n && !(rz[k0] >= 0 && rz[(k0+n-1)%n] < 0); k0++) ;
    if (k0 == n) return;                      /* ganz hinten */

    k = k0;                                   /* Ketten: Eintritt, Vorderpunkte, Austritt */
    do
    {
        if (nc == CHMAX) break;
        crossing((k+n-1)%n, k, &chSx[nc], &chSy[nc]);
        chK[nc] = k;
        while (rz[k] >= 0) k = (k+1)%n;
        crossing((k+n-1)%n, k, &chEx[nc], &chEy[nc]);
        chSp[nc] = pang((long)chSx[nc], (long)chSy[nc]);
        chEp[nc] = pang((long)chEx[nc], (long)chEy[nc]);
        chUsed[nc++] = 0;
        while (rz[k] < 0) k = (k+1)%n;
    } while (k != k0);

    for (c = 0; c < nc; c++)                  /* Ketten ueber Randboegen verbinden */
    {
        if (chUsed[c]) continue;
        cur = c;
        for (;;)
        {
            chUsed[cur] = 1;
            addPt(chSx[cur], chSy[cur]);
            for (k = chK[cur]; rz[k] >= 0; k = (k+1)%n) addPt(rx[k], ry[k]);
            addPt(chEx[cur], chEy[cur]);
            for (i = 0, best = c, bd = 4*PANG; i < nc; i++)    /* naechster Eintritt */
            {
                d = angDist(chEp[cur], chSp[i], dir);
                if (d < bd) { bd = d; best = i; }
            }
            if (!(ringSmall && bd > 2*PANG))  /* kleiner Ring: kein Bogen ueber den halben Kreis */
                addArc(chEx[cur], chEy[cur], chSx[best], chSy[best], dir);
            if (best == c || chUsed[best]) break;
            cur = best;
        }
        flushPolygon();
    }
}

/* Pfad liegt komplett hinter der Schwelle t (Mittelpunkt * Blickrichtung)? */
#define BEHIND(v,t) ((long)v[3]*m31 + (long)v[4]*m32 + (long)v[5]*m33 < (long)(t)*radius)
/* ... oder beim Zoomen ausserhalb des Bildes: Winkel(Mitte, Blick) > Kappe + r */
#define OFFVIEW(v) (zoomCull && v[9] != NEVER && (long)v[3]*m31 + (long)v[4]*m32 + (long)v[5]*m33 < (((long)capC*v[9] - (long)capS*v[10]) >> 14) * radius)

short skipId;                           /* Stufe 1/2: Groenland aus Stufe 0 auslassen */
#define XFORM(v, k) { rx[k] = ((long)v[0]*m11 + (long)v[1]*m12 + (long)v[2]*m13) >> 14; ry[k] = ((long)v[0]*m21 + (long)v[1]*m22 + (long)v[2]*m23) >> 14; rz[k] = ((long)v[0]*m31 + (long)v[1]*m32 + (long)v[2]*m33) >> 14; }

void globePaths(v)
short *v;
{
    short n, *e;

    while (v[0] != V_END)
    {
        short k, dir = v[8] ? v[8] : 1, ch = v[11];

        n = v[1];
        curId = v[7];
        curIsl = (v[8] < 0 ? -v[8] : v[8]) - 1; if (curIsl < 0) curIsl = 0;   /* Inselname */
        if (ch)                            /* Abschnitte: n = Zahl der Abschnitte */
            for (e = v + VHEAD; n > 0; n--) e += VHEAD + 3*e[1];
        else e = v + VHEAD + 3*n;
        if (BEHIND(v, v[6]) || (!ch && (n < 3 || n > PMAX)) || OFFVIEW(v) || (skipId && curId == skipId))
            { v = e; continue; }          /* hinter dem Horizont / neben dem Bild */
        ringSmall = v[9] != NEVER && v[9] > 11585;      /* cos 45 Grad */
        for (v += VHEAD, k = 0; v < e && k < PMAX; k++)
        {
            if (v[0] == V_CHUNK)          /* Abschnitt: neben dem Bild nur der erste Punkt */
            {
                short skip = OFFVIEW(v), m = v[1];

                v += VHEAD;
                if (skip) { XFORM(v, k); v += 3*m; continue; }
            }
            XFORM(v, k); v += 3;
        }
        v = e;
        if (k >= 3) drawRing(k, dir);
    }
}

void endGlobe()
{
    flushPolygon(); hitEnd(); curNames = NULL; keepDegenerate(); nbuf = 0;
    move=1; count=0; AreaEnd(rp);
    drawDegenerate();
}

void draw_globe(v, names)
short *v;
char **names;
{
    curNames = names;
    globePaths(v);
    endGlobe();
}

/* Detailstufen 1 und 2 (globe65/66): Bloecke aus Geodata/World1.geo und World2.geo
   (mkblocks.py), je Block Laender, Kuesten und Groenland im Format 0.64. Beim
   Hineinzoomen werden die sichtbaren Bloecke nachgeladen und behalten; reicht der
   Speicher nicht, fallen unsichtbare und andere Stufen weg, notfalls eine Stufe
   tiefer. Umschalten nach Punktzahl im Bild (winpts.py): Stufe 1 ab Radius 1200,
   Stufe 2 ab 4500 - dann nicht mehr Punkte als beim ganzen Globus in Stufe 0. */
#define NLVL 3
#define LV1 1000                       /* Umschaltradien (winpts.py, globe67) */
#define LV2 3000
#define LV3 8000
struct Blk { short h[6]; long off, len, co, io, lo, ko, ro; short *dat; short vis; };
static char *lvName[NLVL] = { "PROGDIR:Geodata/World1.geo", "PROGDIR:Geodata/World2.geo",
                              "PROGDIR:Geodata/World3.geo" };
static short lvFrom[NLVL] = { LV1, LV2, LV3 }, lvMax[NLVL] = { LV2, LV3, 16000 };
static short lvN[NLVL];
static struct Blk *lvB[NLVL];
short maxRadius = 1000, level;          /* level: gezeichnete Stufe 0..2 */

short topR()                            /* 0.80: groesster Radius, Bildpunkte passen in 16 Bit */
{
    long r = 32000, mx = 32700L - screenSizeX, my = 32700L - screenSizeY;

    if (r > mx) r = mx;
    while (r > 16000 && (aspY == 256 ? r : (r * aspY) >> 8) > my) r -= 250;
    return (short)r;
}

void setRadius(r)                       /* 0.80: Radius begrenzt setzen (kein short-Ueberlauf) */
long r;
{
    if (r > maxRadius) r = maxRadius;
    if (r < 66) r = 66;
    radius = r;
}

void freeBlocks(keepVis, keepLv)        /* keepLv: diese Stufe nur, wenn unsichtbar */
short keepVis, keepLv;
{
    short l, i;
    struct Blk *b;

    for (l = 0; l < NLVL; l++)
        for (i = 0, b = lvB[l]; i < lvN[l]; i++, b++)
            if (b->dat && !(keepVis && l == keepLv && b->vis)) { FreeMem(b->dat, b->len); b->dat = NULL; }
}

void freeLod()
{
    short l;

    freeBlocks(0, -1);
    for (l = 0; l < NLVL; l++)
        if (lvB[l]) { FreeMem(lvB[l], (long)lvN[l] * sizeof(struct Blk)); lvB[l] = NULL; lvN[l] = 0; }
}

void initLod()                       /* nur die Verzeichnisse lesen */
{
    struct Process *pr = (struct Process *)FindTask(0L);
    APTR wp = pr->pr_WindowPtr;
    long fh, Open(), Read();
    short l, i, k, e[20];
    UBYTE h[6];
    struct Blk *b;

    pr->pr_WindowPtr = (APTR)-1;
    for (l = 0; l < NLVL; l++)
    {
        if (!(fh = Open(lvName[l], 1005L))) continue;
        if (Read(fh, h, 6L) == 6 && h[0] == 'G' && h[1] == 'L' && h[2] == 'B' && h[3] == '3' &&
            (k = *(short *)(h + 4)) > 0 &&
            (lvB[l] = (struct Blk *)AllocMem((long)k * sizeof(struct Blk), 0x10000L)))
        {
            for (i = 0, b = lvB[l]; i < k && Read(fh, e, 40L) == 40; i++, b++)
            {
                b->h[0] = e[0]; b->h[1] = e[1]; b->h[2] = e[2]; b->h[3] = e[3]; b->h[4] = e[4];
                b->off = *(long *)&e[6]; b->len = *(long *)&e[8];
                b->co = *(long *)&e[10]; b->io = *(long *)&e[12];
                b->lo = *(long *)&e[14]; b->ko = *(long *)&e[16]; b->ro = *(long *)&e[18];
            }
            if (i == k) { lvN[l] = k; maxRadius = l == NLVL - 1 ? topR() : lvMax[l]; }
            else { FreeMem(lvB[l], (long)k * sizeof(struct Blk)); lvB[l] = NULL; }
        }
        Close(fh);
    }
    pr->pr_WindowPtr = wp;
}

short blkVis(h)                         /* Block-Kappe schneidet die sichtbare Kappe? */
short *h;
{
    long d = (long)h[0]*m31 + (long)h[1]*m32 + (long)h[2]*m33;

    if (h[3] == NEVER) return 1;
    if (!zoomCull) return d >= -(long)h[4] * radius;
    return d >= (((long)capC*h[3] - (long)capS*h[4]) >> 14) * radius;
}

short loadLevel(l)                      /* 1 = alle sichtbaren Bloecke der Stufe l im Speicher */
short l;
{
    struct Process *pr = (struct Process *)FindTask(0L);
    APTR wp;
    long fh, Open(), Read(), Seek();
    short i, ok = 1, need = 0;
    struct Blk *b;

    for (i = 0, b = lvB[l]; i < lvN[l]; i++, b++) if ((b->vis = blkVis(b->h)) && !b->dat) need = 1;
    if (!need) return 1;
    wp = pr->pr_WindowPtr; pr->pr_WindowPtr = (APTR)-1;
    fh = Open(lvName[l], 1005L);
    pr->pr_WindowPtr = wp;
    if (!fh) return 0;
    busy(1);
    for (i = 0, b = lvB[l]; i < lvN[l] && ok; i++, b++)
    {
        if (!b->vis || b->dat) continue;
        if (!(b->dat = (short *)AllocMem(b->len, 0L)))
        {
            freeBlocks(1, l);           /* Unsichtbares und andere Stufen freigeben, nochmal */
            b->dat = (short *)AllocMem(b->len, 0L);
        }
        ok = b->dat && Seek(fh, b->off, -1L) >= 0 && Read(fh, b->dat, b->len) == b->len;
        if (!ok && b->dat) { FreeMem(b->dat, b->len); b->dat = NULL; }
    }
    Close(fh);
    busy(0);
    return ok;
}

void drawOutline()
{
       if (real_z < 0) move = 1;

       if (move == 1)
           {
            Move(rp,real_x,real_y);
            move = 0;
           }
       else
           {    
            Draw(rp,real_x,real_y);
           }
}

void draw_globe_outline(v)
short *v;
{  
    short n;

    while (v[0] != V_END)
    {
        n = v[1];
        move = 1;
        if (BEHIND(v, v[6]) || OFFVIEW(v))
            v += VHEAD + 3*n;             /* alle Punkte z < 0 oder neben dem Bild */
        else
            for (v += VHEAD; n > 0; n--, v += 3) { transform_v(v); drawOutline(); }
    }
    move=1; count=0; 
}

void draw_globe0()
{
    draw_globe_outline(&world0_v[0]);
}

void draw_grid()
{
    SetAPen(rp,pens[3]);
    
    for(s1=-180 ;s1 <180; s1 =s1+10)
      {
      for(s2= -80;s2<90 ; s2 =s2+10)
        {
        rad_a = s2;
        rad_b = s1+shift;
        transform();
    
        if (real_z > 0) WritePixel(rp,real_x,real_y);
        }
      }
}

void gridLine(v, n)                     /* n Punkte als gepunktete Linie (globe71) */
short *v, n;
{
    UWORD pt = rp->LinePtrn;
    UBYTE dm = rp->DrawMode;
    short vis = 0;

    SetDrPt(rp, 0x8888L); SetDrMd(rp, (long)JAM1);   /* Luecken durchsichtig */
    for (; n > 0; n--, v += 3)
    {
        transform_v(v);
        if (real_z <= 0) { vis = 0; continue; }
        if (vis) Draw(rp, real_x, real_y); else Move(rp, real_x, real_y);
        vis = 1;
    }
    SetDrPt(rp, (long)pt); SetDrMd(rp, (long)dm);
}

void draw_null()
{
      short *v, k;

      SetAPen(rp,pens[3]);  
      if (radius > 240)                   /* Punkte je Grad zu weit auseinander */
      {
          for (k = 0; k < 4; k++) gridLine(&grid_v[k * 181 * 3], 181);
          return;
      }
      for (v = &grid_v[0]; v < &grid_v[GRID_EQU]; v += 3)
      {
        transform_v(v);
        if (real_z > 0) WritePixel(rp,real_x,real_y);
      }
}

void draw_equ()
{
      short *v;

      SetAPen(rp,pens[3]);
      if (radius > 240) { gridLine(&grid_v[GRID_EQU], 361); return; }
      for (v = &grid_v[GRID_EQU]; v[0] != V_END; v += 3)
      {
        transform_v(v);
        if (real_z > 0) WritePixel(rp,real_x,real_y);
      }
}

void discPen(pen)                       /* Kugel als Flaeche in Farbe pen (Planes nach rp->Mask) */
long pen;
{
     short i, *v;

     SetAPen (rp,pen);   
     if (!OUTSIDE(centerX - radius, centerY - YS(radius)) &&
         !OUTSIDE(centerX + radius, centerY + YS(radius)))
     {
         AreaEllipse(rp,centerX,centerY,radius,YS(radius));
     }
     else                       /* groesser als der Bildschirm: zuschneiden */
     {
         for (i = 0, v = &grid_v[GRID_EQU]; i < 360; i++, v += 3)
         {
             px[i] = centerX + (((long)v[0] * radius) >> 14);
             py[i] = centerY + YS(((long)v[2] * radius) >> 14);
         }
         pn = 360; pout = 1; flushPolygon(); nbuf = 0;
     }
     AreaEnd(rp);
}

void seaDisc()                          /* Meer als Scheibe (Planes 0-1) */
{
     discPen((long)pens[2]);
}

/* globe75: Stadtlichter aus PROGDIR:Geodata/Lights.geo (mklights.py, NASA Black Marble 2016).
   Kacheln 5x5 Grad mit Mitte/Radius wie die Bloecke, Punkte nach Rang (Raster 48/24/12/6 km).
   Ein Licht ist ein Pixel auf der Nachtseite (Plane 7) mit Stufe 4 (0.76: eine dezente Farbe);
   die alten Stufen (Planes 2-6) werden gemerkt und vor dem naechsten Bild zurueckgeschrieben. */
#define MAXLT 12000
static UBYTE *ltBuf, *ltO;
static short *ltX, *ltY, ltN, ltTried, ltTiles;
static long ltSize;

void freeLights()
{
    if (ltBuf) FreeMem(ltBuf, ltSize), ltBuf = NULL;
    if (ltX) FreeMem(ltX, (long)MAXLT * 5), ltX = NULL;
    ltN = 0;
}

short loadLights()
{
    long fh, Open(), Read(), Seek();

    ltTried = 1;
    if (!(fh = Open("PROGDIR:Geodata/Lights.geo", 1005L))) return 0;
    Seek(fh, 0L, 1L); ltSize = Seek(fh, 0L, -1L);
    if (ltSize > 6 && (ltBuf = (UBYTE *)AllocMem(ltSize, 0L)) && Read(fh, ltBuf, ltSize) == ltSize &&
        ltBuf[0] == 'G' && ltBuf[1] == 'L' && ltBuf[2] == 'L' && ltBuf[3] == '1' &&
        (ltX = (short *)AllocMem((long)MAXLT * 5, 0L)))
    {
        ltY = ltX + MAXLT; ltO = (UBYTE *)(ltY + MAXLT);
        ltTiles = *(UWORD *)(ltBuf + 4);
    }
    else freeLights();
    Close(fh);
    return ltBuf != NULL;
}

void drawLights()
{
    short *h, *v, *e, *pb, i, x, y, rk, lv = 4, o, k, ymax = screenSizeY - safeB - 2, dx, dy;
    long d, ds, off, sx, sy, sz, r2 = (long)(radius - 2) * (radius - 2);
    float decl, lon;
    long days;
    UBYTE bit, *q[8];
    struct BitMap *bm = rp->BitMap;
    struct Layer *ly = rp->Layer;

    ltN = 0;
    if (!dayNight || !shade256 || landOn) return;
    if (!ltTried) loadLights();
    if (!ltBuf) return;
    sunPos(&decl, &lon, &days);         /* Sonne in Erdkoordinaten x 2^14 */
    sx = cos(decl) * sin(lon) * 16384; sy = -sin(decl) * 16384; sz = cos(decl) * cos(lon) * 16384;
    rk = radius < 450 ? 0 : radius < 1000 ? 1 : radius < 2500 ? 2 : 3;
    pb = (short *)(ltBuf + 6 + 24L * ltTiles);    /* erster Punkt */
    if (!isRTG)
    {
        for (k = 0; k < 8; k++) q[k] = bm->Planes[k];
        WaitBlit();
        if (ly) LockLayerRom(ly);
    }
    for (i = 0, h = (short *)(ltBuf + 6); i < ltTiles && ltN < MAXLT; i++, h += 12)
    {
        ds = ((long)h[0] * sx + (long)h[1] * sy + (long)h[2] * sz) >> 14;
        if (ds > h[4]) continue;        /* ganze Kachel auf der Tagseite */
        if (!blkVis(h)) continue;
        off = *(long *)(h + 6);
        for (e = pb + 3 * off, v = e + 3 * (long)h[8 + rk]; e < v && ltN < MAXLT; e += 3)
        {
            d = ((long)m31 * e[0] + (long)m32 * e[1] + (long)m33 * e[2]) >> 14;      /* Tiefe z */
            if (d <= 0) continue;                                    /* Rueckseite */
            if (d * 5 < radius || (d * 5 < radius * 2 && (e[0] & 1))) continue;   /* zum Rand hin ausduennen (0.76) */
            x = centerX + (((long)m11 * e[0] + (long)m12 * e[1] + (long)m13 * e[2]) >> 14);
            y = centerY + YS(((long)m21 * e[0] + (long)m22 * e[1] + (long)m23 * e[2]) >> 14);
            if (x < 0 || y < 0 || x >= screenSizeX || y >= ymax) continue;
            dx = x - centerX; dy = YV(y - centerY);
            if ((long)dx * dx + (long)dy * dy > r2) continue;      /* Kantenglaettung frei (0.76) */
            if (!isRTG)
            {
                off = (long)y * bm->BytesPerRow + (x >> 3); bit = 0x80 >> (x & 7);
                if (!(q[7][off] & bit)) continue;                   /* Tagseite */
                k = ((q[0][off] & bit) ? 1 : 0) | ((q[1][off] & bit) ? 2 : 0);
                if (k == pens[3] || k == pens[0]) continue;          /* Wolke/Linie/Kueste */
                for (o = 0, k = 2; k <= 6; k++) if (q[k][off] & bit) o |= 1 << (k - 2);
                ltX[ltN] = x; ltY[ltN] = y; ltO[ltN++] = o;
                for (k = 2; k <= 6; k++)
                    if (lv >> (k - 2) & 1) q[k][off] |= bit; else q[k][off] &= ~bit;
            }
            else
            {
                d = ReadPixel(rp, (long)x, (long)y);
                if (!(d & 0x80) || (d & 3) == pens[3] || (d & 3) == pens[0]) continue;
                ltX[ltN] = x; ltY[ltN] = y; ltO[ltN++] = (d >> 2) & 31;
                rp->Mask = 0xFF; SetAPen(rp, (d & 0x83) | (lv << 2)); WritePixel(rp, (long)x, (long)y);
            }
        }
    }
    if (!isRTG && ly) UnlockLayerRom(ly);
    if (shade256) rp->Mask = 0x03;
}

void restoreLights()                    /* rueckwaerts: doppelt getroffene Pixel stimmen */
{
    short n, k, x, y;
    long off, d;
    UBYTE bit, *q[7];
    struct BitMap *bm = rp->BitMap;
    struct Layer *ly = rp->Layer;

    if (!ltN) return;
    if (!isRTG)
    {
        for (k = 2; k <= 6; k++) q[k] = bm->Planes[k];
        WaitBlit();
        if (ly) LockLayerRom(ly);
        for (n = ltN - 1; n >= 0; n--)
        {
            off = (long)ltY[n] * bm->BytesPerRow + (ltX[n] >> 3); bit = 0x80 >> (ltX[n] & 7);
            for (k = 2; k <= 6; k++)
                if (ltO[n] >> (k - 2) & 1) q[k][off] |= bit; else q[k][off] &= ~bit;
        }
        if (ly) UnlockLayerRom(ly);
    }
    else
    {
        rp->Mask = 0xFF;
        for (n = ltN - 1; n >= 0; n--)
        {
            x = ltX[n]; y = ltY[n];
            d = ReadPixel(rp, (long)x, (long)y);
            SetAPen(rp, (d & 0x83) | ((long)ltO[n] << 2)); WritePixel(rp, (long)x, (long)y);
        }
        rp->Mask = 0x03;
    }
    ltN = 0;
}

/* globe74: Die weissen Namen setzen auch die Planes 2-6 (Stufe 2). Vor dem naechsten Bild dort
   Bild bzw. Stufe 0 zurueck und die Schattierung neu berechnen (nur wenn sie sonst bleibt). */
extern short lblX0[], lblY0[], lblX1[], lblY1[], lblN;
void restoreRoads();

void restoreLabels()
{
    restoreRoads();                     /* Autobahnen: alte Schattierung zurueck (0.80) */
    short i, x0, y0, x1, y1;

    if (lblN && shade256 && sR == radius && sX == centerX && sY == centerY && sDone && !shForce)
        for (i = 0; i < lblN; i++)
        {
            x0 = lblX0[i] < 0 ? 0 : lblX0[i]; y0 = lblY0[i] < 0 ? 0 : lblY0[i];
            x1 = lblX1[i] > screenSizeX - 1 ? screenSizeX - 1 : lblX1[i];
            y1 = lblY1[i] > screenSizeY - 1 ? screenSizeY - 1 : lblY1[i];
            if (x0 > x1 || y0 > y1) continue;
            if (imgMode && imgReady && !zoomCull)
            {
                rp->Mask = 0xFF;
                BltBitMapRastPort(&imgBM, (long)x0, (long)y0, rp, (long)x0, (long)y0,
                                  (long)(x1 - x0 + 1), (long)(y1 - y0 + 1), 0xC0L);
            }
            else
            {
                UWORD fl = rp->Flags;

                rp->Mask = 0x7C; rp->Flags &= ~AREAOUTLINE;
                SetAPen(rp, 0L);
                RectFill(rp, (long)x0, (long)y0, (long)x1, (long)y1);
                rp->Flags = fl;
            }
            shadeRows(y0, y1, x0, x1);
            aaRing(y0, y1, x0, x1);
        }
    lblN = 0;
    if (shade256 && sR == radius && sX == centerX && sY == centerY && sDone && !shForce) restoreLights();
    ltN = 0;
    rp->Mask = 0x03;
}

void draw_circ()
{
     restoreLabels();
     seaDone = 0;
     if (zoomCull && shade256)           /* Kugel ueber dem ganzen Schirm: gleich Meer (globe74) */
         fillMasked(0x83L, (long)pens[2]), seaDone = 1;
     else clearRast();
     shadeGlobe(1);
     if (!seaDone) seaDisc();
}

void discFill(r, mask)                  /* Kreis um die Kugel in Farbe 0 */
long r, mask;
{
    short i, *v;
    UWORD fl = rp->Flags;

    rp->Mask = mask; rp->Flags &= ~AREAOUTLINE;
    SetAPen(rp, 0L);
    if (!OUTSIDE(centerX - r, centerY - YS(r)) && !OUTSIDE(centerX + r, centerY + YS(r)))
    {
        AreaEllipse(rp, centerX, centerY, r, YS(r));
    }
    else
    {
        for (i = 0, v = &grid_v[GRID_EQU]; i < 360; i++, v += 3)
        {
            px[i] = centerX + (((long)v[0] * r) >> 14);
            py[i] = centerY + YS(((long)v[2] * r) >> 14);
        }
        pn = 360; pout = 1; flushPolygon(); nbuf = 0;
    }
    AreaEnd(rp);
    rp->Flags = fl; rp->Mask = 0x03;
}

void axisRestore();

void discClear()                        /* mit Bild: nur die Kugel loeschen (Karte + Nacht) */
{
    if (axN) axisRestore();
    discFill((long)radius + 1, 0x83L);
}

void drawExit()
{
    SetAPen(rp,pens[3]);
     if (imgMode) rp->Mask = 0xFF;
     Move(rp, safeL, safeT); Draw(rp, safeL+10, safeT); Draw(rp, safeL+10, safeT+10);
     Draw(rp, safeL, safeT+10); Draw(rp, safeL, safeT);

     Move(rp, safeL+4, safeT+3); Draw(rp, safeL+6, safeT+3); Draw(rp, safeL+6, safeT+7);
     Draw(rp, safeL+4, safeT+7); Draw(rp, safeL+4, safeT+3);
     if (imgMode) rp->Mask = 0x03;
     if (landOn) rp->Mask = 0x83;

     Move(rp, centerX-10, centerY); Draw(rp,centerX+10, centerY);
     Move(rp, centerX, centerY-10); Draw(rp,centerX, centerY+10);
     if (landOn) rp->Mask = 0x03;
}


/* Tag/Nacht (nur 256 Farben): Sonnenstand aus Datum und Uhrzeit, die Nachtseite
   wird je Bild als Flaeche in Plane 7 gefuellt (4 Stufen mit Raster = Daemmerung). */
long gmtOff;                            /* Minuten: UTC = Ortszeit + gmtOff */
long sunStamp = -1;                     /* Minute der letzten Berechnung */
#define NS 180                          /* Punkte je Kreis (2 Grad) */
short ax[NS], ay[NS], bx[NS], by[NS];
UBYTE inA[NS], inB[NS];
static UWORD nightPat[3][4] = {          /* je 2 Zeilen gleich: kein Interlace-Flimmern */
    { 0xAAAA, 0xAAAA, 0x0000, 0x0000 },  /* 25 % */
    { 0xAAAA, 0xAAAA, 0x5555, 0x5555 },  /* 50 % */
    { 0xFFFF, 0xFFFF, 0x5555, 0x5555 } };/* 75 % */
static short bandC[4] = { 1475, 492, -492, -1475 };  /* Grenze n.s < c (x 2^14) */

struct Library *LocaleBase;
#pragma amicall(LocaleBase, 0x9c, OpenLocale(a0))
#pragma amicall(LocaleBase, 0x2a, CloseLocale(a0))
UBYTE *OpenLocale();

void initGmt()                          /* Zeitzone aus locale.library (OS 2.1+) */
{
    UBYTE *loc;

    if (LocaleBase = OpenLibrary("locale.library", 38L))
    {
        if (loc = OpenLocale(0L))
        {
            gmtOff = *(long *)(loc + 64);   /* loc_GMTOffset, Minuten */
            CloseLocale(loc);
        }
        CloseLibrary(LocaleBase);
    }
}

void sunPos(dp, lp, dayp)               /* Sonne: Deklination, Laenge (Bogenmass), Tag im Jahr */
float *dp, *lp;
long *dayp;
{
    float ut, eot, b;
    long days, y, n;

    DateStamp(&MagicTime);
    sunStamp = MagicTime.ds_Days * 1440L + MagicTime.ds_Minute;
    days = MagicTime.ds_Days;
    ut = (MagicTime.ds_Minute + gmtOff) / 60.0;
    if (ut < 0) { ut += 24; days--; }
    if (ut >= 24) { ut -= 24; days++; }
    for (y = 1978; days >= (n = (y % 4) ? 365 : 366); y++) days -= n;  /* Tag im Jahr */
    b = 2 * pi * (days - 80) / 364.0;
    eot = 9.87 * sin(2 * b) - 7.53 * cos(b) - 1.5 * sin(b);     /* Zeitgleichung, min */
    *dp = -23.44 * pi / 180 * cos(2 * pi * (days + 10) / 365.0);
    *lp = (-15.0 * (ut - 12.0) - eot / 4.0) * pi / 180;
    *dayp = days;
}

void sunVector(s)                       /* Sonne in Bildkoordinaten x 2^14 */
long s[3];
{
    float decl, lon, v[3];
    long days;

    sunPos(&decl, &lon, &days);
    v[0] = cos(decl) * sin(lon); v[1] = -sin(decl); v[2] = cos(decl) * cos(lon);
    s[0] = (m11 * v[0] + m12 * v[1] + m13 * v[2]) * 16384.0 / radius;
    s[1] = (m21 * v[0] + m22 * v[1] + m23 * v[2]) * 16384.0 / radius;
    s[2] = (m31 * v[0] + m32 * v[1] + m33 * v[2]) * 16384.0 / radius;
}

short runOf(f, len)                     /* Anfang des zusammenhaengenden Laufs */
UBYTE *f;
short *len;
{
    short i, k, n = 0;

    for (i = 0; i < NS; i++) n += f[i];
    *len = n;
    if (n == 0 || n == NS) return 0;
    for (k = 0; k < NS; k++)
        if (f[k] && !f[(k + NS - 1) % NS]) break;
    for (n = 0; n < NS && f[(k + n) % NS]; n++) ;
    *len = n;                           /* nur der erste Lauf */
    return k;
}

void nightPt(x, y)
short x, y;
{
    if (pn >= PMAX) return;
    if (OUTSIDE(x, y)) pout = 1;
    px[pn] = x; py[pn] = y; pn++;
}

void drawNight()
{
    long s[3], u[3], w[3], len, rho, c, r, nx, ny, nz, cw, cu;
    short b, i, k, a0, na, b0, nb, rev;
    UWORD fl = rp->Flags;
    UBYTE dm = rp->DrawMode;

    if (!dayNight || !shade256) return;
    sunVector(s);
    len = isqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    if (len == 0) return;
    for (i = 0; i < 3; i++) s[i] = (s[i] << 14) / len;
    rho = isqrt(s[0] * s[0] + s[1] * s[1]);
    if (rho < 16) { s[0] = 16; rho = 16; }
    u[0] = -(s[1] << 14) / rho; u[1] = (s[0] << 14) / rho; u[2] = 0;  /* u = z x s */
    w[0] = -(s[2] * u[1]) >> 14;                                     /* w = s x u */
    w[1] = (s[2] * u[0]) >> 14;
    w[2] = (s[0] * u[1] - s[1] * u[0]) >> 14;

    rp->Mask = 0x80; rp->Flags &= ~AREAOUTLINE;
    SetDrMd(rp, (long)JAM1); SetAPen(rp, 0x80L);
    for (b = 0; b < 4; b++)
    {
        c = bandC[b]; r = isqrt((1L << 28) - c * c);
        for (i = 0; i < NS; i++)        /* Kreis n.s = c und Rand der Kugel */
        {
            cu = cosT[2 * i]; cw = sinT[2 * i];
            nx = (c * s[0] + r * ((cu * u[0] + cw * w[0]) >> 14)) >> 14;
            ny = (c * s[1] + r * ((cu * u[1] + cw * w[1]) >> 14)) >> 14;
            nz = (c * s[2] + r * ((cu * u[2] + cw * w[2]) >> 14)) >> 14;
            inA[i] = nz >= 0;
            ax[i] = centerX + ((nx * radius) >> 14); ay[i] = centerY + YS((ny * radius) >> 14);
            inB[i] = ((s[0] * cu + s[1] * cw) >> 14) <= c;
            bx[i] = centerX + ((cu * (radius + 1)) >> 14);       /* Randbogen r+1: ganzer Rand (0.76) */
            by[i] = centerY + YS((cw * (radius + 1)) >> 14);
        }
        a0 = runOf(inA, &na); b0 = runOf(inB, &nb);
        pn = 0; pout = 0;
        if (na == NS && nb == NS)     /* Ring: Kugel ohne Tageskappe (XOR-Fuellung) */
        {
            for (i = 0; i < NS; i++) nightPt(bx[i], by[i]);
            flushPolygon();
            for (i = 0; i < NS; i++) nightPt(ax[i], ay[i]);
        }
        else if (nb == NS) for (i = 0; i < NS; i++) nightPt(bx[i], by[i]);
        else if (na == NS) for (i = 0; i < NS; i++) nightPt(ax[i], ay[i]);
        else if (na > 0)
        {
            for (i = 0; i < na; i++) { k = (a0 + i) % NS; nightPt(ax[k], ay[k]); }
            if (nb > 0)                 /* Randbogen in passender Richtung anhaengen */
            {
                k = (a0 + na - 1) % NS;
                rev = (long)(ax[k] - bx[b0]) * (ax[k] - bx[b0]) + (long)(ay[k] - by[b0]) * (ay[k] - by[b0]) >
                      (long)(ax[k] - bx[(b0 + nb - 1) % NS]) * (ax[k] - bx[(b0 + nb - 1) % NS]) +
                      (long)(ay[k] - by[(b0 + nb - 1) % NS]) * (ay[k] - by[(b0 + nb - 1) % NS]);
                for (i = 0; i < nb; i++)
                {
                    k = (b0 + (rev ? nb - 1 - i : i)) % NS;
                    nightPt(bx[k], by[k]);
                }
            }
        }
        if (pn > 2)
        {
            if (b < 3) { rp->AreaPtrn = nightPat[b]; rp->AreaPtSz = 2; }
            flushPolygon(); AreaEnd(rp);
            rp->AreaPtrn = NULL; rp->AreaPtSz = 0;
        }
        pn = 0; nbuf = 0; degN = 0;
    }
    rp->Flags = fl; SetDrMd(rp, (long)dm); rp->Mask = 0x03;
}


/* Grid: weisser Punkt an jedem Schnittpunkt von 10-Grad-Laengen und -Breiten
   (ohne Pole), nur auf dem Meer: nach der Meeresflaeche, vor den Laendern. */
short gridV[612][3];                    /* 36 x 17 Einheitsvektoren x 2^14 */

void initGrid()
{
    short i, j, k = 0;
    double lo, la;

    for (j = -8; j <= 8; j++)
        for (i = 0; i < 36; i++, k++)
        {
            la = j * 10 * pi / 180; lo = (i * 10 - 180) * pi / 180;
            gridV[k][0] = cos(la) * sin(lo) * 16384;
            gridV[k][1] = -sin(la) * 16384;
            gridV[k][2] = cos(la) * cos(lo) * 16384;
        }
}

void drawGrid()
{
    short k, x, y, *v;

    SetAPen(rp, (long)pens[3]);
    for (k = 0, v = gridV[0]; k < 612; k++, v += 3)
    {
        if ((long)m31 * v[0] + (long)m32 * v[1] + (long)m33 * v[2] <= 0) continue;   /* Rueckseite */
        x = centerX + (((long)m11 * v[0] + (long)m12 * v[1] + (long)m13 * v[2]) >> 14);
        y = centerY + YS(((long)m21 * v[0] + (long)m22 * v[1] + (long)m23 * v[2]) >> 14);
        if (x < 0 || y < 0 || x >= screenSizeX || y >= screenSizeY) continue;
        WritePixel(rp, (long)x, (long)y);
    }
}

/* Erdachse: vom Nord- und Suedpol je eine punktierte Linie nach aussen, Laenge
   2/9 des Durchmessers; hinter der Kugel verdeckt. Ueber dem Hintergrundbild werden die
   Punkte gemerkt und beim naechsten Bild aus der Bild-Bitmap wiederhergestellt. */
short axX[800], axY[800];

void axisRestore()
{
    short i;

    rp->Mask = 0xFF;
    for (i = 0; i < axN; i++)
    {
        SetAPen(rp, (long)ReadPixel(&imgRP, (long)axX[i], (long)axY[i]));
        WritePixel(rp, (long)axX[i], (long)axY[i]);
    }
    rp->Mask = 0x03;
    axN = 0;
}

void axisPlot(x, y, in)
short x, y, in;
{
    if (x < 0 || y < 0 || x >= screenSizeX || y >= screenSizeY) return;
    if (shade256) rp->Mask = in ? 0x83 : imgMode ? 0xFF : 0x03;   /* in der Kugel: Nacht aus */
    if (imgMode && !in)
    {
        if (axN >= 800) return;
        axX[axN] = x; axY[axN] = y; axN++;
    }
    WritePixel(rp, (long)x, (long)y);
}

void drawAxis()
{
    long px, py, pz, dx, dy, r2 = (long)(radius + 1) * (radius + 1);
    short p, i, n, x, y, x0, y0, x1, y1, in;

    SetAPen(rp, (long)pens[3]);
    for (p = 0; p < 2; p++)
    {
        px = p ? m12 : -m12; py = p ? m22 : -m22; pz = p ? m32 : -m32;   /* Pol (0, -/+1, 0) */
        x0 = centerX + px; y0 = centerY + YS(py);
        x1 = centerX + px * 13 / 9; y1 = centerY + YS(py * 13 / 9);
        n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
        for (i = 0; i <= n && n > 0; i++)
        {
            x = x0 + (long)(x1 - x0) * i / n; y = y0 + (long)(y1 - y0) * i / n;
            dx = x - centerX; dy = YV(y - centerY);
            in = dx * dx + dy * dy <= r2;
            if (in && pz < 0 || (i & 2)) continue;   /* hinter der Kugel / Luecke */
            axisPlot(x, y, in);
        }
    }
    if (shade256) rp->Mask = 0x03;
}

/* Wolkendecke (globe60, ab 0.76 drehend, 0.78 doppelte Aufloesung): PROGDIR:Backgrounds/Clouds.glcm
   (mkclouds78.py, NASA) "GLC2", Breite, Hoehe, Zeilentabelle 2049 x UWORD (sin Breite -> Zeile),
   atan-Tabelle 1025 x UWORD (4096stel des Vollkreises), dann 4 Bit je Texel (Deckkraft 0..15,
   15 = voll), rektangular, Nord oben, Laenge -180..180. Je 2x2-Zelle der Kugel (innerhalb r-2)
   Bildpunkt -> Erdpunkt (transponierte Drehung), Breite/Laenge per Tabelle, Deckkraft -> 4x4-Bayer
   (1 Plane, cldBM). Wolkenpixel bekommen den Linienstift in den Planes 0-1; Verlauf, Glanz und
   Nacht wirken weiter ueber die Planes 2-7. */
short cldW, cldH, cldCs, cldRs, cldR = -1, cldX, cldY, cldZR = -1, cldSh;
float cldLa, cldLo, cldIn;
UBYTE *cldBuf, *cldMap, cldP2[16][4][2];
UWORD *cldRow, *cldAt, cldZ[2049];
long cldSize;
struct BitMap cldBM;                    /* 1 Plane: Wolkenraster */
static char cldFile[] = "PROGDIR:Backgrounds/Clouds.glcm";
#define CLDHDR (8 + 4098 + 2050)        /* Kopf + Tabellen */

void freeClouds()
{
    if (cldBuf) FreeMem(cldBuf, cldSize), cldBuf = NULL;
    if (cldBM.Planes[0])
        FreeRaster(cldBM.Planes[0], (long)screenSizeX, (long)screenSizeY), cldBM.Planes[0] = 0;
    cldR = -1;
}

short loadClouds()
{
    static UBYTE bay[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };
    long fh, Open(), Read(), Seek();
    short ok = 0, v, y, x;

    if (cldBuf) return 1;
    InitBitMap(&cldBM, 1L, (long)screenSizeX, (long)screenSizeY);
    if (!(cldBM.Planes[0] = (PLANEPTR)AllocRaster((long)screenSizeX, (long)screenSizeY))) return 0;
    if (!(fh = Open(cldFile, 1005L))) { freeClouds(); return 0; }
    busy(1);
    Seek(fh, 0L, 1L); cldSize = Seek(fh, 0L, -1L);
    if (cldSize > CLDHDR && (cldBuf = (UBYTE *)AllocMem(cldSize, 0L)) && Read(fh, cldBuf, cldSize) == cldSize &&
        cldBuf[0] == 'G' && cldBuf[1] == 'L' && cldBuf[2] == 'C' && cldBuf[3] == '2')
    {
        cldW = *(UWORD *)(cldBuf + 4); cldH = *(UWORD *)(cldBuf + 6);
        for (cldCs = 0; cldCs < 8 && (4096 >> cldCs) != cldW; cldCs++) ;   /* Spalte = Winkel >> cldCs */
        for (cldRs = 0; cldRs < 12 && (1 << cldRs) != cldW / 2; cldRs++) ;  /* Zeile = W/2 Bytes */
        cldRow = (UWORD *)(cldBuf + 8); cldAt = (UWORD *)(cldBuf + 8 + 4098); cldMap = cldBuf + CLDHDR;
        ok = cldCs < 8 && cldRs < 12 && cldH > 0 && cldSize >= CLDHDR + (long)cldW * cldH / 2;
    }
    Close(fh);
    busy(0);
    if (!ok) { freeClouds(); return 0; }
    for (v = 0; v < 16; v++)            /* Bayer je Deckkraft, Zeile y&3, Spaltenpaar: 2 Bits (Bit 1 = links) */
        for (y = 0; y < 4; y++)
            for (x = 0; x < 4; x++)
            {
                if (!(x & 1)) cldP2[v][y][x >> 1] = 0;
                if ((v == 15 ? 16 : v) > bay[y][x]) cldP2[v][y][x >> 1] |= 2 >> (x & 1);
            }
    return 1;
}

void setClouds(on)                      /* schalten + Haekchen; ohne Datei aus */
short on;
{
    if (on && !loadClouds()) on = 0;
    showClouds = on;
    if (!menuOn) return;
    ClearMenuStrip(Fenster);
    mItem[I_CLOUDS].Flags = (mItem[I_CLOUDS].Flags & ~CHECKED) | (on ? CHECKED : 0);
    SetMenuStrip(Fenster, &mMenu[0]);
}

static UWORD divuw(n, d)                /* 32/16-Division per DIVU.W (Quotient < 65536) */
ULONG n;
UWORD d;
{
    __asm__("divu.w %2,%0" : "=d" (n) : "0" (n), "dm" (d));
    return (UWORD)n;
}

void makeClouds()                       /* Textur -> Raster (2x2-Zellen, 4x4-Bayer) fuer Lage und Groesse */
{
    long R = radius, RR = R * R, r2 = (R - 2) * (R - 2), s2, q, X0, X1, X2, Y0, Y1, Y2, k0, k1, k2;
    long kX[3], kY[3];
    short z0, z1, z2, i, j, y, ys, x, bx, x0, x1, xa[2], xb[2], dx, dy, pz, ax, az, ang, v[8], sh, cs, rs, h, c;
    short pc, pw, dc, bpr = cldBM.BytesPerRow, H1 = cldH - 1;
    UBYTE *pl = cldBM.Planes[0], *tx, *map = cldMap, b, *pr[2], *p0, *p1;
    UWORD *rowT = cldRow, *at = cldAt, *zT = cldZ;
    float cX[3], cY[3], cZ[3];

    BltClear(cldBM.Planes[0], (long)bpr * cldBM.Rows, 1L);
    cldR = radius; cldX = centerX; cldY = centerY; cldLa = latitude; cldLo = longitude; cldIn = inclination;
    if (R < 6) return;
    if (cldZR != radius)                /* Hoehe pz (x 2^14) ueber s2 = R^2 - dx^2 - dy^2 */
    {
        for (cldSh = 0; (RR >> cldSh) >= 2048; cldSh++) ;
        for (i = 0; i <= 2048; i++)
        {
            q = (long)i << cldSh;
            cldZ[i] = q >= RR ? 16384 : (UWORD)(isqrt(q) * 16384L / R);
        }
        cldZR = radius;
    }
    sh = cldSh; cs = cldCs; rs = cldRs;
    cX[0] = A; cY[0] = D; cZ[0] = G;    /* Bildpunkt -> Kugel: transponierte Drehung (wie clickCenter) */
    cX[1] = B; cY[1] = J; cZ[1] = H;
    cX[2] = C; cY[2] = F; cZ[2] = I;
    for (i = 0; i < 3; i++) { kX[i] = (long)(cX[i] * 268435456.0 / R); kY[i] = (long)(cY[i] * 268435456.0 / R); }
    z0 = (short)(cZ[0] * 16384.0); z1 = (short)(cZ[1] * 16384.0); z2 = (short)(cZ[2] * 16384.0);
    k0 = 16 * kX[0]; k1 = 16 * kX[1]; k2 = 16 * kX[2];
    WaitBlit();
    for (ys = (centerY - YS(R - 2)) & ~1; ys <= centerY + YS(R - 2); ys += 2)
    {
        if (ys + 1 < 0 || ys >= screenSizeY) continue;
        x0 = 32767; x1 = -1;
        for (i = 0; i < 2; i++)         /* 2 Zeilen: Bereich innerhalb r-2 */
        {
            y = ys + i; xa[i] = 1; xb[i] = 0;
            if (y < 0 || y >= screenSizeY) continue;
            dy = YV(y - centerY);
            if ((long)dy * dy > r2) continue;
            q = isqrt(r2 - (long)dy * dy);
            xa[i] = centerX - q < 0 ? 0 : centerX - q;
            xb[i] = centerX + q > screenSizeX - 1 ? screenSizeX - 1 : centerX + q;
            if (xa[i] < x0) x0 = xa[i];
            if (xb[i] > x1) x1 = xb[i];
            pr[i] = pl + (long)y * bpr;
        }
        if (x0 > x1) continue;
        p0 = cldP2[0][ys & 3]; p1 = cldP2[0][(ys + 1) & 3];
        dy = YV(ys - centerY);
        Y0 = dy * kY[0]; Y1 = dy * kY[1]; Y2 = dy * kY[2];
        x0 &= ~15;
        dx = x0 + 1 - centerX;          /* erster Punkt: Mitte der ersten Zelle bei x0 */
        s2 = RR - (long)dx * dx - (long)dy * dy;
        X0 = dx * kX[0] + Y0; X1 = dx * kX[1] + Y1; X2 = dx * kX[2] + Y2;
        for (bx = x0 - 16; bx <= x1; bx += 16)  /* zwei Bytes = acht Zellen: erste genau, sieben dazwischen */
        {
            long e0, e1, e2;

            pz = s2 > 0 ? zT[s2 >> sh] : 0;     /* Punkt bei bx + 16 + 1 (naechstes Bytepaar) */
            e0 = (X0 + (long)z0 * pz) >> 14;    /* cos(Breite) sin(Laenge) x 2^14 */
            e1 = (X1 + (long)z1 * pz) >> 14;    /* -sin(Breite) */
            e2 = (X2 + (long)z2 * pz) >> 14;    /* cos(Breite) cos(Laenge) */
            s2 -= 32L * dx + 256; dx += 16;
            X0 += k0; X1 += k1; X2 += k2;
            q = (16384 - e1) >> 4;
            y = rowT[q < 0 ? 0 : q > 2048 ? 2048 : q];
            ax = e0 < 0 ? -e0 : e0; az = e2 < 0 ? -e2 : e2;
            if (ax <= az) ang = az ? at[divuw((ULONG)ax << 10, az)] : 0;
            else ang = 1024 - at[divuw((ULONG)az << 10, ax)];
            if (e2 < 0) ang = 2048 - ang;
            if (e0 < 0) ang = -ang;
            x = (ang + 2048) & 4095;
            if (bx < x0) { pc = x; pw = y; continue; }      /* erster Punkt */
            dc = ((x - pc + 2048) & 4095) - 2048;            /* Laenge ueber 180 Grad */
            {   short ac = pc << 3, ar = pw << 3, dr = y - pw, cm = cldW - 1, s3 = cs + 3;   /* 1/8-Schritte */
                for (j = 0; j < 8; j++, ac += dc, ar += dr)
                {
                    i = ((UWORD)ac >> s3) & cm;
                    ang = ar >> 3;
                    tx = map + ((long)(ang > H1 ? H1 : ang) << rs) + (i >> 1);
                    v[j] = i & 1 ? *tx & 15 : *tx >> 4;
                }
            }
            pc = x; pw = y;
            for (h = 0; h < 2; h++)     /* zwei Bytes */
            {
                c = bx + 8 * h;
                if (!(v[4*h] | v[4*h+1] | v[4*h+2] | v[4*h+3])) continue;
                for (i = 0; i < 2; i++) /* 2 Zeilen, am Rand beschnitten */
                {
                    if (xa[i] > xb[i] || c + 7 < xa[i] || c > xb[i]) continue;
                    tx = i ? p1 : p0;   /* cldP2[v][Zeile][Paar] = tx[v * 8 + Paar] */
                    b = tx[v[4*h] << 3] << 6 | tx[(v[4*h+1] << 3) + 1] << 4 | tx[v[4*h+2] << 3] << 2 | tx[(v[4*h+3] << 3) + 1];
                    if (c < xa[i]) b &= 0xFF >> (xa[i] - c);
                    if (c + 7 > xb[i]) b &= 0xFF << (c + 7 - xb[i]);
                    pr[i][c >> 3] = b;
                }
            }
        }
    }
}

void drawClouds()                       /* Raster per Blitter in Planes 0-1: Linienstift */
{
    struct BitMap one;
    short i, x0, y0, x1, y1;

    if (!cldBuf || radius < 6) return;
#ifdef CLDBENCH
    {   struct DateStamp d0, d1; short k;   /* Messung: 5x rechnen */
        DateStamp(&d0); for (k = 0; k < 5; k++) makeClouds(); DateStamp(&d1);
        sprintf(msgText, "Clouds %ld ms", ((d1.ds_Minute - d0.ds_Minute) * 3000L + d1.ds_Tick - d0.ds_Tick) * 4);
        msgOn = 1; nameDirty = 1; }
#endif
    if (cldR != radius || cldX != centerX || cldY != centerY || cldLa != latitude || cldLo != longitude ||
        cldIn != inclination) makeClouds();   /* drehen mit der Erde (0.76) */
    x0 = centerX - radius; if (x0 < 0) x0 = 0;
    y0 = centerY - YS(radius); if (y0 < 0) y0 = 0;
    x1 = centerX + radius; if (x1 > screenSizeX - 1) x1 = screenSizeX - 1;
    y1 = centerY + YS(radius); if (y1 > screenSizeY - 1) y1 = screenSizeY - 1;
    if (x0 > x1 || y0 > y1) return;
    if (isRTG)                          /* RTG (globe71): Zeilen chunky lesen und setzen */
    {
        short x, y, bpr = cldBM.BytesPerRow, msk = landOn ? 0x83 : 0x03;
        UBYTE *c, *s, mk = rp->Mask;

        rp->Mask = msk;
        for (y = y0; y <= y1; y++)
        {
            ReadPixelLine8(rp, (long)x0, (long)y, (long)(x1 - x0 + 1), shLine, &shRP);
            c = cldBM.Planes[0] + (long)y * bpr;
            for (x = x0, s = shLine; x <= x1; x++, s++)
                if (c[x >> 3] & (0x80 >> (x & 7))) *s = (*s & ~msk) | pens[3];
            writeLine(x0, y, x1 - x0 + 1, shLine);
        }
        rp->Mask = mk;
        return;
    }
    one = *rp->BitMap; one.Depth = 1;
    if (landOn)                         /* Landfarben: Plane 7 unter den Wolken loeschen */
    {
        one.Planes[0] = rp->BitMap->Planes[7];
        BltBitMap(&cldBM, (long)x0, (long)y0, &one, (long)x0, (long)y0,
                  (long)(x1 - x0 + 1), (long)(y1 - y0 + 1), 0x20L, 1L, 0L);
    }
    for (i = 0; i < 2; i++)             /* Bit gesetzt: ODER (0xE0), sonst loeschen (0x20) */
    {
        one.Planes[0] = rp->BitMap->Planes[i];
        BltBitMap(&cldBM, (long)x0, (long)y0, &one, (long)x0, (long)y0,
                  (long)(x1 - x0 + 1), (long)(y1 - y0 + 1), (pens[3] >> i) & 1 ? 0xE0L : 0x20L, 1L, 0L);
    }
}

/* Landfarben (globe71): Satz T (Schnee + Wueste) in eine Hilfsplane, Satz P (Steppe +
   Wueste) in Plane 7; beide per Blitter auf Landpixel (pens[1]) beschraenkt, T schaltet
   Land auf Eisfarbe (pens[3]) um. Grenzen, Eis, Seen, Fluesse und Kuesten bleiben.
   Die Flaechen ragen ins Meer, die Kueste kommt aus der Karte der jeweiligen Stufe.
   RTG: beide Saetze in Hilfsplanes, dann zeilenweise chunky verrechnen. */
struct BitMap lndBM, lndBM2;
struct RastPort lndRP;
static UBYTE *lblBuf;                   /* Vorlage fuer Staedtenamen (globe72) */
#define LBLBPR 64

void freeLand()
{
    if (lblBuf) WaitBlit(), FreeMem(lblBuf, (long)LBLBPR * 7), lblBuf = NULL;
    if (lndBM.Planes[0])
        FreeRaster(lndBM.Planes[0], (long)screenSizeX + 2, (long)screenSizeY + 2), lndBM.Planes[0] = 0;
    if (lndBM2.Planes[0])
        FreeRaster(lndBM2.Planes[0], (long)screenSizeX + 2, (long)screenSizeY + 2), lndBM2.Planes[0] = 0;
}

short allocLand()                       /* Hilfsplanes in Bildgroesse + 1 Pixel Rand */
{
    struct BitMap *b;
    short i;

    for (i = 0; i < 2; i++)
    {
        b = i ? &lndBM2 : &lndBM;
        if (b->Planes[0]) continue;
        InitBitMap(b, 1L, (long)screenSizeX + 2, (long)screenSizeY + 2);
        if (!(b->Planes[0] = (PLANEPTR)AllocRaster((long)screenSizeX + 2, (long)screenSizeY + 2)))
            return 0;
    }
    return 1;
}

void landMask(b, v)                     /* Flaechen v in die Hilfsplane b (um 1 verschoben) */
struct BitMap *b;
short *v;
{
    struct RastPort *r0 = rp;

    InitRastPort(&lndRP); lndRP.BitMap = b;
    lndRP.AreaInfo = r0->AreaInfo; lndRP.TmpRas = r0->TmpRas;
    BltClear(b->Planes[0], (long)b->BytesPerRow * b->Rows, 1L);
    rp = &lndRP; SetAPen(rp, 1L);
    vOfs = 1;
    draw_globe(v, NULL);
    vOfs = 0; rp = r0;
}

void landChunky(x0, y0, w, h)           /* RTG: Zeile lesen, Klassen setzen, schreiben */
short x0, y0, w, h;
{
    short x, y, b, land = pens[1], d = pens[1] ^ pens[3], bpr = lndBM.BytesPerRow;
    UBYTE *T, *P, *s, m, mk = rp->Mask;

    WaitBlit();                         /* Flaechen in den Hilfsplanes fertig */
    rp->Mask = 0x83;                    /* Plane 7 mitschreiben */
    for (y = y0; y < y0 + h; y++)
    {
        ReadPixelLine8(rp, (long)x0, (long)y, (long)w, shLine, &shRP);
        T = lndBM.Planes[0] + (long)(y + 1) * bpr; P = lndBM2.Planes[0] + (long)(y + 1) * bpr;
        for (x = 0, s = shLine; x < w; x++, s++)
        {
            if ((*s & 0x83) != land) continue;
            b = x0 + x + 1; m = 0x80 >> (b & 7);
            if (P[b >> 3] & m) *s |= 0x80;
            if (T[b >> 3] & m) *s ^= d;
        }
        writeLine(x0, y, w, shLine);
    }
    rp->Mask = mk;
}

void drawLand()
{
    struct BitMap one, p7, *bm = rp->BitMap;
    short i, x0, y0, x1, y1, w, h, land = pens[1], d = pens[1] ^ pens[3];
    UWORD fl = rp->Flags;

    if (!landOn || radius < 6 || !allocLand()) return;
    x0 = centerX - radius; if (x0 < 0) x0 = 0;
    y0 = centerY - YS(radius); if (y0 < 0) y0 = 0;
    x1 = centerX + radius; if (x1 > screenSizeX - 1) x1 = screenSizeX - 1;
    y1 = centerY + YS(radius); if (y1 > screenSizeY - 1) y1 = screenSizeY - 1;
    if (x0 > x1 || y0 > y1) return;
    w = x1 - x0 + 1; h = y1 - y0 + 1;
    landMask(&lndBM, wbLandT_v);
    landMask(&lndBM2, wbLandP_v);
    if (isRTG) { landChunky(x0, y0, w, h); return; }
    one = *bm; one.Depth = 1; p7 = one; p7.Planes[0] = bm->Planes[7];
    for (i = 0; i < 2; i++)             /* T und P nur auf Landpixeln */
    {
        one.Planes[0] = bm->Planes[i];
        BltBitMap(&one, (long)x0, (long)y0, &lndBM, (long)x0 + 1, (long)y0 + 1, (long)w, (long)h,
                  (land >> i) & 1 ? 0x80L : 0x20L, 1L, 0L);
        BltBitMap(&one, (long)x0, (long)y0, &lndBM2, (long)x0 + 1, (long)y0 + 1, (long)w, (long)h,
                  (land >> i) & 1 ? 0x80L : 0x20L, 1L, 0L);
    }
    /* P in Plane 7 nur dazu-odern: Bildpunkte ausserhalb der Kugel (Milchstrasse) bleiben (globe72) */
    BltBitMap(&lndBM2, (long)x0 + 1, (long)y0 + 1, &p7, (long)x0, (long)y0, (long)w, (long)h, 0xE0L, 1L, 0L);
    for (i = 0; i < 2; i++)             /* T: Land -> Eisfarbe */
        if ((d >> i) & 1)
        {
            one.Planes[0] = bm->Planes[i];
            BltBitMap(&lndBM, (long)x0 + 1, (long)y0 + 1, &one, (long)x0, (long)y0, (long)w, (long)h,
                      0x60L, 1L, 0L);
        }
}

/* Staedte (globe71): Hauptstaedte immer, ab F4 Staedte ab 1 Mio. Einwohner, ab F6 ab 300.000.
   Punkt mit Schatten, Name weiss ohne Schatten (globe73); Namen, die sich ueberdecken wuerden, entfallen (Vorrang =
   Reihenfolge der Tabelle). Stadt nahe dem Fadenkreuz -> Namensleiste "Stadt/Land". */
#define MAXLBL 400
short lblX0[MAXLBL], lblY0[MAXLBL], lblX1[MAXLBL], lblY1[MAXLBL], lblN, hitCity;
/* Vorlage fuer die Namen: 512 Pixel breit, 7 Zeilen, Chip-RAM (BltTemplate) */

short lblChar(c, x)                     /* ein Zeichen ab Pixel x in die Vorlage, Breite */
UBYTE c;
short x;
{
    short w = lblW[c], r, o;
    UWORD v;

    if (!w) w = lblW[c = ' '];
    if (x + w > LBLBPR * 8) return -1;
    for (r = 0; r < 7; r++)
        if (lblG[c][r])
        {
            v = (UWORD)lblG[c][r] << 8 >> (x & 7); o = r * LBLBPR + (x >> 3);
            lblBuf[o] |= v >> 8;
            if (v & 0xFF) lblBuf[o + 1] |= v & 0xFF;
        }
    return w;
}

short lblText(s)                        /* Name in Grossbuchstaben in die Vorlage, Breite */
UBYTE *s;
{
    short x = 0, w;
    UBYTE c;

    WaitBlit();                         /* vorige Vorlage vom Blitter gelesen */
    memset(lblBuf, 0, LBLBPR * 7);
    for (; *s; s++)
    {
        c = *s;
        if (lang == LANG_PL && c >= 0xA1 && c <= 0xD1)   /* Latin-2 -> Plaetze 0x80-0x87 (globe76) */
        {
            static UBYTE pl[] = { 0xA1, 0xB1, 0x80, 0xC6, 0xC6, 0x81, 0xCA, 0xCA, 0x82, 0xA3, 0xB3, 0x83,
                                  0xD1, 0xD1, 0x84, 0xA6, 0xB6, 0x85, 0xAC, 0xBC, 0x86, 0xAF, 0xBF, 0x87 };
            short q;
            for (q = 0; q < 24; q += 3) if (c == pl[q] || c == pl[q+1]) { c = pl[q+2]; break; }
        }
        else if (lang == LANG_PL && (c == 0xE6 || c == 0xEA || c == 0xF1))
            c = c == 0xE6 ? 0x81 : c == 0xEA ? 0x82 : 0x84;
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (c >= 0xE0 && c <= 0xFE && c != 0xF7) c -= 32;
        else if (c == 0xFF) c = 'Y';
        if (c == 0xDF)                  /* sz -> SS */
        {
            if ((w = lblChar('S', x)) < 0) break;
            x += w + 1; c = 'S';
        }
        if ((w = lblChar(c, x)) < 0) break;
        x += w + 1;
    }
    return x > 0 ? x - 1 : 0;
}

double zoomQ()                          /* Faktor je F-Taste: 9. Wurzel aus F10-Radius/startR */
{
    double a = (double)(maxRadius < 16000 ? maxRadius : 16000) / startR, q = 2, p;   /* F10 = 16000 (0.80) */
    short k;

    if (a <= 1) return 1;
    for (k = 0; k < 40; k++)
    {
        p = q*q*q; p = p*p*p;
        q -= (p - a) / (9 * p / q);
    }
    return q;
}

#define MAXCV 1600
short cvX[MAXCV], cvY[MAXCV], *cvP[MAXCV];

/* Orte (0.77): PROGDIR:Geodata/Places.geo (mkplaces77.py), GeoNames cities5000 (CC BY 4.0): rund
   62.000 Orte ab 5.000 Einwohnern, die World0 nicht hat, in Kacheln 5 x 5 Grad, je Kachel nach
   Einwohnern. Klasse 0 ab 100.000 (ab F7), 1 ab 30.000 (F8), 2 ab 10.000 (F9), 3 ab 5.000 (F10).
   Je Ort 8 Bytes: x, y, z (wie die Staedte), Klasse (Bit 7: Name auch in Latin-2), Laenge des Namens.
   Geladen beim ersten Bedarf; ohne Datei oder Speicher gibt es keine Orte. */
/* 0.81: kachelweise. Im Speicher bleiben nur Kopf, Kachelindex und Kachelmitten (rund 36 KB); Orte
   und Namen einer Kachel werden geladen, wenn die Kachel ins Bild kommt (ein Block: Orte, dann Namen).
   Mehr als PLCMAX Bytes: Kacheln, die das aktuelle Bild nicht braucht, wieder frei. */
#define PLCMAX 262144L
#define PLCBUF 16384L
static char plcFile[] = "PROGDIR:Geodata/Places.geo";
UBYTE *plcHdr, **plcT;
ULONG *plcIdx;                          /* je Kachel + 1: erster Ort, erstes Namenbyte */
UWORD *plcStp, plcFrm;                  /* zuletzt gebraucht in Bild Nr. */
short *plcCen, plcNX, plcNY, plcFail;
long plcHdrSize, plcCnt, plcRecOff, plcNamOff, plcTot, plcFh;
char *hitPlc;
#define MAXPV 2500
short pvX[MAXPV], pvY[MAXPV];
UBYTE pvC[MAXPV];
char *pvN[MAXPV];

long plcTSize(t)                        /* Bytes der Kachel t */
long t;
{
    return (long)(plcIdx[2 * t + 2] - plcIdx[2 * t]) * 8 + plcIdx[2 * t + 3] - plcIdx[2 * t + 1];
}

void plcDrop(keep)                      /* Kacheln frei; keep: die des aktuellen Bildes bleiben */
short keep;
{
    long k, nt = (long)plcNX * plcNY;

    if (!plcT) return;
    for (k = 0; k < nt; k++)
        if (plcT[k] && !(keep && plcStp[k] == plcFrm))
            FreeMem(plcT[k], plcTSize(k)), plcTot -= plcTSize(k), plcT[k] = NULL;
}

void freePlaces()
{
    plcDrop(0);
    if (plcT) FreeMem(plcT, (long)plcNX * plcNY * 6), plcT = NULL;
    if (plcHdr) FreeMem(plcHdr, plcHdrSize), plcHdr = NULL;
    plcTot = 0;
}

short loadPlaces()                      /* nur Kopf, Index und Kachelmitten */
{
    long fh, Open(), Read(), Seek(), nt, size, h[4];
    UBYTE *b = (UBYTE *)h;

    if (plcHdr) return 1;
    if (plcFail) return 0;
    plcFail = 1;                        /* nur einmal versuchen */
    if (!(fh = Open(plcFile, 1005L))) return 0;
    Seek(fh, 0L, 1L); size = Seek(fh, 0L, -1L);
    if (Read(fh, b, 16L) == 16 && b[0] == 'G' && b[1] == 'L' && b[2] == 'P' && b[3] == '1')
    {
        plcNX = *(UWORD *)(b + 4); plcNY = *(UWORD *)(b + 6); plcCnt = h[2];
        nt = (long)plcNX * plcNY;
        plcHdrSize = 16 + (nt + 1) * 8 + nt * 6;
        plcRecOff = plcHdrSize; plcNamOff = plcRecOff + plcCnt * 8;
        if (nt > 0 && plcNamOff + h[3] <= size &&
            (plcHdr = (UBYTE *)AllocMem(plcHdrSize, 0L)) &&
            (plcT = (UBYTE **)AllocMem(nt * 6, MEMF_CLEAR)) &&
            Seek(fh, 0L, -1L) >= 0 && Read(fh, plcHdr, plcHdrSize) == plcHdrSize)
        {
            plcIdx = (ULONG *)(plcHdr + 16); plcCen = (short *)(plcHdr + 16 + (nt + 1) * 8);
            plcStp = (UWORD *)(plcT + nt);
            plcFail = 0;
        }
        if (plcFail) freePlaces();
    }
    Close(fh);
    return plcHdr != NULL;
}

UBYTE *plcTile(t)                       /* Orte + Namen der Kachel t, bei Bedarf laden */
long t;
{
    long Open(), Read(), Seek(), n = plcIdx[2 * t + 2] - plcIdx[2 * t], s = plcTSize(t);
    UBYTE *b;

    if (plcT[t] || s <= 0) return plcT[t];
    if (plcTot + s > PLCMAX) plcDrop(1);
    if (!plcFh)
    {
        if (!(plcFh = Open(plcFile, 1005L))) return NULL;
        busy(1);
    }
    if (!(b = (UBYTE *)AllocMem(s, 0L)))
    {
        plcDrop(1);
        if (!(b = (UBYTE *)AllocMem(s, 0L))) return NULL;
    }
    if (Seek(plcFh, plcRecOff + (long)plcIdx[2 * t] * 8, -1L) < 0 || Read(plcFh, b, n * 8) != n * 8 ||
        Seek(plcFh, plcNamOff + (long)plcIdx[2 * t + 1], -1L) < 0 || Read(plcFh, b + n * 8, s - n * 8) != s - n * 8)
    {
        FreeMem(b, s);
        return NULL;
    }
    plcTot += s;
    return plcT[t] = b;
}

short pickPlaces(pc, ymax)              /* sichtbare Orte bis Klasse pc -> pvX/pvY/pvC/pvN */
short pc, ymax;
{
    long nt = (long)plcNX * plcNY, t, k, k1, tr = radius / 16 + 2;   /* halbe Kacheldiagonale ~ r/16 */
    short *c, *v, x, y, np = 0, d, best = 7;
    UBYTE *r, *nm, *b;

    plcFrm++; plcFh = 0;
    for (t = 0; t < nt && np < MAXPV; t++)
    {
        c = plcCen + 3 * t;
        if ((((long)m31 * c[0] + (long)m32 * c[1] + (long)m33 * c[2]) >> 14) < -tr) continue;   /* Rueckseite */
        x = centerX + (((long)m11 * c[0] + (long)m12 * c[1] + (long)m13 * c[2]) >> 14);
        y = centerY + YS(((long)m21 * c[0] + (long)m22 * c[1] + (long)m23 * c[2]) >> 14);
        if (x < -tr || x > screenSizeX + tr || y < -tr * 2 || y > screenSizeY + tr * 2) continue;
        plcStp[t] = plcFrm;
        if (!(b = plcTile(t))) continue;
        r = b; k1 = plcIdx[2 * t + 2] - plcIdx[2 * t];
        nm = b + k1 * 8;
        for (k = 0; k < k1 && np < MAXPV; k++, nm += r[7], r += 8)
        {
            if ((r[6] & 3) > pc) break;         /* nach Einwohnern sortiert */
            v = (short *)r;
            if ((long)m31 * v[0] + (long)m32 * v[1] + (long)m33 * v[2] <= 0) continue;
            x = centerX + (((long)m11 * v[0] + (long)m12 * v[1] + (long)m13 * v[2]) >> 14);
            y = centerY + YS(((long)m21 * v[0] + (long)m22 * v[1] + (long)m23 * v[2]) >> 14);
            if (x < 3 || y < 3 || x >= screenSizeX - 3 || y >= ymax) continue;
            pvX[np] = x; pvY[np] = y; pvC[np] = r[6] & 3;
            pvN[np] = (char *)(r[6] & 0x80 && lang == LANG_PL ? nm + strlen((char *)nm) + 1 : nm);
            d = abs(x - centerX) + abs(y - centerY);
            if (!hitCity && d <= 6 && d < best) best = d, hitPlc = pvN[np];
            np++;
        }
    }
    if (plcFh) Close(plcFh), plcFh = 0, busy(0);
    return np;
}

void drawCities()
{
    short *v, x, y, n = 0, nv = 0, i, k, w, a, ay, lx, ly, best = 99, d, rk, dy;
    short th = rp->TxHeight, ymax = screenSizeY - safeB - 17 - th - 2;
    double q;
    long r3, r5, rr, xr;
    char *s;
    UBYTE dm;

    short np = 0, pc = -1, c;

    hitCity = 0; hitPlc = NULL;
    if (!showCities || !wbCities_v || !wbCities_n || radius < 66) return;
    if (!lblBuf && !(lblBuf = (UBYTE *)AllocMem((long)LBLBPR * 7, MEMF_CHIP | MEMF_CLEAR))) return;
    th = 7;
    q = zoomQ(); r3 = startR * q * q * q; r5 = r3 * q * q;
    rk = radius >= r5 ? 3 : radius >= r3 ? 2 : 0;
    if (shade256) rp->Mask = landOn ? 0x83 : 0x03;
    dm = rp->DrawMode;
    SetDrMd(rp, (long)JAM1);
    for (v = wbCities_v; v[0] != V_END && nv < MAXCV; v += 5)   /* 1. Punkte */
    {
        if (v[3] > rk) continue;
        if ((long)m31 * v[0] + (long)m32 * v[1] + (long)m33 * v[2] <= 0) continue;   /* Rueckseite */
        x = centerX + (((long)m11 * v[0] + (long)m12 * v[1] + (long)m13 * v[2]) >> 14);
        y = centerY + YS(((long)m21 * v[0] + (long)m22 * v[1] + (long)m23 * v[2]) >> 14);
        if (x < 3 || y < 3 || x >= screenSizeX - 3 || y >= ymax) continue;
        a = v[3] ? 1 : 2; ay = YS(a); if (ay < 1) ay = 1;
        SetAPen(rp, (long)pens[0]);
        RectFill(rp, (long)(x - a), (long)(y - ay), (long)(x + a), (long)(y + ay));
        if (!v[3])                      /* Hauptstadt: heller Kern */
        {
            SetAPen(rp, (long)pens[3]);
            RectFill(rp, (long)(x - 1), (long)(y - (ay > 1 ? ay - 1 : 0)), (long)(x + 1), (long)(y + (ay > 1 ? ay - 1 : 0)));
        }
        d = abs(x - centerX) + abs(y - centerY);
        if (d <= 6 && d < best) best = d, hitCity = v[4];
        cvX[nv] = x; cvY[nv] = y; cvP[nv++] = v;
    }
    {   double f = r5 * q * 0.98;          /* ab F7 Orte (0.77), je F-Taste eine Klasse mehr */
        if (radius >= f) pc = radius >= f * q * q * q ? 3 : radius >= f * q * q ? 2 : radius >= f * q ? 1 : 0; }
    if (pc >= 0 && loadPlaces()) np = pickPlaces(pc, ymax);
    if (shade256) rp->Mask = 0xFF, SetAPen(rp, (long)(pens[3] + 8));   /* reines Weiss (globe73) */
    else SetAPen(rp, (long)pens[3]);
    for (k = 0; k < nv && n < MAXLBL; k++)  /* 2. Namen in der Reihenfolge des Vorrangs */
    {
        v = cvP[k]; x = cvX[k]; y = cvY[k]; a = v[3] ? 1 : 2;
        s = wbCities_n[v[4]];
        if (!s[0]) continue;
        w = lblText((UBYTE *)s);
        lx = x + a + 2; ly = y - 3;
        dy = YV(y - centerY); rr = (long)radius * radius - (long)dy * dy;
        xr = rr > 0 ? isqrt(rr) : 0;        /* Name innerhalb der Kugel */
        if (lx + w + 1 >= screenSizeX || lx + w > centerX + xr) lx = x - a - 3 - w;
        if (lx < centerX - xr) continue;
        if (lx < 1 || ly < 1 || ly + th + 1 >= ymax) continue;
        for (i = 0; i < n; i++)
            if (lx - 1 <= lblX1[i] && lx + w + 1 >= lblX0[i] && ly - 1 <= lblY1[i] && ly + th >= lblY0[i]) break;
        if (i < n) continue;            /* ueberdeckt: ohne Namen */
        BltTemplate(lblBuf, 0L, (long)LBLBPR, rp, (long)lx, (long)ly, (long)w, 7L);
        lblX0[n] = lx - 1; lblY0[n] = ly - 1; lblX1[n] = lx + w + 1; lblY1[n] = ly + th; n++;
    }
    for (c = 0; c <= pc; c++)           /* 3. Orte (0.77): groessere zuerst, Punkt nur mit Namen */
        for (k = 0; k < np && n < MAXLBL; k++)
        {
            if (pvC[k] != c || !pvN[k][0]) continue;
            x = pvX[k]; y = pvY[k];
            w = lblText((UBYTE *)pvN[k]);
            lx = x + 3; ly = y - 3;
            dy = YV(y - centerY); rr = (long)radius * radius - (long)dy * dy;
            xr = rr > 0 ? isqrt(rr) : 0;
            if (lx + w + 1 >= screenSizeX || lx + w > centerX + xr) lx = x - 4 - w;
            if (lx < centerX - xr || lx < 1 || ly < 1 || ly + th + 1 >= ymax) continue;
            for (i = 0; i < n; i++)
                if (lx - 1 <= lblX1[i] && lx + w + 1 >= lblX0[i] && ly - 1 <= lblY1[i] && ly + th >= lblY0[i]) break;
            if (i < n) continue;
            ay = YS(1); if (ay < 1) ay = 1;
            if (shade256) rp->Mask = landOn ? 0x83 : 0x03;
            SetAPen(rp, (long)pens[0]);
            RectFill(rp, (long)(x - 1), (long)(y - ay), (long)(x + 1), (long)(y + ay));
            if (shade256) rp->Mask = 0xFF, SetAPen(rp, (long)(pens[3] + 8));
            else SetAPen(rp, (long)pens[3]);
            BltTemplate(lblBuf, 0L, (long)LBLBPR, rp, (long)lx, (long)ly, (long)w, 7L);
            lblX0[n] = lx - 1; lblY0[n] = ly - 1; lblX1[n] = lx + w + 1; lblY1[n] = ly + th; n++;
        }
    lblN = n;                           /* fuer restoreLabels (globe74) */
    SetDrMd(rp, (long)dm);
    if (shade256) rp->Mask = 0x03;
}

/* Autobahnen (0.80): Natural Earth 10m Roads, expressway = 1 (gemeinfrei). PROGDIR:Geodata/Roads.geo
   "GLR1", UWORD 3, je Detailstufe 1-3 ULONG Offset und Anzahl shorts; geladen wird nur die Tabelle der
   gezeichneten Stufe. Linien in eine eigene Plane (mit eigenem Clipping), Wolken davon abziehen, dann
   Linienstift + Stufe 4 (eigene Farbe in der Palette) per Blitter bzw. zeilenweise (RTG) ins Bild. */
static short *rdTab, rdLv, rdBad[4], rdW, rdH, rdYm, rdX0, rdY0, rdX1, rdY1;
static long rdLen;
static struct BitMap rdBM, rdSv;        /* Maske; planar: Sicherung der Planes 2-6 */
static struct RastPort rdRP;
static UBYTE *rdOrg;                    /* RTG: alte Pixel unter den Linien */
static long rdOrgN, rdOrgMax;
static short rdSaved;
static struct BitMap *rdSBM;

void freeRdSave()
{
    short i;

    for (i = 0; i < 5; i++)
        if (rdSv.Planes[i]) FreeRaster(rdSv.Planes[i], (long)rdW, (long)rdH), rdSv.Planes[i] = 0;
    if (rdOrg) FreeMem(rdOrg, rdOrgMax), rdOrg = NULL;
    rdSaved = 0;
}

void freeRoads()
{
    if (rdTab) FreeMem(rdTab, rdLen), rdTab = NULL;
    freeRdSave();
    if (rdBM.Planes[0]) FreeRaster(rdBM.Planes[0], (long)rdW, (long)rdH), rdBM.Planes[0] = 0;
    rdLv = 0;
}

void restoreRoads()                     /* vor dem naechsten Bild: Schattierung unter den Linien zurueck */
{
    short i, x, y, w, h;
    long n;
    struct BitMap one, sv;
    UBYTE *m, *s, mk;

    if (!rdSaved) return;
    rdSaved = 0;
    if (rp->BitMap != rdSBM || rdW != screenSizeX || rdH != screenSizeY) return;
    w = rdX1 - rdX0 + 1; h = rdY1 - rdY0 + 1;
    if (!isRTG)
    {
        one = *rp->BitMap; one.Depth = 1; sv = rdSv; sv.Depth = 1;
        for (i = 0; i < 5; i++)
        {
            one.Planes[0] = rp->BitMap->Planes[2 + i]; sv.Planes[0] = rdSv.Planes[i];
            BltBitMap(&sv, (long)rdX0, (long)rdY0, &one, (long)rdX0, (long)rdY0, (long)w, (long)h, 0xC0L, 1L, 0L);
        }
        WaitBlit();
        return;
    }
    mk = rp->Mask; rp->Mask = 0xFF;
    for (y = rdY0, n = 0; y <= rdY1 && n < rdOrgN; y++)
    {
        m = rdBM.Planes[0] + (long)y * rdBM.BytesPerRow;
        ReadPixelLine8(rp, (long)rdX0, (long)y, (long)w, shLine, &shRP);
        for (x = rdX0, s = shLine; x <= rdX1; x++, s++)
            if (m[x >> 3] & (0x80 >> (x & 7))) *s = rdOrg[n++];
        writeLine(rdX0, y, w, shLine);
    }
    rp->Mask = mk;
}

short *loadRoads(l)                     /* Tabelle der Stufe l (1-3) */
short l;
{
    long fh, Open(), Read(), Seek(), off, n;
    short hd[15];
    UBYTE *p = (UBYTE *)hd;

    if (rdLv == l) return rdTab;
    if (rdTab) FreeMem(rdTab, rdLen), rdTab = NULL;
    rdLv = 0;
    if (rdBad[l]) return NULL;          /* fehlt oder kein Speicher: nicht bei jedem Bild neu */
    if (!(fh = Open("PROGDIR:Geodata/Roads.geo", 1005L))) { rdBad[l] = 1; return NULL; }
    if (Read(fh, p, 30L) == 30 && p[0] == 'G' && p[1] == 'L' && p[2] == 'R' && p[3] == '1' && hd[2] == 3)
    {
        off = *(long *)(p + 6 + 8 * (l - 1)); n = *(long *)(p + 10 + 8 * (l - 1)); rdLen = 2 * n;
        if (n > 3 && (rdTab = (short *)AllocMem(rdLen, 0L)) &&
            (Seek(fh, off, -1L) < 0 || Read(fh, rdTab, rdLen) != rdLen || rdTab[n - 3] != V_END))
            FreeMem(rdTab, rdLen), rdTab = NULL;
    }
    Close(fh);
    if (rdTab) rdLv = l; else rdBad[l] = 1;
    return rdTab;
}

short roadMask()                        /* Hilfsplane in Bildgroesse (+ Sicherung) */
{
    short i;

    if (rdBM.Planes[0] && (rdW != screenSizeX || rdH != screenSizeY))
    {
        freeRdSave();
        FreeRaster(rdBM.Planes[0], (long)rdW, (long)rdH), rdBM.Planes[0] = 0;
    }
    if (!rdBM.Planes[0])
    {
        rdW = screenSizeX; rdH = screenSizeY;
        InitBitMap(&rdBM, 1L, (long)rdW, (long)rdH);
        if (!(rdBM.Planes[0] = (PLANEPTR)AllocRaster((long)rdW, (long)rdH))) return 0;
        InitRastPort(&rdRP); rdRP.BitMap = &rdBM;
        SetAPen(&rdRP, 1L); SetDrMd(&rdRP, (long)JAM1);
        if (shade256 && !isRTG)         /* Planes 2-6 sichern (Chip, 5 Planes) */
        {
            InitBitMap(&rdSv, 5L, (long)rdW, (long)rdH);
            for (i = 0; i < 5; i++)
                if (!(rdSv.Planes[i] = (PLANEPTR)AllocRaster((long)rdW, (long)rdH))) { freeRdSave(); break; }
        }
        if (shade256 && isRTG)          /* alte Pixel: bis 1/8 der Bildpunkte */
        {
            rdOrgMax = (long)rdW * rdH / 8;
            rdOrg = (UBYTE *)AllocMem(rdOrgMax, 0L);
        }
    }
    return 1;
}

short rdOC(x, y)                        /* Cohen-Sutherland: Lage zum Bild */
long x, y;
{
    return (x < 0 ? 1 : x >= rdW ? 2 : 0) | (y < 0 ? 4 : y > rdYm ? 8 : 0);
}

void roadSeg(x0, y0, x1, y1)            /* Strecke auf das Bild beschnitten in die Plane */
long x0, y0, x1, y1;
{
    short c0 = rdOC(x0, y0), c1 = rdOC(x1, y1), c;
    long x, y;

    while (c0 | c1)
    {
        if (c0 & c1) return;
        c = c0 ? c0 : c1;
        if (c & 3)
        {
            x = c & 1 ? 0 : rdW - 1;
            y = y0 + (long)((double)(y1 - y0) * (x - x0) / (x1 - x0));
        }
        else
        {
            y = c & 4 ? 0 : rdYm;
            x = x0 + (long)((double)(x1 - x0) * (y - y0) / (y1 - y0));
        }
        if (c == c0) x0 = x, y0 = y, c0 = rdOC(x, y); else x1 = x, y1 = y, c1 = rdOC(x, y);
    }
    Move(&rdRP, x0, y0); Draw(&rdRP, x1, y1);
    if (x0 < rdX0) rdX0 = x0;
    if (x1 < rdX0) rdX0 = x1;
    if (x0 > rdX1) rdX1 = x0;
    if (x1 > rdX1) rdX1 = x1;
    if (y0 < rdY0) rdY0 = y0;
    if (y1 < rdY0) rdY0 = y1;
    if (y0 > rdY1) rdY1 = y0;
    if (y1 > rdY1) rdY1 = y1;
}

void roadPaths(v)
short *v;
{
    short n, on;
    long px = 0, py = 0;

    while (v[0] != V_END)
    {
        n = v[1];
        if (BEHIND(v, v[6]) || OFFVIEW(v)) { v += VHEAD + 3*n; continue; }
        for (v += VHEAD, on = 0; n > 0; n--, v += 3)
        {
            transform_v(v);
            if (real_z < 0) { on = 0; continue; }
            if (on) roadSeg(px, py, real_x, real_y);
            px = real_x; py = real_y; on = 1;
        }
    }
    move = 1; count = 0;
}

void drawRoads()                        /* nach den Wolken, vor der Nacht */
{
    short *t, i, x, y, w, h, d;
    struct BitMap one;
    UBYTE *m, *s, val;

    if (!showRoads || !level || !(t = loadRoads(level)) || !roadMask()) return;
    rdYm = screenSizeY - 1;
    rdX0 = rdY0 = 32767; rdX1 = rdY1 = -1;
    SetRast(&rdRP, 0L);
    roadPaths(t);
    if (rdX1 < 0) return;
    w = rdX1 - rdX0 + 1; h = rdY1 - rdY0 + 1;
    if (showClouds && cldBuf && cldBM.Planes[0])          /* unter den Wolken keine Strassen */
        BltBitMap(&cldBM, (long)rdX0, (long)rdY0, &rdBM, (long)rdX0, (long)rdY0, (long)w, (long)h, 0x20L, 1L, 0L);
    rdSaved = 0;
    if (shade256 && !isRTG)             /* Planes 2-6 im Rechteck sichern (0.80 Korrektur) */
    {
        if (rdSv.Planes[0])
        {
            struct BitMap sv;

            one = *rp->BitMap; one.Depth = 1; sv = rdSv; sv.Depth = 1;
            for (i = 0; i < 5; i++)
            {
                one.Planes[0] = rp->BitMap->Planes[2 + i]; sv.Planes[0] = rdSv.Planes[i];
                BltBitMap(&one, (long)rdX0, (long)rdY0, &sv, (long)rdX0, (long)rdY0, (long)w, (long)h, 0xC0L, 1L, 0L);
            }
            rdSaved = 1; rdSBM = rp->BitMap;
        }
        else shForce = 1;               /* kein Speicher: Schattierung beim naechsten Bild neu */
    }
    if (!isRTG)
    {
        one = *rp->BitMap; one.Depth = 1;
        d = shade256 ? 8 : 2;
        if (d > rp->BitMap->Depth) d = rp->BitMap->Depth;
        for (i = 0; i < d; i++)
        {
            if (i == 7 && !landOn) continue;               /* Plane 7: Nacht kommt danach */
            val = i < 2 ? (pens[3] >> i) & 1 : i == 4;     /* Stufe 4 = Plane 4 */
            one.Planes[0] = rp->BitMap->Planes[i];
            BltBitMap(&rdBM, (long)rdX0, (long)rdY0, &one, (long)rdX0, (long)rdY0, (long)w, (long)h,
                      val ? 0xE0L : 0x20L, 1L, 0L);
        }
        WaitBlit();
    }
    else
    {
        UBYTE mk = rp->Mask;

        WaitBlit();
        rp->Mask = 0xFF;
        val = shade256 ? pens[3] | 16 : pens[3];
        rdOrgN = 0;
        for (y = rdY0; y <= rdY1; y++)
        {
            m = rdBM.Planes[0] + (long)y * rdBM.BytesPerRow;
            ReadPixelLine8(rp, (long)rdX0, (long)y, (long)w, shLine, &shRP);
            for (x = rdX0, s = shLine; x <= rdX1; x++, s++)
                if (m[x >> 3] & (0x80 >> (x & 7)))
                {
                    if (rdOrg && rdOrgN < rdOrgMax) rdOrg[rdOrgN] = *s;
                    rdOrgN++;                           /* alter Wert, dann Linie */
                    *s = (landOn ? 0 : *s & 0x80) | val;
                }
            writeLine(rdX0, y, w, shLine);
        }
        rp->Mask = mk;
        if (shade256)
        {
            if (rdOrg && rdOrgN <= rdOrgMax) rdSaved = 1, rdSBM = rp->BitMap;
            else shForce = 1;           /* Puffer zu klein: Schattierung beim naechsten Bild neu */
        }
    }
}

void draw_everything()
{
     short i, ln;
     struct Blk *lb;

     if (!benchOn) msgOn = 0;             /* fps/Meldung weg */
     calc_matrix();
     imgDrawn = 0;
     draw_circ();
     // draw_grid(); 
     if (showMeridians) { draw_null(); draw_equ(); }
     if (showGrid) drawGrid();           /* vor den Laendern: nur auf dem Meer */
     
     /* SetDrMd (rp,JAM1); */
     SetOPen (rp,pens[3]); 
     if (!showBorders) BNDRYOFF(rp);      /* Laendergrenzen aus */
     SetBPen (rp,pens[0]);
     SetAPen (rp,pens[1]);    
    
     hitName = ""; hitIsl = ""; hitLakeId = -1; nameDirty = 1;
     if (!imgMode || zoomCull || imgDrawn) nameW = 0;   /* sonst steht der alte Text noch da */
     for (level = NLVL; level > 0; level--)   /* hoechste passende Stufe, die sich laden laesst */
         if (lvN[level - 1] && radius > lvFrom[level - 1] && loadLevel(level - 1)) break;
     lb = level ? lvB[level - 1] : NULL; ln = level ? lvN[level - 1] : 0;
     if (level)                           /* Stufe 1/2: sichtbare Bloecke */
     {
         curNames = wbCountries_n;
         for (i = 0; i < ln; i++) if (lb[i].vis) globePaths(lb[i].dat);
         endGlobe();
     }
     else draw_globe(&wbCountries_v[0], wbCountries_n);

     SetAPen(rp,pens[3]);
     if (level)                           /* Antarktis aus Stufe 0, Groenland aus Stufe 1/2 */
     {
         curNames = antarcticaLow_n;
         skipId = 2; globePaths(&antarcticaLow_v[0]); skipId = 0;
         for (i = 0; i < ln; i++) if (lb[i].vis) globePaths(lb[i].dat + lb[i].io / 2);
         endGlobe();
     }
     else draw_globe(&antarcticaLow_v[0], antarcticaLow_n);

     drawLand();                          /* Landfarben (globe71) */

     if (showRivers)                      /* Fluesse in Meeresfarbe, unter den Seen */
     {
         SetAPen(rp,pens[2]);
         if (level)
             { for (i = 0; i < ln; i++) if (lb[i].vis) draw_globe_outline(lb[i].dat + lb[i].ro / 2); }
         else draw_globe_outline(&wbRivers_v[0]);
     }

     if (showLakes)                       /* Seen in Meeresfarbe, ohne Grenzlinie */
     {
         SetAPen(rp,pens[2]); BNDRYOFF(rp);
         curKind = 1;                     /* Treffer: Seename */
         if (level)
         {
             curNames = wbLakeNames_n;
             for (i = 0; i < ln; i++) if (lb[i].vis) globePaths(lb[i].dat + lb[i].lo / 2);
             endGlobe();
         }
         else draw_globe(&wbLakes_v[0], wbLakeNames_n);
         curKind = 0;
     }

     if (showOutline)                     /* Umriss der Kontinente */
     {
         SetAPen(rp,pens[0]);
         if (level)
             { for (i = 0; i < ln; i++) if (lb[i].vis) draw_globe_outline(lb[i].dat + lb[i].co / 2); }
         else draw_globe_outline(&wbCoast_v[0]);
         draw_globe_outline(&antarcticaLine_v[0]);
         if (showLakes)                   /* Ufer der Seen */
         {
             if (level)
                 { for (i = 0; i < ln; i++) if (lb[i].vis) draw_globe_outline(lb[i].dat + lb[i].ko / 2); }
             else draw_globe_outline(&wbLakeLine_v[0]);
         }
     }
 
     if (showClouds) drawClouds();        /* ueber Karte und Linien */
     drawRoads();                         /* Autobahnen (0.80), ohne Wolkenpixel */
     drawNight();
     drawLights();                        /* Stadtlichter (globe75) */
     drawCities();
     if (showAxis) drawAxis();
     drawExit();
}

void draw_fast();

double atan2g(y, x)                     /* atan2 ueber atan (keine atan2 in der Bibliothek) */
double y, x;
{
    if (x > 0) return atan(y / x);
    if (x < 0) return y >= 0 ? atan(y / x) + pi : atan(y / x) - pi;
    return y >= 0 ? pi / 2 : -pi / 2;
}

short clickCenter(mx, my)               /* angeklickten Punkt in die Mitte drehen */
short mx, my;
{
    double dx = (double)(mx - centerX) / radius, dy = (double)YV(my - centerY) / radius;
    double q = 1.0 - dx*dx - dy*dy, pz, u0, u1, u2, a, b, lat0, lon0, dl;
    short s;

    if (q <= 0.0) return 0;             /* neben dem Globus */
    pz = isqrt((long)(q * 268435456.0)) / 16384.0;
    u0 = A*dx + D*dy + G*pz;            /* Bildpunkt -> Kugel: transponierte Drehung */
    u1 = B*dx + J*dy + H*pz;
    u2 = C*dx + F*dy + I*pz;
    a = u0;                             /* = cos(Breite) sin(Laenge) */
    b = -u1;                            /* = sin(Breite) (Kippung steckt in der Matrix) */
    q = 1.0 - b*b;
    lat0 = latitude; lon0 = longitude;
    latitude = atan2g(b, q > 0.0 ? isqrt((long)(q * 268435456.0)) / 16384.0 : 0.0) * 180 / pi;
    longitude = atan2g(a, u2) * 180 / pi;
    dl = longitude - lon0;
    while (dl > 180) dl -= 360;
    while (dl < -180) dl += 360;
    checkValues();
    return 1;
}

void draw_fast()
{
     msgOn = 0;
     calc_matrix();
     nameDirty = 1; imgDrawn = 0;
     
     restoreLabels();
     if (zoomCull && shade256) { fillMasked(0x83L, (long)pens[2]); shadeGlobe(0); }   /* globe74 */
     else { clearRast(); shadeGlobe(0); seaDisc(); }                          /* sonst dunkle Scheibe in Kuestenfarbe (globe73) */
     if (!imgMode || zoomCull || imgDrawn) nameW = 0;
     SetAPen (rp,pens[3]);   
     SetDrPt (rp,0xAAAA);
     if (!zoomCull) DrawEllipse(rp,centerX,centerY,radius,YS(radius));
     // draw_grid(); 
     if (showMeridians) { draw_null(); draw_equ(); }
     draw_globe0();
     SetDrPt (rp,-1);
     move=1;       
     count = 0; 
}

/* Einstellungen (globe62): PROGDIR:globe.settings, Zeilen "Name=Wert".
   Scheme/Background = Nummer im Menue, Schalter 0/1 (Haken im Menue).
   Laden geht ueber keyItem wie eine Taste: Haken, Zustand und gesperrte
   Punkte (ECS, RTG) bleiben dadurch stimmig. */
#define NSET 19
static char setFile[] = "PROGDIR:globe.settings";
static char *setName[NSET] = { "Scheme", "Background", "Meridians", "Borders", "Outline", "Grid",
                               "Axis", "DayNight", "Clouds", "Shading", "Highlight", "Stars",
                               "Language", "Lakes", "Ecliptic", "Rivers", "Cities", "LandColors", "Motorways" };
static UBYTE setMI[NSET] = { 0x30, 0x40, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x20, 0x21, 0x44, 0x50, 0x17, 0x22, 0x18, 0x19, 0x1A, 0x1B };

struct MenuItem *setItem(k)             /* Menuepunkt zum Schalter k */
short k;
{
    struct MenuItem *ItemAddress();

    return ItemAddress(&mMenu[0], (long)((setMI[k] >> 4) | ((setMI[k] & 15) << 5) | (31 << 11)));
}

void showMsg(s)                         /* mittig statt Laendername bis zum Neuzeichnen */
char *s;
{
    strcpy(msgText, s);
    msgOn = 1; nameDirty = 1;
}

#ifdef RTGSCREEN                        /* 0.83: eigener Modus-Eintrag je Fassung */
#define SMKEY "RTGScreenMode="
#define SMOTHER "ScreenMode="
#else
#define SMKEY "ScreenMode="
#define SMOTHER "RTGScreenMode="
#endif
ULONG readModeKey();

long settingsText(buf)                  /* "Name=Wert" je Zeile, Laenge */
char *buf;
{
    long len;
    short k, v;
    ULONG o;

    for (k = len = 0; k < NSET; k++)
    {
        if (k == 0) for (v = 0; v < NSCHEMES - 1 && order[v] != scheme; v++) ;
        else if (k == 1) v = bgColor;
        else if (k == 12) v = lang;
        else if (k == 11) continue;     /* Stars: kein Menuepunkt mehr (0.76) */
        else v = (setItem(k)->Flags & CHECKED) != 0;
        sprintf(buf + len, "%s=%d\n", setName[k], v);
        len += strlen(buf + len);
    }
    sprintf(buf + len, "%s%lx\n", SMKEY, modeID);
    len += strlen(buf + len);
    if ((o = readModeKey(SMOTHER)))     /* Modus der anderen Fassung behalten (0.83) */
        sprintf(buf + len, "%s%lx\n", SMOTHER, o), len += strlen(buf + len);
    return len;
}

void saveSettings()
{
    struct Process *pr = (struct Process *)FindTask(0L);
    APTR oldWin = pr->pr_WindowPtr;
    long fh, Open(), Write(), IoErr(), len, err = 0;
    char buf[500];

    if (!menuOn) return;
    len = settingsText(buf);
    pr->pr_WindowPtr = (APTR)-1L;       /* kein DOS-Requester (Schreibschutz) */
    if (fh = Open(setFile, 1006L))
    {
        if (Write(fh, buf, len) != len) err = IoErr();
        Close(fh);
    }
    else err = IoErr();
    pr->pr_WindowPtr = oldWin;
    showMsg(!err ? T(M_SETSAVED) : err == 214 ? T(M_WRPROT) : T(M_SETNOT));
}

ULONG readModeKey();

ULONG readModeID()                      /* ScreenMode bzw. RTGScreenMode aus globe.settings (0.83) */
{
    return readModeKey(SMKEY);
}

ULONG readModeKey(key)
char *key;
{
    long fh, Open(), Read(), n;
    char buf[500], *p;
    ULONG id = 0;

    if (!(fh = Open(setFile, 1005L))) return 0;
    n = Read(fh, buf, (long)sizeof(buf) - 1);
    Close(fh);
    if (n <= 0) return 0;
    buf[n] = 0;
    for (p = buf; *p; p++)
        if ((p == buf || p[-1] == '\n') && !strncmp(p, key, (long)strlen(key)))
        {
            for (p += strlen(key); ; p++)
                if (*p >= '0' && *p <= '9') id = id * 16 + *p - '0';
                else if ((*p | 32) >= 'a' && (*p | 32) <= 'f') id = id * 16 + (*p | 32) - 'a' + 10;
                else break;
            break;
        }
    return id;
}

void applySettings(buf)                 /* Text wie globe.settings: per keyItem einstellen */
char *buf;
{
    char *p, *q;
    short k, v, l;
    struct MenuItem *it;

    for (p = buf; *p; p = q)
    {
        for (q = p; *q && *q != '\n'; q++) ;
        if (*q) *q++ = 0;
        for (k = 0; k < NSET; k++)
        {
            l = strlen(setName[k]);
            if (strncmp(p, setName[k], l) || p[l] != '=') continue;
            v = atoi(p + l + 1);
            if (k == 0) { if (v >= 0 && v < NSCHEMES && order[v] != scheme) keyItem(3, v); }
            else if (k == 1) { if (v >= 0 && v < NBG && v != bgColor) keyItem(4, v); }
            else if (k == 12) { if (v >= 0 && v < NLANG && v != lang) keyItem(5, v); }
            else if (k == 11) ;         /* Stars: ab 0.76 immer an */
            else if ((it = setItem(k)) && ((it->Flags & CHECKED) != 0) != (v != 0))
                keyItem(setMI[k] >> 4, setMI[k] & 15);
        }
    }
}

void loadSettings()
{
    long fh, Open(), Read(), n;
    char buf[500];

    if (!menuOn || !(fh = Open(setFile, 1005L))) return;
    n = Read(fh, buf, (long)sizeof(buf) - 1);
    Close(fh);
    if (n <= 0) return;
    buf[n] = 0;
    applySettings(buf);
}

/* Bild speichern (globe63): Bildschirm-Bitmap (ohne Menueleiste, Zeiger ist
   ein Sprite) als IFF ILBM mit ByteRun1. Die Planes werden vor dem Requester
   kopiert. Ohne asl.library (Bootdiskette) direkt nach IMGPATH. */
#ifdef IMGTEST
#define IMGPATH "SYS:globe.iff"
#else
#define IMGPATH "RAM:globe.iff"
#endif
#define ILBMBUF 4096
struct Library *AslBase;
#pragma amicall(AslBase, 0x30, AllocAslRequest(d0,a0))
#pragma amicall(AslBase, 0x36, FreeAslRequest(a0))
#pragma amicall(AslBase, 0x3c, AslRequest(a0,a1))
#pragma amicall(GfxBase, 0x318, GetVPModeID(a0))
static UBYTE *ilbmBuf;
static long ilbmN, ilbmTot, ilbmFh, ilbmErr;

void ilbmFlush()
{
    long Write();

    if (ilbmN && Write(ilbmFh, ilbmBuf, ilbmN) != ilbmN) ilbmErr = 1;
    ilbmN = 0;
}

void ilbmPut(p, n)                      /* gepuffert schreiben */
UBYTE *p;
long n;
{
    ilbmTot += n;
    while (n--)
    {
        if (ilbmN == ILBMBUF) ilbmFlush();
        ilbmBuf[ilbmN++] = *p++;
    }
}

void ilbmL(v)                           /* LONG, Amiga = big endian */
long v;
{
    ilbmPut((UBYTE *)&v, 4L);
}

void packRow(s, n)                      /* ByteRun1 */
UBYTE *s;
short n;
{
    short i = 0, j;
    UBYTE c;

    while (i < n)
    {
        for (j = i; j + 1 < n && j - i < 127 && s[j + 1] == s[i]; j++) ;
        if (j - i >= 2)                 /* Wiederholung j-i+1 >= 3 */
        {
            c = -(j - i); ilbmPut(&c, 1L); ilbmPut(s + i, 1L);
            i = j + 1;
            continue;
        }
        for (j = i; j < n && j - i < 128 && !(j + 2 < n && s[j] == s[j + 1] && s[j] == s[j + 2]); j++) ;
        c = j - i - 1; ilbmPut(&c, 1L); ilbmPut(s + i, (long)(j - i));
        i = j;
    }
}

void saveImage()
{
    struct Process *pr = (struct Process *)FindTask(0L);
    struct BitMap *bm;
    struct ViewPort *vp;
    APTR oldWin, AllocAslRequest();
    UBYTE *cpy, *fr, *s, pad = 0;
    short w, h, d, rb, y, k, n, ok = 1;
    long size, bodyPos, v, Open(), Seek(), IoErr();
    static ULONG rgb[3 * 256], tags[11];
    static UBYTE cmap[3 * 256], bmhd[20];
    static char path[256];

    if (!Bildschirm) return;
    bm = Bildschirm->RastPort.BitMap; vp = &Bildschirm->ViewPort;
    w = Bildschirm->Width; h = Bildschirm->Height; d = isRTG ? 8 : bm->Depth;
    if (isRTG && (!shLine || w > screenSizeX)) return;
    rb = ((w + 15) >> 4) << 1;
    size = (long)rb * h * d;
    if (!(cpy = (UBYTE *)AllocMem(size, 0L))) { showMsg(T(M_NOMEM)); return; }
    WaitBlit();
    if (isRTG)                          /* RTG (globe71): Zeilen chunky lesen, in Planes zerlegen */
    {
        short x;
        UBYTE *q, m;

        for (y = 0; y < h; y++)
        {
            ReadPixelLine8(rp, 0L, (long)y, (long)w, shLine, &shRP);
            for (k = 0; k < d; k++)
            {
                q = cpy + ((long)k * h + y) * rb;
                memset(q, 0, rb);
                for (x = 0, m = 0x80; x < w; x++, m = m >> 1 ? m >> 1 : 0x80)
                    if (shLine[x] >> k & 1) q[x >> 3] |= m;
            }
        }
    }
    else
    for (k = 0; k < d; k++)             /* Bildschirm sichern */
        for (y = 0; y < h; y++)
            CopyMem(bm->Planes[k] + (long)y * bm->BytesPerRow, cpy + ((long)k * h + y) * rb, (long)rb);
    n = 1 << d;
    if (GfxBase->LibNode.lib_Version >= 39)
    {
        GetRGB32(vp->ColorMap, 0L, (long)n, rgb);
        for (k = 0; k < 3 * n; k++) cmap[k] = rgb[k] >> 24;
    }
    else for (k = 0; k < n; k++)
    {
        v = GetRGB4(vp->ColorMap, (long)k);
        cmap[3*k] = (v >> 8 & 15) * 17; cmap[3*k+1] = (v >> 4 & 15) * 17; cmap[3*k+2] = (v & 15) * 17;
    }

    strcpy(path, IMGPATH);
    if (AslBase = OpenLibrary("asl.library", 36L))
    {
        tags[0] = 0x80080001L; tags[1] = (ULONG)T(M_SAVEIMG);       /* ASL_Hail */
        tags[2] = 0x80080002L; tags[3] = (ULONG)Fenster;            /* ASL_Window */
        tags[4] = 0x80080009L; tags[5] = (ULONG)"RAM:";             /* ASL_Dir */
        tags[6] = 0x80080008L; tags[7] = (ULONG)"globe.iff";        /* ASL_File */
        tags[8] = 0x80080014L; tags[9] = 32L;                       /* ASL_FuncFlags: FILF_SAVE */
        tags[10] = 0L;
        fr = (UBYTE *)AllocAslRequest(0L, tags);
        ok = fr && AslRequest(fr, 0L) && **(char **)(fr + 4);
        if (ok)                         /* Schublade + Datei */
        {
            strcpy(path, *(char **)(fr + 8));
            k = strlen(path);
            if (k && path[k-1] != ':' && path[k-1] != '/') strcat(path, "/");
            strcat(path, *(char **)(fr + 4));
        }
        if (fr) FreeAslRequest(fr);
        CloseLibrary(AslBase);
    }
    if (!ok || !(ilbmBuf = (UBYTE *)AllocMem((long)ILBMBUF, 0L)))
    {
        FreeMem(cpy, size);
        return;                         /* Abbruch */
    }
    busy(1);
    oldWin = pr->pr_WindowPtr;
    pr->pr_WindowPtr = (APTR)-1L;       /* kein DOS-Requester */
    ilbmN = ilbmTot = ilbmErr = 0;
    if (ilbmFh = Open(path, 1006L))
    {
        ilbmPut("FORM", 4L); ilbmL(0L); ilbmPut("ILBM", 4L);
        *(UWORD *)(bmhd) = w; *(UWORD *)(bmhd + 2) = h;             /* BMHD */
        *(UWORD *)(bmhd + 4) = 0; *(UWORD *)(bmhd + 6) = 0;
        bmhd[8] = d; bmhd[9] = 0; bmhd[10] = 1; bmhd[11] = 0;       /* ByteRun1 */
        *(UWORD *)(bmhd + 12) = 0; bmhd[14] = 10; bmhd[15] = 11;    /* Seitenverhaeltnis */
        *(UWORD *)(bmhd + 16) = w; *(UWORD *)(bmhd + 18) = h;
        ilbmPut("BMHD", 4L); ilbmL(20L); ilbmPut(bmhd, 20L);
        v = GfxBase->LibNode.lib_Version >= 36 ? GetVPModeID(vp) : 0x8004L;
        if (v == -1L) v = 0x8004L;
        ilbmPut("CAMG", 4L); ilbmL(4L); ilbmL(v);
        ilbmPut("CMAP", 4L); ilbmL(3L * n); ilbmPut(cmap, 3L * n);
        ilbmPut("BODY", 4L); bodyPos = ilbmTot; ilbmL(0L);
        for (y = 0; y < h; y++)
            for (k = 0; k < d; k++)
                packRow(cpy + ((long)k * h + y) * rb, rb);
        v = ilbmTot - bodyPos - 4;
        if (v & 1) ilbmPut(&pad, 1L);
        ilbmFlush();
        size = ilbmTot - 8;             /* Laengen nachtragen */
        if (Seek(ilbmFh, 4L, -1L) < 0 || Write(ilbmFh, &size, 4L) != 4 ||
            Seek(ilbmFh, bodyPos, -1L) < 0 || Write(ilbmFh, &v, 4L) != 4) ilbmErr = 1;
        size = (long)rb * h * d;
        if (!ilbmErr) ilbmErr = IoErr() == 214;
        Close(ilbmFh);
    }
    else ilbmErr = IoErr() == 214 ? 214 : 1;
    pr->pr_WindowPtr = oldWin;
    busy(0);
    FreeMem(ilbmBuf, (long)ILBMBUF);
    FreeMem(cpy, size);
    if (ilbmErr == 214) showMsg(T(M_WRPROT));
    else if (ilbmErr) showMsg(T(M_IMGNOT));
    else if (strlen(path) + strlen(T(M_SAVEDP)) < sizeof(msgText))
        { strcpy(msgText, T(M_SAVEDP)); strcat(msgText, path); showMsg(msgText); }
    else showMsg(T(M_IMGSAVED));
}

short rawKey(rawCode, qual)              /* liefert 1, wenn neu gezeichnet werden muss */
int rawCode, qual;
{
    static short moved;                 /* Vorschau gezeichnet: voll beim Loslassen */
    float la = latitude, lo = longitude, in = inclination;
    long r = radius;
    short again = 1, mv = 1;
    float st = (qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) ? 1 : 10;   /* Shift: ein Zehntel */

    if (radius > startR) st = st * startR / radius;   /* gleich viele Pixel bei jedem Zoom */

    if (rawCode & 0x80)                 /* Taste losgelassen */
    {
        again = moved; moved = 0;
        return again;
    }
    switch (rawCode)                    /* Bewegung: auch Wiederholung, nur Vorschau */
    {
    case 76: case 62: latitude += st; break;                         /* Cursor/Ziffernblock 8 */
    case 77: case 30: latitude -= st; break;                         /* 2 */
    case 79: case 45: longitude -= st; break;                        /* 4 */
    case 78: case 47: longitude += st; break;                        /* 6 */
    case 61: latitude += st; longitude -= st; break;                 /* 7 */
    case 63: latitude += st; longitude += st; break;                 /* 9 */
    case 29: latitude -= st; longitude -= st; break;                 /* 1 */
    case 31: latitude -= st; longitude += st; break;                 /* 3 */
    case 46: case 94: case 0x29: setRadius((long)radius + (radius > 200 ? radius / 10 : 20)); break;  /* 5, +, Oe: Zoom + */
    case 15: case 74: case 0x2a: setRadius((long)radius - (radius > 220 ? radius / 11 : 20)); break;  /* 0, -, Ae: Zoom - */
    default: mv = 0;
    }
    if (mv)
    {
        checkValues();
        if (latitude != la || longitude != lo || inclination != in || radius != r)
            draw_fast(), moved = 1;
        return 0;
    }
    if (qual & IEQUALIFIER_REPEAT) return 0;
    switch (rawCode)
    {
    case 1: case 2: case 3: case 4: again = keyItem(3, rawCode - 1); break;         /* Farbschema */
    case 5: case 6: case 7: case 8: again = keyItem(4, rawCode - 5); break;         /* Hintergrund */
    case 0x37: again = keyItem(1, 0); break;                         /* M Meridians */
    case 0x35: again = keyItem(1, 1); break;                         /* B Borders */
    case 0x18: again = keyItem(1, 2); break;                         /* O Outline */
    case 0x24: again = keyItem(1, 3); break;                         /* G Grid */
    case 0x20: again = keyItem(1, 4); break;                         /* A Axis */
    case 0x36: again = keyItem(1, 5); break;                         /* N Day/Night */
    case 0x33: again = keyItem(1, 6); break;                         /* C Clouds */
    case 0x28: again = keyItem(1, 7); break;                         /* L Lakes */
    case 0x13: again = keyItem(1, 8); break;                         /* R Rivers */
    case 0x14: again = keyItem(1, 9); break;                         /* T Cities */
    case 0x34: again = keyItem(1, 10); break;                        /* V Land Colors */
    case 0x11: again = keyItem(1, 11); break;                        /* W Motorways (0.80) */
    case 0x12: again = keyItem(2, 2); break;                         /* E Ecliptic */
    case 0x21: again = keyItem(2, 0); break;                         /* S Shading */
    case 0x25: again = keyItem(2, 1); break;                         /* H Highlight */
    case 0x0a: bench(); again = 0; break;                            /* 0: Benchmark */
    case 0x50: case 0x51: case 0x52: case 0x53: case 0x54:           /* F1-F10: Zoomstufen */
    case 0x55: case 0x56: case 0x57: case 0x58: case 0x59:
    case 0x4b: case 0x6f:                                            /* F11/F12 (PC-Tastatur, 0.80) */
        {
            double q = zoomQ(), z = startR, ref = maxRadius < 16000 ? maxRadius : 16000;
            short k, f = rawCode == 0x4b ? 11 : rawCode == 0x6f ? 12 : rawCode - 0x4f;

            if (f >= 9 && f <= 10 && (qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT))) f += 2;   /* Shift+F9/F10 */
            for (k = 1; k < f && k < 10; k++) z *= q;
            if (f == 10) z = ref;
            if (f == 11) z = ref * 1.41421356;
            if (f == 12) z = maxRadius;
            setRadius((long)(z + 0.5));
            checkValues();
            again = radius != r;
        }
        break;
    case 69: ende(); break;                                          /* Esc */
    default: again = 0;
    }
    return again;
}

GetTime()
    {
        DateStamp(&MagicTime);
        h = MagicTime.ds_Minute/60;
        m = MagicTime.ds_Minute%60;
        s = MagicTime.ds_Tick/TICKS_PER_SECOND;
        hs = (MagicTime.ds_Tick-s*TICKS_PER_SECOND)*2;        
 
        sprintf(timeBuffer,"%02d:%02d:%02d:%02d",h,m,s,hs);    
    }

bench()                                 /* 3x neu zeichnen wie es steht -> fps */
{
    struct DateStamp d0, d1;
    long tk;
    short i;

    DateStamp(&d0);
    benchOn = 1;
    for (i = 0; i < 3; i++) draw_everything();
    benchOn = 0;
    DateStamp(&d1);
    tk = ((d1.ds_Days - d0.ds_Days) * 1440L + d1.ds_Minute - d0.ds_Minute) * 60L * TICKS_PER_SECOND
         + d1.ds_Tick - d0.ds_Tick;
    if (tk < 1) tk = 1;
    tk = 3L * 100 * TICKS_PER_SECOND / tk;          /* Bilder/s x 100 */
    sprintf(msgText, "FPS: %ld.%02ld", tk / 100, tk % 100);
    msgOn = 1; nameDirty = 1;
}

/* Gehe zu (globe71): Fenster mit Texteingabe. Ortsname (Land, Stadt, See, Insel, Meer;
   deutsch oder englisch, Gross/klein egal, auch Anfang eines Wortes) oder Koordinaten
   "47.8 16.2", "47,8 16,2", "47\26050'N 16\26020'O", "16.4E 48.2N". */
static UBYTE gotoBuf[64], gotoUndo[64];
static struct StringInfo gotoSI = { gotoBuf, gotoUndo, 0, 63 };
static SHORT gotoXY[10];
static struct Border gotoB = { -3, -2, 1, 0, JAM1, 5, gotoXY, NULL };
static struct Gadget gotoG = { NULL, 14, 0, 0, 0, GADGHCOMP, RELVERIFY, STRGADGET,
                               (APTR)&gotoB, NULL, NULL, 0, (APTR)&gotoSI, 0, NULL };
static short gtN[5] = { 0, 5, 3, 2, 4 };     /* Art -> Namentabelle (geoN) */

short lc1(c)                            /* klein und ohne Akzent (0.77), Latin-1 und polnisch Latin-2 */
short c;
{
    static UBYTE f[96] = { 0, 97, 0, 108, 0, 0, 115, 0, 0, 0, 97, 0, 122, 0, 0, 122, 0, 97, 0, 108, 0, 0, 115, 0, 0, 0, 111, 0, 122, 0, 0, 122, 97, 97, 97, 97, 97, 97, 97, 99, 101, 101, 101, 101, 105, 105, 105, 105, 100, 110, 111, 111, 111, 111, 111, 0, 111, 117, 117, 117, 117, 121, 116, 115, 97, 97, 97, 97, 97, 97, 97, 99, 101, 101, 101, 101, 105, 105, 105, 105, 100, 110, 111, 111, 111, 111, 111, 0, 111, 117, 117, 117, 117, 121, 116, 121 };

    c &= 255;
    if (c >= 'A' && c <= 'Z') return c + 32;
    return c >= 0xA0 && f[c - 0xA0] ? f[c - 0xA0] : c;
}

short nmatch(nm, q)                     /* 3 gleich, 2 Anfang, 1 Wortanfang innen, 0 nein */
UBYTE *nm, *q;
{
    short i, k;

    for (i = 0; q[i] && lc1(nm[i]) == lc1(q[i]); i++) ;
    if (!q[i]) return nm[i] ? 2 : 3;
    for (k = 1; nm[k]; k++)
        if (nm[k-1] == ' ' || nm[k-1] == '-' || nm[k-1] == '(')
        {
            for (i = 0; q[i] && lc1(nm[k+i]) == lc1(q[i]); i++) ;
            if (!q[i]) return 1;
        }
    return 0;
}

short num(pp, v, dc)                    /* Zahl lesen; dc: Komma = Dezimalzeichen */
UBYTE **pp;
float *v;
short dc;
{
    UBYTE *p = *pp;
    float f = 0, s = 1, d = 0;
    short got = 0;

    if (*p == '-') s = -1, p++; else if (*p == '+') p++;
    while (*p >= '0' && *p <= '9') f = f * 10 + (*p++ - '0'), got = 1;
    if ((*p == '.' || (dc && *p == ',')) && p[1] >= '0' && p[1] <= '9')
        for (p++, d = 0.1; *p >= '0' && *p <= '9'; p++, d /= 10) f += (*p - '0') * d, got = 1;
    if (!got) return 0;
    *v = f * s; *pp = p;
    return 1;
}

short coords(q, la, lo)                 /* 1 = zwei Koordinaten erkannt */
UBYTE *q;
float *la, *lo;
{
    UBYTE *p = q;
    float v[2], m;
    short h[2], n = 0, dc = 0, c;

    for (p = q; *p; p++) if (*p == ' ' || *p == ';') dc = 1;
    for (p = q; n < 2; n++)
    {
        while (*p == ' ' || *p == ',' || *p == ';') p++;
        if (!num(&p, &v[n], dc)) return 0;
        h[n] = 0;
        if (*p == 0xB0)                 /* Grad Minuten Sekunden */
        {
            p++;
            while (*p == ' ') p++;
            if (num(&p, &m, dc) && *p == '\'') { v[n] += (v[n] < 0 ? -m : m) / 60; p++;
                while (*p == ' ') p++;
                if (num(&p, &m, dc) && *p == '"') { v[n] += (v[n] < 0 ? -m : m) / 3600; p++; } }
        }
        while (*p == ' ') p++;
        c = lc1(*p);
        if (c == 'n' || c == 's') h[n] = 1, p++;
        else if (c == 'e' || c == 'w' || c == lc1(eastC[lang]) || c == lc1(westC[lang]))
        {                               /* Ost/West: E/W immer, sonst je Sprache (O = Ost/Oeste) */
            h[n] = 2, p++;
            if (c == 'w' || (c != 'e' && c == lc1(westC[lang]))) v[n] = -v[n];
        }
        if (c == 's') v[n] = -v[n];
    }
    while (*p == ' ') p++;
    if (*p) return 0;
    if (h[0] == 2 || h[1] == 1) { *la = v[1]; *lo = v[0]; }
    else { *la = v[0]; *lo = v[1]; }
    return *la >= -90 && *la <= 90 && *lo >= -180 && *lo <= 180;
}

double atan2g();

short gotoFind(q)                       /* 1 = Ziel gefunden, Lage + Zoom gesetzt */
UBYTE *q;
{
    short *v, *bv = NULL, k, l, sc, best = 0;
    float la, lo, e;
    UBYTE *s;

    while (*q == ' ') q++;
    for (s = q; *s; s++) ;
    while (s > q && s[-1] == ' ') *--s = 0;
    if (!*q) return 0;
    if (coords(q, &la, &lo))
    {
        latitude = la; longitude = lo;
        checkValues();
        return 1;
    }
    for (v = wbGoto_v; v && v[0] != V_END && best < 3; v += 5)
    {
        k = gtN[v[0]];
        if (!geoN[k] || v[1] <= 0 || v[1] >= geoNames[k]) continue;
        for (l = 0; l < NLANG; l++)
            if ((sc = nmatch((UBYTE *)geoN[k][v[1] + l * geoNames[k]], q)) > best) best = sc, bv = v;
    }
    if (best < 3 && loadPlaces())       /* Orte (0.77): nur wenn besser; bei Gleichstand der groessere */
    {                                   /* 0.81: Orte und Namen blockweise aus der Datei */
        UBYTE *rb, *nb, *r, *br = NULL;
        short *pv, bs = best * 4 + 3, brs[4];
        long k, fr, fn, nr = 0, ri = 0, nl = 0, np = 0, eof = 0, n, Open(), Read(), Seek();

        if ((rb = (UBYTE *)AllocMem(2 * PLCBUF, 0L)))
        {
            nb = rb + PLCBUF;
            fr = Open(plcFile, 1005L); fn = Open(plcFile, 1005L);
            if (fr && fn && Seek(fr, plcRecOff, -1L) >= 0 && Seek(fn, plcNamOff, -1L) >= 0)
            {
                busy(1);
                for (k = 0; k < plcCnt; k++, ri++)
                {
                    if (ri >= nr) { nr = Read(fr, rb, PLCBUF) / 8; ri = 0; if (nr <= 0) break; }
                    if (!eof && nl - np < 512)          /* Namen nachladen, Rest nach vorn */
                    {
                        for (n = 0; n < nl - np; n++) nb[n] = nb[np + n];
                        nl -= np; np = 0;
                        n = Read(fn, nb + nl, PLCBUF - nl);
                        if (n < PLCBUF - nl) eof = 1;
                        if (n > 0) nl += n;
                    }
                    r = rb + ri * 8;
                    if (np + r[7] > nl) break;
                    sc = nmatch(nb + np, q);
                    if (r[6] & 0x80 && (l = nmatch(nb + np + strlen((char *)nb + np) + 1, q)) > sc) sc = l;
                    if (sc && (sc = sc * 4 + 3 - (r[6] & 3)) > bs)
                        bs = sc, br = (UBYTE *)brs, CopyMem(r, br, 8L);
                    np += r[7];
                }
                busy(0);
            }
            if (fr) Close(fr);
            if (fn) Close(fn);
            FreeMem(rb, 2 * PLCBUF);
        }
        if (br)
        {
            pv = (short *)br;
            latitude = atan2g(-(double)pv[1], (double)isqrt((long)pv[0] * pv[0] + (long)pv[2] * pv[2])) * 180 / pi;
            longitude = atan2g((double)pv[0], (double)pv[2]) * 180 / pi;
            for (e = startR, k = 0; k < 6 + (br[6] & 3); k++) e *= zoomQ();   /* F7..F10 */
            radius = e > maxRadius ? maxRadius : (short)e;
            checkValues();
            return 1;
        }
    }
    if (!bv) return 0;
    latitude = bv[2] / 100.0; longitude = bv[3] / 100.0;
    e = bv[4] / 10.0;                   /* Ausdehnung: passt etwa in 80 % der Bildhoehe */
    la = e >= 60 ? startR : startR * 1.02 / sin(e * pi / 180);
    radius = la < startR ? startR : la > maxRadius ? maxRadius : (short)la;
    checkValues();
    return 1;
}

short goTo()
{
    struct Screen *scr = Fenster->WScreen;
    struct NewWindow nw;
    struct Window *w;
    struct IntuiMessage *m;
    short fh = scr->RastPort.TxHeight, ww = 380, wh, ok = 0, done = 0, gw, gh;
    ULONG cl;

    gw = ww - 28; gh = fh;
    gotoG.LeftEdge = 14; gotoG.TopEdge = scr->WBorTop + fh + 1 + 6; gotoG.Width = gw; gotoG.Height = gh;
    gotoXY[0] = 0; gotoXY[1] = 0; gotoXY[2] = gw + 5; gotoXY[3] = 0; gotoXY[4] = gw + 5; gotoXY[5] = gh + 3;
    gotoXY[6] = 0; gotoXY[7] = gh + 3; gotoXY[8] = 0; gotoXY[9] = 0;
    wh = gotoG.TopEdge + gh + 8;
    gotoBuf[0] = 0; gotoSI.BufferPos = gotoSI.DispPos = 0;   /* leeres Feld */
    memset(&nw, 0, sizeof(nw));
    nw.LeftEdge = (scr->Width - ww) / 2; nw.TopEdge = (scr->Height - wh) / 2;
    nw.Width = ww; nw.Height = wh; nw.DetailPen = 0; nw.BlockPen = 1;
    nw.IDCMPFlags = GADGETUP | CLOSEWINDOW;
    nw.Flags = WINDOWDRAG | WINDOWDEPTH | WINDOWCLOSE | ACTIVATE | SMART_REFRESH | NOCAREREFRESH;
    nw.FirstGadget = &gotoG;
    nw.Title = (UBYTE *)T(M_GOTO);
    if ((gw = TextLength(&scr->RastPort, T(M_GOTO), (long)strlen(T(M_GOTO))) + 90) > ww)   /* Titel passt */
    {
        ww = gw; gotoG.Width = gw = ww - 28;
        gotoXY[2] = gotoXY[4] = gw + 5;
        nw.Width = ww; nw.LeftEdge = (scr->Width - ww) / 2;
    }
    nw.Screen = Bildschirm; nw.Type = Bildschirm ? CUSTOMSCREEN : WBENCHSCREEN;
    if (!(w = OpenWindow(&nw))) return 0;
    if (IntuitionBase->LibNode.lib_Version >= 36) ActivateGadget(&gotoG, w, NULL);
    while (!done)
    {
        WaitPort(w->UserPort);
        while (m = (struct IntuiMessage *)GetMsg(w->UserPort))
        {
            cl = m->Class; ReplyMsg((struct Message *)m);
            if (cl == GADGETUP) done = ok = 1;
            if (cl == CLOSEWINDOW) done = 1;
        }
    }
    CloseWindow(w);
    if (!ok || !gotoBuf[0]) return 0;
    if (gotoFind(gotoBuf)) return 1;
    DisplayBeep(Bildschirm);
    showMsg(T(M_NOTFOUND));
    return 0;
}

ULONG splashT;
short splashOn;

ULONG ticks()                           /* 1/50 s seit Mitternacht */
{
    struct DateStamp ds;

    DateStamp(&ds);
    return (ULONG)ds.ds_Minute * 3000 + ds.ds_Tick;
}

/* globe75: Startbild PROGDIR:Backgrounds/SplashS.gls (724x566) bzw. SplashL.gls (1152x864) mit
   eigener 256-Farben-Palette (mksplash.py, "GLS8"), direkt auf den Schirm; Mischtabellen fuer den
   kantengeglaetteten Titel (Weiss) und seinen Schatten. */
static char splFile[] = "PROGDIR:Backgrounds/SplashS.gls", splFileL[] = "PROGDIR:Backgrounds/SplashL.gls";
static UBYTE *splTab;                   /* 15 x 256 Richtung Weiss, 15 x 256 Richtung Schwarz */

short loadSplash()
{
    long fh, f2, Open(), Read(), s, r, sw, sh;
    UBYTE hdr[8], *row = NULL, *line = NULL, *pr = NULL;
    UWORD *cmap = NULL;
    short i, y, sy, ox, oy, w = 0, ok = 0, good;

    if (!(fh = Open(splFile, 1005L))) return 0;
    good = Read(fh, hdr, 8L) == 8 && hdr[0] == 'G' && hdr[1] == 'L' && hdr[2] == 'S' && hdr[3] == '8';
    if (good && (((hdr[4] << 8) | hdr[5]) < screenSizeX || ((hdr[6] << 8) | hdr[7]) < screenSizeY) &&
        (f2 = Open(splFileL, 1005L)))
    {
        Close(fh); fh = f2;
        good = Read(fh, hdr, 8L) == 8 && hdr[0] == 'G' && hdr[1] == 'L' && hdr[2] == 'S' && hdr[3] == '8';
    }
    if (good)
    {
        short h;

        w = (hdr[4] << 8) | hdr[5]; h = (hdr[6] << 8) | hdr[7];
        s = ((long)screenSizeX << 16) / w; r = ((long)screenSizeY << 16) / h;
        if (r > s) s = r;
        if (s < 0x10000L) s = 0x10000L; else s++;
        sw = (w * s) >> 16; sh = (h * s) >> 16;
        ox = (sw - screenSizeX) / 2; oy = (sh - screenSizeY) / 2;
        if ((pr = (UBYTE *)AllocMem(768L, 0L)) && Read(fh, pr, 768L) == 768 &&
            (splTab = (UBYTE *)AllocMem(7680L, 0L)) && Read(fh, splTab, 7680L) == 7680 &&
            (row = (UBYTE *)AllocMem((long)w + 16, 0L)) &&
            (s == 0x10000L || ((line = (UBYTE *)AllocMem(screenSizeX + 16L, 0L)) &&
                               (cmap = (UWORD *)AllocMem(screenSizeX * 2L, 0L)))))
        {
            for (i = 0; i < 768; i++) pal32[1 + i] = pr[i] * 0x01010101L;
            for (i = 0; i < 9; i++) pal32[1 + 3 * 17 + i] = ptrRGB[i];
            pal32[0] = 256L << 16; pal32[1 + 768] = 0;
            LoadRGB32(&Bildschirm->ViewPort, pal32);
            if (cmap) for (i = 0; i < screenSizeX; i++) cmap[i] = ((long)(i + ox) << 16) / s;
            rp->Mask = 0xFF;
            for (y = 0, sy = -1; y < screenSizeY; y++)
            {
                r = ((long)(y + oy) << 16) / s;
                while (sy < r && Read(fh, row, (long)w) == w) sy++;
                if (sy < r) break;
                if (cmap)
                {
                    for (i = 0; i < screenSizeX; i++) line[i] = row[cmap[i]];
                    writeLine(0, y, screenSizeX, line);
                }
                else writeLine(0, y, screenSizeX, row + ox);
            }
            ok = y == screenSizeY;
            rp->Mask = 0x03;
        }
    }
    if (cmap) FreeMem(cmap, screenSizeX * 2L);
    if (line) FreeMem(line, screenSizeX + 16L);
    if (row) FreeMem(row, (long)w + 16);
    if (pr) FreeMem(pr, 768L);
    Close(fh);
    if (!ok && splTab) FreeMem(splTab, 7680L), splTab = NULL;
    return ok;
}

void drawTitle()                        /* "Amiga Globe" kantengeglaettet mit weichem Schatten (globe75) */
{
    short v, tw, th, bpr, x, y, i, j, sx = 3, sy, a, w, hh;
    UBYTE *m, *L = shLine, c;

    v = screenSizeX < 600 ? 2 : aspY < 192 ? 1 : 0;
    tw = titleDim[v][0]; th = titleDim[v][1]; bpr = titleDim[v][2]; m = titleA[v];
    sy = YS(3); if (sy < 1) sy = 1;
    x = centerX - tw / 2; y = centerY - th / 2;
    w = tw + sx; hh = th + sy;
    rp->Mask = 0xFF;
#define TA(i, j) ((m[(j) * bpr + ((i) >> 1)] >> (((i) & 1) ? 0 : 4)) & 15)
    for (j = 0; j < hh; j++)
    {
        if (y + j < 0 || y + j >= screenSizeY) continue;
        ReadPixelLine8(rp, (long)x, (long)(y + j), (long)w, L, &shRP);
        for (i = 0; i < w; i++)
        {
            c = L[i];
            if (splTab)
            {
                if (i >= sx && j >= sy && (a = TA(i - sx, j - sy))) c = splTab[3840 + (a - 1) * 256 + c];
                if (i < tw && j < th && (a = TA(i, j))) c = splTab[(a - 1) * 256 + c];
            }
            else                        /* ohne Startbild: Schwelle, Globus-Palette */
            {
                if (i >= sx && j >= sy && TA(i - sx, j - sy) >= 8) c = pens[0];
                if (i < tw && j < th && TA(i, j) >= 8) c = pens[3] + 8;
            }
            L[i] = c;
        }
        writeLine(x, y + j, w, L);
    }
#undef TA
    rp->Mask = 0x03;
}

void splash()                           /* Startbild (globe75): erst das Bild, dann der Titel */
{
    if (!shade256) return;
    if (AvailMem(MEMF_FAST) < 2097152L) return;   /* 0.81: wenig RAM -> ohne Startbild */
    busy(1);
    loadSplash();
    drawTitle();
    busy(0);
    splashT = ticks(); splashOn = 1;    /* Titel mindestens 2 s */
}

void splashEnd()                        /* Startbild mind. 2 s, dann Bildschirm leer */
{
    long d;

    if (!splashOn) return;
    d = 100 - (long)(ticks() - splashT);
    if (d > 0 && d <= 100) Delay(d);
    rp->Mask = 0xFF; SetRast(rp, 0L); rp->Mask = 0x03;
    if (splTab) FreeMem(splTab, 7680L), splTab = NULL;
    splashOn = 0;
}

void fatal(s1, s2)                      /* 0.81: Schirm zu, Meldung auf der Workbench, Ende */
char *s1, *s2;
{
    static struct IntuiText g2 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 17, NULL, NULL, NULL };
    static struct IntuiText g1 = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, 12, 6, NULL, NULL, &g2 };
    static struct IntuiText ok = { AUTOFRONTPEN, AUTOBACKPEN, AUTODRAWMODE, AUTOLEFTEDGE,
                                   AUTOTOPEDGE, NULL, (UBYTE *)"Quit", NULL };
    void closeDisplay();

    g1.IText = (UBYTE *)s1; g2.IText = (UBYTE *)s2;
    if (Fenster) closeDisplay();
    AutoRequest(NULL, &g1, NULL, &ok, 0L, 0L, 420L, 72L);
    cleanup();
    exit(20);
}

#define NOMEM1 "Amiga Globe: not enough memory"
#define NOMEM2 "needs 2 MB Chip RAM and 5.5 MB Fast RAM"

void closeWindow()
{
   cleanup();                              /* alles schließen   */
   exit(TRUE);                             /* Ausgang           */
}

checkValues()
{
   if(longitude > 180) longitude = longitude -360; if(longitude < -180) longitude = longitude +360;
   if(latitude > 90) latitude = 90; if(latitude < -90) latitude = -90;
   if (radius < 66) radius = 66; if (radius > maxRadius) radius = maxRadius;
}

char *seaName()                         /* Meer unter dem Fadenkreuz (= Bildmitte) */
{
    short *v = wbSea_v, n, k, i, j, in;
    long x, y, xi, yi, xj, yj;

    if (!v || !wbSea_n) return "";
    x = (long)(longitude * 100); y = (long)(latitude * 100);
    while ((n = *v++) != 0)
    {
        k = *v++;
        for (i = 0, j = n - 1, in = 0; i < n; j = i++)
        {
            xi = v[2*i]; yi = v[2*i+1]; xj = v[2*j]; yj = v[2*j+1];
            if ((yi > y) != (yj > y) && x < xi + (xj - xi) * (y - yi) / (yj - yi)) in ^= 1;
        }
        if (in) return wbSea_n[k];
        v += 2*n;
    }
    return "";
}

char *placeName()                       /* "See/Land", "Insel/Land", Land oder Meer */
{
    static char buf[100];
    char *a = "", *b = hitName;

    if (hitCity && wbCities_n && wbCities_n[hitCity][0]) a = wbCities_n[hitCity];   /* globe71 */
    else if (hitPlc && hitPlc[0]) a = hitPlc;                                      /* Ort (0.77) */
    else if (hitLakeId > 0 && wbLakeNames_n && wbLakeNames_n[hitLakeId][0]) a = wbLakeNames_n[hitLakeId];
    else if (hitIsl[0]) a = hitIsl;
    if (!a[0]) return b[0] ? b : seaName();
    if (!b[0]) return a;
    strcpy(buf, a); strcat(buf, "/"); strncat(buf, b, 98 - strlen(buf));
    return buf;
}

writeScreenText()
{
     if (imgMode) rp->Mask = 0xFF;      /* ueber dem Bild: alle Planes */
     else if (landOn) rp->Mask = 0x83;  /* Landfarben: Plane 7 mit */
     if (nameDirty)                       /* Land unter dem Fadenkreuz */
     {
         char *s = msgOn ? msgText : placeName();
         short n = strlen(s), w, y0 = screenSizeY-safeB-17 - rp->TxBaseline;
         USHORT fl = rp->Flags;

         {                                /* Platz zwischen Position und Uhr */
             short a = centerX - (safeL + 14 + 16*8 + 8), b = (screenSizeX - safeR - 78 - 8) - centerX;
             long av = 2L * (a < b ? a : b);

             while (n > 0 && TextLength(rp, s, (long)n) > av) n--;
         }
         w = TextLength(rp, s, (long)n);
         if (nameW)                       /* alten Namen loeschen */
         {
             short ex0 = centerX - nameW/2 - 1, ex1 = centerX + nameW/2 + 1;

             if (ex0 < 0) ex0 = 0;
             if (ex1 > screenSizeX - 1) ex1 = screenSizeX - 1;
             if (imgMode && imgReady && !zoomCull && y0 > centerY + YS(radius) + 2)
                 BltBitMapRastPort(&imgBM, (long)ex0, (long)y0, rp, (long)ex0, (long)y0,
                                   (long)(ex1 - ex0 + 1), (long)rp->TxHeight, 0xC0L);   /* Bild zurueck */
             else
             {
                 SetAPen(rp, pens[0]);
                 rp->Flags &= ~AREAOUTLINE;   /* RectFill ohne Rahmen */
                 RectFill(rp, (long)ex0, (long)y0, (long)ex1, (long)(y0 + rp->TxHeight - 1));
                 rp->Flags = fl;
             }
         }
         nameW = w;
         SetAPen(rp, pens[3]);
         Move(rp, centerX - w/2, screenSizeY-safeB-17);
         Text(rp, s, (long)n);
         nameDirty = 0;
     }
     
     GetTime();
     Move(rp, screenSizeX-safeR-78, screenSizeY-safeB-17);
     Text(rp, &timeBuffer[0],8L);
     
     if(longitude > 0) longLabel = eastC[lang]; if(latitude > 0) latLabel = 'N';
     if(longitude < 0) longLabel = westC[lang]; if(latitude < 0) latLabel = 'S';
     if(longitude == 0 || longitude ==180 || longitude == -180) longLabel = ' '; 
     if(latitude == 0) latLabel = ' ';
     
     if (radius >= 1000)                  /* grosser Zoom: Grad und Minuten */
     {
         long a = (long)((longitude < 0 ? -longitude : longitude) * 60 + 0.5),
              b = (long)((latitude < 0 ? -latitude : latitude) * 60 + 0.5);
         sprintf(screenText,"%03ld°%02ld'%c/%02ld°%02ld'%c",
                 a / 60, a % 60, longLabel, b / 60, b % 60, latLabel);
     }
     else
     sprintf(screenText,"%03i°%c/%02i°%c",
                                             abs((int)longitude),longLabel,abs((int)latitude),latLabel);
     {   short i, j;                     /* Leerzeichen entfernen, hinten auffuellen */
         for (i = j = 0; screenText[i]; i++)
             if (screenText[i] != ' ') screenText[j++] = screenText[i];
         while (j < (radius >= 1000 ? 16 : 12)) screenText[j++] = ' ';
         screenText[j] = 0;
     }
     Move(rp, safeL+14, screenSizeY-safeB-17);
     Text(rp, &screenText[0], radius >= 1000 ? 16L : 12L); 
     
     if (imgMode || landOn) rp->Mask = 0x03;
}

void initDisplay()                      /* nach openDisplay(): Menues, Groessen, Puffer */
{
    short i;

    makeL2();                  /* polnische Schrift aus der Fensterschrift (globe76) */
    setupMenus();
    rp = Fenster->RPort;
    langFont();
    screenSizeX = Fenster->Width; screenSizeY = Fenster->Height;
    centerX = safeL + (screenSizeX - safeL - safeR)/2;   /* Mitte des sichtbaren Bereichs */
    centerY = screenSizeY/2;
    aspY = 256;
    if (Bildschirm && GfxBase->LibNode.lib_Version >= 36)   /* Pixel nicht quadratisch? (globe71) */
    {
        struct DisplayInfo di;
        long a;

        if (GetDisplayInfoData(NULL, (APTR)&di, (long)sizeof(di), DTAG_DISP,
                               GetVPModeID(&Bildschirm->ViewPort)) && di.Resolution.x > 0 && di.Resolution.y > 0)
        {
            a = 256L * di.Resolution.x / di.Resolution.y;
            if (a >= 64 && a <= 1024 && (a < 240 || a > 272)) aspY = a;
        }
    }
    radius = startR = (long)YV(screenSizeY) * 200 / 512;     /* Globus passend zur Bildhoehe */
    if (lvN[NLVL - 1]) maxRadius = topR();                   /* F12 haengt vom Bildschirm ab (0.80) */
    
     tmpRasX = screenSizeX + 32; tmpRasY = screenSizeY + 2;   /* Clip -1..Breite */
     workspace = (PLANEPTR)AllocRaster(tmpRasX,tmpRasY); 
   
    if (!workspace) fatal(NOMEM1, NOMEM2);     /* 0.81: saubere Meldung */

    InitTmpRas (&myTmpRas, workspace, RASSIZE (tmpRasX,tmpRasY)); 
    rp->TmpRas = &myTmpRas;         /* In den RastPort einbinden */ 
    areaMax = GfxBase->LibNode.lib_Version >= 47 ? AREAVECS : 8000;
    InitArea (&myAreaInfo,&areaArray[0],(long)areaMax); 
    rp->AreaInfo = &myAreaInfo;     /* In den RastPort einbinden */
    if (Bildschirm)            /* eigener Screen: Weiss auf Stift 1 = Menuefarbe */
        { pens[1] = 3; pens[3] = 1; }
    shade256 = initShade();    /* AGA-Screen mit 8 Planes: 256 Farben */
    if (shade256) initGmt();
    else                       /* 4 Farben: nur Sterne, keine Effekte/Bilder */
    {
        OffMenu(Fenster, (long)(1 | (5 << 5) | (31 << 11)));    /* View/Day/Night */
        for (i = 0; i < 2; i++)                               /* Effects (ohne Ekliptik) */
            OffMenu(Fenster, (long)(2 | (i << 5) | (31 << 11)));
        OffMenu(Fenster, (long)(4 | (3 << 5) | (31 << 11)));    /* Milky Way */
        OffMenu(Fenster, (long)(1 | (10 << 5) | (31 << 11)));   /* Landfarben */
    }
    if (!Bildschirm)           /* Clouds, Save Image: nur eigener Schirm */
    {
        OffMenu(Fenster, (long)(1 | (6 << 5) | (31 << 11)));
        OffMenu(Fenster, (long)(0 | (2 << 5) | (31 << 11)));
        OffMenu(Fenster, (long)(0 | (3 << 5) | (31 << 11)));    /* Bildschirmmodus */
    }
    setPalette(scheme);        /* Workbench: Farben leihen */
}

void closeDisplay()                     /* Schirm schliessen, Geodaten bleiben (globe70) */
{
    struct Message *m;

    if (menuOn) ClearMenuStrip(Fenster), menuOn = 0;
    releasePens();
    if (shade256) freeShade(), shade256 = 0;
    freeClouds(); showClouds = 0;
    freeImage(); imgMode = 0; bgColor = 0;
    landOn = 0; isRTG = 0;
    scheme = order[0]; sR = -1;
    if (workspace) FreeRaster(workspace, tmpRasX, tmpRasY), workspace = NULL;
    while (m = GetMsg(Fenster->UserPort)) ReplyMsg(m);
    if (baseFont) SetFont(Fenster->RPort, baseFont);
    baseFont = NULL;
    CloseWindow(Fenster); Fenster = NULL;
    freeL2();
    CloseScreen(Bildschirm); Bildschirm = NULL;
}

/* Filter fuer den Requester (globe71): nur Modi bis 8 Bit (RTG-Hi/Truecolor fallen weg) */
ULONG smFilter(register struct Hook *h __asm("a0"), register APTR req __asm("a2"), register ULONG id __asm("a1"))
{
    struct DimensionInfo dm;

    return GetDisplayInfoData(NULL, (APTR)&dm, (long)sizeof(dm), DTAG_DIMS, id) && dm.MaxDepth <= 8;
}
static struct Hook smHook = { { NULL, NULL }, (ULONG (*)())smFilter, NULL, NULL };

short screenMode()                      /* ASL-Requester, Schirm im neuen Modus neu oeffnen */
{
    static ULONG tags[] = { 0x80080001L, 0L, 0x80080002L, 0L, 0x80080064L, 0L,
        0x80080072L, 0L, 0x80080073L, 0x100EL /*DIPF_IS_DUALPF, PF2PRI, HAM, EXTRAHALFBRITE*/,
        0x80080074L, 320L, 0x80080076L, 200L, 0x8008002BL, 1L,
        0x80080079L, 8L /*MaxDepth*/, 0x80080078L, 1L /*MinDepth*/,
        0x8008007AL, (ULONG)&smHook /*FilterFunc: RTG nur 8 Bit*/, 0L };
    APTR AllocAslRequest(), req;
    ULONG id = 0, old = modeID;
    char buf[500];
    float lat = latitude, lon = longitude, rr = (float)radius / startR;
    short ok = 0;

    if (!Bildschirm || !(AslBase = OpenLibrary("asl.library", 38L))) { DisplayBeep(0L); return 0; }
    tags[1] = (ULONG)T(M_SCRMODE); tags[3] = (ULONG)Fenster;
    tags[5] = GetVPModeID(&Bildschirm->ViewPort);
    tags[19] = shade256 ? 8L : 1L;                  /* 256 Farben: nur Modi mit 8 Bit */
    if (req = AllocAslRequest(2L, tags))            /* ASL_ScreenModeRequest */
    {
        if (AslRequest(req, 0L)) id = *(ULONG *)req, ok = 1;   /* sm_DisplayID */
        FreeAslRequest(req);
    }
    CloseLibrary(AslBase);
    if (!ok || id == tags[5]) return 0;
    settingsText(buf);
    closeDisplay();
    modeID = id;
    if (!openDisplay())
    {
        modeID = old;
        if (!openDisplay()) { cleanup(); exit(20); }
    }
    initDisplay();
    applySettings(buf);
    latitude = lat; longitude = lon; setRadius((long)(startR * rr));
    checkValues();
    return 1;
}

main()
{
    ULONG MessageClass;
    USHORT code = 0;
    short i;
    
    USHORT qual = 0, zoomDrag = 0;
    struct Message *GetMsg();


    NewWindowStructure1.Flags &= ~RMBTRAP;          /* rechte Taste = Menue */
    NewWindowStructure1.IDCMPFlags |= MENUPICK;
    modeID = readModeID();     /* Bildschirmmodus aus globe.settings (globe70) */
    openlibs();
    if (!((*(struct ExecBase **)4L)->AttnFlags & AFF_68020))       /* 0.81: nur 68020+ */
        fatal("Amiga Globe needs a 68020 or better", "(68000 and 68010 are not supported)");
    initDisplay();
    splash();                  /* Startbild, waehrend die Karte laedt (globe72) */
    if (!loadGeo())
    {
        if (geoMem) fatal(NOMEM1, NOMEM2);
        fatal("Amiga Globe: cannot load", "Geodata/World0.geo missing");
    }
    initGrid();
    initLod();              /* Detailstufen 1/2 vorhanden? */
    keyItem(1, 1);             /* Startwert: Grenzen aus (Tag/Nacht, Wolken aus, Hintergrund schwarz) */
    splashEnd();
    if (shade256) keyItem(4, 3);   /* Vorgabe Milchstrasse (0.76), sonst schwarz */
    loadSettings();            /* PROGDIR:globe.settings */
    if (!imgMode) freeImage(); /* Bild nur fuer den Start geladen */
    setPalette(scheme);        /* Landfarben brauchen die Geodaten */
    
    redraw = 1;

FOREVER
     {        
     
     writeScreenText();
          
     if(redraw==0) 
     {
     
     /* WaitPort(Fenster->UserPort); */
     }
     
     message = (struct IntuiMessage *)GetMsg(Fenster->UserPort) ; 
           
     if (message)
        {
        MessageClass = message->Class;
        code = message->Code;
        qual = message->Qualifier;
        ReplyMsg(message);
               
        switch (MessageClass)
            {
            case CLOSEWINDOW : closeWindow(); break;
            /* case NEWSIZE : resizeWindow(); drawCross(); */
            case RAWKEY : if (rawKey(code, qual)) redraw = 1; break;
            case MENUPICK : if (menuPick(code)) redraw = 1; code = 0; break;
            case NEWSIZE : redraw = 1; break;
            }
            if (code == SELECTDOWN && Fenster->MouseX - safeL < 10 && Fenster->MouseY - safeT < 10) ende(); 
            if (code == MENUDOWN) mouseYold = Fenster->MouseY;
            if (code == SELECTDOWN) 
            {   
                mouseXold = Fenster->MouseX ; mouseYold = Fenster->MouseY;
                zoomDrag = (qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) != 0;
            }
            if (code == SELECTUP && zoomDrag)         /* Shift + Ziehen = Zoom */
            {
                mouseYnew = Fenster->MouseY;
                setRadius((long)radius + (long)((mouseYold-mouseYnew)*((float)radius/200)));
                checkValues();
                draw_everything(); redraw = 0;
            }
            else if (code == SELECTUP)          /* Klick: Punkt in die Mitte (globe66; Ziehen aus) */
            {
                if (clickCenter(Fenster->MouseX, Fenster->MouseY)) { draw_everything(); redraw = 0; }
            }
             if (code == MENUUP) 
            { 
                mouseYnew = Fenster->MouseY;
                setRadius((long)radius + (long)((mouseYold-mouseYnew)*((float)radius/200)));
                checkValues();
                draw_everything(); redraw = 0;
            }
        } 

       /* printf("Message: %i Code: %i\n",message,code); */
        
        if (message==0 && redraw == 1 && code != SELECTDOWN && code != SELECTUP && 
                        code != MENUDOWN && code!= MENUUP) 
                        { 
                        draw_everything(); redraw = 0; 
                        } 
        else if (message == 0 && dayNight && sunStamp >= 0 &&
                 MagicTime.ds_Days * 1440L + MagicTime.ds_Minute - sunStamp >= 4)
                        draw_everything();    /* Sonne weitergewandert */
        else if (message == 0) Delay(2);   /* CPU freigeben (40 ms) */
             
        /* msg = 0, wenn keine weiteren Nachrichten */ 
        
     }
}