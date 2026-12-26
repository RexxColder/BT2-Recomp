#!/bin/sh
# Arma el producto para Windows x64:  dist/BT2-windows-x86_64-<versión>.zip  (carpeta BT2/)
#
#   BT2/
#     bt2full.exe            el juego (port/build/win/full/bt2full.exe, mingw-w64 cruzado)
#     bt2-setup.exe          instalador GUI/consola (setup/build-win/bt2-setup.exe, mingw-w64 cruzado)
#     *.dll                  SDL3, ffmpeg y runtime de mingw (las que importan los .exe y sus dependencias)
#     setup/install.py       instalador de datos alternativo por consola (Python 3)
#     gamedata/              vacía (sólo un LEEME): la llena bt2-setup.exe con la ISO del jugador
#     saves/                 vacía
#     textos/                textos del port (package/textos)
#     bt3_pipelines.txt      caché de pipelines del renderer (versionado)
#     LEEME.txt  LICENSE  VERSION
#
# Antes hay que compilar: scripts/win_deps.sh, BT2_TARGET=win python3 port/tools/build_full.py y link_full.py,
# y ./setup/build_win.sh.
# Nunca empaqueta datos del juego: si encuentra algo que lo parezca, corta.
set -eu
cd "$(dirname "$0")/.."

W=port/build/win
OUT=$W/full
EXE=$OUT/bt2full.exe
SETUP=setup/build-win/bt2-setup.exe
[ -f "$EXE" ] || { echo "falta $EXE: compilá primero con BT2_TARGET=win" >&2; exit 1; }
[ -f "$SETUP" ] || { echo "falta $SETUP: corré ./setup/build_win.sh" >&2; exit 1; }

VER="${BT2_VERSION:-$(git describe --tags --always --dirty)}"
P=dist/win/BT2
rm -rf dist/win
mkdir -p "$P/gamedata" "$P/saves" "$P/textos" "$P/setup"

install -m 755 "$EXE" "$P/bt2full.exe"
install -m 755 "$SETUP" "$P/bt2-setup.exe"
x86_64-w64-mingw32-strip --strip-debug "$P/bt2full.exe" "$P/bt2-setup.exe" 2>/dev/null || true
# El linker deja la primera sección en RVA 0xF0000 y Windows no carga ese PE; las secciones virtuales
# vacías (.pad1/.pad2) completan 0x1000..0x20F0000 sin agregar bytes al archivo.
python3 scripts/pe_pad.py "$P/bt2full.exe"
# DLLs: las que importa el .exe y sus dependencias transitivas (libstdc++ -> libgcc_s_seh + libwinpthread;
# avcodec -> avutil + swresample). Se buscan en el build y en las dependencias de scripts/win_deps.sh; si una
# DLL de terceros no aparece, corta.
MINGW_BIN="/usr/$(x86_64-w64-mingw32-gcc -dumpmachine)/bin"
copy_deps() {
    for d in $(x86_64-w64-mingw32-objdump -p "$1" | awk '/DLL Name:/ {print $3}'); do
        [ -f "$P/$d" ] && continue
        found=
        for dir in "$OUT" "$W/SDL3/bin" "$W/ffmpeg/bin" "$MINGW_BIN"; do
            if [ -f "$dir/$d" ]; then
                cp "$dir/$d" "$P/$d"
                copy_deps "$P/$d"
                found=1
                break
            fi
        done
        if [ -z "$found" ]; then
            case "$d" in
                SDL3.dll|av*.dll|sw*.dll|libgcc*.dll|libstdc++*.dll|libwinpthread*.dll)
                    echo "ABORTO: falta la DLL $d (¿corriste scripts/win_deps.sh y link_full.py?)" >&2
                    exit 1;;
            esac
        fi
    done
}
copy_deps "$P/bt2full.exe"
copy_deps "$P/bt2-setup.exe"

cp setup/install.py "$P/setup/install.py"
cp package/textos/*.txt "$P/textos/"
cp bt3_pipelines.txt "$P/"
cp package/windows/LEEME.txt "$P/LEEME.txt"
cp LICENSE "$P/"
cp package/gamedata/LEEME.txt "$P/gamedata/"
printf '%s\n%s\n' "$VER" "$(date -u +%Y-%m-%dT%H:%MZ)" > "$P/VERSION"

# Guardia: nada del disco del juego ni de partidas.
bad=$(find "$P" \( -iname 'SLUS*' -o -iname '*.afs' -o -iname '*.iso' -o -iname '*.bin' -o -iname '*.elf' \
        -o -iname 'DBZP*' -o -path '*/saves/*' -o -path '*/gamedata/*' ! -name LEEME.txt \) -print)
if [ -n "$bad" ]; then
    echo "ABORTO: el paquete contiene algo que parece dato del juego o partida:" >&2
    echo "$bad" >&2
    exit 1
fi

ZIP="BT2-windows-x86_64-$VER.zip"
rm -f "dist/$ZIP"
(cd dist/win && zip -q -r -9 "../$ZIP" BT2)
(cd dist && sha256sum "$ZIP" > SHA256SUMS.windows)
echo "listo: dist/win/BT2 y dist/$ZIP ($(du -h "dist/$ZIP" | cut -f1))"
