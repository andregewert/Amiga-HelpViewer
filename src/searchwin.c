/**
 * @file searchwin.c
 * @brief The search window (Edit/Search): finds a text in all pages of the
 *        help directory shown and lists the passages.
 *
 * A tool window: it stays open next to the main window, whose event loop
 * serves it (search_sigmask(), search_handle()). The search runs step by
 * step in that loop, one directory or page per turn: the window signals
 * itself for the next one, so both windows stay usable and the search can
 * be stopped. The pages are searched in the order of the tree, a
 * directory's index page first; the text is found and the passages are cut
 * by htmlfind.c. Links are not followed.
 *
 * The rows are collected and put into the list twice a second, as the list
 * is drawn anew each time. While a mouse button is held nothing is
 * searched: Intuition may hold the layers then (a window is moved, a menu
 * is open), and a gadget method called meanwhile can hang the system.
 *
 * A row's user data is the page's path with "#" and the last anchor before
 * the passage (a heading's, usually), so a double-click shows the page
 * there. The passage is not marked in the page: html.gadget has no
 * attribute for that.
 */
#include "helpviewer.h"
#include "helpviewer_strings.h"
#include "htmlfind.h"
#include "htmltitle.h"
#include "natsort.h"

#include <exec/memory.h>
#include <dos/dos.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <classes/window.h>
#include <gadgets/layout.h>
#include <gadgets/button.h>
#include <gadgets/listbrowser.h>
#include <gadgets/string.h>
#include <images/label.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/input.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/window.h>
#include <proto/layout.h>
#include <proto/button.h>
#include <proto/listbrowser.h>
#include <proto/string.h>
#include <proto/label.h>
#include <clib/alib_protos.h>

#include <string.h>

extern struct Library *StringBase;      /* printwin.c, closed by print_cleanup() */
struct Device *InputBase = NULL;        /**< input.device, for PeekQualifier() */

/** Gadget IDs. */
enum { SR_TEXT = 600, SR_SEARCH, SR_LIST, SR_STATUS, SR_SHOW, SR_STOP, SR_CLOSE };
/** Columns of the list. */
enum { COL_PAGE = 0, COL_PASSAGE, COL_COUNT };

#define TEXT_MAX 80             /**< longest text to search for */
#define PASSAGE_SIZE 100        /**< size of a passage's buffer */
#define MAX_HITS 500            /**< the search ends after so many passages */
#define MAX_DEPTH 16            /**< directories below each other that are searched */
#define UPDATE_TICKS 25         /**< ticks (1/50 s) between two updates of the list */
#define FOCUS_TICKS 5           /**< IntuiTicks (1/10 s) within which the field gets the focus */
#define WHEEL_ROWS 3            /**< rows per step of the mouse wheel */
#define KEY_UP 0x4C             /**< raw key: cursor up */
#define KEY_DOWN 0x4D           /**< raw key: cursor down */
#define KEY_WHEEL_UP 0x7A       /**< raw key: mouse wheel up */
#define KEY_WHEEL_DOWN 0x7B     /**< raw key: mouse wheel down */

/** A directory or page that waits to be searched. */
typedef struct Item {
    struct MinNode node;        /**< in sr.work */
    BOOL directory;             /**< a directory, otherwise a page */
    int depth;                  /**< its depth below the root */
    char path[1];               /**< its full path (the structure is allocated longer) */
} Item;

/** State of the window and the search. */
static struct {
    Object *winobj;             /**< window.class object, kept while the window is closed */
    Object *root;               /**< its layout */
    Object *text;               /**< the search field */
    Object *list;               /**< the passages */
    Object *status;             /**< status line */
    Object *stop;               /**< the Stop button */
    struct Window *win;         /**< the open window, NULL if closed */
    struct Window *main;        /**< the viewer's window */
    struct ColumnInfo *columns; /**< the list's columns */
    struct List rows;           /**< the rows shown (LBNA_UserData: the location, AllocVec()) */
    struct List pending;        /**< rows not shown yet */
    struct List work;           /**< Item structures: what is left to search */
    char directory[PATHMAX];    /**< the help directory, "" if none */
    char query[TEXT_MAX + 1];   /**< the text searched for, prepared */
    char message[PATHMAX + 80]; /**< text of the status line */
    long query_length;          /**< length of the query */
    long hits;                  /**< passages found */
    long pages;                 /**< pages they are on */
    long unreadable;            /**< pages and directories that could not be read */
    ULONG updated;              /**< time of the last update of the list (ticks) */
    BYTE signal;                /**< signal for the next step, -1 if not allocated */
    BOOL running;               /**< a search is under way */
    int focus;                  /**< IntuiTicks left to give the field the input focus, 0 = done */
    BOOL hidden;                /**< closed with the iconified main window */
    WORD box[4];                /**< the window's box while it is closed, width 0 if never open */
    struct IOStdReq input;      /**< request input.device was opened with */
} sr = { .signal = -1 };

