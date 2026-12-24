"""mklang80.py <lang80.inc> : Menues und Meldungen in neun Sprachen (globe76, 0.77: + Orte GeoNames, 0.80: + Autobahnen).
Reihenfolge en de it fr es pl nl sv pt; Latin-1, Polnisch ISO-8859-2 (eigene Schrift).
Texte, die das Betriebssystem zeichnet (Menuetitel, Fenstertitel, ASL), bei Polnisch ohne Akzente."""
import sys, unicodedata
LANGS = ['en', 'de', 'it', 'fr', 'es', 'pl', 'nl', 'sv', 'pt']
TITLES = [  # Menuetitel (zeichnet Intuition mit der Bildschirmschrift)
    ['Amiga Globe'] * 9,
    ['View', 'Ansicht', 'Vista', 'Affichage', 'Vista', 'Widok', 'Beeld', 'Visa', 'Vista'],
    ['Effects', 'Effekte', 'Effetti', 'Effets', 'Efectos', 'Efekty', 'Effecten', 'Effekter', 'Efeitos'],
    ['Color', 'Farben', 'Colori', 'Couleurs', 'Colores', 'Kolory', 'Kleuren', 'Färger', 'Cores'],
    ['Background', 'Hintergrund', 'Sfondo', 'Fond', 'Fondo', 'Tło', 'Achtergrond', 'Bakgrund', 'Fundo'],
    ['Language', 'Sprache', 'Lingua', 'Langue', 'Idioma', 'Język', 'Taal', 'Språk', 'Idioma'],
]
ITEMS = [
    ['About...', 'Über...', 'Informazioni...', 'À propos...', 'Acerca de...', 'O programie...', 'Over...', 'Om...', 'Sobre...'],
    ['Save Settings', 'Einstellungen speichern', 'Salva impostazioni', 'Enregistrer réglages', 'Guardar ajustes', 'Zapisz ustawienia', 'Instellingen opslaan', 'Spara inställningar', 'Guardar definições'],
    ['Save Image', 'Bild speichern', 'Salva immagine', "Enregistrer l'image", 'Guardar imagen', 'Zapisz obraz', 'Afbeelding opslaan', 'Spara bild', 'Guardar imagem'],
    ['Screen Mode...', 'Bildschirmmodus...', 'Modo schermo...', "Mode d'écran...", 'Modo de pantalla...', 'Tryb ekranu...', 'Schermmodus...', 'Skärmläge...', 'Modo de ecrã...'],
    ['Go to...', 'Gehe zu...', 'Vai a...', 'Aller à...', 'Ir a...', 'Przejdź do...', 'Ga naar...', 'Gå till...', 'Ir para...'],
    ['Quit', 'Beenden', 'Esci', 'Quitter', 'Salir', 'Zakończ', 'Afsluiten', 'Avsluta', 'Sair'],
    ['Meridians', 'Meridiane', 'Meridiani', 'Méridiens', 'Meridianos', 'Południki', 'Meridianen', 'Meridianer', 'Meridianos'],
    ['Borders', 'Grenzen', 'Confini', 'Frontières', 'Fronteras', 'Granice', 'Grenzen', 'Gränser', 'Fronteiras'],
    ['Outline', 'Küsten', 'Coste', 'Côtes', 'Costas', 'Wybrzeża', 'Kusten', 'Kuster', 'Costas'],
    ['Grid', 'Gitter', 'Griglia', 'Grille', 'Cuadrícula', 'Siatka', 'Raster', 'Rutnät', 'Grelha'],
    ['Axis', 'Achse', 'Asse', 'Axe', 'Eje', 'Oś', 'As', 'Axel', 'Eixo'],
    ['Day/Night', 'Tag/Nacht', 'Giorno/Notte', 'Jour/Nuit', 'Día/Noche', 'Dzień/Noc', 'Dag/Nacht', 'Dag/Natt', 'Dia/Noite'],
    ['Clouds', 'Wolken', 'Nuvole', 'Nuages', 'Nubes', 'Chmury', 'Wolken', 'Moln', 'Nuvens'],
    ['Lakes', 'Seen', 'Laghi', 'Lacs', 'Lagos', 'Jeziora', 'Meren', 'Sjöar', 'Lagos'],
    ['Rivers', 'Flüsse', 'Fiumi', 'Fleuves', 'Ríos', 'Rzeki', 'Rivieren', 'Floder', 'Rios'],
    ['Cities', 'Städte', 'Città', 'Villes', 'Ciudades', 'Miasta', 'Steden', 'Städer', 'Cidades'],
    ['Land Colors', 'Landfarben', 'Colori terra', 'Couleurs du sol', 'Colores de tierra', 'Kolory lądu', 'Landkleuren', 'Landfärger', 'Cores da terra'],
    ['Motorways', 'Autobahnen', 'Autostrade', 'Autoroutes', 'Autopistas', 'Autostrady', 'Snelwegen', 'Motorvägar', 'Autoestradas'],
    ['Shading', 'Schattierung', 'Ombreggiatura', 'Ombrage', 'Sombreado', 'Cieniowanie', 'Schaduw', 'Skuggning', 'Sombreado'],
    ['Highlight', 'Glanzlicht', 'Riflesso', 'Reflet', 'Brillo', 'Połysk', 'Glans', 'Glans', 'Brilho'],
    ['Ecliptic', 'Ekliptik', 'Eclittica', 'Écliptique', 'Eclíptica', 'Ekliptyka', 'Ecliptica', 'Ekliptika', 'Eclíptica'],
    ['Default', 'Standard', 'Standard', 'Standard', 'Estándar', 'Standardowy', 'Standaard', 'Standard', 'Padrão'],
    ['Classic', 'Klassisch', 'Classico', 'Classique', 'Clásico', 'Klasyczny', 'Klassiek', 'Klassisk', 'Clássico'],
    ['Atlas', 'Atlas', 'Atlante', 'Atlas', 'Atlas', 'Atlas', 'Atlas', 'Atlas', 'Atlas'],
    ['Marine', 'Marine', 'Marino', 'Marine', 'Marino', 'Morski', 'Marine', 'Marin', 'Marinho'],
    ['Black', 'Schwarz', 'Nero', 'Noir', 'Negro', 'Czarne', 'Zwart', 'Svart', 'Preto'],
    ['Dark Blue', 'Dunkelblau', 'Blu scuro', 'Bleu foncé', 'Azul oscuro', 'Ciemnoniebieskie', 'Donkerblauw', 'Mörkblå', 'Azul escuro'],
    ['White', 'Weiß', 'Bianco', 'Blanc', 'Blanco', 'Białe', 'Wit', 'Vit', 'Branco'],
    ['Milky Way', 'Milchstraße', 'Via Lattea', 'Voie lactée', 'Vía Láctea', 'Droga Mleczna', 'Melkweg', 'Vintergatan', 'Via Láctea'],
]
LANGNAMES = ['English', 'Deutsch', 'Italiano', 'Français', 'Español', 'Polski', 'Nederlands', 'Svenska', 'Português']
# Meldungen; os = zeichnet das Betriebssystem (Fenster-/ASL-Titel)
MSGS = [
    ('M_ABOUT2', 0, ['A rotating globe of the Earth', 'Ein drehbarer Erdglobus', 'Un globo terrestre rotante', 'Un globe terrestre en rotation', 'Un globo terráqueo giratorio', 'Obracający się globus Ziemi', 'Een draaiende wereldbol', 'En roterande jordglob', 'Um globo terrestre giratório']),
    ('M_ABOUT3', 0, ['compiled with GCC', 'kompiliert mit GCC', 'compilato con GCC', 'compilé avec GCC', 'compilado con GCC', 'skompilowany w GCC', 'gecompileerd met GCC', 'kompilerad med GCC', 'compilado com GCC']),
    ('M_ABOUT4', 0, ['by Gerald Riedhofer', 'von Gerald Riedhofer', 'di Gerald Riedhofer', 'par Gerald Riedhofer', 'por Gerald Riedhofer', 'autor: Gerald Riedhofer', 'door Gerald Riedhofer', 'av Gerald Riedhofer', 'por Gerald Riedhofer']),
    ('M_ABOUT5', 0, ['Borders: World Bank, CC BY 4.0', 'Grenzen: Weltbank, CC BY 4.0', 'Confini: Banca Mondiale, CC BY 4.0', 'Frontières : Banque mondiale, CC BY 4.0', 'Fronteras: Banco Mundial, CC BY 4.0', 'Granice: Bank Światowy, CC BY 4.0', 'Grenzen: Wereldbank, CC BY 4.0', 'Gränser: Världsbanken, CC BY 4.0', 'Fronteiras: Banco Mundial, CC BY 4.0']),
    ('M_ABOUT6', 0, ['Lakes: HydroLAKES, CC BY 4.0', 'Seen: HydroLAKES, CC BY 4.0', 'Laghi: HydroLAKES, CC BY 4.0', 'Lacs : HydroLAKES, CC BY 4.0', 'Lagos: HydroLAKES, CC BY 4.0', 'Jeziora: HydroLAKES, CC BY 4.0', 'Meren: HydroLAKES, CC BY 4.0', 'Sjöar: HydroLAKES, CC BY 4.0', 'Lagos: HydroLAKES, CC BY 4.0']),
    ('M_ABOUT7', 0, ['Rivers, roads, names: Natural Earth', 'Flüsse, Straßen, Namen: Natural Earth', 'Fiumi, strade, nomi: Natural Earth', 'Fleuves, routes, noms : Natural Earth', 'Ríos, carreteras, nombres: Natural Earth', 'Rzeki, drogi, nazwy: Natural Earth', 'Rivieren, wegen, namen: Natural Earth', 'Floder, vägar, namn: Natural Earth', 'Rios, estradas, nomes: Natural Earth']),
    ('M_ABOUT8', 0, ['Land colors, lights, clouds: NASA', 'Landfarben, Lichter, Wolken: NASA', 'Colori, luci, nuvole: NASA', 'Couleurs, lumières, nuages : NASA', 'Colores, luces, nubes: NASA', 'Kolory, światła, chmury: NASA', 'Kleuren, lichten, wolken: NASA', 'Färger, ljus, moln: NASA', 'Cores, luzes, nuvens: NASA']),
    ('M_ABOUT9', 0, ['Places: GeoNames, CC BY 4.0', 'Orte: GeoNames, CC BY 4.0', 'Località: GeoNames, CC BY 4.0', 'Lieux : GeoNames, CC BY 4.0', 'Lugares: GeoNames, CC BY 4.0', 'Miejscowości: GeoNames, CC BY 4.0', 'Plaatsen: GeoNames, CC BY 4.0', 'Orter: GeoNames, CC BY 4.0', 'Localidades: GeoNames, CC BY 4.0']),
    ('M_SETSAVED', 0, ['Settings saved', 'Einstellungen gespeichert', 'Impostazioni salvate', 'Réglages enregistrés', 'Ajustes guardados', 'Ustawienia zapisane', 'Instellingen opgeslagen', 'Inställningar sparade', 'Definições guardadas']),
    ('M_WRPROT', 0, ['Disk is write-protected', 'Datenträger schreibgeschützt', 'Disco protetto da scrittura', 'Disque protégé en écriture', 'Disco protegido contra escritura', 'Dysk chroniony przed zapisem', 'Schijf is beveiligd', 'Disken är skrivskyddad', 'Disco protegido contra escrita']),
    ('M_SETNOT', 0, ['Settings not saved', 'Einstellungen nicht gespeichert', 'Impostazioni non salvate', 'Réglages non enregistrés', 'Ajustes no guardados', 'Ustawienia nie zapisane', 'Instellingen niet opgeslagen', 'Inställningar inte sparade', 'Definições não guardadas']),
    ('M_NOMEM', 0, ['Not enough memory', 'Nicht genug Speicher', 'Memoria insufficiente', 'Mémoire insuffisante', 'Memoria insuficiente', 'Za mało pamięci', 'Onvoldoende geheugen', 'För lite minne', 'Memória insuficiente']),
    ('M_SAVEIMG', 1, ['Save Image', 'Bild speichern', 'Salva immagine', "Enregistrer l'image", 'Guardar imagen', 'Zapisz obraz', 'Afbeelding opslaan', 'Spara bild', 'Guardar imagem']),
    ('M_IMGNOT', 0, ['Image not saved', 'Bild nicht gespeichert', 'Immagine non salvata', 'Image non enregistrée', 'Imagen no guardada', 'Obraz nie zapisany', 'Afbeelding niet opgeslagen', 'Bilden sparades inte', 'Imagem não guardada']),
    ('M_SAVEDP', 0, ['Saved ', 'Gespeichert: ', 'Salvato: ', 'Enregistré : ', 'Guardado: ', 'Zapisano: ', 'Opgeslagen: ', 'Sparad: ', 'Guardado: ']),
    ('M_IMGSAVED', 0, ['Image saved', 'Bild gespeichert', 'Immagine salvata', 'Image enregistrée', 'Imagen guardada', 'Obraz zapisany', 'Afbeelding opgeslagen', 'Bilden sparad', 'Imagem guardada']),
    ('M_GOTO', 1, ['Go to: place or latitude longitude', 'Gehe zu: Ort oder Breite Länge', 'Vai a: luogo o latitudine longitudine', 'Aller à : lieu ou latitude longitude', 'Ir a: lugar o latitud longitud', 'Przejdź do: miejsce lub szerokość długość', 'Ga naar: plaats of breedte lengte', 'Gå till: plats eller latitud longitud', 'Ir para: local ou latitude longitude']),
    ('M_NOTFOUND', 0, ['Not found', 'Nicht gefunden', 'Non trovato', 'Introuvable', 'No encontrado', 'Nie znaleziono', 'Niet gevonden', 'Hittades inte', 'Não encontrado']),
    ('M_SCRMODE', 1, ['Screen Mode', 'Bildschirmmodus', 'Modo schermo', "Mode d'écran", 'Modo de pantalla', 'Tryb ekranu', 'Schermmodus', 'Skärmläge', 'Modo de ecrã']),
]
EAST = 'EOEEEEOÖE'; WEST = 'WWOOOWWVO'   # Himmelsrichtungen je Sprache (Anzeige und Eingabe)
PLOK = 'ĄąĆćĘęŁłŃńÓóŚśŹźŻż'

