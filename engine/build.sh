#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Materia+ contributors
# Builds libskins2_plugin.dll (VLC 3.0.x skins2 + Materia+ patches)
# Run in an MSYS2 MINGW64 shell with: mingw-w64-x86_64-gcc, -zlib, make
# Needs an installed 64-bit VLC 3.0.x (only to create the libvlccore import lib)
set -e
cd "$(dirname "$0")"
VLCDIR="${VLCDIR:-/c/Program Files/VideoLAN/VLC}"
FT_VER=2.15.0
FT_DIR="$PWD/build/freetype"
mkdir -p obj lib build

# Minimal static FreeType (no harfbuzz/png/bzip2/brotli, built-in zlib),
# from the unmodified upstream tarball in third_party/
if [ ! -f "$FT_DIR/lib/libfreetype.a" ]; then
  rm -rf build/freetype-$FT_VER
  tar -xf third_party/freetype-$FT_VER.tar.xz -C build
  ( cd build/freetype-$FT_VER &&
    ./configure --prefix="$FT_DIR" --disable-shared --enable-static \
      --with-zlib=no --with-bzip2=no --with-png=no --with-harfbuzz=no \
      --with-brotli=no CFLAGS=-O2 > ../freetype-configure.log &&
    make -j"$(nproc)" > ../freetype-make.log && make install >> ../freetype-make.log )
fi

# import library for libvlccore.dll
if [ ! -f lib/libvlccore.dll.a ]; then
  { echo "LIBRARY libvlccore.dll"; echo "EXPORTS";
    objdump -p "$VLCDIR/libvlccore.dll" | awk '/Ordinal\/Name Pointer/{f=1;next} f&&/\+base\[/{print $NF} f&&/^$/{exit}'; } > lib/libvlccore.def
  dlltool -d lib/libvlccore.def -l lib/libvlccore.dll.a -D libvlccore.dll
fi

SRCS=$(sed -n '/libskins2_plugin_la_SOURCES/,/^$/p' skins2/Makefile.am | grep -o 'gui/skins2/[^ ]*\.\(cpp\|c\)' | grep -v -e '/x11/' -e '/os2/' -e '/macosx/' | sed 's#gui/##')
SRCS="$SRCS $(sed -n '/if HAVE_WIN32/,/endif/p' skins2/Makefile.am | grep -o 'gui/skins2/win32/[^ ]*\.cpp' | sed 's#gui/##')"
SRCS=$(echo $SRCS | tr ' ' '\n' | sort -u)

DEFS="-DHAVE_CONFIG_H -D__PLUGIN__ -DMODULE_STRING=\"skins2\" -DMODULE_NAME=skins2 -DWIN32_SKINS"
INC="-I. -Iinclude -Iskins2 -I$FT_DIR/include/freetype2"
FLAGS="-O2 -g0 -mms-bitfields -Wall -Wno-deprecated-declarations -include config.h"

OBJS=""
for s in $SRCS; do
  o="obj/$(echo $s | tr '/' '_').o"
  OBJS="$OBJS $o"
  if [ ! -f "$o" ] || [ "$s" -nt "$o" ] || [ config.h -nt "$o" ] || [ "${FORCE:-0}" = 1 ]; then
    case "$s" in
      *.c)   gcc -std=gnu11 $FLAGS $DEFS $INC -c "$s" -o "$o" ;;
      *.cpp) g++ -std=gnu++14 $FLAGS $DEFS $INC -c "$s" -o "$o" ;;
    esac
    echo "CC $s"
  fi
done
[ -f compat.c ] && { gcc -std=gnu11 $FLAGS $DEFS $INC -c compat.c -o obj/compat.o; OBJS="$OBJS obj/compat.o"; }

g++ -shared -o libskins2_plugin.dll $OBJS lib/libvlccore.dll.a \
  -static -static-libgcc -static-libstdc++ \
  "$FT_DIR/lib/libfreetype.a" -lz \
  -lgdi32 -lmsimg32 -lole32 -luuid -lcomctl32 -lshell32 -luser32 -lkernel32 -ldwmapi -lwinmm \
  -s
ls -la libskins2_plugin.dll
objdump -p libskins2_plugin.dll | grep "DLL Name"
