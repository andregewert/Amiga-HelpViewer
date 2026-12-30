# Optionen und Tooltypes

    HelpViewer [DIR] <Verzeichnis oder Seite> [TTF] [FONTSET Vera|DejaVu|Noto]
               [SIZE n] [PORTNAME <Name>]

Alle Optionen gibt es auch als Tooltypes des Programm-Icons. Angaben in der
Shell haben Vorrang.

|Option|Bedeutung|
|---|---|
|`DIR`|Anzuzeigendes Verzeichnis oder Seite|
|`TTF`|Truetype-Schriften verwenden; benötigt `htmlttf.gadget`|
|`FONTSET`|Schriftfamilie für `TTF`: `Vera`, `DejaVu` oder `Noto`|
|`SIZE`|Schriftgröße für `TTF` (Standard: 10)|
|`PORTNAME`|Nur ein Fenster pro Name: Ein weiterer Start mit demselben Namen zeigt seine Seite im bereits laufenden HelpViewer an|

Der HelpViewer speichert die Fensterposition (*Projekt / Fenster fixieren*) und
die Druckeinstellungen ebenfalls als Tooltypes.

`htmlttf.gadget` gehört nicht zu diesem Paket. Es ist im Paket
[html_gadget](http://aminet.net/package/dev/gui/html_gadget) im Aminet
enthalten.

## Aus einem eigenen Programm starten

Ein Programm startet den HelpViewer am besten mit `PORTNAME` und seinem eigenen
Namen. Dann öffnet sich auch bei mehrfachem Aufruf der Hilfe nur ein Fenster:

    HelpViewer PROGDIR:Help/kapitel.html PORTNAME MeinProgramm