XTR = str.maketrans({'ł': 'l', 'Ł': 'L', 'đ': 'd', 'Đ': 'D', 'ø': 'o', 'Ø': 'O', 'æ': 'ae', 'Æ': 'Ae', 'ß': 'ss', 'þ': 'th', 'ı': 'i', 'ħ': 'h', 'ð': 'd'})
def fold(s): return ''.join(c for c in unicodedata.normalize('NFKD', s.translate(XTR)) if ord(c) < 128)
def cstr(s, li, os=0):
    if li == 5 and os: s = fold(s)
    b = s.encode('iso-8859-2' if li == 5 else 'latin-1')
    if li == 5: assert all(ch < 128 or bytes([ch]).decode('iso-8859-2') in PLOK for ch in b), s
    return '"' + ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92) else '\\%03o' % c for c in b) + '"'
N = len(LANGS)
for row in TITLES + ITEMS: assert len(row) == N, row
for m in MSGS: assert len(m[2]) == N, m[0]
o = ['/* lang80.inc (mklang80.py): Menues und Meldungen, Sprachen %s; Polnisch ISO-8859-2 */' % ' '.join(LANGS),
     '#define NLANG %d' % N, '#define LANG_PL 5']
o.append('static char *mTitleL[NLANG][NMENUS] = {')
for li in range(N): o.append('    { ' + ', '.join(cstr(r[li], li, 1) for r in TITLES) + ' },')
o.append('};')
o.append('static char *mNameL[NLANG][NITEMS] = {')
for li in range(N):
    o.append('    { ' + ', '.join(cstr(r[li], li) for r in ITEMS) + ',')
    o.append('      ' + ', '.join(cstr(n, 0) for n in LANGNAMES) + ' },')
o.append('};')
for i, m in enumerate(MSGS): o.append('#define %s %d' % (m[0], i))
o.append('#define NMSG %d' % len(MSGS))
o.append('static char *msgL[NLANG][NMSG] = {')
for li in range(N): o.append('    { ' + ', '.join(cstr(m[2][li], li, m[1]) for m in MSGS) + ' },')
o.append('};')
o.append('#define T(i) msgL[lang][i]')
o.append('static UBYTE eastC[NLANG] = { %s }, westC[NLANG] = { %s };' %
         (', '.join(str(ord(c)) for c in EAST), ', '.join(str(ord(c)) for c in WEST)))
open(sys.argv[1], 'w', encoding='latin-1').write('\n'.join(o) + '\n')
print('Menuepunkte', len(ITEMS) + N, 'Meldungen', len(MSGS))
