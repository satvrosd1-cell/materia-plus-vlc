/*****************************************************************************
 * config.h: build configuration for building skins2 out of the VLC tree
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
/* Minimal config.h for building the skins2 plugin out of tree (mingw-w64, msvcrt) */
#ifndef SKINS2_CONFIG_H
#define SKINS2_CONFIG_H

#define PACKAGE "vlc"
#define PACKAGE_NAME "vlc"
#define PACKAGE_VERSION "3.0.24"
#define VERSION "3.0.24"
#define VERSION_MESSAGE "3.0.24 Vetinari"
#define COPYRIGHT_YEARS "1996-2025"
#define COPYRIGHT_MESSAGE "Copyright (c) 1996-2025 VLC authors and VideoLAN"

#ifndef UNICODE
# define UNICODE
#endif
#ifndef _UNICODE
# define _UNICODE
#endif
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#undef WINVER
#define WINVER 0x0601
#define _WIN32_IE 0x0600
#define __USE_MINGW_ANSI_STDIO 1
#define _ISOC99_SOURCE 1
#define _ISOC11_SOURCE 1
#define _POSIX_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#define _XOPEN_SOURCE_EXTENDED 1
#define _BSD_SOURCE 1
#define _SVID_SOURCE 1
#define _DEFAULT_SOURCE 1
#define _FILE_OFFSET_BITS 64
#define _LARGEFILE64_SOURCE 1

#define ENABLE_NLS 1
#define HAVE_DYNAMIC_PLUGINS 1
#define HAVE_ZLIB_H 1

#define HAVE_ATOF 1
#define HAVE_ATOLL 1
#define HAVE_GETENV 1
#define HAVE_GETPID 1
#define HAVE_REWIND 1
#define HAVE_STRDUP 1
#define HAVE_STRNLEN 1
#define HAVE_STRTOF 1
#define HAVE_STRTOLL 1
#define HAVE_STRTOK_R 1
#define HAVE_LLDIV 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_MAX_ALIGN_T 1
#define HAVE_STATIC_ASSERT 1
#define HAVE_SWAB 1
#define HAVE_STRUCT_TIMESPEC 1
#define HAVE_TIMESPEC_GET 1
#define HAVE_THREAD_LOCAL 1
#define HAVE_SEARCH_H 1
#define HAVE_REALPATH 0
#undef HAVE_REALPATH

#define HAVE_STRUCT_POLLFD 1
#define HAVE_NANF 1
#define HAVE_LRINTF 1
#define HAVE_LRINT 1
#define HAVE_STRCASECMP 1
#define HAVE_GMTIME_R 1
#define HAVE_LOCALTIME_R 1


#define restrict __restrict

#include <vlc_fixups.h>

#endif
