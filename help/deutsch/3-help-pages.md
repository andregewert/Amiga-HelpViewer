# Eigene Hilfeseiten erstellen

Eine Hilfe ist ein Verzeichnis mit HTML-Dateien.

- Die Seiten werden nach ihren Dateinamen sortiert, Zahlen zählen dabei als
  Ganzes: `2-...` steht vor `10-...`. Angezeigt wird der Titel der Seite.
- Ein Unterverzeichnis erscheint mit dem Titel seiner `index.html`.
- Die `index.html` im Hauptverzeichnis ist die Startseite.
- Für mehrere Sprachen erhält jede Sprache ein eigenes Verzeichnis, benannt wie
  die Sprachen von AmigaOS (`english`, `deutsch` usw.). Der HelpViewer öffnet
  automatisch die passende Sprache.

## Mit Markdown

Einfacher als HTML ist Markdown. Das mitgelieferte Programm `mdtohtml` wandelt
ein ganzes Verzeichnis um:

    mdtohtml FROM src ALL TO Help TEMPLATE template.html

Links auf andere `.md`-Dateien führen danach zu den HTML-Seiten. Tote Links
werden gemeldet. Die Vorlage ist eine HTML-Datei mit den Platzhaltern
`$title$`, `$encoding$` und `$body$`; ohne `TEMPLATE` wird ein einfacher Rahmen
verwendet.

## Weitergabe

Der HelpViewer steht unter der MIT-Lizenz und darf mit eigenen Programmen
weitergegeben werden. Er sucht die Klassen `dirtree.gadget` und `html.gadget`
im System und danach neben sich im Verzeichnis `Classes/Gadgets`.
