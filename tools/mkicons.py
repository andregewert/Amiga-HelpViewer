#!/usr/bin/env python3
# mkicons.py - Workbench icons of the HelpViewer distribution
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# The icon writer (classic 4 colour icons, Modern Icons, NewIcons) and the
# motifs drawer, readme, license, install and tiles come from
# amiga-devkit/tools/amigaicons.py (git submodule). This file adds the motif
# helpviewer, a blue handbook with a question mark on its cover.
#
# Run directly (or "make icons") to write sample icons of all styles to
# icons/<Style>/ and a preview picture icons/preview.png.

import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'amiga-devkit', 'tools'))
import amigaicons as ai  # noqa: E402

from amigaicons import WBDRAWER, WBTOOL, WBPROJECT  # noqa: E402,F401

BLACK, WHITE = ai.BLACK, ai.WHITE
BLUE, GREY, PAPER = ai.BLUE, ai.GREY, ai.PAPER

# the question mark: 5 x 7 for Modern Icons and NewIcons, 3 x 5 for classic
GLYPHS = {'?': ('.###.', '#...#', '....#', '...#.', '..#..', '.....', '..#..')}
SMALL = {'?': ('##.', '..#', '.#.', '...', '.#.')}


def pic_helpviewer():
    c = ai.Canvas(36, 24)
    c.rect(26, 3, 29, 22, 2)                  # the pages, at the right
    for y in range(5, 22, 3):
        c.rect(27, y, 29, y, 0)
    c.frame(26, 3, 29, 22, 1, 1)
    c.rect(7, 1, 27, 21, 3)                   # the cover
    c.frame(7, 1, 27, 21, 1, 1)
    c.rect(9, 1, 9, 21, 1)                    # the spine's fold
    # the question mark, twice the size of the small letters
    for dy, row in enumerate(SMALL['?']):
        for dx, p in enumerate(row):
            if p == '#':
                c.rect(14 + 3 * dx, 4 + 3 * dy, 16 + 3 * dx, 6 + 3 * dy, 2)
    return c


def m_helpviewer(s, c):
    pages = [(30, 6), (35, 9), (35, 37), (30, 37)]
    c.poly(pages, s.ramp(*PAPER)(30, 6, 35, 37), s.line(GREY[1]))
    for y in range(10, 36, 3):
        c.line(31, y, 34, y, GREY[0])
    c.rect(5, 2, 31, 34, s.line(BLUE[1]))                       # the cover
    c.rect(6, 3, 30, 33, s.ramp(*BLUE)(6, 3, 30, 33))
    c.rect(6, 3, 8, 33, s.ramp(BLUE[1], ai.mix(BLUE[1], BLACK, 0.4))(6, 3, 8, 33))   # spine
    c.line(9, 3, 9, 33, ai.mix(BLUE[0], WHITE, 0.4))
    # the question mark: the 5 x 7 letter, each dot 3 x 3
    for dy, row in enumerate(GLYPHS['?']):
        for dx, p in enumerate(row):
            if p == '#':
                c.rect(12 + 3 * dx, 7 + 3 * dy, 14 + 3 * dx, 9 + 3 * dy, WHITE)


def n_helpviewer(c, sel):
    """ an upright blue handbook on its platform, a question mark on its
        cover; selected: the question mark lights up yellow              """
    book = ai.Box(10, 9, 8, 3, 22)
    ai.platform(c, 6, 32, 12, 5, book)
    book.draw(c, WHITE, ai.N_G51, ai.N_BLUE, edge=ai.N_BLUE)
    book.top_line(c, 2, 3, 2 * (book.a + book.b) - 2, ai.N_G170)    # pages
    for t in (3, book.h - 2):                                       # bands on the spine
        for u in range(1, 2 * book.b):
            c.put(book.x0 + u, book.ymid(u) + t, ai.N_LBLUE)
    mark = ai.N_YELLOW if sel else WHITE
    for dy, row in enumerate(GLYPHS['?']):                          # pixel pairs
        for dx, p in enumerate(row):
            if p == '#':
                u = 2 * book.b + 3 + 2 * dx
                for t in (5 + 2 * dy, 6 + 2 * dy):
                    book.face_line(c, t, u, u + 1, mark)


ai.register('helpviewer', pic_helpviewer, m_helpviewer, n_helpviewer)

ROLES = ('drawer', 'helpviewer', 'readme', 'license')
SAMPLES = (('Drawer', 'drawer', WBDRAWER, {}),
           ('HelpViewer', 'helpviewer', WBTOOL, {'stack': 32768}),
           ('ReadMe', 'readme', WBPROJECT, {'default_tool': 'SYS:Utilities/MultiView'}),
           ('License', 'license', WBPROJECT, {'default_tool': 'SYS:Utilities/MultiView'}))

if __name__ == '__main__':
    ai.write_samples(os.path.join(ROOT, 'icons'), SAMPLES, ROLES)
