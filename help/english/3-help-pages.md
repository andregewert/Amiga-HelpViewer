# Making help pages

A help is a directory of HTML files. All you need to make one is a text editor.

## The first page

These lines, saved as `index.html` in an empty directory, are a complete help
already:

    <html>
    <head><title>My Program</title></head>
    <body>
    <h1>My Program</h1>
    <p>Welcome! Go on with the <a href="1-start.html">usage</a>.</p>
    </body>
    </html>

Every other HTML file appears in the table of contents by itself. HelpViewer or
any browser shows the result.

## Structure

- The pages are sorted by their file names, numbers count as a whole: `2-...`
  comes before `10-...`. The title of the page is shown.
- A drawer appears with the title of its `index.html`.
- The `index.html` in the main directory is the home page.
- For several languages, every language gets a drawer of its own, named like the
  languages of AmigaOS (`english`, `deutsch` and so on). HelpViewer opens the
  fitting language by itself.

## More convenient with Markdown (optional)

Instead of writing HTML by hand, you can make the pages from Markdown files.
This is especially convenient for developers who write their documentation in
Markdown anyway. The program `mdtohtml` (included) converts a whole
directory:

    mdtohtml FROM src ALL TO Help TEMPLATE template.html

Links to other `.md` files then lead to the HTML pages. Dead links are
reported. The template is an HTML file with the placeholders `$title$`,
`$encoding$` and `$body$`; without `TEMPLATE` a simple frame is used.

## With TinyDev

The editor [TinyDev](https://github.com/andregewert/Amiga-TinyDev) is a convenient
development environment for documentation projects:

- The project template *Help pages* sets up everything: sample pages, a page
  template and the commands of the *Build* menu.
- *Build* converts the pages, *Run* shows them in HelpViewer.
- While you write, TinyDev highlights the Markdown syntax, lists the headings
  and reports dead links.

## Distribution

HelpViewer is released under the MIT License and may be delivered with your own
programs. It looks for the classes `dirtree.gadget` and `html.gadget` in the
system and then in the drawer `Classes/Gadgets` beside itself.
