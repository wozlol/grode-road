#!/bin/sh
# Builds Grode Road. Usage: sh build.sh mac|sp|web|all
# sp: aarch64 Linux for PortMaster handhelds, made with zig against old glibc 2.28 so it runs on most firmwares.
# web: WebAssembly with WebGL, made with Emscripten, output in build/web.
set -e
cd "$(dirname "$0")"
SRC="src/groderoad.c src/a11_font.c src/a11_font_data.c"
BN=$(( $(git rev-list --count HEAD 2>/dev/null || echo 0) + 1 ))   # the build number: the commit this build ships in, shown on the title screen
S=${SDLROOT:-sdk}   # SDL2 headers (deb/) and aarch64 libraries (sdlib/) from Debian, not in git
mkdir -p build
for t in ${1:-all}; do
  case $t in
    mac|all)
      cc -O2 -std=gnu11 -DSDLGL -DGR_BUILD=$BN -Isrc $(sdl2-config --cflags | sed 's|/SDL2||g') $(sdl2-config --cflags) $SRC $(sdl2-config --libs) -lm -o build/groderoad.mac
      echo "built build/groderoad.mac" ;;
  esac
  case $t in
    sp|all)
      zig cc -target aarch64-linux-gnu.2.28 -O2 -std=gnu11 -DSDLGL -DGR_BUILD=$BN -D_REENTRANT -Isrc -I$S/deb/root/usr/include -I$S/deb/root/usr/include/aarch64-linux-gnu -I$S/deb/root/usr/include/SDL2 -I$S/deb/root/usr/include/aarch64-linux-gnu/SDL2 \
        $SRC -L$S/sdlib -lSDL2 -lm -Wl,--allow-shlib-undefined -s -o build/groderoad.aarch64
      cp build/groderoad.aarch64 port/groderoad/groderoad.aarch64
      echo "built build/groderoad.aarch64, copied into port/groderoad" ;;
  esac
  case $t in
    web|all)
      mkdir -p build/web
      emcc -O2 -std=gnu11 -DSDLGL -DGR_BUILD=$BN -Isrc $SRC -sUSE_SDL=2 -sFULL_ES2=0 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=134217728 \
        --shell-file web/shell.html -o build/web/index.html
      mkdir -p docs && cp build/web/index.html build/web/index.js build/web/index.wasm docs/
      echo "built build/web/index.html, copied into docs for GitHub Pages" ;;
  esac
done
