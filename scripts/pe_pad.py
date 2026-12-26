#!/usr/bin/env python3
"""Completa el layout del PE de bt2full.exe para que Windows lo cargue.

El enlazado deja la primera sección en RVA 0xF0000 (.ps2ram) y un hueco hasta
.text (0x20F0000). Windows rechaza ese PE ("no es una aplicación Win32 válida").
Se agregan dos secciones virtuales vacías para reservar el rango contiguo
0x1000..0x20F0000 sin agregar bytes al archivo:

    .pad1    0x001000..0x0F0000  (debajo de .ps2ram)
    .ps2ram  0x0F0000..0x1FF0000 (RAM de la PS2, __bt2_ps2ram == 0x100000)
    .pad2    0x1FF0000..0x20F0000 (completa los 32 MiB de RAM + hueco hasta .text)

Uso: python3 scripts/pe_pad.py ruta/al/bt2full.exe
"""
import struct
import sys


def pad(path):
    b = bytearray(open(path, "rb").read())
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    if b[pe:pe + 4] != b"PE\0\0":
        raise SystemExit(f"{path}: no es un PE")
    ns = struct.unpack_from("<H", b, pe + 6)[0]
    so = struct.unpack_from("<H", b, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", b, opt)[0]
    if magic != 0x20B:
        raise SystemExit(f"{path}: no es PE32+ (x64)")
    su_off = opt + 12
    soh_off = opt + 60
    soh = struct.unpack_from("<I", b, soh_off)[0]
    tab = opt + so

    secs = []
    for i in range(ns):
        s = tab + i * 40
        name = bytes(b[s:s + 8])
        secs.append((name, s))
    names = [x[0].rstrip(b"\0").decode() for x in secs]
    if ".pad1" in names and ".pad2" in names:
        print(f"ya tiene padding: {path}")
        return

    def padsec(name, va, vs):
        h = bytearray(40)
        h[0:8] = name.encode().ljust(8, b"\0")
        # virtual size, virtual address, raw size/ptrs en 0, características = uninit data (RW)
        struct.pack_into("<IIIIIIHHI", h, 8, vs, va, 0, 0, 0, 0, 0, 0, 0xC0000080)
        return bytes(h)

    p1 = padsec(".pad1", 0x1000, 0xEF000)
    p2 = padsec(".pad2", 0x1FF0000, 0x100000)
    items = [(struct.unpack_from("<I", b, s + 12)[0], bytes(b[s:s + 40])) for _, s in secs]
    items += [(0x1000, p1), (0x1FF0000, p2)]
    items.sort(key=lambda t: t[0])
    newtab = b"".join(x[1] for x in items)
    if tab + len(newtab) > soh:
        raise SystemExit(f"{path}: no hay lugar para la tabla de secciones ({tab + len(newtab):#x} > {soh:#x})")
    b[tab:tab + len(newtab)] = newtab
    struct.pack_into("<H", b, pe + 6, len(items))
    su = struct.unpack_from("<I", b, su_off)[0]
    struct.pack_into("<I", b, su_off, su + 0xEF000)
    open(path, "wb").write(b)
    print(f"PE preparado {path}: secciones {ns}->{len(items)}, SizeOfUninitData 0x{su:X}->0x{su + 0xEF000:X}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("uso: pe_pad.py ruta/al/bt2full.exe")
    pad(sys.argv[1])
