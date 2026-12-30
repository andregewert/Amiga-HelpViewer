/**
 * @file test_htmlfind.c
 * @brief Host-native tests of the search in HTML pages.
 */
#include "htmlfind.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Most anchors the tests note. */
#define MAX_ANCHORS 8

/**
 * @brief Assert two texts are equal.
 * @param got The text found.
 * @param expected The text expected.
 */
static void same(const char *got, const char *expected)
{
    if (strcmp(got, expected) != 0) { fprintf(stderr, "got \"%s\", expected \"%s\"\n", got, expected); assert(0); }
}

/**
 * @brief Assert the plain text of a page (in buffers without a byte to
 *        spare, so the sanitizer sees any access outside).
 * @param html The page.
 * @param expected Its text.
 */
static void plain(const char *html, const char *expected)
{
    size_t size = strlen(html);
    char *text = malloc(size + (size == 0)), *out = malloc(size + 1);
    long count, n;
    assert(text != NULL && out != NULL);
    memcpy(text, html, size);
    n = html_plain(text, (long)size, out, NULL, 0, &count);
    assert(n >= 0 && (size_t)n <= size);
    out[n] = '\0';
    same(out, expected);
    free(text);
    free(out);
}

/**
 * @brief Assert the anchor before the first hit in a page.
 * @param html The page.
 * @param query The text to find.
 * @param expected The anchor's name, NULL for none.
 */
static void anchor(const char *html, const char *query, const char *expected)
{
    HtmlAnchor anchors[MAX_ANCHORS];
    char out[400], q[40], name[40];
    long count, n, at, i;
    assert(strlen(html) < sizeof(out));
    n = html_plain(html, (long)strlen(html), out, anchors, MAX_ANCHORS, &count);
    assert(count <= MAX_ANCHORS);
    strcpy(q, query);
    text_query(q);
    at = text_find(out, n, 0, q);
    assert(at >= 0);
    i = anchor_before(anchors, count, at);
    if (expected == NULL) { assert(i == -1); return; }
    assert(i >= 0);
    memcpy(name, html + anchors[i].name, (size_t)anchors[i].length);
    name[anchors[i].length] = '\0';
    same(name, expected);
}

/**
 * @brief Assert the passages of all hits, joined with '|'.
 * @param text The plain text.
 * @param query The text to find.
 * @param width Characters of a passage.
 * @param expected The passages.
 */
static void passages(const char *text, const char *query, long width, const char *expected)
{
    char q[40], out[100], all[400] = "";
    long size = (long)strlen(text), at = 0, n;
    strcpy(q, query);
    n = text_query(q);
    while ((at = text_find(text, size, at, q)) >= 0) {
        long next = text_passage(text, size, at, n, out, width + 1);
        assert(next >= at + n && next <= size && (long)strlen(out) <= width);
        if (all[0] != '\0') strcat(all, "|");
        strcat(all, out);
        at = next;
    }
    same(all, expected);
}

/** @brief Read random mixtures of markup, to find accesses outside the text. */
static void random_pages(void)
{
    static const char *const parts[] = {
        "<", ">", "</", "<!--", "-->", "<title", "</title>", "<p id=", "\"", "'", "a", "=", " ", "&",
        "&amp;", "&hellip;", "\xE2\x80", "\xE2\x80\xA6", "\xC3", "\xC3\xA4", "<script>", "</script", "<a name=x>", "/", "&#", ";",
        "<br>", "wort", "\n"
    };
    int round, k;
    srand(1);
    for (round = 0; round < 20000; ++round) {
        char html[200], *text, *out, passage[16];
        HtmlAnchor anchors[2];
        size_t size;
        long count, n, at = 0;
        html[0] = '\0';
        for (k = rand() % 16; k > 0; --k) strcat(html, parts[(size_t)rand() % (sizeof(parts) / sizeof(parts[0]))]);
        size = strlen(html);
        text = malloc(size + 1);
        out = malloc(size + 1);
        assert(text != NULL && out != NULL);
        text = realloc(text, size + (size == 0));
        out = realloc(out, size + (size == 0));
        assert(text != NULL && out != NULL);
        memcpy(text, html, size);
        n = html_plain(text, (long)size, out, anchors, 2, &count);
        assert(n >= 0 && (size_t)n <= size);
        while ((at = text_find(out, n, at, "a")) >= 0) at = text_passage(out, n, at, 1, passage, sizeof(passage));
        free(text);
        free(out);
    }
}

