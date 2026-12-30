/**
 * @file mkhelp.c
 * @brief Host tool of the Makefile: turns help/ (Markdown) into HTML pages
 *        with the converter of mdtohtml.
 *
 * The file functions of the converter come from Kickdown's host test, which
 * is included here without its own main().
 */
#define main hosttree_main
#include "hosttree.c"
#undef main

/**
 * @brief mkhelp \<source drawer\> \<target drawer\> \<template\>
 * @param argc Number of arguments.
 * @param argv The arguments.
 * @return 0, or non-zero if the converter reported anything (dead links).
 */
int main(int argc, char **argv)
{
    struct MDConvOptions opt;
    size_t size;
    int rc;
    if (argc != 4) return 20;
    memset(&opt, 0, sizeof(opt));
    opt.flags = mdconv_default_flags();
    opt.tmpl = mdfs_read(argv[3], &size);
    if (opt.tmpl == NULL) return 20;
    rc = mdtree_convert(argv[1], argv[2], &opt);
    fputs(messages, stdout);
    return rc;
}
