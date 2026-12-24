/* lang80.inc (mklang80.py): Menues und Meldungen, Sprachen en de it fr es pl nl sv pt; Polnisch ISO-8859-2 */
#define NLANG 9
#define LANG_PL 5
static char *mTitleL[NLANG][NMENUS] = {
    { "Amiga Globe", "View", "Effects", "Color", "Background", "Language" },
    { "Amiga Globe", "Ansicht", "Effekte", "Farben", "Hintergrund", "Sprache" },
    { "Amiga Globe", "Vista", "Effetti", "Colori", "Sfondo", "Lingua" },
    { "Amiga Globe", "Affichage", "Effets", "Couleurs", "Fond", "Langue" },
    { "Amiga Globe", "Vista", "Efectos", "Colores", "Fondo", "Idioma" },
    { "Amiga Globe", "Widok", "Efekty", "Kolory", "Tlo", "Jezyk" },
    { "Amiga Globe", "Beeld", "Effecten", "Kleuren", "Achtergrond", "Taal" },
    { "Amiga Globe", "Visa", "Effekter", "F\344rger", "Bakgrund", "Spr\345k" },
    { "Amiga Globe", "Vista", "Efeitos", "Cores", "Fundo", "Idioma" },
};
static char *mNameL[NLANG][NITEMS] = {
    { "About...", "Save Settings", "Save Image", "Screen Mode...", "Go to...", "Quit", "Meridians", "Borders", "Outline", "Grid", "Axis", "Day/Night", "Clouds", "Lakes", "Rivers", "Cities", "Land Colors", "Motorways", "Shading", "Highlight", "Ecliptic", "Default", "Classic", "Atlas", "Marine", "Black", "Dark Blue", "White", "Milky Way",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "\334ber...", "Einstellungen speichern", "Bild speichern", "Bildschirmmodus...", "Gehe zu...", "Beenden", "Meridiane", "Grenzen", "K\374sten", "Gitter", "Achse", "Tag/Nacht", "Wolken", "Seen", "Fl\374sse", "St\344dte", "Landfarben", "Autobahnen", "Schattierung", "Glanzlicht", "Ekliptik", "Standard", "Klassisch", "Atlas", "Marine", "Schwarz", "Dunkelblau", "Wei\337", "Milchstra\337e",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "Informazioni...", "Salva impostazioni", "Salva immagine", "Modo schermo...", "Vai a...", "Esci", "Meridiani", "Confini", "Coste", "Griglia", "Asse", "Giorno/Notte", "Nuvole", "Laghi", "Fiumi", "Citt\340", "Colori terra", "Autostrade", "Ombreggiatura", "Riflesso", "Eclittica", "Standard", "Classico", "Atlante", "Marino", "Nero", "Blu scuro", "Bianco", "Via Lattea",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "\300 propos...", "Enregistrer r\351glages", "Enregistrer l'image", "Mode d'\351cran...", "Aller \340...", "Quitter", "M\351ridiens", "Fronti\350res", "C\364tes", "Grille", "Axe", "Jour/Nuit", "Nuages", "Lacs", "Fleuves", "Villes", "Couleurs du sol", "Autoroutes", "Ombrage", "Reflet", "\311cliptique", "Standard", "Classique", "Atlas", "Marine", "Noir", "Bleu fonc\351", "Blanc", "Voie lact\351e",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "Acerca de...", "Guardar ajustes", "Guardar imagen", "Modo de pantalla...", "Ir a...", "Salir", "Meridianos", "Fronteras", "Costas", "Cuadr\355cula", "Eje", "D\355a/Noche", "Nubes", "Lagos", "R\355os", "Ciudades", "Colores de tierra", "Autopistas", "Sombreado", "Brillo", "Ecl\355ptica", "Est\341ndar", "Cl\341sico", "Atlas", "Marino", "Negro", "Azul oscuro", "Blanco", "V\355a L\341ctea",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "O programie...", "Zapisz ustawienia", "Zapisz obraz", "Tryb ekranu...", "Przejd\274 do...", "Zako\361cz", "Po\263udniki", "Granice", "Wybrze\277a", "Siatka", "O\266", "Dzie\361/Noc", "Chmury", "Jeziora", "Rzeki", "Miasta", "Kolory l\261du", "Autostrady", "Cieniowanie", "Po\263ysk", "Ekliptyka", "Standardowy", "Klasyczny", "Atlas", "Morski", "Czarne", "Ciemnoniebieskie", "Bia\263e", "Droga Mleczna",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "Over...", "Instellingen opslaan", "Afbeelding opslaan", "Schermmodus...", "Ga naar...", "Afsluiten", "Meridianen", "Grenzen", "Kusten", "Raster", "As", "Dag/Nacht", "Wolken", "Meren", "Rivieren", "Steden", "Landkleuren", "Snelwegen", "Schaduw", "Glans", "Ecliptica", "Standaard", "Klassiek", "Atlas", "Marine", "Zwart", "Donkerblauw", "Wit", "Melkweg",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "Om...", "Spara inst\344llningar", "Spara bild", "Sk\344rml\344ge...", "G\345 till...", "Avsluta", "Meridianer", "Gr\344nser", "Kuster", "Rutn\344t", "Axel", "Dag/Natt", "Moln", "Sj\366ar", "Floder", "St\344der", "Landf\344rger", "Motorv\344gar", "Skuggning", "Glans", "Ekliptika", "Standard", "Klassisk", "Atlas", "Marin", "Svart", "M\366rkbl\345", "Vit", "Vintergatan",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
    { "Sobre...", "Guardar defini\347\365es", "Guardar imagem", "Modo de ecr\343...", "Ir para...", "Sair", "Meridianos", "Fronteiras", "Costas", "Grelha", "Eixo", "Dia/Noite", "Nuvens", "Lagos", "Rios", "Cidades", "Cores da terra", "Autoestradas", "Sombreado", "Brilho", "Ecl\355ptica", "Padr\343o", "Cl\341ssico", "Atlas", "Marinho", "Preto", "Azul escuro", "Branco", "Via L\341ctea",
      "English", "Deutsch", "Italiano", "Fran\347ais", "Espa\361ol", "Polski", "Nederlands", "Svenska", "Portugu\352s" },
};
#define M_ABOUT2 0
#define M_ABOUT3 1
#define M_ABOUT4 2
#define M_ABOUT5 3
#define M_ABOUT6 4
#define M_ABOUT7 5
#define M_ABOUT8 6
#define M_ABOUT9 7
#define M_SETSAVED 8
#define M_WRPROT 9
#define M_SETNOT 10
#define M_NOMEM 11
#define M_SAVEIMG 12
#define M_IMGNOT 13
#define M_SAVEDP 14
#define M_IMGSAVED 15
#define M_GOTO 16
#define M_NOTFOUND 17
#define M_SCRMODE 18
#define NMSG 19
static char *msgL[NLANG][NMSG] = {
    { "A rotating globe of the Earth", "compiled with GCC", "by Gerald Riedhofer", "Borders: World Bank, CC BY 4.0", "Lakes: HydroLAKES, CC BY 4.0", "Rivers, roads, names: Natural Earth", "Land colors, lights, clouds: NASA", "Places: GeoNames, CC BY 4.0", "Settings saved", "Disk is write-protected", "Settings not saved", "Not enough memory", "Save Image", "Image not saved", "Saved ", "Image saved", "Go to: place or latitude longitude", "Not found", "Screen Mode" },
    { "Ein drehbarer Erdglobus", "kompiliert mit GCC", "von Gerald Riedhofer", "Grenzen: Weltbank, CC BY 4.0", "Seen: HydroLAKES, CC BY 4.0", "Fl\374sse, Stra\337en, Namen: Natural Earth", "Landfarben, Lichter, Wolken: NASA", "Orte: GeoNames, CC BY 4.0", "Einstellungen gespeichert", "Datentr\344ger schreibgesch\374tzt", "Einstellungen nicht gespeichert", "Nicht genug Speicher", "Bild speichern", "Bild nicht gespeichert", "Gespeichert: ", "Bild gespeichert", "Gehe zu: Ort oder Breite L\344nge", "Nicht gefunden", "Bildschirmmodus" },
    { "Un globo terrestre rotante", "compilato con GCC", "di Gerald Riedhofer", "Confini: Banca Mondiale, CC BY 4.0", "Laghi: HydroLAKES, CC BY 4.0", "Fiumi, strade, nomi: Natural Earth", "Colori, luci, nuvole: NASA", "Localit\340: GeoNames, CC BY 4.0", "Impostazioni salvate", "Disco protetto da scrittura", "Impostazioni non salvate", "Memoria insufficiente", "Salva immagine", "Immagine non salvata", "Salvato: ", "Immagine salvata", "Vai a: luogo o latitudine longitudine", "Non trovato", "Modo schermo" },
    { "Un globe terrestre en rotation", "compil\351 avec GCC", "par Gerald Riedhofer", "Fronti\350res : Banque mondiale, CC BY 4.0", "Lacs : HydroLAKES, CC BY 4.0", "Fleuves, routes, noms : Natural Earth", "Couleurs, lumi\350res, nuages : NASA", "Lieux : GeoNames, CC BY 4.0", "R\351glages enregistr\351s", "Disque prot\351g\351 en \351criture", "R\351glages non enregistr\351s", "M\351moire insuffisante", "Enregistrer l'image", "Image non enregistr\351e", "Enregistr\351 : ", "Image enregistr\351e", "Aller \340 : lieu ou latitude longitude", "Introuvable", "Mode d'\351cran" },
    { "Un globo terr\341queo giratorio", "compilado con GCC", "por Gerald Riedhofer", "Fronteras: Banco Mundial, CC BY 4.0", "Lagos: HydroLAKES, CC BY 4.0", "R\355os, carreteras, nombres: Natural Earth", "Colores, luces, nubes: NASA", "Lugares: GeoNames, CC BY 4.0", "Ajustes guardados", "Disco protegido contra escritura", "Ajustes no guardados", "Memoria insuficiente", "Guardar imagen", "Imagen no guardada", "Guardado: ", "Imagen guardada", "Ir a: lugar o latitud longitud", "No encontrado", "Modo de pantalla" },
    { "Obracaj\261cy si\352 globus Ziemi", "skompilowany w GCC", "autor: Gerald Riedhofer", "Granice: Bank \246wiatowy, CC BY 4.0", "Jeziora: HydroLAKES, CC BY 4.0", "Rzeki, drogi, nazwy: Natural Earth", "Kolory, \266wiat\263a, chmury: NASA", "Miejscowo\266ci: GeoNames, CC BY 4.0", "Ustawienia zapisane", "Dysk chroniony przed zapisem", "Ustawienia nie zapisane", "Za ma\263o pami\352ci", "Zapisz obraz", "Obraz nie zapisany", "Zapisano: ", "Obraz zapisany", "Przejdz do: miejsce lub szerokosc dlugosc", "Nie znaleziono", "Tryb ekranu" },
    { "Een draaiende wereldbol", "gecompileerd met GCC", "door Gerald Riedhofer", "Grenzen: Wereldbank, CC BY 4.0", "Meren: HydroLAKES, CC BY 4.0", "Rivieren, wegen, namen: Natural Earth", "Kleuren, lichten, wolken: NASA", "Plaatsen: GeoNames, CC BY 4.0", "Instellingen opgeslagen", "Schijf is beveiligd", "Instellingen niet opgeslagen", "Onvoldoende geheugen", "Afbeelding opslaan", "Afbeelding niet opgeslagen", "Opgeslagen: ", "Afbeelding opgeslagen", "Ga naar: plaats of breedte lengte", "Niet gevonden", "Schermmodus" },
    { "En roterande jordglob", "kompilerad med GCC", "av Gerald Riedhofer", "Gr\344nser: V\344rldsbanken, CC BY 4.0", "Sj\366ar: HydroLAKES, CC BY 4.0", "Floder, v\344gar, namn: Natural Earth", "F\344rger, ljus, moln: NASA", "Orter: GeoNames, CC BY 4.0", "Inst\344llningar sparade", "Disken \344r skrivskyddad", "Inst\344llningar inte sparade", "F\366r lite minne", "Spara bild", "Bilden sparades inte", "Sparad: ", "Bilden sparad", "G\345 till: plats eller latitud longitud", "Hittades inte", "Sk\344rml\344ge" },
    { "Um globo terrestre girat\363rio", "compilado com GCC", "por Gerald Riedhofer", "Fronteiras: Banco Mundial, CC BY 4.0", "Lagos: HydroLAKES, CC BY 4.0", "Rios, estradas, nomes: Natural Earth", "Cores, luzes, nuvens: NASA", "Localidades: GeoNames, CC BY 4.0", "Defini\347\365es guardadas", "Disco protegido contra escrita", "Defini\347\365es n\343o guardadas", "Mem\363ria insuficiente", "Guardar imagem", "Imagem n\343o guardada", "Guardado: ", "Imagem guardada", "Ir para: local ou latitude longitude", "N\343o encontrado", "Modo de ecr\343" },
};
#define T(i) msgL[lang][i]
static UBYTE eastC[NLANG] = { 69, 79, 69, 69, 69, 69, 79, 214, 69 }, westC[NLANG] = { 87, 87, 79, 79, 79, 87, 87, 86, 79 };
