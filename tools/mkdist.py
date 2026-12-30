#!/usr/bin/env python3
# mkdist.py - builds the Aminet archive HelpViewer.lha from the built tree
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# Creates dist/HelpViewer/ with the installer script, the programs, classes,
# catalogs and help pages from bin/ (laid out as on the Amiga, so it runs from
# the archive), the licence of md4c and the icons (the Masonicons of
# icons/Masonicons/ next to the files, every style in Icons/), then packs it.
# The sources are not in the archive, the readme names the repository.
# Run "make dist".

import os, shutil, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mkicons import ROOT, WBDRAWER, WBTOOL, WBPROJECT  # noqa: E402  (registers the motif)
from distlib import copy, copytree, package_icons, pack, to_latin1_text  # noqa: E402

NAME = 'HelpViewer'
DRAWER_ICON = NAME + '-Drawer'      # the drawer is called like the program
DIST = os.path.join(ROOT, 'dist')
PKG = os.path.join(DIST, NAME)
MULTIVIEW = 'SYS:Utilities/MultiView'


def main():
    def b(*p):
        return os.path.join(ROOT, *p)
    shutil.rmtree(DIST, ignore_errors=True)
    os.makedirs(PKG)

    copy(b('package', NAME + '.readme'), os.path.join(PKG, NAME + '.readme'))
    copy(b('package', 'Install'), os.path.join(PKG, 'Install'))
    copy(b('LICENSE'), os.path.join(PKG, 'LICENSE'))
    for f in ('HelpViewer', 'mdtohtml'):
        copy(b('bin', f), os.path.join(PKG, f))
    for d in ('Classes', 'Catalogs', 'Help'):
        copytree(b('bin', d), os.path.join(PKG, d))
    # md4c is part of mdtohtml; everything else is ours, see LICENSE
    with open(b('external', 'mdtools', 'md4c', 'LICENSE.md'), encoding='utf-8') as f:
        text = f.read().replace('\u0161', 's')      # no s with caron in ISO-8859-1
    os.makedirs(os.path.join(PKG, 'Licenses'))
    with open(os.path.join(PKG, 'Licenses', 'md4c.license'), 'wb') as f:
        f.write(to_latin1_text(text))

    icons = [('Install', 'install', WBPROJECT,
              dict(default_tool='Installer', tooltypes=('APPNAME=' + NAME, 'MINUSER=AVERAGE'))),
             (NAME, 'helpviewer', WBTOOL,
              dict(stack=32768, tooltypes=('(DIR=PROGDIR:Help)', '(TTF)', '(FONTSET=Vera)', '(SIZE=10)'))),
             (NAME + '.readme', 'readme', WBPROJECT, dict(default_tool=MULTIVIEW)),
             ('LICENSE', 'license', WBPROJECT, dict(default_tool=MULTIVIEW))]
    shown = ['Icons']
    for dirpath, dirnames, _ in os.walk(PKG):
        shown += [os.path.relpath(os.path.join(dirpath, d), PKG) for d in dirnames]
    icons += [(d, 'drawer', WBDRAWER, {}) for d in sorted(shown)]

    top = b('icons', 'Masonicons')
    have = {os.path.relpath(os.path.join(d, f), top)[:-5]
            for d, _, files in os.walk(top) for f in files if f.endswith('.info')}
    want = {i[0] for i in icons} | {DRAWER_ICON, 'AUTHOR'}
    if have != want:
        print('warning: Masonicons missing:', sorted(want - have), 'left over:', sorted(have - want))
    package_icons(PKG, NAME, icons, DRAWER_ICON)
    pack(DIST, NAME)


if __name__ == '__main__':
    main()
