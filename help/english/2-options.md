# Options and tool types

    HelpViewer [DIR] <directory or page> [TTF] [FONTSET Vera|DejaVu|Noto]
               [SIZE n] [PORTNAME <name>]

All options are tool types of the program icon as well. Arguments in the Shell
win over them.

|Option|Meaning|
|---|---|
|`DIR`|Directory or page to show|
|`TTF`|Use TrueType fonts; needs `htmlttf.gadget`|
|`FONTSET`|Font family for `TTF`: `Vera`, `DejaVu` or `Noto`|
|`SIZE`|Font size for `TTF` (default: 10)|
|`PORTNAME`|One window per name: a later start with the same name shows its page in the HelpViewer already running|

HelpViewer keeps the window position (*Project / Snapshot Window*) and the
print settings as tool types, too.

`htmlttf.gadget` is not part of this package. It is included in the package
[html_gadget](http://aminet.net/package/dev/gui/html_gadget) on Aminet.

## Starting it from your own program

A program should start HelpViewer with `PORTNAME` and its own name. Then only
one window opens, however often the help is called:

    HelpViewer PROGDIR:Help/chapter.html PORTNAME MyProgram
