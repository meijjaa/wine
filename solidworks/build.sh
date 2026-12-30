#!/usr/bin/env bash
# Builds lib/libGL.so.1, see README.md.
set -eu
cd -- "$(dirname -- "$0")"
mkdir -p lib
gcc -std=gnu11 -O2 -Wall -Wextra -fPIC -shared -fvisibility=hidden -Wl,-soname,sw-frontbuffer.so -o lib/libGL.so.1 frontbuffer.c \
    -Wl,--no-as-needed -l:libOpenGL.so.0 -l:libGLX.so.0 -Wl,--as-needed -ldl -lpthread
