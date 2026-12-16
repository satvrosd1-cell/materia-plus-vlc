/*****************************************************************************
 * compat.c: asprintf/vasprintf/realpath for building skins2 out of the VLC tree
 *****************************************************************************
 * Copyright (C) 2026 Materia+ contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *****************************************************************************/
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

int vasprintf(char **strp, const char *fmt, va_list ap)
{
    va_list ap2;
    va_copy(ap2, ap);
    int len = vsnprintf(NULL, 0, fmt, ap2);
    va_end(ap2);
    if (len < 0) { *strp = NULL; return -1; }
    char *buf = malloc(len + 1);
    if (!buf) { *strp = NULL; return -1; }
    vsnprintf(buf, len + 1, fmt, ap);
    *strp = buf;
    return len;
}

int asprintf(char **strp, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vasprintf(strp, fmt, ap);
    va_end(ap);
    return r;
}

#include <windows.h>
char *realpath(const char *restrict path, char *restrict resolved)
{
    wchar_t wpath[MAX_PATH*4], wfull[MAX_PATH*4];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, MAX_PATH*4)) return NULL;
    if (!_wfullpath(wfull, wpath, MAX_PATH*4)) return NULL;
    int n = WideCharToMultiByte(CP_UTF8, 0, wfull, -1, NULL, 0, NULL, NULL);
    if (n <= 0) return NULL;
    char *out = resolved ? resolved : malloc(n);
    if (!out) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, wfull, -1, out, n, NULL, NULL);
    return out;
}
