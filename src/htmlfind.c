/**
 * @file htmlfind.c
 * @brief Searching the text of HTML pages (portable, no Amiga headers).
 *
 * Plain C without the C library, like htmltitle.c. The pages are read
 * tolerantly: a '<' that starts no tag is text, a tag or comment without
 * an end reaches to the end of the page.
 */
#include "htmlfind.h"
#include "htmltitle.h"

/** What a tag puts between the texts before and after it. */
enum {
    SEP_NONE = 0,       /**< nothing: the word goes on */
    SEP_SPACE,          /**< a space */
    SEP_LINE            /**< '\n': another paragraph */
};

/** Tags within a line, they separate nothing. */
static const char *const inline_tags[] = {
    "a", "abbr", "acronym", "b", "bdo", "big", "cite", "code", "del", "dfn", "em", "font", "i",
    "img", "ins", "kbd", "label", "mark", "nobr", "q", "s", "samp", "small", "span", "strike",
    "strong", "sub", "sup", "tt", "u", "var", "wbr", 0
};
/** Tags that separate words of the same passage. */
static const char *const space_tags[] = { "br", "dd", "td", "th", 0 };
/** Elements whose content is no text of the page. */
static const char *const skipped_tags[] = { "script", "style", "title", 0 };

/**
 * @brief Fold a letter of ISO-8859-1 to lower case.
 * @param c The character.
 * @return Its lower-case form.
 */
static unsigned char fold(char c)
{
    unsigned char u = (unsigned char)c;
    if ((u >= 'A' && u <= 'Z') || (u >= 0xC0 && u <= 0xDE && u != 0xD7)) return (unsigned char)(u + 32);
    return u;
}

/**
 * @brief Tell whether a character is white space.
 * @param c The character.
 * @return Non-zero if it is.
 */
static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

/**
 * @brief Tell whether a character is an ASCII letter.
 * @param c The character.
 * @return Non-zero if it is.
 */
static int is_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/**
 * @brief Compare a part of the text with a name, ignoring case.
 * @param s The part.
 * @param n Its length.
 * @param name The name (lower case).
 * @return Non-zero if they are equal.
 */
static int is_name(const char *s, long n, const char *name)
{
    long i;
    for (i = 0; i < n && name[i] != '\0' && fold(s[i]) == (unsigned char)name[i]; ++i) ;
    return i == n && name[i] == '\0';
}

/**
 * @brief Tell whether a name is in a list.
 * @param s The name.
 * @param n Its length.
 * @param list The list, ended by 0.
 * @return Non-zero if it is.
 */
static int in_list(const char *s, long n, const char *const *list)
{
    for (; *list != 0; ++list)
        if (is_name(s, n, *list)) return 1;
    return 0;
}

/**
 * @brief Skip the content of an element that is no text.
 * @param text The HTML text.
 * @param size Its length.
 * @param i Position after the start tag.
 * @param name The element's name in the text.
 * @param n Length of the name.
 * @return Position of its end tag, or @p size.
 */
static long skip_content(const char *text, long size, long i, const char *name, long n)
{
    long k;
    for (; i + 2 + n <= size; ++i) {
        if (text[i] != '<' || text[i + 1] != '/') continue;
        for (k = 0; k < n && fold(text[i + 2 + k]) == fold(name[k]); ++k) ;
        if (k == n) return i;
    }
    return size;
}

/**
 * @brief Skip a comment ("<!--" to "-->") or a declaration ("<!" or "<?"
 *        to ">").
 * @param text The HTML text.
 * @param size Its length.
 * @param i Position of the '<'.
 * @return Position after it.
 */
static long skip_markup(const char *text, long size, long i)
{
    if (i + 3 < size && text[i + 1] == '!' && text[i + 2] == '-' && text[i + 3] == '-') {
        for (i += 4; i + 2 < size; ++i)
            if (text[i] == '-' && text[i + 1] == '-' && text[i + 2] == '>') return i + 3;
        return size;
    }
    while (i < size && text[i] != '>') ++i;
    return i < size ? i + 1 : size;
}

