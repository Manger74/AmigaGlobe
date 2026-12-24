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

A rotating globe of the Earth.

Programs
--------
globe            full screen (AGA/RTG: 256 colours), 68020 or better
globe_fpu        the same for 68020+ with FPU (68881/68882/68040/68060)
globeRTG         own RTG screen, 256 colours, size of the Workbench
globeRTG_fpu     the same for 68020+ with FPU

Installation
------------
amigaglobe83.lha contains the drawer Globe83. Unpack it anywhere, e.g.
"lha x amigaglobe83.lha Work:". The programs can be started directly
from this drawer, installing is not necessary.

Install (English) or Installieren (German) copies the globe into a new
drawer "AmigaGlobe" (the place can be chosen). The installer checks the
CPU (68020 or better) and the Kickstart (3.1 or better), warns without
AGA chipset, with too little memory or too little free space (about
45 MB), suggests globe or globe_fpu to match the CPU and adds the RTG
version if Picasso96 is installed. It needs the Commodore Installer
(C:Installer, part of AmigaOS 3.1 and later).

The hard disk image Globe83.hdf (volume "Globe", for emulators and FPGA
Amigas) boots into a menu: 1 = full screen 68020, 2 = full screen FPU,
0 = exit.

Minimum requirements
--------------------
CPU          68020 or better (68000 and 68010 are not supported);
             globe runs without FPU, the _fpu programs need
             68881/68882/68040/68060
Kickstart    3.1 or better (tested with 3.1 and 3.2)
Chipset      AGA, or a graphics card with an 8-bit RTG screen
Chip RAM     2 MB
Fast RAM     5.5 MB (8 MB recommended)
             The globe also starts with 4 MB Fast RAM, but then not
             everything fits at the same time (clouds, places, city
             lights, motorways and the detail levels): parts that are
             not visible are freed, if necessary a coarser level is
             drawn.
Hard disk    about 45 MB with all detail levels

With less than about 2 MB free Fast RAM the start picture is left out.
If the memory is not enough for the map, the screen closes and a
requester on the Workbench says "not enough memory" (before, the
program seemed to hang on a bare A1200).

Kickstart 3.1: up to 0.80 the globe crashed there while drawing the
countries. graphics.library before 3.2 computes the buffer layout of
InitArea with 16 bits, so with large buffers the flags overwrite the
vectors. Since 0.81 the buffer is smaller before 3.2 and large maps are
filled in several parts.

Mouse
-----
Left button, click            the clicked point jumps to the centre
                              (also on the sea; dragging no longer
                              rotates)
Shift + left button, drag     zoom
Right button                  menu
                              (Language: nine languages, see below;
                              the choice is kept by Save Settings)
Box in the top left corner    quit

Keys
----
Cursor keys                   rotate (10 degrees at the start size;
                              the step gets smaller when zoomed in,
                              so the picture always moves by about
                              the same distance)
Shift + cursor/keypad         rotate in a tenth of that step
F1 ... F10                    zoom levels: F1 = start size,
                              F10 = radius 16000 (about 0.4 km per pixel)
Shift + F9 / F10              F11 / F12: radius 22,600 and about 32,000
                              (0.28 / 0.2 km per pixel; on a PC keyboard
                              also F11 / F12)