/**
 * @brief Read an attribute.
 * @param o The object.
 * @param attr The attribute.
 * @return Its value.
 */
static ULONG get(Object *o, ULONG attr)
{
    ULONG v = 0;
    GetAttr(attr, o, &v);
    return v;
}

/**
 * @brief Tell whether a mouse button is held.
 * @return Non-zero if so.
 */
static int mouse_held(void)
{
    if (InputBase == NULL) {
        if (OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)&sr.input, 0) != 0) return 0;
        InputBase = sr.input.io_Device;
    }
    return (PeekQualifier() & (IEQUALIFIER_LEFTBUTTON | IEQUALIFIER_RBUTTON)) != 0;
}

/**
 * @brief The time.
 * @return Ticks (1/50 s) since midnight.
 */
static ULONG now(void)
{
    struct DateStamp ds;
    DateStamp(&ds);
    return (ULONG)ds.ds_Minute * 60 * TICKS_PER_SECOND + (ULONG)ds.ds_Tick;
}

/** @brief Show sr.message in the status line. */
static void show_message(void)
{
    SetGadgetAttrs((struct Gadget *)sr.status, sr.win, NULL, GA_Text, (ULONG)sr.message, TAG_END);
}

/**
 * @brief Give the list its rows.
 * @param rows The rows, ~0 to detach them for changes.
 */
static void set_rows(struct List *rows)
{
    SetGadgetAttrs((struct Gadget *)sr.list, sr.win, NULL, LISTBROWSER_Labels, (ULONG)rows, TAG_END);
}

/**
 * @brief Free the rows of a list that is not attached.
 * @param rows The rows.
 */
static void free_rows(struct List *rows)
{
    struct Node *n;
    while ((n = RemHead(rows)) != NULL) {
        APTR location = NULL;
        GetListBrowserNodeAttrs(n, LBNA_UserData, (ULONG)&location, TAG_END);
        FreeListBrowserNode(n);
        FreeVec(location);
    }
}

/** @brief Put the collected rows into the list. */
static void show_pending(void)
{
    struct Node *n;
    if (IsListEmpty(&sr.pending)) return;
    set_rows((struct List *)~0UL);
    while ((n = RemHead(&sr.pending)) != NULL) AddTail(&sr.rows, n);
    set_rows(&sr.rows);
}

/**
 * @brief Make the Stop button usable or not.
 * @param on Non-zero while a search runs.
 */
static void enable_stop(BOOL on)
{
    SetGadgetAttrs((struct Gadget *)sr.stop, sr.win, NULL, GA_Disabled, (ULONG)!on, TAG_END);
}

/**
 * @brief Append a text to sr.message, as far as it fits.
 * @param text The text.
 */
static void append(const char *text)
{
    strncat(sr.message, text, sizeof(sr.message) - strlen(sr.message) - 1);
}

/**
 * @brief End the search (if one runs) and report what was found.
 * @param reason Text to append, "" if it came to its end.
 */
static void finish(const char *reason)
{
    struct Node *n;
    if (!sr.running) return;
    sr.running = FALSE;
    while ((n = RemHead(&sr.work)) != NULL) FreeVec(n);
    show_pending();
    /* Show (or Return outside the field) opens the first passage */
    if (sr.hits > 0 && get(sr.list, LISTBROWSER_SelectedNode) == 0)
        SetGadgetAttrs((struct Gadget *)sr.list, sr.win, NULL, LISTBROWSER_Selected, 0, TAG_END);
    if (sr.hits > 0) fmt(sr.message, sizeof(sr.message), S(MSG_SR_FOUND), sr.hits, sr.pages);
    else fmt(sr.message, sizeof(sr.message), "%s", S(MSG_SR_NONE));
    if (sr.unreadable > 0) {
        char text[80];
        fmt(text, sizeof(text), S(MSG_SR_UNREADABLE), sr.unreadable);
        append(text);
    }
    append(reason);
    show_message();
    enable_stop(FALSE);
}

