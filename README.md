# Amiga Globe

A rotating globe of the Earth for the Commodore Amiga (AGA or RTG graphics card), by Gerald Riedhofer.

<img width="640" height="511" alt="AmigaGlobe" src="https://github.com/user-attachments/assets/d8944366-cef0-4225-ab03-c09662e3ce62" />

<img width="640" height="496" alt="1000483387" src="https://github.com/user-attachments/assets/14d00e37-0878-48ac-b57b-340228357b1f" />


Current version: **0.83**. Download: [Releases](https://github.com/Manger74/AmigaGlobe/releases) (`amigaglobe83.lha`).

## Features

- Filled countries, coasts, borders, lakes, rivers, motorways and Antarctic ice in four detail levels, from the whole globe down to a radius of 32,000 pixels
- Shading with highlight, anti-aliased edge, day/night with twilight, city lights at night, land colours, rotating cloud cover
- Places from 5,000 inhabitants, capitals and cities, names of countries, seas, islands and lakes under the crosshair
- "Go to" search for a place, lat/long display, meridians, grid, axis and ecliptic
- Nine languages (English, Deutsch, Italiano, Français, Español, Polski, Nederlands, Svenska, Português)
- Milky Way background, colour schemes, Save Settings, Save Image (IFF)
- Own RTG screen (Picasso96, 256 colours); the screen mode can be set with the icon tooltype `SCREENMODE`
- Font Topaz Double Sans 16 on screens with square pixels

## Programs

| Program | Display | CPU |
|---|---|---|
| `globe` | full screen (AGA/RTG, 256 colours) | 68020 or better |
| `globe_fpu` | full screen | 68020+ with FPU (68881/68882/68040/68060) |
| `globeRTG` | own RTG screen, 256 colours | 68020 or better |
| `globeRTG_fpu` | own RTG screen | 68020+ with FPU |

## Requirements

- CPU 68020 or better (68000/68010 are not supported)
- Kickstart 3.1 or better (tested with 3.1 and 3.2)
- AGA chipset, or a graphics card with an 8-bit RTG screen (Picasso96)
- 2 MB Chip RAM, 5.5 MB Fast RAM (8 MB recommended)
- About 45 MB hard disk space with all detail levels

## Installation

Unpack `amigaglobe83.lha` anywhere, e.g. `lha x amigaglobe83.lha Work:`. The programs run directly from the drawer `Globe83`. Optionally `Install` (English) or `Installieren` (German) copies the globe into a new drawer `AmigaGlobe`; this needs the Commodore Installer (part of AmigaOS 3.1 and later).

Controls, menus, keys and all details: `readme.txt` (English) and `liesmich.txt` (German) in the package and in [`package/`](package/).

## Building

The globe is built with [amiga-gcc](https://codeberg.org/bebbo/amiga-gcc) (bebbo, GCC 6.5.0b, libnix, NDK 3.2):

```sh
SF68=/path/to/folder/with/libsf68 ./build.sh
```

- `src/globe.c` is the main source; `src/gccport.py` converts it for GCC (`build/globeg.c`). `globeRTG` is the same source with `-DRTGSCREEN=1`.
- The builds without FPU link `libsf68.a`, a soft-float library for the 68020. It is made from the GCC sources: `libgcc/config/m68k/lb1sf68.S` (double/float routines) plus `fpgnulib.c` (conversions) and an own `sqrt`. It avoids the mathieee libraries, which are not in the Kickstart ROM. The FPU builds need no extra library.
- `build.sh` reproduces the 0.83 binaries byte for byte.
- `tools/` holds the development scripts (patch steps, language tables, icons, installer scripts, package). They use the paths of the build machine.
- The map and picture data (`Geodata/`, `Backgrounds/`) are only in the release package.

## Data sources

- Countries, borders, coasts: World Bank Official Boundaries, CC BY 4.0
- Lakes: HydroLAKES (Messager et al. 2016, www.hydrosheds.org), CC BY 4.0
- Rivers, roads, cities, names: Natural Earth, public domain
- Places from 5,000 inhabitants: GeoNames (www.geonames.org), CC BY 4.0
- Land colours, city lights, clouds: NASA (Blue Marble Next Generation, Black Marble 2016), public domain
- Font "Topaz Double Sans" by Alex Limi (Aminet text/bfont/TopazDouble.lha), included with permission

## Known issues

- RTG on PiStorm (VideoCore modes): in some modes, e.g. 1024x768, lines (coasts, meridians, rivers, motorways) are only drawn in the lower half of the screen. 800x600 and 1280x1024 are fine.

## Feedback

The globe is work in progress. Please report bugs, feature wishes and feedback as an [issue](https://github.com/Manger74/AmigaGlobe/issues).
