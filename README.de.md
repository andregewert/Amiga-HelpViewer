# HelpViewer

*[English version](README.md)*

Der HelpViewer zeigt unter **AmigaOS 3.2** ein Verzeichnis mit HTML-Seiten an, zum Beispiel die
Hilfe eines Programms: links ein Inhaltsverzeichnis mit den Titeln der Seiten, rechts die
ausgewählte Seite. Er ist für den Editor [TinyDev](https://github.com/andregewert/Amiga-TinyDev)
entstanden und funktioniert mit jedem Verzeichnis aus HTML-Seiten.

* Das Inhaltsverzeichnis entsteht aus den Dateien selbst, ein Index ist nicht nötig
* Mehrere Sprachen: die Schublade der eigenen Sprache wird geöffnet
* Startseite, Zurück und Vor, Text kopieren, Links ins Internet
* Druckt die Seite als Grafik, PostScript oder PDF
* Ein Fenster pro Anwendung, auch bei mehrfachem Aufruf der Hilfe
* `mdtohtml` (liegt bei) macht Hilfeseiten aus Markdown-Dateien und meldet tote Links

## Voraussetzungen

* AmigaOS 3.2
* `dirtree.gadget` und `html.gadget` (liegen bei)
* Optional: `htmlttf.gadget` aus [html_gadget](https://aminet.net/package/dev/gui/html_gadget) für
  Truetype-Schriften, [openurl.library](https://github.com/jens-maus/libopenurl) für Links ins
  Internet

## Optionen

```
HelpViewer [DIR] <Verzeichnis oder Seite> [TTF] [FONTSET Vera|DejaVu|Noto] [SIZE n] [PORTNAME <Name>]
```

| Option, Tooltype | Bedeutung |
|---|---|
| `DIR` | Anzuzeigendes Verzeichnis oder Seite |
| `TTF` | `htmlttf.gadget` benutzen |
| `FONTSET`, `SIZE` | Schriftfamilie und Schriftgröße für `TTF` |
| `PORTNAME` | Ein Fenster pro Name: ein weiterer Start mit demselben Namen zeigt seine Seite dort |

Wie Hilfeseiten entstehen, beschreibt die [Hilfe](help/deutsch/3-help-pages.md).

## Bauen

Benötigt [bebbos amiga-gcc](https://github.com/bebbo/amiga-gcc) mit NDK 3.2 in `/opt/amiga` (sonst
`make PREFIX=...`), einen C-Compiler für den Host und Python 3.

```
git clone --recursive https://github.com/andregewert/Amiga-HelpViewer.git
make          # alles in bin/, aufgebaut wie auf dem Amiga
make check    # Host-Tests
make dist     # Aminet-Archiv dist/HelpViewer.lha
```

## Autor

**André Gewert**  
Elisenstraße 4  
23554 Lübeck  
[agewert@ubergeek.de](mailto:agewert@ubergeek.de) · [www.ubergeek.de](https://www.ubergeek.de)

Wer sich bedanken oder mich unterstützen möchte, schickt mir gern eine Postkarte an die Adresse
oben.

Der größte Teil des Codes wurde mit [Claude Code](https://claude.com/claude-code) (Anthropic)
geschrieben. Konzept, Entscheidungen und Tests auf dem Amiga: André Gewert.

## Lizenz

MIT, siehe [LICENSE](LICENSE). Die benutzten Bibliotheken haben eigene Lizenzen: md4c (in
`mdtohtml`) MIT, die Header von openurl.library siehe deren Projekt. Die Masonicons stammen von
Martin "Mason" Merz ([masonicons.info](http://masonicons.info/)) und werden mit seiner freundlichen
Genehmigung benutzt; sie stehen nicht unter der MIT-Lizenz.