long html_plain(const char *text, long size, char *out, HtmlAnchor *anchors, long max, long *count)
{
    long i = 0, n = 0;
    int sep = SEP_NONE;
    *count = 0;
    while (i < size) {
        char c = text[i], chars[HTML_CHAR_MAX];
        long used;
        int k, written;
        if (is_space(c)) {
            if (sep == SEP_NONE) sep = SEP_SPACE;
            ++i;
            continue;
        }
        if (c == '<' && i + 1 < size && (text[i + 1] == '!' || text[i + 1] == '?')) {
            i = skip_markup(text, size, i);
            continue;
        }
        if (c == '<' && i + 1 < size &&
            (is_letter(text[i + 1]) || (text[i + 1] == '/' && i + 2 < size && is_letter(text[i + 2])))) {
            int end = text[i + 1] == '/';
            long name = i + 1 + end, length;
            for (i = name; i < size && !is_space(text[i]) && text[i] != '>' && text[i] != '/'; ++i) ;
            length = i - name;
            while (i < size && text[i] != '>') {        /* the attributes */
                long attr, attr_length, value, value_length;
                if (is_space(text[i]) || text[i] == '/' || text[i] == '=') { ++i; continue; }
                for (attr = i; i < size && !is_space(text[i]) && text[i] != '=' && text[i] != '>' &&
                               text[i] != '/'; ++i) ;
                attr_length = i - attr;
                while (i < size && is_space(text[i])) ++i;
                if (i >= size || text[i] != '=') continue;
                for (++i; i < size && is_space(text[i]); ++i) ;
                if (i < size && (text[i] == '"' || text[i] == '\'')) {
                    char quote = text[i++];
                    for (value = i; i < size && text[i] != quote; ++i) ;
                    value_length = i - value;
                    if (i < size) ++i;
                } else {
                    for (value = i; i < size && !is_space(text[i]) && text[i] != '>'; ++i) ;
                    value_length = i - value;
                }
                if (!end && value_length > 0 &&
                    (is_name(text + attr, attr_length, "id") ||
                     (is_name(text + attr, attr_length, "name") && is_name(text + name, length, "a")))) {
                    if (anchors != 0 && *count < max) {
                        anchors[*count].at = n;
                        anchors[*count].name = value;
                        anchors[*count].length = value_length;
                    }
                    ++*count;
                }
            }
            if (i < size) ++i;                          /* the '>' */
            if (in_list(text + name, length, inline_tags)) continue;
            if (!in_list(text + name, length, space_tags)) sep = SEP_LINE;
            else if (sep == SEP_NONE) sep = SEP_SPACE;
            if (!end && in_list(text + name, length, skipped_tags))
                i = skip_content(text, size, i, text + name, length);
            continue;
        }
        written = html_char(text + i, size - i, &used, chars);
        i += used;
        if (chars[0] == (char)173) continue;            /* soft hyphen */
        if (chars[0] == (char)160 || is_space(chars[0])) {
            if (sep == SEP_NONE) sep = SEP_SPACE;
            continue;
        }
        /* the separator fits: at least one character was read for it */
        if (sep != SEP_NONE && n > 0) out[n++] = sep == SEP_LINE ? '\n' : ' ';
        sep = SEP_NONE;
        for (k = 0; k < written; ++k) out[n++] = chars[k];
    }
    return n;
}

long text_query(char *query)
{
    long i, n = 0;
    int space = 0;
    for (i = 0; query[i] != '\0'; ++i) {
        if (is_space(query[i]) || query[i] == (char)160) {
            space = n > 0;
            continue;
        }
        if (space) query[n++] = ' ';
        space = 0;
        query[n++] = (char)fold(query[i]);
    }
    query[n] = '\0';
    return n;
}

long text_find(const char *text, long size, long from, const char *query)
{
    unsigned char first = (unsigned char)query[0];
    long i, k;
    for (i = from; i < size; ++i) {
        if (fold(text[i]) != first) continue;
        for (k = 1; query[k] != '\0' && i + k < size && fold(text[i + k]) == (unsigned char)query[k]; ++k) ;
        if (query[k] == '\0') return i;
    }
    return -1;
}

long text_passage(const char *text, long size, long at, long length, char *out, long out_size)
{
    long start = at, end = at + length, room = out_size - 1, first, last, n = 0, i;
    while (start > 0 && text[start - 1] != '\n') --start;
    while (end < size && text[end] != '\n') ++end;
    first = start;
    last = end;
    if (end - start > room) {
        room -= 6;                                      /* "..." at both ends */
        if (at - start > room / 3) {
            /* some words before the hit, from the start of a word */
            first = length > room - room / 3 ? at : at - room / 3;
            for (i = first; i <= at && text[i - 1] != ' '; ++i) ;
            if (i <= at) first = i;
        }
        if (end - first > room) {
            last = first + room;
            for (i = last; i > at + length && text[i] != ' '; --i) ;
            if (i > at + length) last = i;
        }
    }
    if (first > start) for (i = 0; i < 3; ++i) out[n++] = '.';
    for (i = first; i < last; ++i) out[n++] = text[i];
    if (last < end) for (i = 0; i < 3; ++i) out[n++] = '.';
    out[n] = '\0';
    return last > at + length ? last : at + length;
}

long anchor_before(const HtmlAnchor *anchors, long count, long at)
{
    long i = count;
    while (i > 0 && anchors[i - 1].at > at) --i;
    return i - 1;
}
