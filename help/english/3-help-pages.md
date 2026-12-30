# Making help pages

A help is a directory of HTML files.

- The pages are sorted by their file names, numbers count as a whole: `2-...`
  comes before `10-...`. The title of the page is shown.
- A drawer appears with the title of its `index.html`.
- The `index.html` in the main directory is the home page.
- For several languages, every language gets a drawer of its own, named like the
  languages of AmigaOS (`english`, `deutsch` and so on). HelpViewer opens the
  fitting language by itself.

## With Markdown

Markdown is easier than HTML. The program `mdtohtml` (included) converts a whole
directory:

    mdtohtml FROM src ALL TO Help TEMPLATE template.html

Links to other `.md` files then lead to the HTML pages. Dead links are
reported. The template is an HTML file with the placeholders `$title$`,
`$encoding$` and `$body$`; without `TEMPLATE` a simple frame is used.

## Distribution

HelpViewer is released under the MIT License and may be delivered with your own
programs. It looks for the classes `dirtree.gadget` and `html.gadget` in the
system and then in the drawer `Classes/Gadgets` beside itself.
