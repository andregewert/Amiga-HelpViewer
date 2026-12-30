/**
 * @file htmlfind.h
 * @brief Searching the text of HTML pages (portable, no Amiga headers).
 *
 * html_plain() turns a page into its text and notes the anchors in it,
 * text_find() finds a text in that without regard to case, text_passage()
 * cuts out the words around a hit for a list and anchor_before() names the
 * anchor a hit is shown at.
 */
#ifndef HELPVIEWER_HTMLFIND_H
#define HELPVIEWER_HTMLFIND_H

/** An anchor of a page: an "id" of any element or the "name" of an "a". */
typedef struct HtmlAnchor {
    long at;            /**< its position in the plain text */
    long name;          /**< position of its name in the HTML text */
    long length;        /**< length of the name */
} HtmlAnchor;

/**
 * @brief Turn a page into plain text.
 *
 * Tags, comments, scripts, style sheets and the title are left out, white
 * space becomes single spaces, characters are read with html_char(), soft
 * hyphens are dropped. A new paragraph, heading, list item or table row
 * starts after a '\\n'; table cells and line breaks are separated by a
 * space, and tags within a line (such as "b") by nothing.
 *
 * @param text The HTML text (need not be terminated).
 * @param size Its length.
 * @param[out] out Buffer of at least @p size characters; it may not be
 *             @p text. The result is not terminated.
 * @param[out] anchors The anchors in the order of the text, or NULL.
 * @param max Number of anchors that fit in there; more are left out.
 * @param[out] count Number of anchors in the page (may exceed @p max).
 * @return Length of the plain text.
 */
long html_plain(const char *text, long size, char *out, HtmlAnchor *anchors, long max, long *count);

/**
 * @brief Prepare a text to search for: lower case, single spaces, none at
 *        its ends.
 * @param[in,out] query The text.
 * @return Its length; 0 if there is nothing to search for.
 */
long text_query(char *query);

/**
 * @brief Find a text, ignoring the case of all letters of ISO-8859-1.
 * @param text Where to search (need not be terminated).
 * @param size Its length.
 * @param from The first position a hit may start at.
 * @param query The text to find, prepared by text_query(), not empty.
 * @return Position of the hit, or -1.
 */
long text_find(const char *text, long size, long from, const char *query);

/**
 * @brief Cut out the passage around a hit: its line of the plain text, or
 *        the words around the hit with "..." where something is left out.
 * @param text The plain text.
 * @param size Its length.
 * @param at Position of the hit.
 * @param length Its length.
 * @param[out] out Buffer for the passage, terminated.
 * @param out_size Its size, at least 16.
 * @return Position after the passage (after the hit at least), where the
 *         search for the next passage goes on.
 */
long text_passage(const char *text, long size, long at, long length, char *out, long out_size);

/**
 * @brief Find the last anchor at or before a position.
 * @param anchors The anchors from html_plain().
 * @param count Number of them.
 * @param at The position in the plain text.
 * @return Its index, or -1 if there is none.
 */
long anchor_before(const HtmlAnchor *anchors, long count, long at);

#endif