/** @brief Ask for the next step of the search. */
static void wake(void)
{
    Signal(FindTask(NULL), 1UL << sr.signal);
}

/**
 * @brief Make an item of the work list.
 * @param directory Its directory.
 * @param name Its name in there, "" for the directory itself.
 * @param is_directory Whether it is a directory.
 * @param depth Its depth.
 * @return The item, or NULL if there is no memory or the path is too long.
 */
static Item *new_item(const char *directory, const char *name, BOOL is_directory, int depth)
{
    ULONG size = (ULONG)(strlen(directory) + strlen(name) + 2);
    Item *item;
    if (size > PATHMAX || (item = AllocVec((ULONG)sizeof(Item) + size, MEMF_ANY)) == NULL) return NULL;
    item->directory = is_directory;
    item->depth = depth;
    strcpy(item->path, directory);
    if (*name != '\0') AddPart((STRPTR)item->path, (STRPTR)name, size);
    return item;
}

/**
 * @brief Tell whether a file is a page, and whether it is an index page.
 * @param name Its name.
 * @return 0 for no page, 1 for a page, 2 for index.html or index.htm.
 */
static int page_kind(const char *name)
{
    size_t n = strlen(name);
    if (Stricmp((STRPTR)name, (STRPTR)"index.html") == 0 || Stricmp((STRPTR)name, (STRPTR)"index.htm") == 0)
        return 2;
    return (n > 5 && Stricmp((STRPTR)name + n - 5, (STRPTR)".html") == 0) ||
           (n > 4 && Stricmp((STRPTR)name + n - 4, (STRPTR)".htm") == 0);
}

/**
 * @brief Read a directory and put its pages and directories in front of
 *        the work list: the index page, then the others in natural order.
 * @param dir The directory.
 * @return Non-zero on success.
 */
static int read_directory(const Item *dir)
{
    struct List found;
    struct FileInfoBlock *fib = NULL;
    struct Node *n;
    BPTR lock;
    int count = 0, ok = 0, i;

    NewList(&found);
    if ((lock = Lock((STRPTR)dir->path, ACCESS_READ)) != 0 &&
        (fib = AllocDosObject(DOS_FIB, NULL)) != NULL && Examine(lock, fib)) {
        ok = 1;
        while (ExNext(lock, fib)) {
            BOOL is_dir = fib->fib_DirEntryType == ST_USERDIR;
            Item *item;
            if (is_dir ? dir->depth >= MAX_DEPTH
                       : fib->fib_DirEntryType >= 0 || !page_kind((const char *)fib->fib_FileName))
                continue;
            if ((item = new_item(dir->path, (const char *)fib->fib_FileName, is_dir, dir->depth + 1)) == NULL) {
                ok = 0;
                continue;
            }
            AddTail(&found, (struct Node *)item);
            ++count;
        }
        if (IoErr() != ERROR_NO_MORE_ENTRIES) ok = 0;
    }
    if (fib != NULL) FreeDosObject(DOS_FIB, fib);
    if (lock != 0) UnLock(lock);
    if (count > 0) {
        /* the items, their names and the order in one block */
        ULONG size = (ULONG)count * (ULONG)(sizeof(Item *) + sizeof(char *) + sizeof(int));
        Item **items = AllocVec(size, MEMF_ANY);
        if (items != NULL) {
            const char **names = (const char **)(items + count);
            int *order = (int *)(names + count);
            for (i = 0; i < count; ++i) {
                items[i] = (Item *)RemHead(&found);
                names[i] = (const char *)FilePart((STRPTR)items[i]->path);
                order[i] = i;
            }
            natural_order(names, order, count);
            for (i = count - 1; i >= 0; --i)
                if (items[order[i]]->directory || page_kind(names[order[i]]) != 2)
                    AddHead(&sr.work, (struct Node *)items[order[i]]);
            for (i = count - 1; i >= 0; --i)
                if (!items[order[i]]->directory && page_kind(names[order[i]]) == 2)
                    AddHead(&sr.work, (struct Node *)items[order[i]]);
            FreeVec(items);
        } else ok = 0;
    }
    while ((n = RemHead(&found)) != NULL) FreeVec(n);
    return ok;
}