/**
 * @brief Run the tests.
 * @return 0 when all assertions pass.
 */
int main(void)
{
    char q[60];

    plain("", "");
    plain("<html><head><title>Titel</title><style>p { x }</style></head>\n<body>\n<h1 id=\"a\">Eins</h1>\n"
          "<p>Ein  <b>fett</b>es\nWort.</p></body></html>", "Eins\nEin fettes Wort.");
    plain("<table><tr><th>Taste</th><td>Amiga+O</td></tr><tr><td>x</td></tr></table>", "Taste Amiga+O\nx");
    plain("a<br>b<!-- c <p> d -->e<script>if (a < b) x('</p>');</SCRIPT>f", "a be\nf");
    plain("Gr&ouml;&szlig;e &lt;b&gt; &amp;&nbsp;mehr&shy;zeilig &unknown;", "Gr\xF6\xDF" "e <b> & mehrzeilig &unknown;");
    plain("Gr\xC3\xB6\xC3\x9F" "e \xE2\x80\x9Ex\xE2\x80\x9C \xE2\x80\x93 y&hellip; &#8212; \xF6", "Gr\xF6\xDF" "e \"x\" - y... - \xF6");
    plain("a < b, 3<4 <", "a < b, 3<4 <");
    plain("<!DOCTYPE html><?xml x?>a<a title=\"1 > 2\" href='x>y'>b</a>", "ab");
    plain("<header>oben</header>unten", "oben\nunten");
    plain("x<!-- offen", "x");
    plain("x<p id=\"offen", "x");
    plain("<title>offen", "");

    strcpy(q, "  Verzeichnis \t \xD6" "FFNEN ");
    assert(text_query(q) == 18);
    same(q, "verzeichnis \xF6" "ffnen");
    strcpy(q, " \t ");
    assert(text_query(q) == 0);

    assert(text_find("abc ABC", 7, 0, "abc") == 0);
    assert(text_find("abc ABC", 7, 1, "abc") == 4);
    assert(text_find("abc AB", 6, 1, "abc") == -1);
    assert(text_find("\xDC" "ber", 4, 0, "\xFC" "ber") == 0);
    assert(text_find("\xD7", 1, 0, "\xF7") == -1);     /* times and divide are no pair */
    assert(text_find("ab\ncd", 5, 0, "b c") == -1);     /* not across paragraphs */

    passages("eins zwei\ndrei vier\nf\xFCnf", "VIER", 40, "drei vier");
    passages("wort und wort\nnoch ein Wort", "wort", 40, "wort und wort|noch ein Wort");
    passages("Eins zwei drei vier f\xFCnf sechs sieben acht neun zehn", "sechs", 30, "...f\xFCnf sechs sieben acht...");
    passages("Eins zwei drei vier f\xFCnf sechs sieben acht neun zehn", "eins", 20, "Eins zwei drei...");
    passages("Eins zwei drei vier f\xFCnf sechs sieben acht neun zehn", "zehn", 20, "...zehn");
    passages("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "aaaaaaaaaaaaaaaaaaaa", 16, "aaaaaaaaaa...");
    passages("nichts", "wort", 16, "");

    anchor("<p>vorn</p><h1 id=\"eins\">Eins</h1><p>Text</p><h2 id='zwei'>Zwei</h2>mehr", "text", "eins");
    anchor("<p>vorn</p><h1 id=\"eins\">Eins</h1><p>Text</p><h2 id='zwei'>Zwei</h2>mehr", "zwei", "zwei");
    anchor("<p>vorn</p><h1 id=\"eins\">Eins</h1>", "vorn", NULL);
    anchor("<h2><a NAME=tasten>Tasten</a></h2><meta name=\"x\"><input name=y>Ende", "ende", "tasten");
    random_pages();
    puts("htmlfind tests passed");
    return 0;
}
