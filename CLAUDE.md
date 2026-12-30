# HelpViewer – Hinweise für Claude

Betrachter für Verzeichnisse aus HTML-Hilfeseiten (AmigaOS 3.2, ReAction), aus TinyDev
(`~/Dokumente/TinyDev`) mit seiner Git-Historie herausgelöst. Beschreibung für Anwender:
`README.md` und `README.de.md` (gleicher Inhalt).

Gemeinsame Regeln aller Amiga-Projekte (Submodule `amiga-devkit/`, gepinnt auf ein Tag):

@amiga-devkit/docs/Amiga-Regeln.md
@amiga-devkit/docs/ReAction-Styleguide.md
@amiga-devkit/docs/Dokumentation.md

## Aufbau

| Pfad | Inhalt |
|---|---|
| `src/helpviewer.c` | das Programm: Optionen, Fenster, Verzeichnisbaum, Navigation, Port |
| `src/printwin.c` | Druckfenster (aus Kickdown übernommen; Korrekturen gehören in beide) |
| `src/searchwin.c` | Suchfenster: Suche über alle Seiten, schrittweise in der Ereignisschleife |
| `src/htmltitle.c` | Titel, Zeichen und Links einer Seite, portabel (Test in `tests/`, `make check`) |
| `src/htmlfind.c` | Suche im Text einer Seite: reiner Text, Treffer, Textstelle, Anker; portabel (Test in `tests/`) |
| `src/helpviewer_strings.h` | aus `catalogs/HelpViewer.cd` erzeugt, eingecheckt |
| `help/<Sprache>/` | eigene Hilfe in Markdown, in jeder Sprache dieselben Dateinamen; `tools/mkhelp.c` macht daraus beim Bauen HTML |
| `sample/` | kleines Hilfeverzeichnis zum Testen |
| `external/` | Submodule: html_gadget, reaction_gadgets (dirtree.gadget), mdtools (Kickdown, für `mdtohtml`), openurl (nur Header); nie dort ändern |
| `package/`, `tools/mkdist.py` | Aminet-Paket |
| `icons/Masonicons/` | fertige Icons von Martin "Mason" Merz, Bilder nicht ändern; die übrigen Sätze erzeugt `make icons` |

## Regeln

- **Eigenständig:** kein Code, der eine bestimmte Anwendung voraussetzt.
- **CPU:** 68000 (`-m68000 -msoft-float -noixemul`), abweichend von der Devkit-Vorgabe.
- **html.gadget:** Eine installierte Klasse geht der beigelegten vor. Der HelpViewer muss mit 1.2
  laufen; `HTMLM_HandleKey` gibt es erst ab 1.3.
- **Installation:** alles in einer Schublade, auch Kataloge und Klassen (`PROGDIR:`), anders als
  der Styleguide vorsieht. Zusätzliche Kopien gibt es nur auf Wunsch: `mdtohtml` in `C:`, die
  Klassen in `SYS:Classes/Gadgets` (vorgewählt, wenn `dirtree.gadget` dort schon liegt). Ein Update lässt das Icon mit den Einstellungen auf Wunsch stehen.
- **Kein stdio** im Programm (Workbench-Start).
- **PORTNAME:** öffentlicher Port `HELPVIEWER.<NAME>`; ein weiterer Start schickt eine
  `OpenMessage` mit vollem Pfad und endet. TinyDev verlässt sich darauf.
- **Kataloge:** Neue Texte ans Ende; Entfernen oder Umsortieren erhöht `HV_CATALOG_VERSION` und die
  Version in den `.ct`-Dateien.
- **Versionen** nur zu einem Release und auf Ansage.
- **Vor einem Commit:** `make`, `make check`, `make docs`.
- **Als Submodul:** Ein Projekt ruft das Ziel `viewer` mit absoluten Pfaden für `B`, `O`, `DEVKIT`,
  `HTML_GADGET`, `REACTION_GADGETS` und `OPENURL` auf. Diese Variablen erhalten.