/**
 * @brief Add a row to the collected ones.
 * @param path The page.
 * @param anchor The anchor to show it at (not terminated).
 * @param length Its length, 0 for none.
 * @param title The page's title.
 * @param passage The passage.
 * @return Non-zero on success.
 */
static int add_row(const char *path, const char *anchor, long length, const char *title, const char *passage)
{
    ULONG size = (ULONG)strlen(path) + (ULONG)length + 2;
    struct Node *n;
    char *location;
    if (size > PATHMAX) {                       /* the page without the anchor */
        size -= (ULONG)length;
        length = 0;
    }
    if ((location = AllocVec(size, MEMF_ANY)) == NULL) return 0;
    strcpy(location, path);
    if (length > 0) {
        strcat(location, "#");
        strncat(location, anchor, (size_t)length);
    }
    n = AllocListBrowserNode(COL_COUNT, LBNA_UserData, (ULONG)location,
        LBNA_Column, COL_PAGE, LBNCA_CopyText, TRUE, LBNCA_Text, (ULONG)title,
        LBNA_Column, COL_PASSAGE, LBNCA_CopyText, TRUE, LBNCA_Text, (ULONG)passage,
        TAG_END);
    if (n == NULL) {
        FreeVec(location);
        return 0;
    }
    AddTail(&sr.pending, n);
    ++sr.hits;
    return 1;
}

/**
 * @brief Search the text of a page. A page with the text only in its title
 *        gets one row.
 * @param path The page.
 * @param html Its content.
 * @param size Length of the content.
 * @param plain Buffer of the same size for the plain text.
 * @return Non-zero on success, zero if there was no memory for a row.
 */
static int search_text(const char *path, const char *html, long size, char *plain)
{
    char title[128], passage[PASSAGE_SIZE];
    HtmlAnchor *anchors = NULL;
    long count, length, at, before = sr.hits;
    int ok = 1;

    length = html_plain(html, size, plain, NULL, 0, &count);
    at = text_find(plain, length, 0, sr.query);
    if (!html_title(html, size, title, sizeof(title))) {
        strncpy(title, (const char *)FilePart((STRPTR)path), sizeof(title) - 1);
        title[sizeof(title) - 1] = '\0';
    } else if (at < 0 && text_find(title, (long)strlen(title), 0, sr.query) >= 0)
        ok = add_row(path, "", 0, title, title);
    /* only a page with a hit is read again for its anchors */
    if (at >= 0 && count > 0 &&
        (anchors = AllocVec((ULONG)count * (ULONG)sizeof(HtmlAnchor), MEMF_ANY)) != NULL)
        html_plain(html, size, plain, anchors, count, &count);
    while (at >= 0 && ok && sr.hits < MAX_HITS) {
        long next = text_passage(plain, length, at, sr.query_length, passage, sizeof(passage));
        long a = anchors != NULL ? anchor_before(anchors, count, at) : -1;
        ok = add_row(path, a >= 0 ? html + anchors[a].name : "", a >= 0 ? anchors[a].length : 0,
                     title, passage);
        at = text_find(plain, length, next, sr.query);
    }
    FreeVec(anchors);
    if (sr.hits > before) ++sr.pages;
    return ok;
}

/**
 * @brief Read a page and search it.
 * @param path The page.
 * @return Non-zero on success, zero if it could not be read.
 */
static int search_page(const char *path)
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    LONG size = -1;
    char *data;
    int ok = 0;
    if (fh == 0) return 0;
    if (Seek(fh, 0, OFFSET_END) >= 0) size = Seek(fh, 0, OFFSET_BEGINNING);
    if (size == 0) ok = 1;
    else if (size > 0 && (data = AllocVec((ULONG)size * 2, MEMF_ANY)) != NULL) {
        if (Read(fh, data, size) == size) ok = search_text(path, data, size, data + size);
        FreeVec(data);
    }
    Close(fh);
    return ok;
}

