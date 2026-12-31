# HelpViewer

*[Deutsche Fassung](README.de.md)*

HelpViewer shows a directory of HTML pages on **AmigaOS 3.2**, for example the help of a program:
a table of contents with the titles of the pages on the left, the selected page on the right. It
was made for the editor [TinyDev](https://github.com/andregewert/Amiga-TinyDev) and works with any
directory of HTML pages.

## Why HelpViewer?

* **No file format of its own:** a help consists of ordinary HTML files in a directory. There is
  no special syntax to learn, no compiler and no project file.
* **A text editor is enough:** nothing else is needed to write a help. The table of contents makes
  itself from the titles of the pages.
* **Markdown, if you like:** if you prefer to write in Markdown, convert your texts with
  `mdtohtml` (included). This is very convenient for developers, but not required.
* **Ready-made development environment:** [TinyDev](https://github.com/andregewert/Amiga-TinyDev) has a
  project template for help pages, checks the links while you write and converts and shows the
  pages from its menu.
* **Readable everywhere:** the same pages can be viewed in your favourite browser, on the Amiga
  and on any other computer, and put on the web as they are.
* **Light and fast:** HelpViewer is a small program, not a full browser. In return it always shows
  a clear table of contents.
* **Simple search across the whole documentation:** one search goes through all pages and lists the
  passages found; a double-click leads there.
* **Excellent printing:** pages go to the printer through its driver or are saved as PostScript or
  PDF, with paper size, margins and page numbers.

## More features

* Several languages: the drawer of the user's language is opened
* Home, Back and Forward, copying text, links to the web
* One window per application, however often its help is called
* `mdtohtml` reports dead links
* MIT License: deliver HelpViewer with your own programs

## Requirements

* AmigaOS 3.2
* `dirtree.gadget` and `html.gadget` (included)
* Optional: `htmlttf.gadget` from [html_gadget](https://aminet.net/package/dev/gui/html_gadget) for
  TrueType fonts, [openurl.library](https://github.com/jens-maus/libopenurl) for web links

## Options

```
HelpViewer [DIR] <directory or page> [TTF] [FONTSET Vera|DejaVu|Noto] [SIZE n] [PORTNAME <name>]
```

| Option, tool type | Meaning |
|---|---|
| `DIR` | Directory or page to show |
| `TTF` | Use `htmlttf.gadget` |
| `FONTSET`, `SIZE` | Font family and size for `TTF` |
| `PORTNAME` | One window per name: a later start with the same name shows its page there |

How to make help pages is described in the [help](help/english/3-help-pages.md).

## Building

Needs [bebbo's amiga-gcc](https://github.com/bebbo/amiga-gcc) with NDK 3.2 in `/opt/amiga` (or
`make PREFIX=...`), a C compiler for the host and Python 3.

```
git clone --recursive https://github.com/andregewert/Amiga-HelpViewer.git
make          # everything in bin/, laid out as on the Amiga
make check    # host tests
make dist     # Aminet archive dist/HelpViewer.lha
```

## Icons

The **Masonicons** in the archive were made by **Martin "Mason" Merz**
([masonicons.info](http://www.masonicons.info/)). Many thanks for them! They are used with his kind
permission and are not covered by the MIT License.

## Author

**André Gewert**  
Elisenstraße 4  
23554 Lübeck, Germany  
[agewert@ubergeek.de](mailto:agewert@ubergeek.de) · [www.ubergeek.de](https://www.ubergeek.de)

If you like this software and want to say thank you or support me, please send a postcard
to the address above.

Most of the code was written with [Claude Code](https://claude.com/claude-code) (Anthropic).
Concept, decisions and tests on the Amiga: André Gewert.

## License

MIT, see [LICENSE](LICENSE). The libraries used have their own licences: md4c (in `mdtohtml`) MIT,
the headers of openurl.library see its project.
