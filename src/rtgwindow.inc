/* rtgwindow.inc - wie workbench.inc, Fenster aber per OpenWindowTagList (globe50) */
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
struct RastPort *rp;
struct ViewPort *vp;

int iter;

struct NewWindow NewWindowStructure1 = {
	0,0,	                              /* window XY origin relative to TopLeft of screen */
	1280,1024,                            /* window width and height */
	0,1,	                              /* detail and block pens */
	MOUSEBUTTONS | RAWKEY | CLOSEWINDOW | NEWSIZE,   /* IDCMP flags */
	BORDERLESS+ACTIVATE+NOCAREREFRESH+RMBTRAP,    /* other window flags */
	NULL,                                 /* first gadget in gadget list */
	NULL,                                 /* custom CHECKMARK imagery */
	(UBYTE *)"Amiga Globe",               /* window title */
	NULL,                                 /* custom screen pointer */
	NULL,                                 /* custom bitmap */
	300,300,                              /* minimum width and height */
	-1,-1,	                              /* maximum width and height */
	WBENCHSCREEN	                      /* destination screen type */
};

ULONG modeID;                   /* nur Vollbild (globe70) */
short openDisplay() { return 0; }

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

	/* ab OS 2.0 mit Tags: passt sich der Workbench-Groesse an (AutoAdjust),
	   ab OS 3.0 Menues im neuen Look; sonst klassisch per NewWindow */
	if (IntuitionBase->LibNode.lib_Version >= 36)
	{
	    static ULONG tags[] = {
	        WA_Left, 0, WA_Top, 0, WA_Width, 0, WA_Height, 0,
	        WA_IDCMP, 0, WA_Flags, 0, WA_Title, 0,
	        WA_PubScreen, 0,                 /* Standard-Schirm (Workbench) */
	        WA_Dummy + 0x2D, TRUE,           /* WA_AutoAdjust */
	        WA_Dummy + 0x30, TRUE,           /* WA_NewLookMenus (V39) */
	        TAG_DONE };
	    struct Window *OpenWindowTagList();

	    tags[5] = NewWindowStructure1.Width;  tags[7] = NewWindowStructure1.Height;
	    tags[9] = NewWindowStructure1.IDCMPFlags;
	    tags[11] = NewWindowStructure1.Flags;
	    tags[13] = (ULONG)NewWindowStructure1.Title;
	    Fenster = OpenWindowTagList(0L, tags);
	}
	else Fenster = (struct Window *)OpenWindow(&NewWindowStructure1);
	if (Fenster == NULL)
	{
		CloseLibrary(GfxBase);
		CloseLibrary(IntuitionBase);
			  printf("Fenster öffnen nicht möglich\n");
		Exit(FALSE);
	}

 
   
  
}