/** @brief Search the next directory or page. */
static void step(void)
{
    Item *item;
    ULONG t;
    if (mouse_held()) {                 /* see the head of this file */
        Delay(2);
        wake();
        return;
    }
    if ((item = (Item *)RemHead(&sr.work)) == NULL) {
        finish("");
        return;
    }
    if (!(item->directory ? read_directory(item) : search_page(item->path))) ++sr.unreadable;
    t = now();
    if (t < sr.updated || t - sr.updated >= UPDATE_TICKS) {
        sr.updated = t;
        show_pending();
        fmt(sr.message, sizeof(sr.message), S(MSG_SR_RUNNING), FilePart((STRPTR)item->path));
        show_message();
    }
    FreeVec(item);
    if (sr.hits >= MAX_HITS) finish(S(MSG_SR_LIMIT));
    else wake();
}

/** @brief Empty the list. */
static void clear(void)
{
    set_rows((struct List *)~0UL);
    free_rows(&sr.rows);
    free_rows(&sr.pending);
    SetGadgetAttrs((struct Gadget *)sr.list, sr.win, NULL, LISTBROWSER_Labels, (ULONG)&sr.rows,
                   LISTBROWSER_Selected, ~0UL, LISTBROWSER_Top, 0, TAG_END);
}

/** @brief Start a search for the text in the field. */
static void start(void)
{
    const char *text = (const char *)get(sr.text, STRINGA_TextVal);
    Item *item;
    finish("");
    clear();
    sr.hits = sr.pages = sr.unreadable = 0;
    sr.query[0] = '\0';
    if (text != NULL) strncat(sr.query, text, TEXT_MAX);
    if ((sr.query_length = text_query(sr.query)) == 0) {
        fmt(sr.message, sizeof(sr.message), "%s", S(MSG_SR_EMPTY));
        show_message();
        sr.focus = FOCUS_TICKS;
        return;
    }
    if ((item = new_item(sr.directory, "", TRUE, 0)) == NULL) return;
    AddTail(&sr.work, (struct Node *)item);
    sr.running = TRUE;
    sr.updated = now();
    fmt(sr.message, sizeof(sr.message), S(MSG_SR_RUNNING), "");
    show_message();
    enable_stop(TRUE);
    wake();
}

/** @brief Show the selected passage's page in the main window. */
static void show_selected(void)
{
    struct Node *n = (struct Node *)get(sr.list, LISTBROWSER_SelectedNode);
    char *location = NULL;
    if (n == NULL) return;
    GetListBrowserNodeAttrs(n, LBNA_UserData, (ULONG)&location, TAG_END);
    if (location == NULL) return;
    open_page(location);
    if (sr.main != NULL) ActivateWindow(sr.main);       /* its keys scroll the page */
}

/**
 * @brief Select the row above or below the selected one.
 * @param delta -1 or 1.
 */
static void move_selection(LONG delta)
{
    LONG row = (LONG)get(sr.list, LISTBROWSER_Selected) + delta;
    struct Node *n;
    LONG count = 0;
    for (n = sr.rows.lh_Head; n->ln_Succ != NULL; n = n->ln_Succ) ++count;
    if (row >= count) row = count - 1;
    if (row < 0) row = 0;
    if (count > 0)
        SetGadgetAttrs((struct Gadget *)sr.list, sr.win, NULL, LISTBROWSER_Selected, (ULONG)row,
                       LISTBROWSER_MakeVisible, (ULONG)row, TAG_END);
}

/**
 * @brief Put the cursor into the search field.
 *
 * Asked for with sr.focus = #FOCUS_TICKS. Once is not enough: right after
 * the window opened it may not be active yet, and a gadget activated then
 * loses the input again when the window is laid out. So the field is
 * activated when the window reports WMHI_ACTIVE and once more with the
 * IntuiTicks that follow (only the active window gets them), until that
 * succeeds.
 *
 * @param tick Non-zero for an IntuiTick, zero for WMHI_ACTIVE.
 */
static void focus_field(int tick)
{
    BOOL done;
    if (sr.win == NULL || sr.focus == 0) return;
    if (tick && sr.focus-- == FOCUS_TICKS) return;      /* let the layout settle */
    done = ActivateLayoutGadget((struct Gadget *)sr.root, sr.win, NULL, (ULONG)sr.text);
    if (tick && done) sr.focus = 0;
}

