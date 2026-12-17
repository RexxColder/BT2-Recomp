#!/usr/bin/env python3
"""Utilidades de ABI para el build Windows (BT2_TARGET=win).

En Windows x64 la ABI de Microsoft asigna los argumentos por POSICION (rcx/rdx/r8/r9, xmm0..3), mientras que la
ABI System V (Linux/PS2 EABI) separa enteros y floats en registros independientes. El C decompilado de BT2 se
escribio para esta ultima (prototipos que mezclan enteros y floats en orden distinto entre archivos), asi que en
Windows compilamos el C del juego y la capa plat_* que el juego llama con __attribute__((sysv_abi)) y dejamos
CRT/SDL/ffmpeg (ms_abi) como vienen de sus encabezados.

   msabi_externals(): simbolos de las libs de mingw/libgcc que NO define el C del juego ni la capa plat_*; sus
                      declaraciones en el texto del juego no se anotan (siguen ms_abi).
   host_candidate_names(): funciones no-static definidas en el C host compilado (port/full/*.c sin los excluidos
                      + win/*.c + gs/gs_sony.c); se parsea con libclang para no depender de regex.
   annotate_functions(): inserta __attribute__((sysv_abi)) delante de declaraciones/definiciones de esos nombres.
"""
import os
import re
import subprocess
from pathlib import Path

import clang.cindex as ci

ROOT = Path(__file__).resolve().parents[2]
HOST_SKIP = {"mem.c", "plat_trace.c", "glibc_compat.c"}
CC = os.environ.get("BT2_MINGW_CC", "x86_64-w64-mingw32-gcc")
NM = CC[:-3] + "nm" if CC.endswith("gcc") else "x86_64-w64-mingw32-nm"


def host_sources(root=ROOT):
    files = sorted(p for p in (root / "port/full").glob("*.c") if p.name not in HOST_SKIP)
    files += sorted((root / "port/full/win").glob("*.c"))
    return files


def host_candidate_files(root=ROOT):
    """Archivos del host cuyas funciones no-static pueden exportarse al C del juego (sin win/*.c: windows.h)."""
    files = sorted(p for p in (root / "port/full").glob("*.c") if p.name not in HOST_SKIP)
    files.append(root / "port/full/gs/gs_sony.c")
    return files


_DEF_RE = re.compile(r'^(?!static\b)(?:__attribute__\s*\(\([^)]*\)\)\s*)*[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{}]*\)\s*\{', re.M)
# definiciones variadic (con `...` en los parametros). Clang no admite va_start en una funcion sysv_abi (Windows),
# asi que estas quedan ms_abi de punta a punta y sus declaraciones tampoco se anotan.
_VAR_DEF_RE = re.compile(r'(?m)^[ \t]*(?:extern\s+|static\s+|inline\s+|__attribute__\s*\(\([^)]*\)\)\s*)*'
                         r'[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\.\.\.[^;{}]*\)\s*\{')


def defined_names_regex(files):
    """Nombres de funciones definidas (aproximacion por regex; sirve para restar del set de libs)."""
    out = set()
    for f in files:
        text = re.sub(r'#if 0.*?#endif', '', Path(f).read_text(errors="replace"), flags=re.S)
        out.update(m.group(1) for m in _DEF_RE.finditer(text))
    return out


def variadic_def_names(files):
    """Funciones con definicion variadic (C `...`) en los archivos dados."""
    out = set()
    for f in files:
        text = re.sub(r'#if 0.*?#endif', '', Path(f).read_text(errors="replace"), flags=re.S)
        out.update(m.group(1) for m in _VAR_DEF_RE.finditer(text))
    return out