Keypad 8 / 2 / 4 / 6          rotate up / down / left / right
Keypad 7 / 9 / 1 / 3          rotate diagonally
Keypad 5, keypad +, Ö         zoom in  (10 % per step)
Keypad 0, keypad -, Ä         zoom out
                              (US keyboard: ; and ' instead of Ö and Ä)
Hold a key to keep rotating or zooming: a quick preview is
drawn while the key is held, the full globe when it is released.

M    Meridians    on/off
B    Borders      on/off
O    Outline      on/off
G    Grid         on/off
A    Axis         on/off
N    Day/Night    on/off   (*)
C    Clouds       on/off   (full screen only)
L    Lakes        on/off
R    Rivers       on/off
T    Cities       on/off
V    Land Colors  on/off   (*)
W    Motorways    on/off
S    Shading      on/off   (*)
H    Highlight    on/off   (*)
E    Ecliptic     on/off   (Earth's axis tilted as seen from the Sun's plane)

1    colour scheme Default
2    colour scheme Classic
3    colour scheme Atlas
4    colour scheme Marine

5    background Black
6    background Dark Blue
7    background White
8    background Milky Way  (*)

0    benchmark: draws the globe 3 times as it is and shows the
     frames per second at the bottom centre (until the next redraw)
Right Amiga + G   Go to... (place or coordinates)
Esc  quit (also Right Amiga + Q)

(*) full screen with 256 colours only (AGA or 8-bit RTG screen).

Every key does the same as its menu item, including the check mark.
Keys of disabled menu items do nothing. Keys without a function do
not redraw the globe. The menus show the key next to each item,
e.g. "Meridians (M)".

Start
-----
At the start (256 colours only) the Milky Way picture is shown in 256
colours with its own palette (SplashS.gls, on screens larger than
724x566 SplashL.gls in its original size 1152x864, enlarged if the
screen is larger still). When the picture is complete, the title
"Amiga Globe" appears, anti-aliased with a soft shadow. The picture
stays on screen while the map loads, for at least 2 seconds. After that
the background set in the settings is used. On screens larger than
724x566 the Milky Way background is loaded in its original size too
(MilkyWayL.glbg).

While a key is held, the quick preview shows the globe in its sea
colour with dotted outlines.

Without globe.settings the program starts with: Day/Night off, Clouds
off, background Milky Way (black without 256 colours), Borders off,
Lakes off, Rivers off, Cities off, Land Colors off, Motorways off,
Ecliptic off.

Stars are always drawn on the black, dark blue and white backgrounds
(on white they cannot be seen), never on the Milky Way picture; there
is no Stars switch any more (key 9 and the menu item are gone).

The edge of the globe is anti-aliased again (always on, 256 colours
only); the night side now covers the edge completely.

From radius 1000 on, the position bottom left shows degrees and
minutes (e.g. 016°49'E/47°50'N). When the globe fills the whole
screen, the background (Milky Way, stars) is not drawn.

Ecliptic
--------
Effects -> Ecliptic (key E, off by default) turns the picture so that
the north pole of the ecliptic (the plane of the Earth's orbit) points
up - the Earth as seen in space. The tilt follows the position of the
Sun: in December the North Pole leans away from the Sun, in June towards
it; looking at the equator, the day/night line is then vertical. The
angle changes with the view, the time of day and the season and is
23.4 degrees at most when looking at the equator. The point in the
centre stays the same; only the picture turns around it. When the
switch is off, north is up.

City lights
-----------
With Day/Night (key N) the night side shows city lights: soft warm
points in one subdued colour, thinned out towards the edge of the
globe, not on coasts, lines and clouds, taken from NASA's Black Marble 2016 picture
(3 km, public domain). The closer you zoom, the finer the grid (48, 24,
12 and 6 km). The lights switch on and off together with Day/Night;
there is no separate switch. Only with 256 colours.

Settings
--------
Menu Amiga Globe -> Save Settings stores the colour scheme, the
background, the language and all View and Effects switches
in the file globe.settings next to the program. They are loaded at every start.
The volume must not be write-protected; otherwise the bottom line
shows "Disk is write-protected" and nothing is saved. To go back to the
defaults, delete globe.settings.

Save Image
----------
Menu Amiga Globe -> Save Image saves the screen (without menu bar and
mouse pointer) as an IFF ILBM picture with 256 colours (4 colours on
ECS). A file requester opens in RAM: with the name globe.iff. Without
asl.library the picture is saved directly as RAM:globe.iff. Full
screen versions only (also on an RTG screen with 256 colours).

Map data
--------
Countries, borders and coasts come from the World Bank Official
Boundaries (Admin 0 and the areas of non-determined legal status, e.g.
Western Sahara, Kashmir, Golan Heights), licence CC BY 4.0, simplified
for the Amiga. Neighbouring countries share their borders exactly, so
there are no gaps between them. Country names follow the menu language.
Antarctica is the same as before.

Lakes come from HydroLAKES (Messager et al. 2016, www.hydrosheds.org),
licence CC BY 4.0: since 0.79 all 16,689 lakes and reservoirs of at
least 10 km² (before: 1234 from the size of Lake Neusiedl), e.g. in
Austria Traunsee, Attersee, Mondsee, Wolfgangsee, Woerthersee and
Millstaetter See. They are simplified like the countries, per detail
level; a lake that is too small for a level appears from the next finer
level on (most small lakes from radius 3000). View -> Lakes (key L, off
by default) switches them on and off. 1961 lakes have a name (Natural
Earth or HydroLAKES), shown as "lake/country" below the crosshair; on
the others the bar shows the country. In regions with many lakes
(Finland, Canada) drawing takes longer: A1200 with 68020 at F6 over
Finland 3.4 s instead of 2.4 s without lakes.

Rivers come from Natural Earth (1:10 million, public domain,
www.naturalearthdata.com): the large rivers at the start size, more and
smaller ones with every detail level. View -> Rivers (key R, off by
default) switches them on and off.

Motorways (new in 0.80) come from Natural Earth too (roads 1:10
million, public domain): all 7,720 road sections marked as expressway,
about 313,000 km worldwide. View -> Motorways (key W, off by default)
draws them as thin orange lines from detail level 1 on (F5, radius
1000); at smaller sizes they would only be a tangle. Each detail level
has its own simplification (0.07°, 0.025°, 0.007°), and only the table
of the level being drawn is loaded from Geodata/Roads.geo (at most
500 KB). Clouds cover them, at night they are dimmed. Natural Earth is
not complete: in some countries only a few motorways are marked.
A1200 with 68020 at F5 over Western Europe: 6.2 s per picture instead
of 5.0 s without motorways.

Land colours come from NASA's Blue Marble Next Generation (July 2004,
NASA Earth Observatory, public domain): four classes (forest and
grassland, steppe and savanna, desert, snow) with about 0.13 degrees
resolution, the same at every zoom; the coast always comes from the
current detail level. Cities: Natural Earth populated places (public
domain).

Names
-----
The bar below the globe shows what lies under the crosshair: the
country; on an island "island/country" (e.g. Elba/Italy); on a lake
"lake/country" (e.g. Lake Neusiedl/Austria, depending on the side of
the border); over the sea the name of the sea (e.g. Mediterranean Sea,
Baltic Sea, Black Sea). Island and sea names come from Natural Earth
(public domain) plus a short list of small islands; lake names from
Natural Earth and HydroLAKES. All names follow the menu language.

Cities
------
View -> Cities (key T, off by default) shows the capitals as small
squares with a light centre and their names in white (without shadow)
in a small font of capital letters. From F4 on, cities with
at least 1 million inhabitants are added, from F6 on all cities with
at least 300,000 (1559 places, Natural Earth, public domain). Names
that would overlap another name are left out; the more important city
wins. A city close to the crosshair appears in the bar below the globe
as "city/country" (e.g. Vienna/Austria). Names follow the menu language.

Places
------
With Cities on, more places appear from F7 on: from F7 places with at
least 100,000 inhabitants, from F8 30,000, from F9 10,000 and from F10
5,000 - all 62,131 places of GeoNames (cities5000, www.geonames.org,
licence CC BY 4.0) that are not among the cities above, without parts of
cities. Only places whose name fits are drawn (point and name); the
larger place wins. The names are the local names (Latin-1, other
letters without accent; Polish places keep their letters in Polish).
A place close to the crosshair appears in the bar as "place/country".
Since 0.81 the places are loaded tile by tile (5 x 5 degrees): only
the index (36 KB) stays in memory, the places and names of a tile are
read from Geodata/Places.geo (1.2 MB) when the tile comes into view;
at most 256 KB of tiles are kept, tiles that are not needed any more
are freed. Go to reads the file in blocks of 16 KB.

Land colours
------------
View -> Land Colors (key V, off by default) colours the land like a
satellite picture: forest and grassland (the land colour of the scheme),
steppe and savanna, desert, snow. The areas were taken from NASA's Blue
Marble Next Generation picture (July 2004, public domain) and are drawn
as additional vector areas, only on land; borders, lakes, rivers and
coasts stay on top. Only with 256 colours. Day/Night uses the same bit
plane: while Day/Night is on, the land colours are not shown.

Clouds
------
View -> Clouds (key C, off by default) shows a real cloud cover from a
360-degree NASA picture (public domain), reduced to 2048x1024 points with
17 densities, in cells of 2x2 pixels (since 0.78, twice the resolution).
The clouds turn with the Earth and keep the pixel look of the earlier
versions (4x4 dither pattern). They are calculated again for every full
picture (on an A1200 with 68020 about one second, much less on faster
CPUs). Thin
haze is left out, dense clouds are fully white.

Colour scheme Marine
--------------------
Colour scheme 4 (Marine) is a light blue globe: medium blue sea with a
gradient from light in the middle to dark at the edge, very light blue
land, slightly darker towards the edge, light lines and white clouds.
It looks best on the white background.

Languages
---------
Menu Language: English, Deutsch, Italiano, Français, Español, Polski,
Nederlands, Svenska, Português. Menus, messages and all names (countries,
seas, islands, lakes, cities) follow the language; names come from
Natural Earth and the World Bank, missing ones in English. East is shown
as E, in German and Dutch as O, in Swedish as Ö; west as W, in Italian,
French, Spanish and Portuguese as O, in Swedish as V. Polish uses its
own letters (ISO-8859-2): the program builds a copy of the screen font
with a c e l n s z z with accents; texts that the system draws itself (menu titles,
window titles, file requester) are shown without accents. The keys are
the same in all languages.

Go to
-----
Amiga Globe -> Go to... (Right Amiga + G) asks for a place or a
position. Places: countries, cities, all places from 5,000 inhabitants,
lakes, islands and seas, in any of the nine languages, upper or lower
case, with or without accents ("Zurich" finds Zürich), also the beginning of a name or of a
word in it (e.g. "Wien", "Tokyo", "neusiedl", "Elba", "Ostsee"). The
globe turns there at once and zooms so that the place fits on the
screen. Positions: latitude and longitude as numbers ("47.8 16.2",
"47,8 16,2") or with degrees, minutes and N/S/E/W ("47°50'N 16°20'E",
"16.4E 48.2N"; also the letters of the menu language); the zoom stays. If nothing is found, the bar shows
"Not found".

Screen mode
-----------
Amiga Globe -> Screen Mode... opens the screen mode requester. With AGA
it lists the modes with 256 colours (e.g. PAL HighRes Interlace,
DblPAL, Multiscan, SuperHighRes) and, with a graphics card (P96), the
8-bit RTG modes; dual playfield, EHB and HAM modes are left out. The
screen is reopened at once in the chosen mode; the view and all switches
stay. Save Settings keeps the mode for the next start (ScreenMode= in
globe.settings, RTGScreenMode= for the RTG versions, so both keep their
own mode; delete the line to get the default mode back). If a
mode cannot be opened, the program falls back to the default mode. The
globe stays round in every mode: in modes with non-square pixels
(HighRes without interlace, SuperHighRes Interlace) the height is
corrected. On an RTG screen clouds, land colours and Save Image are
handled line by line by the CPU. The requester needs asl.library (on
the boot image).

The RTG version (globeRTG) opens its own Picasso96 screen with 256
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
whose letters are only half as high there.

Detail levels
-------------
The map comes in four levels of detail:

Level  file                 detail   used from radius   size
0      Geodata/World0.geo   0.35°    start              881 KB
1      Geodata/World1.geo   0.07°    1000               1.9 MB
2      Geodata/World2.geo   0.025°   3000               7.2 MB
3      Geodata/World3.geo   0.007°   8000               27.2 MB

Level 3 is about the full detail of the World Bank data (lakes included); you can zoom
in up to radius 16000 with F10 and further with F11 and F12
(Shift+F9/F10) to 22,600 and about 32,000 (1 pixel is about 0.2 km;
the limit depends on the screen size, because screen coordinates have
to fit into 16 bits). The program loads
only the parts of levels 1 to 3 that are in the picture (the mouse
pointer shows a clock while loading) and keeps them. If memory runs
short, parts that are not visible are freed; if that is not enough,
the next lower level is drawn. The levels switch over where the
coarser level would be off by more than about 4 to 6 pixels; right
after a switch the picture holds up to twice as many points as the
whole globe at level 0 (fjord regions in Norway and Chile), so drawing
takes a little longer there.

Files
-----
Geodata/World0.geo            map data (needed by all four programs)
Geodata/World1.geo            detail level 1 (optional)
Geodata/World2.geo            detail level 2 (optional)
Geodata/World3.geo            detail level 3 (optional)
liesmich.txt                  this text in German
Install, Installieren          installer scripts (English, German)
Icons/                        icons for the installed drawer
Backgrounds/MilkyWay.glbg     background picture (Milky Way, 724x566)
Backgrounds/MilkyWayL.glbg    the same in its original size 1152x864
                              (for larger RTG screens)
Backgrounds/Clouds.glcm       cloud cover for View -> Clouds (NASA, 360°, 1 MB)
Backgrounds/SplashS.gls       start picture, 256 colours, 724x566
Backgrounds/SplashL.gls       start picture, 256 colours, 1152x864
Geodata/Lights.geo            city lights (NASA Black Marble 2016)
Geodata/Places.geo            places from 5,000 inhabitants (GeoNames)
Geodata/Roads.geo             motorways (Natural Earth, from F5)
globe.settings                saved settings (created by Save Settings)