/**
 * @brief Make a button as wide as its text.
 * @param id Its ID.
 * @param text Its text.
 * @param disabled Whether it is ghosted.
 * @return The button, or NULL.
 */
static Object *button(ULONG id, const char *text, BOOL disabled)
{
    return NewObject(BUTTON_GetClass(), NULL, GA_ID, id, GA_RelVerify, TRUE, GA_Text, (ULONG)text,
                     GA_Disabled, (ULONG)disabled, BUTTON_TextPadding, TRUE, TAG_END);
}

/**
 * @brief Choose where the window opens first: below the main window, or
 *        over its lower edge where the screen ends.
 * @param screen The screen.
 */
static void first_box(const struct Screen *screen)
{
    WORD w = (WORD)(sr.main->Width * 3 / 4), h = (WORD)(screen->Height / 3);
    WORD l, t;
    if (w < 320) w = 320;
    if (h < 160) h = 160;
    if (w > screen->Width) w = screen->Width;
    if (h > screen->Height) h = screen->Height;
    l = (WORD)(sr.main->LeftEdge + sr.main->Width - w);
    t = (WORD)(sr.main->TopEdge + sr.main->Height);
    if (l > screen->Width - w) l = (WORD)(screen->Width - w);
    if (t > screen->Height - h) t = (WORD)(screen->Height - h);
    sr.box[0] = l < 0 ? 0 : l;
    sr.box[1] = t < 0 ? 0 : t;
    sr.box[2] = w;
    sr.box[3] = h;
}

/**
 * @brief Create the window (once; it is only closed later).
 * @param screen The screen.
 * @return Non-zero on success.
 */
