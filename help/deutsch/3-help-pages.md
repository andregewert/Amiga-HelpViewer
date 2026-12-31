# Eigene Hilfeseiten erstellen

Eine Hilfe ist ein Verzeichnis mit HTML-Dateien. Zum Erstellen reicht ein
Texteditor.

## Die erste Seite

Diese Zeilen, als `index.html` in einem leeren Verzeichnis gespeichert, sind
bereits eine vollständige Hilfe:

    <html>
    <head><title>Mein Programm</title></head>
    <body>
    <h1>Mein Programm</h1>
    <p>Willkommen! Weiter geht es mit der <a href="1-start.html">Bedienung</a>.</p>
    </body>
    </html>

Jede weitere HTML-Datei erscheint automatisch im Inhaltsverzeichnis. Ob alles
stimmt, zeigt der HelpViewer oder jeder Browser.

## Aufbau

- Die Seiten werden nach ihren Dateinamen sortiert, Zahlen zählen dabei als
  Ganzes: `2-...` steht vor `10-...`. Angezeigt wird der Titel der Seite.
- Ein Unterverzeichnis erscheint mit dem Titel seiner `index.html`.
- Die `index.html` im Hauptverzeichnis ist die Startseite.
- Für mehrere Sprachen erhält jede Sprache ein eigenes Verzeichnis, benannt wie
  die Sprachen von AmigaOS (`english`, `deutsch` usw.). Der HelpViewer öffnet
  automatisch die passende Sprache.

## Bequemer mit Markdown (optional)

Statt HTML von Hand zu schreiben, können die Seiten auch aus Markdown-Dateien
erzeugt werden. Für Entwickler, die ihre Dokumentation ohnehin in Markdown
schreiben, ist das besonders bequem. Das mitgelieferte Programm `mdtohtml`
wandelt ein ganzes Verzeichnis um:

    mdtohtml FROM src ALL TO Help TEMPLATE template.html

Links auf andere `.md`-Dateien führen danach zu den HTML-Seiten. Tote Links
werden gemeldet. Die Vorlage ist eine HTML-Datei mit den Platzhaltern
`$title$`, `$encoding$` und `$body$`; ohne `TEMPLATE` wird ein einfacher Rahmen
verwendet.

## Mit TinyDev

Der Editor [TinyDev](https://github.com/andregewert/Amiga-TinyDev) ist eine bequeme
Entwicklungsumgebung für Dokumentationsprojekte:

- Die Projektvorlage *Hilfeseiten* richtet alles ein: Beispielseiten, eine
  Seitenvorlage und die Befehle des Menüs *Erstellen*.
- *Erstellen* wandelt die Seiten um, *Ausführen* zeigt sie im HelpViewer an.
- Beim Schreiben hebt TinyDev die Markdown-Syntax hervor, listet die
  Überschriften auf und meldet tote Links.

## Weitergabe

Der HelpViewer steht unter der MIT-Lizenz und darf mit eigenen Programmen
weitergegeben werden. Er sucht die Klassen `dirtree.gadget` und `html.gadget`
im System und danach neben sich im Verzeichnis `Classes/Gadgets`.
