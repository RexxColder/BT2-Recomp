#!/bin/sh
# Compila bt2-setup.exe para Windows x64 (mingw-w64 cruzado desde Linux).
#   ./build_win.sh          -> build-win/bt2-setup.exe (+ DLLs de runtime para probarlo en Wine)
#   ./build_win.sh --clean  -> borra build-win/ y compila de cero
# Requiere scripts/win_deps.sh (SDL3 de Windows en port/build/win/SDL3) y mingw-w64.
set -eu
cd "$(dirname "$0")"

if [ "${1:-}" = "--clean" ]; then
    rm -rf build-win
fi

JOBS="${JOBS:-4}"
cmake -S . -B build-win -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres
cmake --build build-win -j"$JOBS"

# Las DLLs que necesita el .exe ya viajan en el zip de BT2; acá se copian al build para probar en Wine.
SDL3_BIN=../port/build/win/SDL3/bin
[ -f "$SDL3_BIN/SDL3.dll" ] && cp -f "$SDL3_BIN/SDL3.dll" build-win/
MINGW_BIN="/usr/$(x86_64-w64-mingw32-gcc -dumpmachine)/bin"
for d in libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll; do
    [ -f "$MINGW_BIN/$d" ] && cp -f "$MINGW_BIN/$d" build-win/
done
echo "listo: $(pwd)/build-win/bt2-setup.exe"