static int build(struct Screen *screen)
{
    if (StringBase == NULL && (StringBase = OpenLibrary((STRPTR)"gadgets/string.gadget", 44)) == NULL) {
        fmt(sr.message, sizeof(sr.message), S(MSG_ERR_CLASS), "string.gadget");
        message(sr.message);
        sr.message[0] = '\0';
        return 0;
    }
    if (sr.signal < 0 && (sr.signal = AllocSignal(-1)) < 0) return 0;
    NewList(&sr.rows);
    NewList(&sr.pending);
    NewList(&sr.work);
    if (sr.columns == NULL &&
        (sr.columns = AllocLBColumnInfo(COL_COUNT,
            LBCIA_Column, COL_PAGE, LBCIA_Title, (ULONG)S(MSG_SR_COL_PAGE),
            LBCIA_Weight, 30, LBCIA_DraggableSeparator, TRUE,
            LBCIA_Column, COL_PASSAGE, LBCIA_Title, (ULONG)S(MSG_SR_COL_PASSAGE),
            LBCIA_Weight, 70, TAG_END)) == NULL)
        return 0;
    first_box(screen);
    sr.text = NewObject(STRING_GetClass(), NULL, GA_ID, SR_TEXT, GA_RelVerify, TRUE, GA_TabCycle, TRUE,
        STRINGA_MaxChars, TEXT_MAX, STRINGA_TextVal, (ULONG)"", TAG_END);
    sr.list = NewObject(LISTBROWSER_GetClass(), NULL, GA_ID, SR_LIST, GA_RelVerify, TRUE,
        LISTBROWSER_Labels, (ULONG)&sr.rows, LISTBROWSER_ColumnInfo, (ULONG)sr.columns,
        LISTBROWSER_ColumnTitles, TRUE, LISTBROWSER_ShowSelected, TRUE,
        LISTBROWSER_AutoWheel, TRUE, TAG_END);
    sr.status = NewObject(BUTTON_GetClass(), NULL, GA_ID, SR_STATUS, GA_ReadOnly, TRUE,
        GA_Underscore, 0,               /* before GA_Text: file names may contain '_' */
        GA_Text, (ULONG)"", BUTTON_BevelStyle, BVS_NONE, BUTTON_Transparent, TRUE,
        BUTTON_Justification, BCJ_LEFT, TAG_END);
    sr.stop = button(SR_STOP, S(MSG_SR_STOP), TRUE);
    if (sr.text == NULL || sr.list == NULL || sr.status == NULL || sr.stop == NULL) {
        if (sr.text != NULL) DisposeObject(sr.text);
        if (sr.list != NULL) DisposeObject(sr.list);
        if (sr.status != NULL) DisposeObject(sr.status);
        if (sr.stop != NULL) DisposeObject(sr.stop);
        return 0;
    }
    sr.winobj = NewObject(WINDOW_GetClass(), NULL,
        WA_Title, (ULONG)S(MSG_SR_TITLE),
        WA_PubScreen, (ULONG)screen,
        WA_SmartRefresh, TRUE,          /* the list scrolls, as in the main window */
        WA_Left, (ULONG)sr.box[0], WA_Top, (ULONG)sr.box[1],
        WA_Width, (ULONG)sr.box[2], WA_Height, (ULONG)sr.box[3],
        WA_Activate, TRUE,
        WA_DepthGadget, TRUE, WA_DragBar, TRUE, WA_CloseGadget, TRUE, WA_SizeGadget, TRUE,
        WA_IDCMP, IDCMP_RAWKEY | IDCMP_VANILLAKEY | IDCMP_ACTIVEWINDOW | IDCMP_INTUITICKS,
        WINDOW_ParentGroup, (ULONG)(sr.root = NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
            LAYOUT_SpaceOuter, TRUE,
            LAYOUT_LeftSpacing, 6, LAYOUT_RightSpacing, 6,
            LAYOUT_TopSpacing, 6, LAYOUT_BottomSpacing, 6,
            LAYOUT_InnerSpacing, 4,
            LAYOUT_DeferLayout, TRUE,
            LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
                LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
                LAYOUT_AddChild, (ULONG)sr.text,
                CHILD_Label, (ULONG)NewObject(LABEL_GetClass(), NULL, LABEL_Text, (ULONG)S(MSG_SR_TEXT), TAG_END),
                LAYOUT_AddChild, (ULONG)button(SR_SEARCH, S(MSG_SR_SEARCH), FALSE),
                CHILD_WeightedWidth, 0,
                TAG_END),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)sr.list,
            CHILD_MinHeight, 60,
            LAYOUT_AddChild, (ULONG)sr.status,
            CHILD_WeightedHeight, 0,
            /* the actions left, Close right, each as wide as its text */
            LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
                LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
                LAYOUT_AddChild, (ULONG)button(SR_SHOW, S(MSG_SR_SHOW), FALSE),
                CHILD_WeightedWidth, 0,
                LAYOUT_AddChild, (ULONG)sr.stop,
                CHILD_WeightedWidth, 0,
                LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL, TAG_END),
                LAYOUT_AddChild, (ULONG)button(SR_CLOSE, S(MSG_SR_CLOSE), FALSE),
                CHILD_WeightedWidth, 0,
                TAG_END),
            CHILD_WeightedHeight, 0,
            TAG_END)),
        TAG_END);
    return sr.winobj != NULL;
}

/** @brief Close the window, remembering where it was. */
static void close_window(void)
{
    if (sr.win == NULL) return;
    sr.box[0] = sr.win->LeftEdge;
    sr.box[1] = sr.win->TopEdge;
    sr.box[2] = sr.win->Width;
    sr.box[3] = sr.win->Height;
    DoMethod(sr.winobj, WM_CLOSE, NULL);
    sr.win = NULL;
}

/**
 * @brief Open the window where it was.
 * @return Non-zero if it is open.
 */
static int open_window(void)
{
    struct Window *w;
    if (sr.win != NULL) return 1;
    if ((w = (struct Window *)DoMethod(sr.winobj, WM_OPEN, NULL)) == NULL) return 0;
    sr.win = w;
    if (w->LeftEdge != sr.box[0] || w->TopEdge != sr.box[1] || w->Width != sr.box[2] ||
        w->Height != sr.box[3])
        ChangeWindowBox(w, sr.box[0], sr.box[1], sr.box[2], sr.box[3]);
    return 1;
}

void search_open(struct Screen *screen, struct Window *main)
{
    sr.main = main;
    if (sr.winobj == NULL && !build(screen)) return;
    if (sr.win != NULL) {
        WindowToFront(sr.win);
        ActivateWindow(sr.win);
    } else if (!open_window()) {
        message(S(MSG_ERR_WINDOW));
        return;
    }
    sr.focus = FOCUS_TICKS;
}

