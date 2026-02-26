/*
 * lt_dvat.h — the stream a shim tells the launcher what it served on.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_DVAT_H
#define LT_DVAT_H

#include <stdio.h>

int         lt_dvatt(FILE *f);
void        lt_dvsay(const char *tag, const char *nm);

#endif