def host_lib_symbols():
    """Simbolos definidos por las import/static libs de mingw-w64 y libgcc (ms_abi por defecto)."""
    try:
        mingw32 = subprocess.check_output([CC, "-print-file-name=libmingw32.a"], text=True).strip()
        libgcc = subprocess.check_output([CC, "-print-libgcc-file-name"], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        return set()
    libdir = Path(mingw32).parent
    libs = []
    for name in ("libmingw32.a", "libmsvcrt.a", "libucrt.a", "libmingwex.a", "libwinpthread.a"):
        p = libdir / name
        if p.exists():
            libs.append(str(p))
    if libgcc and Path(libgcc).exists():
        libs.append(libgcc)
    syms = set()
    for lib in libs:
        out = subprocess.run([NM, "-g", "--defined-only", lib], capture_output=True, text=True).stdout
        for line in out.splitlines():
            p = line.split()
            if len(p) == 3 and p[1] in "TtDdRr":
                syms.add(p[2].split("@")[0])
    return syms


def msabi_externals(game_sources, root=ROOT):
    """Nombres que en el C del juego deben quedar en la ABI de Microsoft (declaraciones de CRT/libc/libgcc y
    funciones variadic definidas en C del juego o del host: clang no admite va_start en sysv_abi)."""
    game_defs = defined_names_regex(game_sources)
    hfiles = host_candidate_files(root)
    host_defs = defined_names_regex(hfiles)
    msabi = (host_lib_symbols() - game_defs - host_defs) | {"main"}
    msabi |= variadic_def_names(game_sources) | variadic_def_names(hfiles)
    return msabi


def clang_resource_dir():
    try:
        return subprocess.check_output(["clang", "-print-resource-dir"], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        return ""


def host_parse_args(root=ROOT, extra_include=()):
    """Argumentos para parsear el C host con libclang (target Linux, sin win_compat: windows.h/direct.h no hacen falta)."""
    args = ["-x", "c", "-std=gnu11", "-DBT2_GS", "-DBT2_FALLBACK", "-resource-dir", clang_resource_dir(),
            "-I", str(root / "port/build/win/SDL3/include"),
            "-I", str(root / "port/build/win/ffmpeg/include"),
            "-I", str(root / "port/full"),
            "-I", str(root / "port/full/gs"),
            "-I", str(root / "port/build/full/gen"),
            "-I", str(root / "port/third_party/imgui")]
    for inc in extra_include:
        args += ["-I", str(inc)]
    return args


def _file_cursors(tu, path):
    rp = os.path.realpath(str(path))
    stack = [tu.cursor]
    while stack:
        c = stack.pop()
        for ch in c.get_children():
            stack.append(ch)
        if c.kind == ci.CursorKind.FUNCTION_DECL:
            f = c.location.file
            if f is not None and os.path.realpath(f.name) == rp:
                yield c


def host_candidate_names(root=ROOT):
    """Funciones no-static DEFINIDAS en el host (sin win/*.c, que no se parsean con libclang)."""
    names = set()
    args = host_parse_args(root)
    for f in host_candidate_files(root):
        tu = ci.Index.create().parse(str(f), args=args)
        errs = [d for d in tu.diagnostics if d.severity >= 3]
        if errs:
            raise RuntimeError(f"libclang no pudo parsear {f}: {errs[0].spelling}")
        for c in _file_cursors(tu, f):
            if c.is_definition() and c.storage_class != ci.StorageClass.STATIC:
                names.add(c.spelling)
    return names


def annotate_c_text(path, names, args):
    """Devuelve (bytes, cantidad) con __attribute__((sysv_abi)) ante cada decl/def de `names` en `path`."""
    data = Path(path).read_bytes()
    if not names:
        return data, 0
    tu = ci.Index.create().parse(str(path), args=args)
    errs = [d for d in tu.diagnostics if d.severity >= 3]
    if errs:
        raise RuntimeError(f"libclang no pudo parsear {path}: {errs[0].spelling}")
    offs = set()
    for c in _file_cursors(tu, path):
        if c.spelling not in names:
            continue
        try:
            if c.type.is_function_variadic():   # variadic: queda ms_abi (clang no admite va_start en sysv_abi)
                continue
        except Exception:
            pass
        off = c.extent.start.offset
        if off >= 0:
            offs.add(off)
    for off in sorted(offs, reverse=True):
        data = data[:off] + b"__attribute__((sysv_abi)) " + data[off:]
    return data, len(offs)


def transform_c_files(root, files, names, outdir, extra_include=()):
    """Copia cada archivo a outdir/<nombre> anotando las funciones de `names`; devuelve las rutas nuevas en el mismo orden.
    Los archivos de win/ no se parsean y se devuelven tal cual (sus funciones de frontera se anotan a mano)."""
    outdir = Path(outdir)
    outdir.mkdir(parents=True, exist_ok=True)
    args = host_parse_args(root, extra_include)
    out = []
    for f in files:
        f = Path(f)
        if f.parent.name == "win":
            out.append(f)
            continue
        data, n = annotate_c_text(f, names, args)
        dst = outdir / f.name
        dst.write_bytes(data)
        out.append(dst)
    return out