void search_set_directory(const char *directory)
{
    if (Stricmp((STRPTR)directory, (STRPTR)sr.directory) == 0) return;
    if (sr.winobj != NULL) {            /* what was found is of another help */
        finish("");
        clear();
        sr.message[0] = '\0';
        show_message();
    }
    strncpy(sr.directory, directory, sizeof(sr.directory) - 1);
}

void search_hide(void)
{
    sr.hidden = sr.win != NULL;
    sr.main = NULL;
    close_window();
}

void search_show(struct Window *main)
{
    sr.main = main;
    if (sr.hidden) open_window();
    sr.hidden = FALSE;
}

void search_busy(BOOL on)
{
    if (sr.win != NULL) SetAttrs(sr.winobj, WA_BusyPointer, (ULONG)on, TAG_END);
}

ULONG search_sigmask(void)
{
    ULONG sig = 0;
    if (sr.win != NULL) GetAttr(WINDOW_SigMask, sr.winobj, &sig);
    if (sr.running) sig |= 1UL << sr.signal;
    return sig;
}

/** @brief Close the window as the user asked for, ending the search. */
static void dismiss(void)
{
    finish(S(MSG_SR_STOPPED));
    close_window();
}

/** @brief Handle the window's input. */
static void handle_input(void)
{
    ULONG result;
    WORD code = 0;
    while (sr.win != NULL && (result = DoMethod(sr.winobj, WM_HANDLEINPUT, &code)) != WMHI_LASTMSG) {
        switch (result & WMHI_CLASSMASK) {
        case WMHI_CLOSEWINDOW:
            dismiss();
            break;
        case WMHI_ACTIVE:
            focus_field(0);
            break;
        case WMHI_INTUITICK:
            focus_field(1);
            break;
        case WMHI_VANILLAKEY:
            if ((result & WMHI_KEYMASK) == 13) show_selected();     /* Return */
            else if ((result & WMHI_KEYMASK) == 27) dismiss();      /* Esc */
            break;
        case WMHI_RAWKEY:
            switch (result & WMHI_KEYMASK) {
            case KEY_UP:   move_selection(-1); break;
            case KEY_DOWN: move_selection(1); break;
            case KEY_WHEEL_UP:
            case KEY_WHEEL_DOWN: {
                /* listbrowser.gadget gets them only while it is active */
                LONG top = (LONG)get(sr.list, LISTBROWSER_Top);
                top += (result & WMHI_KEYMASK) == KEY_WHEEL_UP ? -WHEEL_ROWS : WHEEL_ROWS;
                SetGadgetAttrs((struct Gadget *)sr.list, sr.win, NULL, LISTBROWSER_Top,
                               (ULONG)(top < 0 ? 0 : top), TAG_END);
                break;
            }
            }
            break;
        case WMHI_GADGETUP:
            switch (result & WMHI_GADGETMASK) {
            case SR_TEXT:
                start();
                /* Return ended the input: the field keeps the focus */
                ActivateLayoutGadget((struct Gadget *)sr.root, sr.win, NULL, (ULONG)sr.text);
                break;
            case SR_SEARCH: start(); break;
            case SR_LIST:
                if (get(sr.list, LISTBROWSER_RelEvent) & LBRE_DOUBLECLICK) show_selected();
                break;
            case SR_SHOW: show_selected(); break;
            case SR_STOP: finish(S(MSG_SR_STOPPED)); break;
            case SR_CLOSE: dismiss(); break;
            }
            break;
        }
    }
}

void search_handle(ULONG signals)
{
    if (sr.winobj == NULL) return;
    handle_input();
    if (sr.running && (signals & (1UL << sr.signal))) step();
}

void search_cleanup(void)
{
    if (sr.winobj != NULL) {
        finish("");
        close_window();
        set_rows((struct List *)~0UL);
        DisposeObject(sr.winobj);
        sr.winobj = NULL;
        free_rows(&sr.rows);
        free_rows(&sr.pending);
    }
    if (sr.columns != NULL) FreeLBColumnInfo(sr.columns);
    sr.columns = NULL;
    if (sr.signal >= 0) FreeSignal(sr.signal);
    sr.signal = -1;
    if (InputBase != NULL) CloseDevice((struct IORequest *)&sr.input);
    InputBase = NULL;
}
