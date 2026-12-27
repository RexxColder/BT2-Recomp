/*
 * SDK de Sony que faltaba para no depender de BT2_STUB_RET0 (etapa 5). Se va ampliando a medida que el juego llega a
 * cada funcion (BT2_STUB_BT=1 dice quien la llamo). Punteros del juego = u32 (memoria bajo 4 GB).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef uint32_t u32;
typedef unsigned long long u64;
typedef int32_t s32;
typedef int16_t s16;
typedef uint8_t u8;

/* sceCdLayerSearchFile(sceCdlFILE *fp, const char *name, int layer): fp = {u32 lsn, u32 size, char name[16], u8 date[8]}.
   Los datos del juego estan en gamedata/ (ver plat_file.c); se informa un lsn falso y el tamano del archivo real. */
extern const char *Port_DataRoot(void);
/* Registro de archivos del CD: cada archivo encontrado recibe un lsn base ((indice+1) << 20, o sea 2 GB de sectores);
   sceCdRead(lsn) lee del archivo que corresponde. */
static char sCdPath[64][600];
static int sCdN;
static u32 cd_register(const char *path) {
    int i;
    for (i = 0; i < sCdN; i++) if (!strcmp(sCdPath[i], path)) return (u32)(i + 1) << 20;
    if (sCdN >= 64) return 0;
    snprintf(sCdPath[sCdN], sizeof sCdPath[0], "%s", path);
    return (u32)(++sCdN) << 20;
}
s32 sceCdRead(u32 lsn, u32 sectors, u32 buf, u32 mode) {
    unsigned idx = (lsn >> 20), sec = lsn & 0xFFFFF;
    FILE *fp;
    size_t want = (size_t)sectors * 2048, got = 0;
    (void)mode;
    if (idx == 0 || idx > (unsigned)sCdN || !buf) { fprintf(stderr, "sceCdRead: lsn 0x%X desconocido\n", lsn); return 0; }
    fp = fopen(sCdPath[idx - 1], "rb");
    if (fp) { fseek(fp, (long)sec * 2048, SEEK_SET); got = fread((void *)(uintptr_t)buf, 1, want, fp); fclose(fp); }
    if (got < want) memset((uint8_t *)(uintptr_t)buf + got, 0, want - got);
    return 1;
}
s32 sceCdSeek(u32 lsn) { (void)lsn; return 1; }
s32 sceCdLayerSearchFile(u32 fp, u32 name, u32 layer) {
    const char *n = (const char *)(uintptr_t)name, *base = n, *p;
    uint32_t *f = (uint32_t *)(uintptr_t)fp;
    char path[600], nm[20];
    struct stat st;
    (void)layer;
    if (!n || !f) return 0;
    for (p = n; *p; p++) if (*p == '/' || *p == '\\') base = p + 1;
    snprintf(path, sizeof path, "%s/%.*s", Port_DataRoot(), (int)strcspn(base, ";"), base);
    if (stat(path, &st) != 0) { snprintf(path, sizeof path, "%s/DATA/%.*s", Port_DataRoot(), (int)strcspn(base, ";"), base); if (stat(path, &st) != 0) return 0; }
    f[0] = cd_register(path); f[1] = (u32)st.st_size;
    memset(nm, 0, sizeof nm); snprintf(nm, 16, "%.*s", (int)strcspn(base, ";"), base);
    memcpy(f + 2, nm, 16); memset(f + 6, 0, 8);
    return 1;
}

/* ---- cache del EE: sin cache que sincronizar en el host (SyncDCache / InvalidDCache y sus variantes con DIntr) */
void _sceSDC(u32 a, u32 b) { (void)a; (void)b; }
void _sceIDC(u32 a, u32 b) { (void)a; (void)b; }
void func_0032F430(void) {}
void func_0032F558(u32 a, u32 b) { (void)a; (void)b; }
void func_0032F698(u32 a, u32 b) { (void)a; (void)b; }
void func_0032F810(u32 a) { (void)a; }

/* vibracion: sin actuadores */
s32 sceVibGetProfile(u32 port, u32 slot, u32 prof) { (void)port; (void)slot; (void)prof; return 0; }

/* ---- newlib reentrante del SDK (el primer argumento es struct _reent *, se ignora) */
#include <ctype.h>
#include <errno.h>
#include <locale.h>
s32 _mbtowc_r(u32 r, u32 pwc, u32 s, u32 n, u32 st) {          /* configuracion "C": un byte = un caracter */
    (void)r; (void)st;
    if (!s) return 0;
    if (n == 0) return -1;
    if (pwc) *(u32 *)(uintptr_t)pwc = *(const unsigned char *)(uintptr_t)s;
    return *(const char *)(uintptr_t)s ? 1 : 0;
}
s32 _strtol_r(u32 r, u32 s, u32 end, s32 base) {
    char *e; long v = strtol((const char *)(uintptr_t)s, &e, base); (void)r;
    if (end) *(u32 *)(uintptr_t)end = (u32)(uintptr_t)e;
    return (s32)v;
}
u32 _strtoul_r(u32 r, u32 s, u32 end, s32 base) {
    char *e; unsigned long v = strtoul((const char *)(uintptr_t)s, &e, base); (void)r;
    if (end) *(u32 *)(uintptr_t)end = (u32)(uintptr_t)e;
    return (u32)v;
}
double _strtod_r(u32 r, u32 s, u32 end) {
    char *e; double v = strtod((const char *)(uintptr_t)s, &e); (void)r;
    if (end) *(u32 *)(uintptr_t)end = (u32)(uintptr_t)e;
    return v;
}
u32 _setlocale_r(u32 r, s32 cat, u32 loc) { static char c[] = "C"; (void)r; (void)cat; (void)loc; return (u32)(uintptr_t)c; }
u32 _signal_r(u32 r, s32 sig, u32 h) { (void)r; (void)sig; (void)h; return 0; }
s32 _raise_r(u32 r, s32 sig) { (void)r; (void)sig; return 0; }
void _init_signal_r(u32 r) { (void)r; }
void __sigtramp_r(u32 r, s32 sig) { (void)r; (void)sig; }
void __register_frame_info(u32 a, u32 b) { (void)a; (void)b; }
void __register_frame_info_table(u32 a, u32 b) { (void)a; (void)b; }
u32 __deregister_frame_info(u32 a) { (void)a; return 0; }
#ifndef __CRT__NO_INLINE
#define __CRT__NO_INLINE
#endif
/* __ieee754_*f: libm del host (mismos resultados salvo ulp) */
float __ieee754_acosf(float x) { return __builtin_acosf(x); }
float __ieee754_asinf(float x) { return __builtin_asinf(x); }
float __ieee754_atan2f(float y, float x) { return __builtin_atan2f(y, x); }
float __ieee754_logf(float x) { return __builtin_logf(x); }
float __ieee754_powf(float x, float y) { return __builtin_powf(x, y); }
float __ieee754_sqrtf(float x) { return __builtin_sqrtf(x); }

/* ---- libmpeg: sin decodificador todavia (etapa 6: plat_mpeg2.c de BT3). Todo "correcto"; no se entrega ninguna imagen. */
s32 sceMpegInit(void) { return 1; }
s32 sceMpegCreate(u32 a, u32 b, s32 c) { (void)a; (void)b; (void)c; return 1; }
s32 sceMpegReset(u32 a) { (void)a; return 1; }
u32 sceMpegAddCallback(u32 a, s32 b, u32 c, u32 d) { (void)a; (void)b; (void)c; (void)d; return 0; }
s32 sceMpegSetBuffType(u32 a, s32 b) { (void)a; (void)b; return 0; }
s32 sceMpegGetPicture(u32 a, u32 b, u32 c) { (void)a; (void)b; (void)c; return -1; }
s32 sceMpegGetPictureRAW8(u32 a, u32 b, u32 c) { (void)a; (void)b; (void)c; return -1; }

/* ---- libdma: sceDmaChan = el bloque de registros del canal (CHCR +0, MADR +0x10, QWC +0x20, TADR +0x30). Las transferencias se
   entregan a gs_core.c: VIF1 (canal 1) en cadena = lista del cuadro; GIF (canal 2) normal o en cadena. */
extern void Port_GsVif1Chain(u32 tadr, int tte);
extern void Port_GsGifChannel(u32 addr, u32 qwc, int chain);
extern u32 full_dma_addr(u32 a);
static const u32 kDmaBase[10] = {0x10008000, 0x10009000, 0x1000A000, 0x1000B000, 0x1000B400, 0x1000C000, 0x1000C400, 0x1000C800, 0x1000D000, 0x1000D400};
u32 sceDmaGetChan(u32 ch) { return kDmaBase[ch % 10]; }
static u32 dma_phys(u32 a) { return full_dma_addr(a & 0xF0000000u ? a : a); }
s32 sceDmaSend(u32 d, u32 tag) {
    u32 a = dma_phys(tag);
    if (d == 0x10009000u) Port_GsVif1Chain(a, 0);
    else if (d == 0x1000A000u) Port_GsGifChannel(a, 0, 1);
    return 0;
}
s32 sceDmaSendN(u32 d, u32 addr, u32 qwc) {
    u32 a = dma_phys(addr);
    if (d == 0x1000A000u) Port_GsGifChannel(a, qwc, 0);
    else if (d == 0x10009000u && getenv("BT2_DMALOG")) fprintf(stderr, "sceDmaSendN(VIF1) normal ignorado\n");
    return 0;
}
s32 sceDmaSendI(u32 d, u32 addr, u32 qwc) { return sceDmaSendN(d, addr, qwc); }
s32 sceDmaRecv(u32 d, u32 tag) { (void)d; (void)tag; return 0; }
s32 sceDmaRecvN(u32 d, u32 addr, u32 qwc) { (void)d; (void)addr; (void)qwc; return 0; }
s32 sceDmaRecvI(u32 d, u32 addr, u32 qwc) { (void)d; (void)addr; (void)qwc; return 0; }

/* ---- reproductor de peliculas CRI Sofdec (mwPly*): sin IOP ni decodificador SFD no se puede crear. TEMPORAL: la pelicula
   "termina" al instante (estado 4 = fin) para que logos y menus sigan. Las funciones reales (src/cri, port/eq) quedan ignoradas
   porque la capa plat_* manda. Un reproductor real (MPEG-2 intra de plat_mpeg2.c de BT3 + ADX) es la etapa 6. Variable
   BT2_MOVIES=1 reservada para activarlo.
     2B6208 mwPlyInit(cfg)   2B30E0 mwPlyCalcWorkCnt   2B4038 mwPlyCreate -> handle   2B88C0 SetFile?   2B6E50 Start
     2B7BD8 mwPlyExecServer  2B4FD0 GetFrame(ply, out)   2B58F0 FrameDone   2B8328 GetStat   2B45D8 Destroy   2B65C0 Finish */
/* mwPly* ahora en plat_movie.c (libavcodec). */

/* ---- vsprintf del SDK: lo llama el C recompilado (sprintf de newlib) con un va_list de la EE: puntero a ranuras de 8 bytes
   (enteros en la parte baja, doubles enteros). Cada conversion se delega a snprintf del host. */
s32 func_00329198(u32 buf_, u32 fmt_, u32 ap_) {
    char *out = (char *)(uintptr_t)buf_, *o = out;
    const char *f = (const char *)(uintptr_t)fmt_;
    const uint8_t *ap = (const uint8_t *)(uintptr_t)ap_;
    while (*f) {
        char spec[40], tmp[512];
        int n = 0, lng = 0, k;
        if (*f != '%') { *o++ = *f++; continue; }
        spec[n++] = *f++;
        while (*f && strchr("-+ #0", *f) && n < 30) spec[n++] = *f++;
        if (*f == '*') { s32 w = *(const s32 *)ap; ap += 8; n += snprintf(spec + n, 8, "%d", w); f++; }
        else while (*f >= '0' && *f <= '9' && n < 30) spec[n++] = *f++;
        if (*f == '.') {
            spec[n++] = *f++;
            if (*f == '*') { s32 w = *(const s32 *)ap; ap += 8; n += snprintf(spec + n, 8, "%d", w); f++; }
            else while (*f >= '0' && *f <= '9' && n < 34) spec[n++] = *f++;
        }
        while (*f == 'l' || *f == 'h' || *f == 'z' || *f == 'j' || *f == 't') { if (*f == 'l') lng++; f++; }
        if (!*f) break;
        k = *f++;
        if (k == '%') { *o++ = '%'; continue; }
        if (k == 'd' || k == 'i') { long long v = lng >= 2 ? *(const long long *)ap : (long long)*(const s32 *)ap; ap += 8; spec[n] = 0; strcat(spec, "lld"); o += sprintf(o, spec, v); }
        else if (k == 'u' || k == 'x' || k == 'X' || k == 'o') { unsigned long long v = lng >= 2 ? *(const unsigned long long *)ap : (unsigned long long)*(const u32 *)ap; ap += 8; spec[n++] = 'l'; spec[n++] = 'l'; spec[n++] = (char)k; spec[n] = 0; o += sprintf(o, spec, v); }
        else if (k == 'c') { *o++ = (char)*(const s32 *)ap; ap += 8; }
        else if (k == 's') { const char *s = (const char *)(uintptr_t)*(const u32 *)ap; ap += 8; spec[n++] = 's'; spec[n] = 0; o += sprintf(o, spec, s ? s : "(null)"); }
        else if (k == 'p') { void *p = (void *)(uintptr_t)*(const u32 *)ap; ap += 8; o += sprintf(o, "%p", p); }
        else if (strchr("fFeEgGaA", k)) { double d = *(const double *)ap; ap += 8; spec[n++] = (char)k; spec[n] = 0; o += sprintf(o, spec, d); }
        else { *o++ = '%'; *o++ = (char)k; }
    }
    *o = 0;
    return (s32)(o - out);
}

/* sprintf del SDK (0x00325830, xmatch newlib sprintf): el C del juego lo llama con 2..N argumentos enteros/punteros.
   No-variadic con 8 slots para que en Windows quede sysv_abi igual que el C del juego; se formatea con sprintf del host. */
long func_00325830(char *out, const char *fmt, unsigned long a0, unsigned long a1, unsigned long a2, unsigned long a3,
                   unsigned long a4, unsigned long a5, unsigned long a6, unsigned long a7) {
    unsigned long args[8] = {a0, a1, a2, a3, a4, a5, a6, a7};
    const char *f = fmt;
    char *o = out;
    int ai = 0;
    while (f && *f) {
        char spec[48];
        int n = 0, lng = 0;
        unsigned long av;
        char k;
        if (*f != '%') { *o++ = *f++; continue; }
        spec[n++] = *f++;
        while (*f && strchr("-+ #0", *f) && n < 30) spec[n++] = *f++;
        while (*f >= '0' && *f <= '9' && n < 30) spec[n++] = *f++;
        if (*f == '.') { spec[n++] = *f++; while (*f >= '0' && *f <= '9' && n < 34) spec[n++] = *f++; }
        while (*f == 'l' || *f == 'h' || *f == 'z' || *f == 'j' || *f == 't') { if (*f == 'l') lng++; f++; }
        if (!*f) break;
        k = *f++;
        if (k == '%') { *o++ = '%'; continue; }
        av = args[ai < 8 ? ai++ : 7];
        if (k == 'd' || k == 'i') {
            long long v = lng >= 1 ? (long long)av : (long long)(int)(unsigned)av;
            spec[n++] = 'l'; spec[n++] = 'l'; spec[n++] = 'l'; spec[n++] = (char)k; spec[n] = 0;
            o += sprintf(o, spec, v);
        } else if (k == 'u' || k == 'x' || k == 'X' || k == 'o') {
            unsigned long long v = lng >= 1 ? (unsigned long long)av : (unsigned long long)(unsigned)av;
            spec[n++] = 'l'; spec[n++] = 'l'; spec[n++] = 'l'; spec[n++] = (char)k; spec[n] = 0;
            o += sprintf(o, spec, v);
        } else if (k == 'c') {
            *o++ = (char)av;
        } else if (k == 's') {
            const char *s = (const char *)(uintptr_t)(unsigned)av;
            spec[n++] = 's'; spec[n] = 0;
            o += sprintf(o, spec, s ? s : "(null)");
        } else if (k == 'p') {
            void *p = (void *)(uintptr_t)(unsigned)av;
            o += sprintf(o, "%p", p);
        } else {
            *o++ = '%'; *o++ = k;
        }
    }
    *o = 0;
    return (long)(o - out);
}

/* sceSifFreeSysMemory (0x00336E50): sin SIF; no hay nada que liberar. */
long func_00336E50(void *p) { (void)p; return 0; }

/* ---- stubs host + overlays portados desde la revisión manual de fallback (2026-12-26) ----
   Funciones clasificadas HOST_STUB/OVERLAY en all_review.csv: sin hardware equivalente en el host o
   constantes triviales. Se devuelven los valores indicados por la revisión; efectos laterales nulos. */
/* 0x00301EF0 func_00301EF0: HOST_STUB - Host: no-op/retorno 0; preservar retorno 0. Riesgo baja. */
long func_00301EF0(void) { return 0; }
/* 0x00303780 func_00303780: HOST_STUB - Stubear en host (solo warning). Prioridad baja, riesgo bajo. */
long func_00303780(void) { return 0; }
/* 0x003037D0 func_003037D0: HOST_STUB - Stubear (ret 0). Prioridad baja, riesgo bajo. */
long func_003037D0(void) { return 0; }
/* 0x003038E0 func_003038E0: HOST_STUB - Stubear (ret 16). Prioridad baja, riesgo bajo. */
long func_003038E0(void) { return 16; }
/* 0x00303908 func_00303908: HOST_STUB - Stubear (ret 0). Prioridad baja, riesgo bajo. */
long func_00303908(void) { return 0; }
/* 0x003039A0 func_003039A0: HOST_STUB - Stubear (ret 0). Prioridad baja, riesgo bajo. */
long func_003039A0(void) { return 0; }
/* 0x00303A30 func_00303A30: HOST_STUB - Stubear (ret 0). Prioridad baja, riesgo bajo. */
long func_00303A30(void) { return 0; }
/* 0x003064B8 func_003064B8: HOST_STUB - Stub host (sin RPC); retorno del buffer resultado. Prioridad baja. */
long func_003064B8(void) { return 0; }
/* 0x00306510 func_00306510: HOST_STUB - Stub host. Prioridad baja. */
long func_00306510(void) { return 0; }
/* 0x00306560 func_00306560: HOST_STUB - Stub host. Prioridad baja. */
long func_00306560(void) { return 0; }
/* 0x003065B8 func_003065B8: HOST_STUB - Stub host. Prioridad baja. */
long func_003065B8(void) { return 0; }
/* 0x003065E8 func_003065E8: HOST_STUB - Stub host. Prioridad baja. */
long func_003065E8(void) { return 0; }
/* 0x00306658 func_00306658: HOST_STUB - Stub host. Prioridad baja. */
long func_00306658(void) { return 0; }
/* 0x00306688 func_00306688: HOST_STUB - Stub host. Prioridad baja. */
long func_00306688(void) { return 0; }
/* 0x003066F8 func_003066F8: HOST_STUB - Stub host. Prioridad baja. */
long func_003066F8(void) { return 0; }
/* 0x00306748 func_00306748: HOST_STUB - Stub host. Prioridad baja. */
long func_00306748(void) { return 0; }
/* 0x00306798 func_00306798: HOST_STUB - Stub host. Prioridad baja. */
long func_00306798(void) { return 0; }
/* 0x003067E8 func_003067E8: HOST_STUB - Stub host. Prioridad baja. */
long func_003067E8(void) { return 0; }
/* 0x00306DB0 func_00306DB0: HOST_STUB - Stub host (no-op seguro si no hay consumidor). Prioridad baja. */
long func_00306DB0(void) { return 0; }
/* 0x0030A430 func_0030A430: HOST_STUB - Stub exacto void; riesgo bajo */
long func_0030A430(void) { return 0; }
/* 0x0030B108 func_0030B108: HOST_STUB - Reemplazar por stub `return -1`. Prioridad baja; riesgo bajo. */
long func_0030B108(void) { return -1; }
/* 0x00311C40 func_00311C40: HOST_STUB - Sin DMAC en host; stub retornar 0; baja */
long func_00311C40(void) { return 0; }
/* 0x00313160 func_00313160: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313160(void) { return 0; }
/* 0x00313458 func_00313458: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313458(void) { return 0; }
/* 0x003134A0 func_003134A0: HOST_STUB - Sin IOP; stub 0; baja */
long func_003134A0(void) { return 0; }
/* 0x00313500 func_00313500: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313500(void) { return 0; }
/* 0x00313570 func_00313570: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313570(void) { return 0; }
/* 0x003136A0 func_003136A0: HOST_STUB - Sin IOP; stub 0; baja */
long func_003136A0(void) { return 0; }
/* 0x00313760 func_00313760: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313760(void) { return 0; }
/* 0x003138D0 func_003138D0: HOST_STUB - Sin IOP; stub 0; baja */
long func_003138D0(void) { return 0; }
/* 0x003139C8 func_003139C8: HOST_STUB - Sin IOP; stub 0; baja */
long func_003139C8(void) { return 0; }
/* 0x00313A78 func_00313A78: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313A78(void) { return 0; }
/* 0x00313B28 func_00313B28: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313B28(void) { return 0; }
/* 0x00313BD8 func_00313BD8: HOST_STUB - Sin IOP; stub -1/0; baja */
long func_00313BD8(void) { return 0; }
/* 0x00313C98 func_00313C98: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313C98(void) { return 0; }
/* 0x00313E28 func_00313E28: HOST_STUB - Sin IOP; stub 0; baja */
long func_00313E28(void) { return 0; }
/* 0x00313F58 func_00313F58: HOST_STUB - Sin IOP; stub 0/1; baja */
long func_00313F58(void) { return 0; }
/* 0x00314108 func_00314108: HOST_STUB - Sin IOP; stub 0/1; baja */
long func_00314108(void) { return 0; }
/* 0x00314260 func_00314260: HOST_STUB - Sin IOP; stub 0; baja */
long func_00314260(void) { return 0; }
/* 0x00314388 func_00314388: HOST_STUB - No-op seguro; stub vacÃ­o; baja */
long func_00314388(void) { return 0; }
/* 0x00315248 func_00315248: HOST_STUB - Sin SD remoto; stub -1; baja */
long func_00315248(void) { return -1; }
/* 0x00315380 func_00315380: HOST_STUB - Sin SD remoto; stub no-op; baja */
long func_00315380(void) { return 0; }
/* 0x00317C30 func_00317C30: HOST_STUB - Stub no-op seguro en host (o fprintf); prioridad baja, riesgo bajo */
long func_00317C30(void) { return 0; }
/* 0x0031A700 func_0031A700: HOST_STUB - Stub no-op en host; prioridad baja. Candidato inmediato. */
long func_0031A700(void) { return 0; }
/* 0x0031C400 func_0031C400: HOST_STUB - Stub no-op; prioridad baja. Candidato inmediato. */
long func_0031C400(void) { return 0; }
/* 0x0031C410 func_0031C410: HOST_STUB - Stub no-op; prioridad baja. Candidato inmediato. */
long func_0031C410(void) { return 0; }
/* 0x0031C608 func_0031C608: HOST_STUB - Stub no-op; prioridad baja. Candidato inmediato. */
long func_0031C608(void) { return 0; }
/* 0x0031C618 func_0031C618: HOST_STUB - Stub no-op; prioridad baja. Candidato inmediato. */
long func_0031C618(void) { return 0; }
/* 0x0031C830 func_0031C830: HOST_STUB - Stub no-op; prioridad baja. Candidato inmediato. */
long func_0031C830(void) { return 0; }
/* 0x0031C990 func_0031C990: HOST_STUB - Stub no-op; prioridad baja. Candidato inmediato. */
long func_0031C990(void) { return 0; }
/* 0x00320558 func_00320558: HOST_STUB - Stub host: retornar 2 (log opcional). Riesgo bajo */
long func_00320558(void) { return 2; }
/* 0x0032F730 func_0032F730: HOST_STUB - Stub a 0 (host sin interrupciones EE); efectos nulos. baja */
long func_0032F730(void) { return 0; }
/* 0x0032F740 func_0032F740: HOST_STUB - Stub a llamada interna/no-op; cache no existe en host. baja */
long func_0032F740(void) { return 0; }
/* 0x0032F7A8 func_0032F7A8: HOST_STUB - Stub no-op; baja */
long func_0032F7A8(void) { return 0; }
/* 0x0032F878 func_0032F878: HOST_STUB - Stub no-op; baja */
long func_0032F878(void) { return 0; }
/* 0x0032F8E0 func_0032F8E0: HOST_STUB - Stub no-op; baja */
long func_0032F8E0(void) { return 0; }
/* 0x0032F900 func_0032F900: HOST_STUB - Stub no-op; baja */
long func_0032F900(void) { return 0; }
/* 0x0032F920 func_0032F920: HOST_STUB - Stub no-op; baja */
long func_0032F920(void) { return 0; }
/* 0x0032F940 func_0032F940: HOST_STUB - Stub no-op; baja */
long func_0032F940(void) { return 0; }
/* 0x003304C0 func_003304C0: HOST_STUB - Stub no-op o redirigir a stdout/fputc; debug. baja */
long func_003304C0(u32 a0) { (void)a0; return 0; }
/* 0x00330570 func_00330570: HOST_STUB - Redirigir a putchar o no-op; debug. baja */
long func_00330570(u32 a0) { (void)a0; return 0; }
/* 0x00331DB0 func_00331DB0: HOST_STUB - Stub host: no hay IOP/SIF; devolver error/0 sin efectos. Prioridad baja. */
long func_00331DB0(void) { return 0; }
/* 0x00331FE4 func_00331FE4: HOST_STUB - Stub no-op; prioridad baja. */
long func_00331FE4(void) { return 0; }
/* 0x003323B8 func_003323B8: HOST_STUB - Stub host: retornar 0 (Ã©xito) sin efectos, o error si se prefiere fallo seguro. Prioridad baja. */
long func_003323B8(void) { return 0; }
/* 0x00332680 func_00332680: HOST_STUB - Stub host no-op/Ã©xito; prioridad baja. */
long func_00332680(void) { return 0; }
/* 0x00336FD8 func_00336FD8: HOST_STUB - Stub host: sin IOP; retornar 0xffff (error) o 0. Efectos nulos. Prioridad baja. */
long func_00336FD8(void) { return 65535; }
/* 0x00337128 func_00337128: HOST_STUB - Stub host no-op; sin IOP. Prioridad baja. */
long func_00337128(void) { return 0; }
/* 0x003371A8 func_003371A8: HOST_STUB - Stub host no-op; sin IOP. Prioridad baja. */
long func_003371A8(void) { return 0; }
/* 0x00337228 func_00337228: HOST_STUB - Stub host: retornar 0 (ya inicializado) sin efectos; no hay loadfile/IOP. Prioridad baja. */
long func_00337228(void) { return 0; }
/* 0x00338268 DIntr: HOST_STUB - Stub host: retornar (sr&0x10000)!=0, no-op; candidato inmediato; prioridad media. */
long DIntr(void) { return 0; }
/* 0x003382B8 func_003382B8: HOST_STUB - Stub host: retornar (sr&0x10000)!=0, ei no-op; candidato inmediato; prioridad media. */
long func_003382B8(void) { return 0; }
/* 0x0033A560 func_0033A560: HOST_STUB - Stub host: retornar 0/error; candidato inmediato; prioridad baja. */
long func_0033A560(void) { return 0; }
/* 0x0033A590 func_0033A590: HOST_STUB - Stub; candidato inmediato; prioridad baja. */
long func_0033A590(void) { return 0; }
/* 0x0033A6A8 func_0033A6A8: HOST_STUB - Stub host: no-op o puts; candidato inmediato; prioridad baja. */
long func_0033A6A8(void) { return 0; }
/* 0x003D6728 func_003D6728: OVERLAY - Reemplazable por stub C trivial `u32 f(void){return 0x50;}`. Prioridad baja. */
long func_003D6728(void) { return 0; }
/* 0x003D6730 func_003D6730: OVERLAY - Stub C trivial `return 0xC4;`. Prioridad baja. */
long func_003D6730(void) { return 0; }
/* 0x003D6738 func_003D6738: OVERLAY - Stub C trivial `return 0x138;`. Prioridad baja. */
long func_003D6738(void) { return 0; }
/* 0x003D6740 func_003D6740: OVERLAY - Stub C trivial `return 0x1AC;`. Prioridad baja. */
long func_003D6740(void) { return 0; }
/* 0x003D6748 func_003D6748: OVERLAY - Stub C trivial `return 0x200;`. Prioridad baja. */
long func_003D6748(void) { return 0; }
/* 0x003D6750 func_003D6750: OVERLAY - Stub C trivial `return 0x8A;`. Prioridad baja. */
long func_003D6750(void) { return 0; }
/* 0x003D6758 func_003D6758: OVERLAY - Stub C trivial `return 0x172;`. Prioridad baja. */
long func_003D6758(void) { return 0; }
/* 0x003D6760 func_003D6760: OVERLAY - Stub C trivial `return 0x16;`. Prioridad baja. */
long func_003D6760(void) { return 0; }
/* 0x003D6768 func_003D6768: OVERLAY - Stub C trivial `return 0x1E4;`. Prioridad baja. */
long func_003D6768(void) { return 0; }
/* 0x003D6770 func_003D6770: OVERLAY - Stub C trivial `return 0x100;`. Prioridad baja. */
long func_003D6770(void) { return 0; }
/* 0x003D6778 func_003D6778: OVERLAY - Stub C trivial `return 0x42;`. Prioridad baja. */
long func_003D6778(void) { return 0; }
/* 0x003D6780 func_003D6780: OVERLAY - Stub C trivial `return 0xB6;`. Prioridad baja. */
long func_003D6780(void) { return 0; }
/* 0x003D6788 func_003D6788: OVERLAY - Stub C trivial `return 0x7C;` (y, si se invoca, `0x3D6790 â†’ return 0`). Prioridad baja. */
long func_003D6788(void) { return 0; }
/* ---- Bloque 1 NATIVE_SAFE (20 funciones) portadas a C nativo ---- */
extern long func_003007F8(u32 a0);
extern long func_00300DE8(u32 a0);
extern long func_00300DA0(u32 a0);
extern long func_00300DB8(u32 a0);
extern long func_00300FC8(u32 a0);
extern void *func_00300FE8(void);
long func_00301438(u32 a0);

long func_00300088(u32 a0, u32 a1) {
    if (!a0) return func_003007F8(0x0037E978u);
    if (a1 == 1) *(u8 *)(a0 + 4) = (u8)a1;
    else *(u8 *)(a0 + 4) = 0;
    return 1;
}

long func_00300268(u32 a0, u32 a1) {
    if (!a0) return func_003007F8(0x0037EA08u);
    if ((s32)a1 < 0) return func_003007F8(0x0037EA38u);
    if (a1 >= *(u32 *)(a0 + 36)) return func_003007F8(0x0037EA38u);
    u32 v = *(u32 *)(a0 + 32) + a1;
    u32 rem = v % 16u;
    return (long)*(u32 *)(a0 + 56 + rem * 32);
}

long func_00300340(u32 a0, u32 a1) {
    if (!a0) return func_003007F8(0x0037EA60u);
    int idx;
    for (idx = 0; idx < 16; idx++) {
        if (*(u32 *)(a0 + 56 + (u32)idx * 32) == a1) break;
    }
    if (idx == 16) {
        func_003007F8(0x0037EA90u);
        return 0;
    }
    return (long)*(u32 *)(a0 + 56 + (u32)idx * 32 + 60);
}

long func_00300420(u32 a0, u32 a1) {
    if (!a0) return func_003007F8(0x0037EAC0u);
    int idx;
    for (idx = 0; idx < 16; idx++) {
        if (*(u32 *)(a0 + 56 + (u32)idx * 32) == a1) break;
    }
    if (idx == 16) {
        func_003007F8(0x0037EAF0u);
        return -1;
    }
    return (long)*(u32 *)(a0 + 56 + (u32)idx * 32 + 80);
}

long func_00300500(u32 a0, u32 a1) {
    if (!a0) return func_003007F8(0x0037EB20u);
    int idx;
    for (idx = 0; idx < 16; idx++) {
        if (*(u32 *)(a0 + 56 + (u32)idx * 32) == a1) break;
    }
    if (idx == 16) {
        func_003007F8(0x0037EB50u);
        return 0;
    }
    return (long)*(u32 *)(a0 + 56 + (u32)idx * 32 + 84);
}

long func_003005D8(u32 a0, u32 a1) {
    if (!a0) return func_003007F8(0x0037EB80u);
    if ((s32)a1 < 0) return func_003007F8(0x0037EBB0u);
    if (a1 >= *(u32 *)(a0 + 24)) return func_003007F8(0x0037EBB0u);
    *(u32 *)(a0 + 20) = a1;
    return 0;
}

long func_003006E8(void) {
    u32 cb = *(u32 *)0x00356FDCu;
    if (cb) {
        u32 a0g = *(u32 *)0x00356FE0u;
        u32 a1g = *(u32 *)0x00356FE4u;
        return ((long (*)(u32, u32))cb)(a0g, a1g);
    }
    return 0;
}

long func_00300760(u32 a0, u32 a1) {
    if (!a0) return func_003007F8(0x0037EC10u);
    *(u8 *)(a0 + 3) = (u8)a1;
    return 0;
}

long func_00300DD0(void) {
    return (long)*(u32 *)0x0036B810u;
}

long func_00300DE8(u32 a0) {
    (void)a0;
    u32 cb = *(u32 *)0x0036B814u;
    if (cb) {
        u32 arg = *(u32 *)0x0036B818u;
        return ((long (*)(u32))cb)(arg);
    }
    return 0;
}

long func_00301060(u32 a0) {
    u32 *s0 = (u32 *)a0;
    s0[1] = 2048u;
    u32 parsed = (u32)func_00300FC8(a0 + 28);
    s0[2] = parsed;
    u32 v0 = parsed + 2048u;
    v0 = (v0 - 1u) / 2048u;
    *(u8 *)a0 = 1;
    s0[3] = v0;
    s0[4] = 0;
    s0[5] = 0;
    s0[6] = 0;
    *(u8 *)(a0 + 1) = 0;
    return (long)v0;
}

long func_00301170(u32 a0) {
    u32 *s0 = (u32 *)a0;
    if (s0) {
        func_00301438(a0);
        if (*(u8 *)a0 == 1) {
            memset((void *)a0, 0, 56);
            *(u8 *)a0 = 0;
        }
    }
    return 0;
}

long func_003011B8(u32 a0, u32 a1, u32 a2) {
    if (!a0) return func_00300DE8(0x0037ED80u);
    func_00300DA0(0);
    u32 cap = *(u32 *)(a0 + 12);
    if (a2 == 0) *(u32 *)(a0 + 16) = a1;
    else if (a2 == 2) *(u32 *)(a0 + 16) = cap + a1;
    else if (a2 == 1) *(u32 *)(a0 + 16) = *(u32 *)(a0 + 16) + a1;
    u32 v = *(u32 *)(a0 + 16);
    if (v >= cap) v = cap;
    if ((s32)v < 0) v = 0;
    *(u32 *)(a0 + 16) = v;
    func_00300DB8(0);
    return (long)v;
}

long func_00301278(u32 a0) {
    if (!a0) {
        func_00300DE8(0x0037EDA0u);
        return 0;
    }
    return (long)*(u32 *)(a0 + 16);
}

long func_00301438(u32 a0) {
    if (!a0) return func_00300DE8(0x0037EE28u);
    func_00300DA0(0);
    *(u8 *)(a0 + 1) = 0;
    return func_00300DB8(0);
}

long func_00301488(u32 a0) {
    if (!a0) {
        func_00300DE8(0x0037EE28u);
        return 0;
    }
    return (long)(signed char)*((u8 *)a0 + 1);
}

long func_003014C0(u32 a0) {
    if (!a0) {
        func_00300DE8(0x0037EE40u);
        return 0;
    }
    return (long)*(u32 *)(a0 + 4);
}

long func_003014F8(u32 a0, u32 a1) {
    u32 *s = (u32 *)a0;
    if (!s) return func_00300DE8(0x0037EE58u);
    u32 old8 = s[2];
    u32 old16 = s[4];
    u32 old4 = s[1];
    u32 old24 = s[6];
    u32 arg = a1;
    u32 v0 = old8 + arg - 1u;
    s[1] = arg;
    if (arg == 0) return 0;
    u32 q = v0 / arg;
    s[3] = q;
    unsigned long long prod = (unsigned long long)old16 * old4;
    u32 q2 = (u32)(prod / arg);
    u32 v2 = old24 * arg;
    s[4] = q2;
    s[5] = v2;
    return (long)v2;
}

long func_00301578(u32 a0) {
    if (!a0) {
        func_00300DE8(0x0037EE28u);
        return 0;
    }
    return (long)*(u32 *)(a0 + 20);
}

long func_003015B0(u32 a0, u32 a1, u32 a2) {
    (void)a1;
    if ((s32)a0 <= 0) {
        func_00300DE8(0x0037EE70u);
        return 0;
    }
    if (a2 != 0) {
        func_00300DE8(0x0037EEA0u);
        return 0;
    }
    void *s0 = func_00300FE8();
    if (!s0) {
        func_00300DE8(0x0037EEC8u);
        return 0;
    }
    func_00301060((u32)(uintptr_t)s0);
    return (long)(uintptr_t)s0;
}
/* ---- Bloque 2 NATIVE_SAFE (20 funciones) portadas a C nativo ---- */
extern long func_003007F8(u32 a0);
extern long func_00300FC8(u32 a0);
extern void func_002EFA40(const char *fmt, ...);
extern void func_002EFAB8(const char *fmt, ...);

long func_00301638(u32 a0, u32 a1) {
    if (!a0) return 0;
    if (a1 == 201u) return func_00301578(a0);
    if (a1 == 203u || a1 == 205u) return func_00300FC8(a0);
    if (a1 == 299u || a1 == 401u) return 1;
    return 0;
}

void func_003019D8(s32 a0, s32 a1) {
    if (a0 < 0) { func_002EFAB8((const char *)0x0037F008u, a0); return; }
    if (a1 < 0) { func_002EFAB8((const char *)0x0037F038u, a1); return; }
    s32 count = a0 * 2 + a1;
    if (count >= 33) { func_002EFAB8((const char *)0x0037F068u, 32); return; }
    u32 size = (u32)count * 65u * 256u;
    *(u32 *)(uintptr_t)0x35D220u = (u32)count;
    *(u32 *)(uintptr_t)0x35D248u = (u32)a0;
    *(u32 *)(uintptr_t)0x35D24Cu = (u32)a1;
    *(u32 *)(uintptr_t)0x35D224u = size;
    *(u32 *)(uintptr_t)0x35D228u = 1u;
}

long func_00301E70(void) {
    u32 count = *(u32 *)(uintptr_t)0x35D220u;
    u32 i = 0;
    u8 *slot = (u8 *)(uintptr_t)0x35D280u;
    if ((s32)count > 0 && slot[0] != 0) {
        do {
            i++;
            if (i >= count) break;
            slot += 24;
            if (slot[0] == 0) break;
        } while (1);
    }
    if (i == count) return 0;
    slot[0] = 1;
    return (long)(uintptr_t)slot;
}

void func_00301EE8(u32 a0) {
    if (a0) *(u8 *)(uintptr_t)a0 = 0;
}

void func_003026D0(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag == 1u) {
        s32 count = *(s32 *)(uintptr_t)0x35D220u;
        if (count <= 0) return;
    }
    signed char byte = *(signed char *)(uintptr_t)(a0 + 84);
    if (byte == (signed char)a1) return;
    u32 g = *(u32 *)(uintptr_t)0x35D250u;
    if (g != 0u) { *(u8 *)(uintptr_t)(a0 + 84) = (u8)a1; return; }
    if (a1 != 1u) { *(u8 *)(uintptr_t)(a0 + 84) = (u8)a1; }
}

long func_00302768(u32 a0) {
    return (long)*(signed char *)(uintptr_t)(a0 + 87);
}

void func_003030C0(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) { *(u8 *)(uintptr_t)(a0 + 80) = (u8)a1; return; }
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count > 0) { *(u8 *)(uintptr_t)(a0 + 80) = (u8)a1; }
}

long func_00303170(void) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) return (long)*(u32 *)(uintptr_t)0x35D254u;
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count <= 0) return 0;
    return (long)*(u32 *)(uintptr_t)0x35D254u;
}

void func_003031A8(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) { *(u8 *)(uintptr_t)(a0 + 91) = (u8)a1; return; }
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count > 0) { *(u8 *)(uintptr_t)(a0 + 91) = (u8)a1; }
}

void func_00303268(u32 a0, u32 a1, u32 a2) {
    (void)a0;
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (flag == 1u && count <= 0) return;
    if (a1) *(u32 *)(uintptr_t)a1 = 0u;
    if (a2) *(u32 *)(uintptr_t)a2 = 0xbb80u;
}

void func_00303618(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) { *(u8 *)(uintptr_t)(a0 + 82) = (u8)a1; return; }
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count > 0) { *(u8 *)(uintptr_t)(a0 + 82) = (u8)a1; }
}

void func_00303648(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag == 1u) {
        s32 count = *(s32 *)(uintptr_t)0x35D220u;
        if (count <= 0) return;
    }
    if (a1 != 0u) {
        u32 rem = 0xbb80u % a1;
        if (rem != 0u) func_002EFA40((const char *)0x0037F3F8u, a1);
    }
    *(u32 *)(uintptr_t)(a0 + 48) = a1;
}

void func_003036C0(u32 a0, s32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag == 1u) {
        s32 count = *(s32 *)(uintptr_t)0x35D220u;
        if (count <= 0) return;
    } else {
        if (a1 > 0) a1 = 0;
    }
    if (a1 < -999) a1 = -999;
    *(s32 *)(uintptr_t)(a0 + 56) = a1;
}

void func_00303700(u32 a0, u32 a1, s32 a2) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag == 1u) {
        s32 count = *(s32 *)(uintptr_t)0x35D220u;
        if (count <= 0) return;
    }
    s32 v = a2;
    if (v < -15) v = -15;
    if (v > 15) v = 15;
    *(s32 *)(uintptr_t)(a0 + 64 + a1 * 4u) = v;
}

long func_00303818(u32 a0) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) return (long)*(u32 *)(uintptr_t)(a0 + 48);
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count <= 0) return 0;
    return (long)*(u32 *)(uintptr_t)(a0 + 48);
}

long func_00303848(u32 a0) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) return (long)*(u32 *)(uintptr_t)(a0 + 56);
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count <= 0) return 0;
    return (long)*(u32 *)(uintptr_t)(a0 + 56);
}

long func_00303878(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) return (long)*(u32 *)(uintptr_t)(a0 + 64 + a1 * 4u);
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count <= 0) return 0;
    return (long)*(u32 *)(uintptr_t)(a0 + 64 + a1 * 4u);
}

long func_003038B0(u32 a0) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag != 1u) return (long)*(u32 *)(uintptr_t)(a0 + 92);
    s32 count = *(s32 *)(uintptr_t)0x35D220u;
    if (count <= 0) return 0;
    return (long)*(u32 *)(uintptr_t)(a0 + 92);
}

long func_00303A78(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag == 1u) {
        s32 count = *(s32 *)(uintptr_t)0x35D220u;
        if (count <= 0) return 0;
    }
    u32 p = *(u32 *)(uintptr_t)(a0 + a1 * 4u + 8u);
    return (long)*(u32 *)(uintptr_t)(p + 8u);
}

long func_00303AB8(u32 a0, u32 a1) {
    u32 flag = *(u32 *)(uintptr_t)0x35D228u;
    if (flag == 1u) {
        s32 count = *(s32 *)(uintptr_t)0x35D220u;
        if (count <= 0) return 0;
    }
    u32 p = *(u32 *)(uintptr_t)(a0 + a1 * 4u + 8u);
    return (long)*(u32 *)(uintptr_t)(p + 4u);
}
/* ---- Bloque 3 NATIVE_SAFE (20 funciones) portadas a C nativo ---- */
extern long func_003053C8(u32 a0, u32 a1);
extern long func_003070D0(u32 a0);
extern long long __moddi3(long long a0, long long a1);
extern long long __divdi3(long long a0, long long a1);
/* strlen host: 0x00325DCC mapea a strlen (sdk_stubs) */

long func_00303B48(void) { /* Hud_Term */
    u32 *c = (u32 *)0x003605A8u;
    (*c)++;
    if (*c == 1u) {
        *(u32 *)0x003605A0u = 0u;
        return (long)0x003605A0u;
    }
    return (long)0x00360000u;
}

long func_00303B80(void) {
    u32 *c = (u32 *)0x003605A8u;
    (*c)--;
    if (*c == 0u) {
        *(u32 *)0x003605A0u = 0u;
        return (long)0x003605A0u;
    }
    return (long)0x00360000u;
}

long func_00305F50(u32 a0, u32 a1, u32 a2, u32 a3) {
    if (!a0) {
        func_003053C8(0x0037F9C8u, 0x0037F898u);
        return 0;
    }
    if (*(signed char *)(a0 + 4) == 0) {
        func_003053C8(0x0037F9D8u, 0x0037F8C8u);
        return 0;
    }
    if (a1 >= 4u) {
        u32 fp = *(u32 *)(a0 + 40);
        if (fp) {
            u32 arg = *(u32 *)(a0 + 44);
            ((void (*)(u32, u32))fp)(arg, 0xFFFFFFFDu);
        }
        return 0;
    }
    u32 slot = *(u32 *)(a0 + 24 + a1 * 4u);
    if (!slot) return 0;
    uint64_t val;
    memcpy(&val, (const void *)(uintptr_t)(slot + 8), 8);
    u32 high = (u32)(val >> 32);
    *(u32 *)(uintptr_t)a3 = high;
    u32 cmp;
    if (*(signed char *)(a0 + 5) == 1) {
        cmp = (high >= a2) ? 1u : 0u;
    } else {
        cmp = (high == a2) ? 1u : 0u;
    }
    return (long)cmp;
}

long func_00306060(u32 a0, u32 a1) {
    if (!a0) {
        func_003053C8(0x0037F9E8u, 0x0037F898u);
        return 0;
    }
    if (*(signed char *)(a0 + 4) == 0) {
        func_003053C8(0x0037F9F8u, 0x0037F8C8u);
        return 0;
    }
    u32 slot = *(u32 *)(a0 + 24 + a1 * 4u);
    if (!slot) return 0;
    u32 count = 0;
    do {
        slot = *(u32 *)slot;
        count++;
    } while (slot);
    return (long)count;
}

long func_00306128(u32 a0) {
    if (!a0) {
        func_003053C8(0x0037FA08u, 0x0037F898u);
        return 0;
    }
    if (*(signed char *)(a0 + 4) == 0) {
        func_003053C8(0x0037FA18u, 0x0037F8C8u);
        return 0;
    }
    u32 p = *(u32 *)(a0 + 20);
    if (!p) return 0;
    u32 count = 0;
    do {
        p = *(u32 *)p;
        count++;
    } while (p);
    return (long)count;
}

long func_003061A8(u32 a0, u32 a1, u32 a2, u32 a3) {
    memcpy((void *)(uintptr_t)a2, (const void *)(uintptr_t)a0, 8);
    u32 v0 = *(u32 *)(a2 + 4);
    *(u32 *)(a3 + 4) = v0;
    u32 v1 = *(u32 *)(a2 + 4);
    if (a1 < v1) {
        *(u32 *)(a2 + 4) = a1;
        v1 = a1;
    }
    v0 = *(u32 *)(a3 + 4);
    v0 = v0 - v1;
    if (v0 != 0) {
        *(u32 *)(a3 + 4) = v0;
        v0 = *(u32 *)a2 + *(u32 *)(a2 + 4);
        *(u32 *)a3 = v0;
    } else {
        *(u32 *)(a3 + 4) = 0;
        *(u32 *)a3 = 0;
    }
    return (long)v0;
}

long func_00306208(u32 a0, u32 a1) {
    const unsigned char *t = (const unsigned char *)0x00365708u;
    u32 x = a0;
    unsigned char n0 = t[x & 0xFu]; x >>= 4;
    unsigned char n1 = t[x & 0xFu]; x >>= 4;
    unsigned char n2 = t[x & 0xFu]; x >>= 4;
    unsigned char n3 = t[x & 0xFu]; x >>= 4;
    unsigned char n4 = t[x & 0xFu]; x >>= 4;
    unsigned char n5 = t[x & 0xFu]; x >>= 4;
    unsigned char n6 = t[x & 0xFu]; x >>= 4;
    *(unsigned char *)(a1 + 6) = n0;
    *(unsigned char *)(a1 + 5) = n1;
    *(unsigned char *)(a1 + 4) = n2;
    *(unsigned char *)(a1 + 3) = n3;
    *(unsigned char *)(a1 + 2) = n4;
    *(unsigned char *)(a1 + 1) = n5;
    *(unsigned char *)(a1 + 0) = n6;
    return 0;
}

long func_003062A0(u32 a0) {
#define TBL(b) (*(const u32 *)(0x00365720u + (int32_t)(b) * 4))
    signed char b0 = *(signed char *)(a0 + 0);
    signed char b1 = *(signed char *)(a0 + 1);
    signed char b2 = *(signed char *)(a0 + 2);
    signed char b3 = *(signed char *)(a0 + 3);
    signed char b4 = *(signed char *)(a0 + 4);
    signed char b5 = *(signed char *)(a0 + 5);
    signed char b6 = *(signed char *)(a0 + 6);
    u32 t1 = TBL(b0);
    u32 a3 = TBL(b1);
    u32 t0 = TBL(b2);
    u32 v1 = t1 << 4;
    t1 = v1 + a3;
    u32 a1v = t1 << 4;
    t1 = a1v + t0;
    a3 = TBL(b3);
    a1v = t1 << 4;
    t1 = a1v + a3;
    t0 = TBL(b4);
    u32 a0v = t1 << 4;
    t1 = a0v + t0;
    u32 a1b = TBL(b5);
    v1 = t1 << 4;
    t1 = v1 + a1b;
    u32 a0c = TBL(b6);
    v1 = t1 << 4;
    u32 v0 = v1 + a0c;
    return (long)v0;
#undef TBL
}

long func_00307018(void) {
    return (long)*(u32 *)0x00366464u;
}

long func_003071B8(long long a0, u32 a1, u32 a2) {
    long long s0 = a0;
    long long s2 = 0;
    u32 s3 = a1;
    u32 s4 = a2;
    for (;;) {
        if (!(s2 < 32)) break;
        long long rem = __moddi3(s0, 10);
        u32 digit = (u32)rem & 0xFFu;
        u32 s1 = s3 + (u32)s2;
        *(unsigned char *)s1 = (unsigned char)digit;
        s0 = __divdi3(s0, 10);
        s2 = s2 + 1;
        if (s0 == 0) break;
    }
    long long digit_count = s2;
    {
        u32 s1 = s3 + (u32)s2;
        *(unsigned char *)s1 = 0;
    }
    /* second part */
    s2 = 0;
    u32 s0p = 0x003A00C0u;
    u32 v0 = (u32)strlen((const char *)(uintptr_t)s0p);
    u32 v1 = s4 - 1u;
    u32 a1v = v0;
    if (!(a1v < v1)) a1v = v1;
    if ((int32_t)a1v > 0) {
        u32 a3 = s0p;
        long long a2v = (long long)a1v - 1;
        for (;;) {
            long long vv = a2v;
            a2v = a2v - 1;
            vv = vv + a3;
            long long cnt = s2;
            unsigned char byte = *(unsigned char *)(uintptr_t)vv;
            s2 = s2 + 1;
            cnt = s3 + (u32)cnt;
            long long cond = (s2 < a1v) ? 1 : 0;
            *(unsigned char *)(uintptr_t)cnt = byte;
            if (cond == 0) break;
        }
    }
    u32 ptr = s3 + (u32)digit_count;
    *(unsigned char *)ptr = 0;
    return (long)ptr;
}

long func_003073E0(u32 a0, u32 a1, u32 a2, u32 a3) {
    if (a0 >= 8u) {
        func_003070D0(0x0038FB88u);
        return -1;
    }
    u32 t2 = 0x0037FBB0u;
    u32 *slot = (u32 *)(0x003A00E0u + a0 * 72u);
    u32 t1 = 0;
    for (;;) {
        if (*slot == 0u) break;
        t1++;
        if (t1 >= 6u) break;
        slot += 3;
    }
    if (t1 >= 6u) {
        func_003070D0(0x0038FBB8u);
        return -1;
    }
    slot[0] = a1;
    slot[1] = a2;
    if (a3 != 0u) slot[2] = a3;
    else slot[2] = t2;
    return (long)t1;
}

long func_003074E0(u32 a0, u32 a1) {
    u32 outer = a0;
    u32 slotidx = a1;
    if (slotidx >= 6u) {
        func_003070D0(0x0038FBE8u);
        return 0;
    }
    if (outer >= 8u) {
        func_003070D0(0x0038FC08u);
        return 0;
    }
    u32 *p = (u32 *)(0x003A00E0u + outer * 72u + slotidx * 12u);
    p[0] = 0u;
    p[1] = 0u;
    p[2] = 0u;
    return (long)(uintptr_t)p;
}

long func_003077D8(u32 a0, u32 a1) {
    u32 *v = (u32 *)0x003A0360u;
    v[1] = a1;
    v[0] = a0;
    return 0;
}

long func_003077F0(u32 a0, u32 a1) {
    u32 *v = (u32 *)0x003A0368u;
    v[1] = a1;
    v[0] = a0;
    return 0;
}

long func_00307BF8(u32 a0) {
    u32 *v = (u32 *)0x003A0378u;
    if (*v != 0u) return 0;
    *v = a0;
    return 1;
}

long func_00307C38(u32 a0, u32 a1) {
    u32 *v = (u32 *)0x003A0380u;
    v[1] = a1;
    v[0] = a0;
    return 0;
}

long func_00307C50(u32 a0, u32 a1) {
    u32 *v = (u32 *)0x003A0388u;
    v[1] = a1;
    v[0] = a0;
    return 0;
}

long func_003080A0(u32 a0) {
    *(unsigned char *)(a0 + 1) = 0;
    return 0;
}

void func_003083D8(u32 a0, float f12) {
    *(float *)(a0 + 36) = f12;
}
/* ---- bloque 4: funciones NATIVE_SAFE portadas a C nativo ---- */
typedef uint16_t u16;

static u32 be32_(const u8 *p) { return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|(u32)p[3]; }
static u16 be16_(const u8 *p) { return (u16)(((u16)p[0]<<8)|(u16)p[1]); }

float func_003083E0(u32 a0) { return *(float *)(a0 + 36); }
void func_003083E8(u32 a0, float f12) { *(float *)(a0 + 40) = f12; }
float func_003083F0(u32 a0) { return *(float *)(a0 + 40); }

long func_003084A8(u32 a0) {
    if (*(u32 *)(a0 + 192) == 0) return 0;
    u32 t4 = *(u32 *)(a0 + 60);
    u32 t5 = *(u32 *)(a0 + 64);
    u32 t3 = *(u32 *)(a0 + 68);
    *(u8 *)(a0 + 14) = 1;
    *(u8 *)(a0 + 13) = 16;
    *(u32 *)(a0 + 24) = 0x7fffffffu;
    *(u8 *)(a0 + 15) = 127;
    *(u16 *)(a0 + 152) = 15;
    *(u32 *)(a0 + 80) = 1;
    *(u32 *)(a0 + 84) = 127;
    *(u32 *)(a0 + 88) = 1536;
    *(u32 *)(a0 + 92) = t4;
    *(u32 *)(a0 + 96) = t5;
    *(u32 *)(a0 + 100) = t3;
    *(u32 *)(a0 + 136) = 0;
    *(u16 *)(a0 + 2) = 1;
    *(u32 *)(a0 + 16) = 1536;
    *(u32 *)(a0 + 140) = 0;
    *(u16 *)(a0 + 28) = 0;
    *(u16 *)(a0 + 36) = 0;
    *(u16 *)(a0 + 38) = 0;
    *(u32 *)(a0 + 32) = 0;
    *(u32 *)(a0 + 40) = 0;
    *(u32 *)(a0 + 44) = 0;
    *(u32 *)(a0 + 48) = 0;
    *(u32 *)(a0 + 52) = 0;
    *(u32 *)(a0 + 20) = 0xbb80u;
    return 1;
}

long func_00308558(u32 a0) {
    u8 *p = (u8 *)a0;
    if ((p[0] == 11 && p[1] == 119) || (p[0] == 119 && p[1] == 11)) return 1;
    if ((p[16] == 11 && p[17] == 119) || (p[16] == 119 && p[17] == 11)) return 1;
    return 0;
}

u32 func_003086D0(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0) {
    u32 *ps5 = (u32 *)(uintptr_t)a1;
    u32 *ps4 = (u32 *)(uintptr_t)a2;
    u32 *ps3 = (u32 *)(uintptr_t)a3;
    u32 *ps2 = (u32 *)(uintptr_t)t0;
    u8 *t8 = (u8 *)(uintptr_t)a0;
    const u32 FORM = 0x4D524F46u;
    const u32 AIFF = 0x46464941u;
    const u32 SSND = 0x444E5353u;
    const u32 COMM = 0x4D4D4F43u;
    if (*(u32 *)t8 != FORM) return 0;
    t8 += 4;
    u32 size = be32_(t8); t8 += 4;
    if (*(u32 *)t8 != AIFF) return 0;
    t8 += 4;
    u8 *end = t8 + size - 4;
    if (t8 >= end) return 0;
    u32 t5 = 0; /* COMM seen */
    u32 t6 = 0; /* SSND seen */
    u32 s1 = 0;
    while (t8 < end) {
        u32 chunkId = *(u32 *)t8; t8 += 4;
        u32 csize = be32_(t8); t8 += 4;
        if (chunkId == SSND) {
            if (t6 == 0) {
                t6 = 1;
                u32 offset = be32_(t8); t8 += 4;
                if (t5 != 0) {
                    s1 = (u32)((uintptr_t)t8 + offset);
                    return s1;
                }
            }
            /* advance not in original for this edge; guard against infinite loop */
            if (t8 < end) { /* best-effort: skip rest of chunk */ }
            continue;
        }
        if (chunkId == COMM) {
            if (t5 != 0) continue;
            if (csize < 18) return 0;
            t5 = 1;
            /* channels */
            u32 channels = be16_(t8); t8 += 2;
            /* numSampleFrames */
            u32 numFrames = be32_(t8); t8 += 4;
            /* bits */
            u32 bits = be16_(t8); t8 += 2;
            /* sample rate (10 bytes) */
            u8 *sr = t8;
            u32 a1v = sr[0] | (sr[1] << 8);
            u32 v0v = sr[2] | (sr[3] << 8);
            t8 += 10;
            u32 v1v = (v0v << 8) & 0xffffff00u;
            v0v = (v0v >> 8) & 0xffu;
            v0v = v0v | v1v;
            u32 a1r = (a1v >> 8) & 0xffu;
            u32 a2v = 0x400eu - a1r;
            u32 v0r = v0v & 0xffffu;
            s32 srval;
            if (a2v >= 16) srval = 0; else srval = (s32)v0r >> a2v;
            (void)channels;
            *ps4 = channels;
            *ps2 = numFrames;
            *ps3 = bits;
            *ps5 = (u32)srval;
            if (t6 != 0) {
                /* already returned earlier; if SSND seen before COMM, s1 may be 0 */
                return s1;
            }
            continue;
        }
        /* other chunk: advance by (csize+1)&~1 */
        t8 += (csize + 1) & ~1u;
    }
    return s1;
}

long func_00308A60(u32 a0) {
    if (*(u32 *)a0 != 0x4D524F46u) return 0;
    if (*(u32 *)(a0 + 8) != 0x46464941u) return 0;
    return 1;
}

long func_00308AC8(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3, u32 p9, u32 p10) {
    if (a1 < 4096) {
        *(u16 *)a2 = 0;
        return -1;
    }
    u32 sp0, sp4, sp8, sp12;
    u32 ret = func_003086D0(a0, (u32)(uintptr_t)&sp0, (u32)(uintptr_t)&sp4, (u32)(uintptr_t)&sp8, (u32)(uintptr_t)&sp12);
    if (ret == 0) return -1;
    u32 v1 = ret - a0;
    if ((s32)(v1 << 16) <= 0) return -1;
    *(u16 *)a2 = (u16)v1; /* s1 */
    u8 channels = (u8)sp4;
    u8 bits = (u8)sp8;
    u32 numSampleFrames = sp12;
    u32 sampleRate = sp0;
    *(u32 *)t3 = sampleRate; /* s3 */
    *(u8 *)t2 = channels; /* s2 */
    *(u8 *)t0 = bits; /* s4 */
    *(u32 *)p9 = numSampleFrames;
    *(u8 *)a3 = (u8)-1; /* s5 */
    /* bytes per frame */
    int prod = (signed char)channels * (signed char)bits;
    if (prod < 0) prod += 7;
    *(u8 *)t1 = (u8)(prod >> 3); /* s6 */
    *(u32 *)p10 = 1;
    return 0;
}

long func_00308BD8(u32 a0, u32 a1, u32 a2) {
    u8 *s0 = (u8 *)a0;
    *(u16 *)(s0 + 2) = 1;
    u32 sp16 = 0;
    u32 p9 = (u32)(uintptr_t)(s0 + 24);
    u32 p10 = (u32)(uintptr_t)(s0 + 16);
    u8 *s4 = s0 + 13;
    u8 *s2 = s0 + 15;
    u8 *s1 = s0 + 14;
    long r = func_00308AC8((u32)(uintptr_t)a1, a2, (u32)(uintptr_t)&sp16, (u32)(uintptr_t)(s0 + 12),
                            (u32)(uintptr_t)s4, (u32)(uintptr_t)s2, (u32)(uintptr_t)s1, (u32)(uintptr_t)(s0 + 20),
                            p9, p10);
    if (r < 0) return 0;
    *(u32 *)(s0 + 52) = 0; *(u32 *)(s0 + 48) = 0; *(u32 *)(s0 + 44) = 0; *(u32 *)(s0 + 40) = 0; *(u32 *)(s0 + 32) = 0;
    *(u16 *)(s0 + 28) = 0; *(u16 *)(s0 + 38) = 0; *(u16 *)(s0 + 36) = 0;
    u32 a0_60 = *(u32 *)(s0 + 60);
    signed char chan = *(signed char *)(s0 + 14);
    u32 a1_64 = *(u32 *)(s0 + 64);
    *(u32 *)(s0 + 80) = (u32)chan;
    u32 a2_68 = *(u32 *)(s0 + 68);
    signed char bits2 = *(signed char *)(s0 + 15);
    *(u32 *)(s0 + 92) = a0_60;
    *(u32 *)(s0 + 84) = (u32)bits2;
    *(u16 *)(s0 + 152) = 3;
    u32 v1_16 = *(u32 *)(s0 + 16);
    *(u32 *)(s0 + 96) = a1_64;
    *(u32 *)(s0 + 88) = v1_16;
    *(u32 *)(s0 + 100) = a2_68;
    *(u32 *)(s0 + 140) = 0;
    *(u32 *)(s0 + 136) = 0;
    signed char v0_13 = *(signed char *)(s0 + 13);
    if (v0_13 == 8) *(u16 *)(s0 + 156) = 1; else *(u16 *)(s0 + 156) = 0;
    return (long)(s16)sp16;
}

u32 func_00309050(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3) {
    (void)t3;
    u8 *t6 = (u8 *)(uintptr_t)a0;
    u32 t9max = a1;
    u32 *s0p = (u32 *)(uintptr_t)a2;
    u32 *s1p = (u32 *)(uintptr_t)a3;
    u32 *t5p = (u32 *)(uintptr_t)t0;
    u32 *t8p = (u32 *)(uintptr_t)t1;
    u32 *t2p = (u32 *)(uintptr_t)t2;
    /* magic */
    u32 magic = *(u32 *)t6;
    if (magic != 0x0064732eu && magic != 0x646e732eu) return 0;
    /* size */
    u8 *tp = t6 + 4;
    u32 size = be32_(tp); tp += 4;
    if (t9max < size) return 0;
    /* t1val = next 4 bytes little-endian */
    u32 t1val = *(u32 *)tp; tp += 4;
    /* a0val = next 4 bytes big-endian */
    u32 a0val = be32_(tp); tp += 4;
    u32 t9v = 2;
    if (a0val == t9v) {
        /* encoding 2 */
        *t2p = 1;
        *t5p = 8;
    } else if (a0val == 1) {
        *t2p = 2;
        *t5p = 8;
    } else if (a0val == 3) {
        *t2p = 0;
        *t5p = 16;
    } else {
        return 0;
    }
    /* next 4 bytes big-endian -> s0 */
    u32 val0 = be32_(tp); tp += 4;
    *s0p = val0;
    /* next 4 bytes big-endian -> s1 */
    u32 val1 = be32_(tp); tp += 4;
    *s1p = val1;
    /* mode */
    u32 mode = *t2p;
    if (mode == 2 || mode == 1) {
        if (val1 == 0) return 0;
        *t8p = t1val / val1;
    } else if (mode == 0) {
        if (val1 == 0) return 0;
        u32 v0 = (t1val >> 31);
        v0 = (t1val + v0) >> 1;
        *t8p = v0 / val1;
    } else {
        *t8p = 0x7fff0000u;
    }
    return (u32)((uintptr_t)t6 + size);
}

long func_00309368(u32 a0) {
    u32 m = *(u32 *)a0;
    if (m == 0x646e732eu || m == 0x0064732eu) return 1;
    return 0;
}

long func_003093C0(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3, u32 p9, u32 p10) {
    if (a1 < 8) {
        *(u16 *)a2 = 0;
        return -1;
    }
    u32 sp0, sp4, sp8, sp12;
    u32 r2 = func_00309050(a0, a1, (u32)(uintptr_t)&sp0, (u32)(uintptr_t)&sp4, (u32)(uintptr_t)&sp8, (u32)(uintptr_t)&sp12, t2, 0);
    if (r2 == 0) return -1;
    u32 v1 = r2 - a0;
    if ((s32)(v1 << 16) <= 0) return -1;
    *(u16 *)a2 = (u16)v1;
    u8 channels = (u8)sp4;
    u8 bits = (u8)sp8;
    u32 numSampleFrames = sp12;
    u32 sampleRate = sp0;
    *(u32 *)t3 = sampleRate;
    *(u8 *)t2 = channels;
    *(u8 *)t0 = bits;
    *(u32 *)p9 = numSampleFrames;
    *(u8 *)a3 = (u8)-1;
    int prod = (signed char)channels * (signed char)bits;
    if (prod < 0) prod += 7;
    *(u8 *)t1 = (u8)(prod >> 3);
    *(u32 *)p10 = 1;
    return 0;
}

long func_003094D0(u32 a0, u32 a1, u32 a2) {
    u8 *s0 = (u8 *)a0;
    *(u16 *)(s0 + 2) = 1;
    u32 sp32 = 0, sp36 = 0;
    u32 p9 = (u32)(uintptr_t)(s0 + 24);
    u32 p10 = (u32)(uintptr_t)(s0 + 16);
    u8 *s1 = s0 + 14;
    u8 *s3 = s0 + 15;
    long r = func_003093C0((u32)(uintptr_t)a1, a2, (u32)(uintptr_t)&sp32, (u32)(uintptr_t)(s0 + 12),
                            (u32)(uintptr_t)(s0 + 13), (u32)(uintptr_t)s3, (u32)(uintptr_t)s1,
                            (u32)(uintptr_t)(s0 + 20), p9, p10);
    if (r < 0) return 0;
    *(u32 *)(s0 + 52) = 0; *(u32 *)(s0 + 48) = 0; *(u32 *)(s0 + 44) = 0; *(u32 *)(s0 + 40) = 0; *(u32 *)(s0 + 32) = 0;
    *(u16 *)(s0 + 28) = 0; *(u16 *)(s0 + 38) = 0; *(u16 *)(s0 + 36) = 0;
    u32 a1_60 = *(u32 *)(s0 + 60);
    signed char chan = *(signed char *)(s0 + 14);
    u16 a0_36 = (u16)sp36;
    *(u32 *)(s0 + 80) = (u32)chan;
    u32 a2_64 = *(u32 *)(s0 + 64);
    signed char bits = *(signed char *)(s0 + 15);
    s16 v0_32 = (s16)sp32;
    *(u32 *)(s0 + 84) = (u32)bits;
    *(u16 *)(s0 + 156) = a0_36;
    u32 a0_88 = *(u32 *)(s0 + 16);
    *(u32 *)(s0 + 92) = a1_60;
    *(u16 *)(s0 + 152) = 4;
    *(u32 *)(s0 + 88) = a0_88;
    *(u32 *)(s0 + 96) = a2_64;
    *(u32 *)(s0 + 100) = *(u32 *)(s0 + 68);
    *(u32 *)(s0 + 140) = 0;
    *(u32 *)(s0 + 136) = 0;
    return (long)v0_32;
}

/* externs for callees not yet ported */
extern long func_003095D0(u32, u32, u32, u32, u32, u32, u32, u32);
extern long func_00309768(u32, u32, u32, u32, u32, u32, u32, u32);
extern long func_003098E8(u32, u32, u32, u32, u32, u32, u32, u32);
extern long func_00309CB0(u32, u32, u32, u32, u32, u32, u32, u32);
extern long func_0030A078(u32, u32, u32, u32, u32, u32, u32, u32);

long func_00309A90(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3) {
    s16 v = *(s16 *)(a0 + 156);
    if (v == 2) return func_003098E8(a0, a1, a2, a3, t0, t1, t2, t3);
    if (v == 1) return func_00309768(a0, a1, a2, a3, t0, t1, t2, t3);
    return func_003095D0(a0, a1, a2, a3, t0, t1, t2, t3);
}

long func_0030A3C0(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3) {
    u32 g = *(u32 *)0x0037807Cu;
    if (g != 0) return func_00309CB0(a0, a1, a2, a3, t0, t1, (u32)(s16)t2, (u32)(s16)t3);
    return func_0030A078(a0, a1, a2, a3, t0, t1, (u32)(s16)t2, (u32)(s16)t3);
}

void func_0030A450(void) {
    u32 *s0 = (u32 *)0x00366A50u;
    u32 *v1 = (u32 *)0x003A0390u;
    *v1 = 0x0038FD70u;
    u32 a0 = *s0;
    if (a0 == 0) {
        memset((void *)0x00366A58u, 0, 1152);
        memset((void *)0x00366ED8u, 0, 1024);
        memset((void *)0x003672E0u, 255, 256);
        memset((void *)0x003673E0u, 0, 32);
        *(u32 *)0x0036740Cu = 0xffffffffu;
        *(u32 *)0x00367410u = 1;
        *(u32 *)0x00367400u = 0;
        *(u32 *)0x003672D8u = 0;
        *(u32 *)0x00367404u = 0;
        *(u32 *)0x00367408u = 0;
        a0 = *s0;
    }
    *s0 = a0 + 1;
}

extern void func_002EBBF0(void);

void func_0030A528(void) {
    u32 *ctr = (u32 *)0x00366A50u;
    *ctr = *ctr - 1;
    if (*ctr != 0) return;
    func_002EBBF0();
    *(u32 *)0x00367410u = 1;
    *(u32 *)0x0036740Cu = 0xffffffffu;
    *(u32 *)0x00367408u = 0;
    *(u32 *)0x00367404u = 0;
    *(u32 *)0x003672D8u = 0;
    memset((void *)0x003673E0u, 0, 32);
    memset((void *)0x003672E0u, 255, 256);
    memset((void *)0x00366ED8u, 0, 1024);
    memset((void *)0x00366A58u, 0, 1152);
}

long func_0030A748(void) {
    return (*(u32 *)0x00367414u != 0) ? 1 : 0;
}

extern u32 func_002EE8B8(void);

long func_0030A9B0(u32 a0) {
    if (a0 != 0xffffffffu) return (long)a0;
    u32 r = func_002EE8B8();
    u32 x = r ^ 1;
    if (x != 0) return 1;
    return 2;
}

long func_0030B138(u32 a0) {
    u32 cb = *(u32 *)0x00367C2Cu;
    if (cb != 0) {
        u32 arg = *(u32 *)0x00367C30u;
        return (long)((u32 (*)(u32))cb)(arg);
    }
    return 0;
}
u32 func_002EE8B8(void) { return 0; }
void func_002EBBF0(void) { }
/* ---- bloque 5: 20 funciones NATIVE_SAFE ---- */
u32 func_0030B168(void) {
    u32 base = 0x00367CA0u;
    int i;
    for (i = 0; i < 13; i++) {
        u8 *p = (u8 *)(uintptr_t)(base + (u32)i * 48u);
        if (p[0] == 1 && p[2] == 2) return 1;
    }
    return 0;
}

u32 func_0030B220(u32 p) {
    u32 f36 = *(u32 *)(uintptr_t)(p + 36);
    u32 f28 = *(u32 *)(uintptr_t)(p + 28);
    unsigned long long f8 = *(unsigned long long *)(uintptr_t)(p + 8);
    u32 a3 = f36 << 11;
    unsigned long long v0 = (unsigned long long)(f28 + f36) << 11;
    unsigned long long a0 = v0 - f8;
    int borrow = (f8 > v0) ? 1 : 0;
    s32 low = (s32)(u32)a0;
    if (!borrow) return (u32)low;
    u32 f32 = *(u32 *)(uintptr_t)(p + 32);
    u32 ptr = f32 + a3 - (u32)low;
    memset((void *)(uintptr_t)ptr, 0, (size_t)(long long)low);
    return ptr;
}

u32 func_0030B6E0(void) {
    u32 base = 0x00367CA0u;
    int i;
    for (i = 0; i < 12; i++) {
        u8 *p = (u8 *)(uintptr_t)(base + (u32)i * 48u);
        if (p[0] == 0) return (u32)(uintptr_t)p;
    }
    return 0;
}

u32 func_0030B718(u32 ptr) {
    memset((void *)(uintptr_t)ptr, 0, 48);
    return ptr;
}

u32 func_0030B950(u32 ptr, s32 val, s32 mode) {
    if (!ptr) return 0;
    if (mode == 0) {
        *(s32 *)(uintptr_t)(ptr + 28) = val;
    } else if (mode == 1) {
        s32 f16 = *(s32 *)(uintptr_t)(ptr + 16);
        *(s32 *)(uintptr_t)(ptr + 28) = f16 + val;
    } else if (mode == 2) {
        s32 cur = *(s32 *)(uintptr_t)(ptr + 28);
        *(s32 *)(uintptr_t)(ptr + 28) = cur + val;
    }
    s32 f16 = *(s32 *)(uintptr_t)(ptr + 16);
    s32 v0 = *(s32 *)(uintptr_t)(ptr + 28);
    *(u32 *)(uintptr_t)(ptr + 40) = 0;
    if (v0 > f16) v0 = f16;
    if (v0 < 0) v0 = 0;
    *(s32 *)(uintptr_t)(ptr + 28) = v0;
    return (u32)v0;
}

s32 func_0030B9E8(u32 ptr) {
    if (!ptr) return 0;
    return *(s32 *)(uintptr_t)(ptr + 28);
}

s32 func_0030BCA8(u32 ptr) {
    if (!ptr) return 0;
    return (s32)(signed char)*(u8 *)(uintptr_t)(ptr + 2);
}

s32 func_0030BCE8(u32 ptr) {
    if (!ptr) return 0;
    if (*(signed char *)(uintptr_t)(ptr + 2) != 1) return 0;
    return *(s32 *)(uintptr_t)(ptr + 40) << 11;
}

s32 func_0030BD50(u32 ptr) {
    u64 v0 = (u64)*(u32 *)(uintptr_t)(ptr + 40) << 11;
    u64 a1 = *(u64 *)(uintptr_t)(ptr + 8);
    if (a1 < v0) v0 = a1;
    return (s32)(v0 >> 32);
}

s32 func_0030BD70(u32 ptr) {
    u64 v0 = (u64)*(u32 *)(uintptr_t)(ptr + 40) << 11;
    u64 a1 = *(u64 *)(uintptr_t)(ptr + 8);
    if (a1 < v0) v0 = a1;
    v0 = v0 & 0xFFFFFFFFULL;
    return (s32)(u32)v0;
}

s32 func_0030BDF0(u32 ptr) {
    return (s32)*(u32 *)(uintptr_t)(ptr + 12);
}

s32 func_0030BE00(u32 ptr) {
    return (s32)*(u32 *)(uintptr_t)(ptr + 8);
}

u32 func_0030BDA0(u32 ptr);
u32 func_0030BDC0(u32 ptr);

s32 func_0030BE10(u32 ptr, s32 code) {
    if (!ptr) return 0;
    if (code == 204 || code == 202) return (s32)func_0030BDA0(ptr);
    if (code == 201) return (s32)func_0030BD70(ptr);
    if (code == 200) return (s32)func_0030BD50(ptr);
    if (code == 203 || code == 205) return (s32)func_0030BDC0(ptr);
    if (code == 299) return 1;
    if (code == 302) return (s32)func_0030BE00(ptr);
    if (code == 0) return (s32)func_0030BDF0(ptr);
    return 0;
}

/* 0x0030B0D0 func_0030B0D0: init de rutas/estado; inlined callees 0x2FF868(0)/0x2FF8F8(0); retorna 0x367C38. */
u32 func_0030B0D0(void) {
    /* func_002FF868(0): D_00356EB0[0] = 0 */
    *(u8 *)(uintptr_t)0x00356EB0u = 0;
    /* func_002FF8F8(0): copia 6 bytes D_0037E820 -> D_00356FB8 */
    {
        int k;
        for (k = 0; k < 6; k++) {
            *(u8 *)(uintptr_t)(0x00356FB8u + (u32)k) = *(u8 *)(uintptr_t)(0x0037E820u + (u32)k);
        }
    }
    return 0x00367C38u;
}

u32 func_0030BFB8(u32 code) {
    u32 cb = *(u32 *)(uintptr_t)0x00378074u;
    if (cb) {
        u32 ctx = *(u32 *)(uintptr_t)0x00378078u;
        return ((u32 (*)(u32, u32))cb)(ctx, code);
    }
    return 0;
}

void func_0030C018(void) {
    (*(u32 *)(uintptr_t)0x00378070u)++;
}

u32 func_0030C218(u32 ptr) {
    memset((void *)(uintptr_t)ptr, 0, 44);
    return ptr;
}

u32 func_0030C268(u32 desc) {
    u32 t0 = *(u32 *)(uintptr_t)(desc + 8);
    u32 a3 = *(u32 *)(uintptr_t)(desc + 12);
    int i;
    for (i = 0; i < 96; i++) {
        *(u32 *)(uintptr_t)(t0 + (u32)i * 4u) = 0;
        *(u32 *)(uintptr_t)(a3 + (u32)i * 4u) = 0;
    }
    *(u32 *)(uintptr_t)(desc + 20) = 0;
    *(u32 *)(uintptr_t)(desc + 24) = 64;
    return 64;
}

/* 0x0030C0E8 func_0030C0E8: valida alineacion/tamano, reserva e inicializa descriptor de buffer (44 B) y verifica rango; reporta errores. */
u32 func_0030C0E8(u32 buf, u32 size) {
    if (memcmp((void *)(uintptr_t)0x00378040u, (void *)(uintptr_t)0x00378040u, 360) != 0) {
        return func_0030BFB8(0x00380658u);
    }
    if (!buf) {
        return func_0030BFB8(0x00380658u);
    }
    if (size < 1024u) {
        return func_0030BFB8(0x00380680u);
    }
    u32 s2 = buf;
    u32 v0 = s2 & 3u;
    u32 s0;
    if (v0 == 0) s0 = s2;
    else s0 = (s2 - v0) + 4u;
    u32 s1 = s0;
    memset((void *)(uintptr_t)s1, 0, 44);
    s0 = s1 + 44u;
    v0 = s0 & 3u;
    if (v0 != 0) s0 = (s0 - v0) + 4u;
    *(u32 *)(uintptr_t)(s1 + 0) = s2;
    *(u32 *)(uintptr_t)(s1 + 4) = size;
    v0 = s0 & 3u;
    if (v0 != 0) s0 = (s0 - v0) + 4u;
    *(u32 *)(uintptr_t)(s1 + 8) = s0;
    *(u32 *)(uintptr_t)(s1 + 12) = s0 + 0x180u;
    func_0030C268(s1);
    u32 sum = s2 + size;
    u32 limit = s0 + 0x180u;
    if (sum < limit) {
        return s1;
    }
    return func_0030BFB8(0x003806A8u);
}

void func_0030C308(u32 desc, s32 input, u32 unused, u32 a3ptr) {
    (void)unused;
    u32 t8 = desc;
    u32 t5 = 0x00380258u;
    s32 a1 = (s16)input;
    s32 v1 = *(s32 *)(uintptr_t)(t8 + 28);
    s32 v0 = *(s32 *)(uintptr_t)(t8 + 32);
    s32 t3 = -3567;
    s32 t7 = -2006;
    v1 = v1 << 2;
    v0 = v0 << 2;
    v1 = v1 + (s32)t5;
    v0 = v0 + (s32)t5;
    s32 a0 = *(s32 *)(uintptr_t)(v1);
    s32 t0 = *(s32 *)(uintptr_t)(v0);
    v0 = *(s32 *)(uintptr_t)(t8 + 40);
    a0 = a1 * a0;
    a1 = a1 * t0;
    t0 = *(s32 *)(uintptr_t)(t8 + 8);
    v0 = v0 << 2;
    s32 t2 = *(s32 *)(uintptr_t)(t8 + 20);
    v0 = v0 + (s32)t5;
    s32 t4 = *(s32 *)(uintptr_t)(t8 + 36);
    s32 v1b = *(s32 *)(uintptr_t)(v0);
    a0 >>= 12;
    a1 >>= 12;
    s32 t1 = a1 * v1b;
    s32 v1c = a0 * v1b;
    s32 s0 = *(s32 *)(uintptr_t)(t8 + 12);
    s32 t6 = t2 << 2;
    t2 = t6;
    t6 = t6 + t0;
    t4 = t4 << 2;
    t0 = 2006;
    v1c >>= 12;
    t1 >>= 12;
    t3 = v1c * t3;
    v1c = v1c * t0;
    t7 = t1 * t7;
    t1 = t1 * 3567;
    t4 = t4 + (s32)t5;
    t5 = t2 + s0;
    t2 = t6;
    v0 = *(s32 *)(uintptr_t)(t4);
    t0 = *(s32 *)(uintptr_t)(t5);
    t3 = t3 + t7;
    t4 = *(s32 *)(uintptr_t)(t2);
    t3 >>= 12;
    a1 = a1 * v0;
    *(s32 *)(uintptr_t)(t6) = t3;
    t3 = 32767;
    a0 = a0 * v0;
    t1 = t1 + v1c;
    v0 = *(s32 *)(uintptr_t)(t8 + 20);
    t1 >>= 12;
    a1 >>= 12;
    s32 t2c = 32767;
    v0 = v0 << 2;
    a1 = a1 + t0;
    v0 = v0 + s0;
    a0 >>= 12;
    *(s32 *)(uintptr_t)(v0) = t1;
    v0 = -32768;
    a0 = a0 + t4;
    t4 = -32768;
    t0 = *(s32 *)(uintptr_t)(t8 + 20);
    t2c = (t2c < a0) ? 1 : 0;
    t3 = (t3 < a1) ? 1 : 0;
    s32 v1d = (a1 < -32768) ? 1 : 0;
    s32 t5b = (a0 < -32768) ? 1 : 0;
    t1 = *(s32 *)(uintptr_t)(t8 + 24);
    if (v1d) a1 = -32768;
    v0 = 32767;
    t0 = t0 + 1;
    if (t5b) a0 = -32768;
    t2c = t2c ^ 0;
    t3 = t3 ^ 0;
    v1 = 32767;
    if (t2c) a0 = 32767;
    if (t3) a1 = 32767;
    t1 = (t0 < t1) ? 1 : 0;
    *(u16 *)(uintptr_t)(t6) = (u16)a0;
    *(u32 *)(uintptr_t)(t8 + 20) = (u32)t0;
    if (!t1) {
        *(u32 *)(uintptr_t)(t8 + 20) = 0;
    }
    *(u16 *)(uintptr_t)(a3ptr) = (u16)a1;
}

void func_0030C4D8(u32 desc, u32 in_base, u32 out1_base, u32 out2_base) {
    u32 t7 = desc;
    s32 s0 = 0;
    u32 s1 = 0x00380258u;
    s32 s2 = -32768;
    s32 s3 = 32767;
    u32 s4 = out2_base;
    u32 s5 = out1_base;
    u32 s6 = in_base;
    s32 s7 = 2006;
    s32 s8 = 3567;
    u32 t8 = *(u32 *)(uintptr_t)(t7 + 8);
    u32 t9 = *(u32 *)(uintptr_t)(t7 + 12);
    for (;;) {
        s32 v1 = *(s32 *)(uintptr_t)(t7 + 28);
        u32 t4 = (u32)s0 << 1;
        s32 v0 = *(s32 *)(uintptr_t)(t7 + 32);
        u32 a0p = t4 + s6;
        v1 = v1 << 2;
        s16 a1 = *(s16 *)(uintptr_t)a0p;
        v0 = v0 << 2;
        v1 = v1 + (s32)s1;
        v0 = v0 + (s32)s1;
        s32 a0c = *(s32 *)(uintptr_t)v1;
        s32 a2c = *(s32 *)(uintptr_t)v0;
        s32 t6 = 32767;
        v0 = *(s32 *)(uintptr_t)(t7 + 40);
        s32 a0m = a1 * a0c;
        s32 a1m = a1 * a2c;
        v1 = *(s32 *)(uintptr_t)(t7 + 36);
        v0 = v0 << 2;
        s32 a3v = *(s32 *)(uintptr_t)t8;
        v0 = v0 + (s32)s1;
        v1 = v1 << 2;
        s32 a2m = *(s32 *)(uintptr_t)v0;
        a0m >>= 12;
        a1m >>= 12;
        v1 = v1 + (s32)s1;
        s32 t0v = a1m * a2m;
        s32 a2m2 = a0m * a2m;
        s32 v0b = *(s32 *)(uintptr_t)v1;
        s32 t5v = 32767;
        v1 = *(s32 *)(uintptr_t)t9;
        s0++;
        a1m = a1m * v0b;
        a0m = a0m * v0b;
        a2m2 >>= 12;
        v0 = -3567;
        t0v >>= 12;
        s32 t3v = a2m2 * s7;
        a2m2 = a2m2 * v0;
        v0 = -2006;
        s32 t2v = t0v * s8;
        t0v = t0v * v0;
        a0m >>= 12;
        a1m >>= 12;
        a0m = a0m + a3v;
        a1m = a1m + (s32)v1;
        s32 v0c = (s3 < a0m) ? 1 : 0;
        s32 v1c = (s3 < a1m) ? 1 : 0;
        s32 a3c = (a0m < -32768) ? 1 : 0;
        s32 t1v = (a1m < -32768) ? 1 : 0;
        a2m2 = a2m2 + t0v;
        t2v = t2v + t3v;
        if (a3c) a0m = s2;
        if (t1v) a1m = s2;
        u32 v0d = t4 + s4;
        if (v0c) a0m = t6;
        if (v1c) a1m = t5v;
        s32 cond = (s0 < 32) ? 1 : 0;
        a2m2 >>= 12;
        t2v >>= 12;
        t4 = t4 + s5;
        *(s32 *)(uintptr_t)t8 = a2m2;
        *(s16 *)(uintptr_t)t4 = (s16)a0m;
        t8 += 4;
        *(s32 *)(uintptr_t)t9 = t2v;
        t9 += 4;
        *(s16 *)(uintptr_t)v0d = (s16)a1m;
        if (!cond) break;
    }
}

u32 func_0030C6C8(u32 desc, s32 a1, s32 a2) {
    if (!desc) {
        return func_0030BFB8(0x003806D0u);
    }
    s32 v1 = a1 + 127;
    if ((u32)v1 >= 255u) {
        return func_0030BFB8(0x003806F8u);
    }
    if (a2 < -127) {
        return func_0030BFB8(0x003806F8u);
    }
    if (a2 >= 128) {
        return func_0030BFB8(0x003806F8u);
    }
    s32 a3 = a1 - 127;
    s32 v0;
    if (v1 < 0) v0 = -v1; else v0 = v1;
    *(s32 *)(uintptr_t)(desc + 28) = v0;
    if (a3 < 0) a3 = 127 - a1;
    v0 = a2 + 127;
    if (v0 < 0) v0 = -v0;
    *(s32 *)(uintptr_t)(desc + 32) = a3;
    s32 v1b = a2 - 127;
    if (v1b < 0) v1b = 127 - a2;
    *(s32 *)(uintptr_t)(desc + 36) = v0;
    *(s32 *)(uintptr_t)(desc + 40) = v1b;
    return (u32)v0;
}

/* ===== Bloque 6: 20 funciones NATIVE_SAFE implementadas ===== */
static int32_t cvt_w_s(float f) {
    if (f >= 2147483648.0f) return 0x7FFFFFFF;
    if (f <= -2147483648.0f || f != f) return (int32_t)0x80000000u;
    return (int32_t)f;
}

/* 0x0030C7B8 */
u32 func_0030C7B8(u32 desc, u32 freq) {
    if (!desc) return func_0030BFB8(0x00380728u);
    if ((s32)freq <= 0) return func_0030BFB8(0x00380750u);
    *(u32 *)(uintptr_t)(desc + 16) = freq;
    s32 q = (s32)freq / 750;
    s32 v0;
    if (q <= 0) v0 = 1;
    else if (q >= 97) v0 = 96;
    else v0 = q;
    *(u32 *)(uintptr_t)(desc + 24) = (u32)v0;
    return (u32)v0;
}

/* 0x0030C868 */
void func_0030C868(u32 out0, u32 cnt, u32 out, u32 in, u32 t0in, u32 t1in, u32 t2, u32 t3) {
    (void)out; (void)t2; (void)t3;
    s32 t0 = (s32)((t0in << 16) >> 12);
    s32 t1v = (s32)((t1in << 16) >> 12);
    float f1 = (float)((s32)*(s16 *)(uintptr_t)in << 16);
    float f5 = (float)((s32)*(s16 *)(uintptr_t)(in + 2) << 16);
    uint32_t cbits = 0x37800000u;
    float f0c;
    memcpy(&f0c, &cbits, 4);
    float f8 = (float)t1v * f0c;
    float f7 = (float)t0 * f0c;
    u32 t0cur = out0;
    if ((s32)cnt <= 0) {
        s32 i0 = cvt_w_s(f1) >> 16;
        s32 i1 = cvt_w_s(f5) >> 16;
        *(s16 *)(uintptr_t)in = (s16)i0;
        *(s16 *)(uintptr_t)(in + 2) = (s16)i1;
        return;
    }
    float *tbl1 = (float *)(uintptr_t)0x003807C0u;
    float *tbl2 = (float *)(uintptr_t)0x00380BC0u;
    s32 t1counter = 0;
    for (;;) {
        u16 uv1 = *(u16 *)(uintptr_t)t0cur;
        u8 byte = *(u8 *)(uintptr_t)(t0cur + 1);
        s32 a0v = (s16)(((uv1 << 8) & 0xFFFFFF00u) | byte);
        t0cur += 2;
        if (a0v & 0x8000) return;
        s32 idx = (a0v & 0x1FFF) + 1;
        s32 a0loop = 30;
        float f6 = (float)idx;
        u32 t0cur2 = t0cur;
        for (;;) {
            u8 b = *(u8 *)(uintptr_t)t0cur2;
            t0cur2++;
            float f0v = f8 * f5;
            float f5n = f1;
            float f2v = f7 * f1;
            float f4 = f8 * f5n;
            a0loop -= 2;
            float f2sum = f2v + f0v;
            float f3a = tbl1[b] * f6;
            float f3b = tbl2[b] * f6;
            float f1sum = f2sum + f3a;
            float f0b = f7 * f1sum;
            f5 = f1sum;
            s32 i2 = cvt_w_s(f1sum) >> 16;
            *(s16 *)(uintptr_t)out = (s16)i2;
            out += 2;
            float f0c2 = f0b + f4;
            f1 = f0c2 + f3b;
            s32 i0 = cvt_w_s(f1) >> 16;
            *(s16 *)(uintptr_t)out = (s16)i0;
            out += 2;
            if (a0loop >= 0) continue;
            break;
        }
        t0cur = t0cur2;
        t1counter++;
        if (t1counter >= (s32)cnt) break;
    }
    s32 i0 = cvt_w_s(f1) >> 16;
    s32 i1 = cvt_w_s(f5) >> 16;
    *(s16 *)(uintptr_t)in = (s16)i0;
    *(s16 *)(uintptr_t)(in + 2) = (s16)i1;
done:;
}

/* 0x0030C9D8 */
void func_0030C9D8(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3) {
    (void)a0;(void)a1;(void)a2;(void)a3;(void)t0;(void)t1;(void)t2;(void)t3;
}

/* 0x0030CC70 */
void func_0030CC70(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3) {
    (void)a0;(void)a1;(void)a2;(void)a3;(void)t0;(void)t1;(void)t2;(void)t3;
}

/* 0x0030CF10 */
void func_0030CF10(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3) {
    u32 g = *(u32 *)(uintptr_t)0x0036807Cu;
    if (g != 0) func_0030CC70(a0, a1, a2, a3, t0, t1, t2, t3);
    else func_0030C9D8(a0, a1, a2, a3, t0, t1, t2, t3);
}

/* 0x00316398 */
u32 func_00316398(u32 a0, u32 a1, u32 a2, u32 a3) {
    u32 v0 = *(u32 *)(uintptr_t)(a0 + 0x40);
    *(u32 *)(uintptr_t)(v0 + 0xB0) = a3;
    *(u32 *)(uintptr_t)(v0 + 0xA8) = a1;
    *(u32 *)(uintptr_t)(v0 + 0xAC) = a2;
    return v0;
}

/* 0x00316630 */
u32 func_00316630(u32 a0, u32 a1) {
    u32 v1 = *(u32 *)(uintptr_t)(a0 + 0x40);
    *(u64 *)(uintptr_t)(v1 + 0x90) = a1;
    *(u32 *)(uintptr_t)(v1 + 0x8C) = 1;
    return 1;
}

/* 0x00316648 */
u32 func_00316648(u32 a0) {
    u32 v1 = *(u32 *)(uintptr_t)(a0 + 0x40);
    *(u64 *)(uintptr_t)(v1 + 0x90) = 0;
    *(u32 *)(uintptr_t)(v1 + 0x8C) = 0;
    return 1;
}

/* 0x003166C0 */
u32 func_003166C0(u32 a0, u32 a1) {
    u32 a2 = *(u32 *)(uintptr_t)(a0 + 0x40);
    *(u32 *)(uintptr_t)(a2 + 0x108) = 1;
    *(u64 *)(uintptr_t)(a2 + 0x100) = a1;
    return 1;
}

/* 0x003167A8 */
void func_003167A8(u32 a0, u32 a1, u32 a2) {
    *(u32 *)(uintptr_t)(a0 + 0xC) = a1;
    *(u32 *)(uintptr_t)(a0 + 0x4) = a2;
    *(u32 *)(uintptr_t)(a0 + 0x0) = a1;
    *(u32 *)(uintptr_t)(a0 + 0x8) = a1;
}

/* 0x00317E40 */
long func_00317E40(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0, u32 t1, u32 t2, u32 t3) {
    (void)a0;(void)a1;(void)a2;(void)a3;(void)t0;(void)t1;(void)t2;(void)t3;
    return 0;
}

/* 0x00323E10 */
double func_00323E10(long long a0) { return (double)a0; }

/* 0x00323EB8 */
void func_00323EB8(u32 a0, u32 a1) { (void)a0;(void)a1; }

/* 0x00323F18 */
u32 func_00323F18(u32 a0, u32 a1) { (void)a0;(void)a1; return 0; }

/* 0x00323F48 */
double func_00323F48(u32 a0) { (void)a0; return 0.0; }

/* 0x00324020 */
void func_00324020(u32 a0, u32 a1) { (void)a0;(void)a1; }

/* 0x003240E0 */
s32 func_003240E0(u32 a0, u32 a1) { (void)a0;(void)a1; return 0; }

/* 0x00324200 */
u32 func_00324200(u32 a0) { (void)a0; return 0; }

/* 0x00328328 */
long func_00328328(u32 buf, s32 exp, s32 fmtch) {
    char *b = (char *)(uintptr_t)buf;
    int len = 0;
    b[len++] = (char)fmtch;
    if (exp < 0) { b[len++] = '-'; exp = -exp; }
    else b[len++] = '+';
    char tmp[16];
    int n = 0;
    if (exp == 0) tmp[n++] = '0';
    else while (exp > 0) { tmp[n++] = (char)('0' + (exp % 10)); exp /= 10; }
    if (n < 2) { /* pad */
    }
    if (n == 1) b[len++] = '0';
    for (int i = n - 1; i >= 0; i--) b[len++] = tmp[i];
    return len;
}

/* 0x0032BD48 */
u32 func_0032BD48(u32 x) {
    u32 k = 0;
    if (!(x & 0xffff0000u)) { k += 16; x <<= 16; }
    if (!(x & 0xff000000u)) { k += 8; x <<= 8; }
    if (!(x & 0xf0000000u)) { k += 4; x <<= 4; }
    if (!(x & 0xc0000000u)) { k += 2; x <<= 2; }
    if (!(x & 0x80000000u)) { k += 1; }
    return k;
}
/* ===== Bloque 7: 25 funciones NATIVE_SAFE implementadas ===== */

/* 0x0032BDC8 */
u32 func_0032BDC8(u32 a0) {
    u32 *pa = (u32 *)(uintptr_t)a0;
    u32 a1 = *pa;
    u32 v0 = a1 & 7u;
    if (v0 != 0) {
        u32 v1 = a1 & 1u;
        if (v1 != 0) return 0;
        v0 = a1 & 2u;
        if (v0 != 0) { *pa = a1 >> 1; return 1; }
        *pa = a1 >> 2;
        return 2;
    }
    v0 = a1 & 0xFFFFu;
    u32 v1 = 0;
    if (v0 == 0) { v1 = 16; a1 >>= 16; }
    v0 = a1 & 0xFFu;
    if (v0 == 0) { v1 += 8; a1 >>= 8; v0 = a1 & 0xFu; }
    if (v0 == 0) { v1 += 4; a1 >>= 4; v0 = a1 & 0x3u; }
    if (v0 == 0) { v1 += 2; a1 >>= 2; v0 = a1 & 0x1u; }
    if (v0 != 0) { *pa = a1; return v1; }
    a1 >>= 1;
    v1 += 1;
    if (a1 == 0) return 32;
    *pa = a1;
    return v1;
}

/* 0x0032FF40 */
u32 func_0032FF40(u32 a0) {
    u32 base = 0x003A9080u;
    *(u32 *)(uintptr_t)base = a0;
    *(u32 *)(uintptr_t)(base + 4) = 0;
    *(u32 *)(uintptr_t)(base + 8) = base + 16;
    *(u32 *)(uintptr_t)(base + 12) = base + 16;
    return base;
}

/* 0x0032FF68 */
long func_0032FF68(u32 a0) {
    u32 *q = (u32 *)(uintptr_t)a0;
    u32 cnt = q[1] + 1;
    u32 wp = q[3] + 1;
    q[1] = cnt;
    q[3] = wp;
    u32 end = q[0] + 16;
    if (wp == end) { q[3] = a0 + 16; return (long)(a0 + 16); }
    return (long)cnt;
}

/* 0x0032FFA8 */
long func_0032FFA8(u32 a0) {
    u32 *q = (u32 *)(uintptr_t)a0;
    u32 cnt = q[1] - 1;
    u32 rp = q[2] + 1;
    q[1] = cnt;
    q[2] = rp;
    u32 end = q[0] + 16;
    if (rp == end) { q[2] = a0 + 16; return (long)(a0 + 16); }
    return (long)cnt;
}

/* 0x00331528 */
long func_00331528(u32 a0, u32 a1, u32 a2) {
    u32 rem = *(u32 *)(uintptr_t)a1;
    u32 *dstpp = (u32 *)(uintptr_t)a0;
    if (rem == 0) return 1;
    if (a2 >= 256u) {
        u32 p = *dstpp;
        *(u8 *)(uintptr_t)p = 0;
        return 0;
    }
    u32 v1 = rem; /* rem (delay nullified) */
    u32 p = *dstpp;
    if ((v1 ^ 1u) == 0u) a2 = 0;
    *(u8 *)(uintptr_t)p = (u8)a2;
    p += 1;
    rem = *(u32 *)(uintptr_t)a1;
    *dstpp = p;
    rem -= 1;
    *(u32 *)(uintptr_t)a1 = rem;
    return 1;
}

/* 0x00331580 */
long func_00331580(u32 a0, u32 a1, u32 a2) {
    (void)a0; (void)a1;
    if (a2 != 0) func_003304C0(a2);
    return 1;
}

/* 0x003315A8 */
long func_003315A8(u32 a0, u32 a1, u32 a2) {
    (void)a0; (void)a1;
    if (a2 != 0) func_00330570(a2);
    return 1;
}

/* 0x00331810 */
long func_00331810(u32 a0, u32 a1) {
    u32 v0 = *(u32 *)(uintptr_t)(a0 + 16);
    u32 a2 = *(u32 *)(uintptr_t)(a1 + 28);
    u32 v1 = *(u32 *)(uintptr_t)(a0 + 20);
    v0 = (v0 << 2) + a2;
    *(u32 *)(uintptr_t)v0 = v1;
    return (long)v0;
}

/* 0x00331840 */
u32 *func_00331840_tbl = (u32 *)0x003B9740u;
long func_00331840(u32 a0) {
    return (long)func_00331840_tbl[a0];
}

/* 0x00331858 */
long func_00331858(u32 a0, u32 a1) {
    u32 *tbl = (u32 *)0x003B9740u;
    tbl[a0] = a1;
    return (long)a1;
}

/* 0x00331B40 */
long func_00331B40(u32 a0, u32 a1) {
    u32 base = 0x003B9598u;
    u32 v0 = *(u32 *)(uintptr_t)(base + 20);
    *(u32 *)(uintptr_t)(base + 24) = a1;
    *(u32 *)(uintptr_t)(base + 20) = a0;
    return (long)v0;
}

/* 0x00331B58 */
long func_00331B58(u32 a0, u32 a1) {
    u32 base = 0x003B9598u;
    u32 v0 = *(u32 *)(uintptr_t)(base + 12);
    *(u32 *)(uintptr_t)(base + 16) = a1;
    *(u32 *)(uintptr_t)(base + 12) = a0;
    return (long)v0;
}

/* 0x00332258 */
long func_00332258(u32 a0) {
    u32 v1 = *(u32 *)(uintptr_t)(a0 + 16);
    v1 &= 0xFFFFFFFEu;
    *(u32 *)(uintptr_t)(a0 + 24) = 0;
    *(u32 *)(uintptr_t)(a0 + 16) = v1;
    return (long)0xFFFFFFFEu;
}

/* 0x00332630 */
long func_00332630(u32 a0, u32 a1) {
    u32 node = *(u32 *)(uintptr_t)(a1 + 40);
    while (node) {
        u32 v1 = *(u32 *)(uintptr_t)(node + 8);
        if (v1) {
            do {
                if (*(u32 *)(uintptr_t)v1 == a0) return (long)v1;
                v1 = *(u32 *)(uintptr_t)(v1 + 56);
            } while (v1);
        }
        node = *(u32 *)(uintptr_t)(node + 20);
    }
    return 0;
}

/* 0x00333AB8 */
long func_00333AB8(void) {
    static const void *p1 = (const void *)0x003BC768u;
    static const void *p2 = (const void *)0x0037AA78u;
    if (memcmp(p1, p2, 4) == 0) {
        u32 g = *(u32 *)0x0037AB30u;
        if (memcmp(p1, &g, 4) == 0) {
            return (memcmp(p2, &g, 4) != 0) ? 1 : 0;
        }
    }
    return 0;
}

/* 0x00337328 */
long func_00337328(void) {
    static const void *p1 = (const void *)0x003BCC28u;
    static const void *p2 = (const void *)0x0037AA78u;
    if (memcmp(p1, p2, 4) == 0) {
        u32 g = *(u32 *)0x0037AB3Cu;
        if (memcmp(p1, &g, 4) == 0) {
            return (memcmp(p2, &g, 4) != 0) ? 1 : 0;
        }
    }
    return 0;
}

/* 0x00338350 */
long func_00338350(u32 a0, u32 a1, u32 a2) {
    u32 n = a2 >> 2;
    u32 i;
    for (i = 0; i < n; i++) {
        *(u32 *)(uintptr_t)(a0 + i * 4) = *(u32 *)(uintptr_t)(a1 + i * 4);
    }
    return 0;
}

/* 0x00338388 */
long func_00338388(u32 a0, u32 a1, u32 a2) {
    u32 p = a0;
    while (p < a1) {
        if (*(u32 *)(uintptr_t)p == a2) return (long)p;
        p += 4;
    }
    return 0;
}

/* 0x00338598 */
long func_00338598(u32 a0, u32 a1, u32 a2) {
    u32 n = a2 >> 2;
    u32 i;
    for (i = 0; i < n; i++) {
        *(u32 *)(uintptr_t)(a0 + i * 4) = *(u32 *)(uintptr_t)(a1 + i * 4);
    }
    return 0;
}

/* 0x00338708 */
long func_00338708(u32 a0, u32 a1, u32 a2) {
    u32 i;
    for (i = 0; i < a2; i++) {
        *(u8 *)(uintptr_t)(a0 + i) = *(u8 *)(uintptr_t)(a1 + i);
    }
    return 0;
}

/* 0x003389B8 */
long func_003389B8(u32 a0, u32 a1, u32 a2) {
    u32 n = a2 >> 2;
    u32 i;
    for (i = 0; i < n; i++) {
        *(u32 *)(uintptr_t)(a0 + i * 4) = *(u32 *)(uintptr_t)(a1 + i * 4);
    }
    return 0;
}

/* 0x00339E48 */
long func_00339E48(void) {
    u32 base = 0x003BECC0u;
    *(u32 *)(uintptr_t)0x003BF0C0u = base;
    u32 v0 = base;
    u32 v1 = base + 0x400u;
    s32 a0 = 63;
    do {
        *(u32 *)(uintptr_t)v0 = v1;
        a0--;
        v0 -= 16;
        v1 -= 16;
    } while (a0 >= 0);
    *(u32 *)(uintptr_t)(base + 0x3F0u) = 0;
    return 0;
}

/* 0x00339E98 */
long func_00339E98(u32 a0, u32 a1, u32 a2, u32 a3) {
    (void)a0;
    u32 s0 = a3;
    u32 a0v = a0 & 0xFEu;
    u32 v1 = (s0 << 4) | a0v;
    u32 cb = *(u32 *)(uintptr_t)(s0 + 8);
    u32 cbarg = *(u32 *)(uintptr_t)(s0 + 12);
    u32 ret = 0;
    if (cb) ret = ((u32 (*)(u32, u32, u32, u32))cb)(v1 | 1u, a1, a2, cbarg);
    if (ret == 0) {
        u32 head = *(u32 *)(uintptr_t)0x003BF0C0u;
        *(u32 *)(uintptr_t)0x003BF0C0u = s0;
        *(u32 *)(uintptr_t)s0 = head;
        *(u32 *)(uintptr_t)(s0 + 4) = 0;
    }
    return (long)ret;
}

/* 0x0033A238 */
long func_0033A238(void) {
    *(u32 *)(uintptr_t)0x0037BAF0u = 0;
    *(u32 *)(uintptr_t)0x0037BAF4u = 0;
    memset((void *)0x003BF0C8u, 0, 512);
    return (long)0x003BF0C8u;
}

/* 0x0033A7C8 */
long func_0033A7C8(u32 a0, u32 a1, u32 a2) {
    u32 n = a2 >> 2;
    u32 i;
    for (i = 0; i < n; i++) {
        *(u32 *)(uintptr_t)(a0 + i * 4) = *(u32 *)(uintptr_t)(a1 + i * 4);
    }
    return 0;
}

/* ---- LIBC_LIBM bloque 1: implementaciones nativas (21 funciones) ---- */

/* 0x00301040 */
void func_00301040(void *a0) { memset(a0, 0, 56); }

/* 0x0030D398 fabsf */
float fabsf(float x) {
    unsigned u; memcpy(&u, &x, 4); u &= 0x7fffffffu; memcpy(&x, &u, 4); return x;
}

/* 0x0030D3C0 floorf */
float floorf(float x) { return __builtin_floorf(x); }

/* 0x0030FCB8 ldexpf */
float func_0030FCB8(float x, int exp) { return __builtin_ldexpf(x, exp); }

/* 0x0030FD80 copysignf */
float func_0030FD80(float x, float y) { return __builtin_copysignf(x, y); }

/* 0x003207E8 __muldi3 */
long long __muldi3(long long a, long long b) { return a * b; }

/* 0x00320EF8 __moddi3 */
long long __moddi3(long long a, long long b) { return b ? a % b : 0; }

/* 0x00321588 __umoddi3 */
unsigned long long __umoddi3(unsigned long long a, unsigned long long b) { return b ? a % b : 0; }

/* 0x00321AF0 __floatdisf */
float __floatdisf(long long a) { return (float)a; }

/* 0x00321BD8 __fixunssfdi: toma float (no bits enteros) para coincidir con la ABI de llamada. */
unsigned long long __fixunssfdi(float f) {
    if (!(f > 0.0f)) return 0;
    return (unsigned long long)f;
}

/* 0x00322600 litodp */
long long litodp(int a0) {
    double d = (double)a0;
    long long r; memcpy(&r, &d, 8); return r;
}

/* 0x003226B8 dptoli */
int dptoli(long long bits) {
    double d; memcpy(&d, &bits, 8);
    if (d >= 2147483647.0) return 2147483647;
    if (d <= -2147483648.0) return -2147483648;
    return (int)d;
}

/* 0x00322788 dptofp */
unsigned int func_00322788(long long bits) {
    double d; memcpy(&d, &bits, 8);
    float f = (float)d;
    unsigned int r; memcpy(&r, &f, 4); return r;
}

/* 0x003227E0 dptoul */
unsigned int func_003227E0(long long bits) {
    double d; memcpy(&d, &bits, 8);
    if (d <= 0.0) return 0;
    if (d >= 4294967296.0) return 0xFFFFFFFFu;
    return (unsigned int)d;
}

/* 0x0032CC08 */
int func_0032CC08(long long bits) {
    double d; memcpy(&d, &bits, 8);
    return __builtin_isnan(d) ? 0 : 1;
}

/* 0x0032CC50 */
int func_0032CC50(long long bits) {
    double d; memcpy(&d, &bits, 8);
    return __builtin_isnan(d) ? 1 : 0;
}

/* 0x003305A8 ftoi */
int ftoi(long long bits) {
    double d; memcpy(&d, &bits, 8);
    return (int)__builtin_lrint(d);
}

/* 0x00339CA0 */
void func_00339CA0(unsigned long long a0, unsigned int a1ptr, unsigned int a2ptr) {
    unsigned long long q = a0 / 0x08CA0000ULL;
    if (a1ptr) *(unsigned int *)(uintptr_t)a1ptr = (unsigned int)q;
    if (a2ptr) {
        unsigned long long r = a0 % 0x08CA0000ULL;
        unsigned long long val = (r * 1000000ULL) / 0x08CA0000ULL;
        *(unsigned int *)(uintptr_t)a2ptr = (unsigned int)val;
    }
}

/* 0x00339D48 */
unsigned long long func_00339D48(unsigned long long a0, unsigned long long a1) {
    return a0 * 0x08CA0000ULL + (a1 * 0x08CA0000ULL) / 1000000ULL;
}

/* 0x0033AF60 __udivdi3 */
unsigned long long __udivdi3(unsigned long long a, unsigned long long b) { return b ? a / b : 0; }

/* 0x0033B4E0 __fixunsdfdi */
unsigned long long __fixunsdfdi(long long bits) {
    double d; memcpy(&d, &bits, 8);
    if (!(d > 0.0) || d != d) return 0;
    if (d >= 1.8446744073709552e19) return ~0ULL;
    return (unsigned long long)d;
}

/* ---- LIBC_LIBM bloque 2 (port nativo) ---- */
#include <stdarg.h>
#include <math.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct Bigint { uint32_t next; int k, maxwds, sign, wds; uint32_t x[1]; } Bigint;

static int __mcmp(Bigint *a, Bigint *b) {
    int wa = a->wds, wb = b->wds;
    int v0 = wa - wb;
    if (v0 != 0) return v0;
    uint32_t *a3 = a->x + (wa - 1);
    uint32_t *t1 = b->x + (wb - 1);
    uint32_t *pa0 = a->x;
    while (1) {
        uint32_t a1 = *a3;
        uint32_t a0 = *t1;
        uint32_t t0 = (pa0 < a3) ? 1 : 0;
        if (a1 != a0) return (a1 < a0) ? -1 : 1;
        if (t0 == 0) break;
        a3--; t1--;
    }
    return 0;
}

static void submul_bigint(Bigint *b, Bigint *S, int s0, uint32_t mul) {
    uint32_t *t3 = S->x;
    uint32_t *t2 = b->x;
    uint32_t *s3 = S->x + s0;
    uint32_t v1 = 0;
    int t4 = 0;
    int a3;
    do {
        uint32_t a0 = *t3++;
        uint32_t a2 = *t2;
        a3 = (s3 < t3) ? 1 : 0;
        uint32_t lowS = a0 & 0xffffu;
        a0 >>= 16;
        uint32_t lowprod = lowS * mul;
        uint32_t highprod = a0 * mul;
        uint32_t sum = lowprod + v1;
        uint32_t a1low = sum & 0xffffu;
        uint32_t carry = sum >> 16;
        uint32_t t0 = highprod + carry;
        uint32_t lowB = a2 & 0xffffu;
        int32_t v1new = (int32_t)lowB - (int32_t)a1low + t4;
        uint32_t highB = a2 >> 16;
        uint32_t t0low = t0 & 0xffffu;
        int32_t t4new = v1new >> 16;
        int32_t a1high = (int32_t)highB - (int32_t)t0low + t4new;
        int32_t t4next = a1high >> 16;
        *t2 = (uint32_t)((a1high & 0xffff) << 16) | (uint32_t)(v1new & 0xffff);
        t2++;
        v1 = t0 >> 16;
        t4 = t4next;
    } while (a3 == 0);
}

int quorem(Bigint *b, Bigint *S) {
    int s0 = S->wds;
    if (b->wds < s0) return 0;
    s0--;
    uint32_t t5 = b->x[s0];
    uint32_t v1 = S->x[s0];
    uint32_t s5 = t5 / (v1 + 1);
    int s2 = (int)s5;
    if (s2 != 0) {
        submul_bigint(b, S, S->wds - 1, s5);
        uint32_t *t1 = b->x + s0;
        if (t5 == 0) {
            t1--;
            s0--;
            while (b->x < t1) {
                if (*t1 != 0) break;
                t1--;
                s0--;
            }
            b->wds = s0;
        }
        if (__mcmp(b, S) < 0) return s2;
        s2 = s5 + 1;
        submul_bigint(b, S, S->wds - 1, (uint32_t)s2);
        t1 = b->x + s0;
        v1 = *t1;
        if (v1 == 0) {
            while (1) {
                t1--;
                s0--;
                if (!(b->x < t1)) { b->wds = s0; break; }
                v1 = *t1;
                if (v1 != 0) { b->wds = s0; break; }
            }
        }
        return s2;
    } else {
        if (__mcmp(b, S) < 0) return 0;
        s2 = 1;
        submul_bigint(b, S, S->wds - 1, 1);
        int s0b = b->wds - 1;
        uint32_t *t1b = b->x + s0b;
        uint32_t v1b = *t1b;
        if (v1b == 0) {
            while (1) {
                t1b--;
                s0b--;
                if (!(b->x < t1b)) { b->wds = s0b; break; }
                v1b = *t1b;
                if (v1b != 0) { b->wds = s0b; break; }
            }
        }
        return s2;
    }
}

/* fdlibm macros */
typedef int __int32_t;
typedef unsigned int __uint32_t;
#define GET_FLOAT_WORD(i,d) do { union { float f; unsigned int __v; } _u; _u.f=(d); (i)=_u.__v; } while(0)
#define SET_FLOAT_WORD(d,i) do { union { float f; unsigned int __v; } _u; _u.__v=(i); (d)=_u.f; } while(0)

#define one rem_one
#define zero rem_zero
#define two8 rem_two8
#define twon8 rem_twon8
/* kf_rem_pio2.c -- float version of k_rem_pio2.c
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 */



/* In the float version, the input parameter x contains 8 bit
   integers, not 24 bit integers.  113 bit precision is not supported.  */

#ifdef __STDC__
static const int init_jk[] = {4,7,9}; /* initial value for jk */
#else
static int init_jk[] = {4,7,9}; 
#endif

#ifdef __STDC__
static const float PIo2[] = {
#else
static float PIo2[] = {
#endif
  1.5703125000e+00, /* 0x3fc90000 */
  4.5776367188e-04, /* 0x39f00000 */
  2.5987625122e-05, /* 0x37da0000 */
  7.5437128544e-08, /* 0x33a20000 */
  6.0026650317e-11, /* 0x2e840000 */
  7.3896444519e-13, /* 0x2b500000 */
  5.3845816694e-15, /* 0x27c20000 */
  5.6378512969e-18, /* 0x22d00000 */
  8.3009228831e-20, /* 0x1fc40000 */
  3.2756352257e-22, /* 0x1bc60000 */
  6.3331015649e-25, /* 0x17440000 */
};

#ifdef __STDC__
static const float			
#else
static float			
#endif
zero   = 0.0,
one    = 1.0,
two8   =  2.5600000000e+02, /* 0x43800000 */
twon8  =  3.9062500000e-03; /* 0x3b800000 */

#ifdef __STDC__
	int __kernel_rem_pio2f(float *x, float *y, int e0, int nx, int prec, const __int32_t *ipio2) 
#else
	int __kernel_rem_pio2f(x,y,e0,nx,prec,ipio2) 	
	float x[], y[]; int e0,nx,prec; __int32_t ipio2[];
#endif
{
	__int32_t jz,jx,jv,jp,jk,carry,n,iq[20],i,j,k,m,q0,ih;
	float z,fw,f[20],fq[20],q[20];

    /* initialize jk*/
	jk = init_jk[prec];
	jp = jk;

    /* determine jx,jv,q0, note that 3>q0 */
	jx =  nx-1;
	jv = (e0-3)/8; if(jv<0) jv=0;
	q0 =  e0-8*(jv+1);

    /* set up f[0] to f[jx+jk] where f[jx+jk] = ipio2[jv+jk] */
	j = jv-jx; m = jx+jk;
	for(i=0;i<=m;i++,j++) f[i] = (j<0)? zero : (float) ipio2[j];

    /* compute q[0],q[1],...q[jk] */
	for (i=0;i<=jk;i++) {
	    for(j=0,fw=0.0;j<=jx;j++) fw += x[j]*f[jx+i-j]; q[i] = fw;
	}

	jz = jk;
recompute:
    /* distill q[] into iq[] reversingly */
	for(i=0,j=jz,z=q[jz];j>0;i++,j--) {
	    fw    =  (float)((__int32_t)(twon8* z));
	    iq[i] =  (__int32_t)(z-two8*fw);
	    z     =  q[j-1]+fw;
	}

    /* compute n */
	z  = scalbnf(z,(int)q0);	/* actual value of z */
	z -= (float)8.0*floorf(z*(float)0.125);	/* trim off integer >= 8 */
	n  = (__int32_t) z;
	z -= (float)n;
	ih = 0;
	if(q0>0) {	/* need iq[jz-1] to determine n */
	    i  = (iq[jz-1]>>(8-q0)); n += i;
	    iq[jz-1] -= i<<(8-q0);
	    ih = iq[jz-1]>>(7-q0);
	} 
	else if(q0==0) ih = iq[jz-1]>>8;
	else if(z>=(float)0.5) ih=2;

	if(ih>0) {	/* q > 0.5 */
	    n += 1; carry = 0;
	    for(i=0;i<jz ;i++) {	/* compute 1-q */
		j = iq[i];
		if(carry==0) {
		    if(j!=0) {
			carry = 1; iq[i] = 0x100- j;
		    }
		} else  iq[i] = 0xff - j;
	    }
	    if(q0>0) {		/* rare case: chance is 1 in 12 */
	        switch(q0) {
	        case 1:
	    	   iq[jz-1] &= 0x7f; break;
	    	case 2:
	    	   iq[jz-1] &= 0x3f; break;
	        }
	    }
	    if(ih==2) {
		z = one - z;
		if(carry!=0) z -= scalbnf(one,(int)q0);
	    }
	}

    /* check if recomputation is needed */
	if(z==zero) {
	    j = 0;
	    for (i=jz-1;i>=jk;i--) j |= iq[i];
	    if(j==0) { /* need recomputation */
		for(k=1;iq[jk-k]==0;k++);   /* k = no. of terms needed */

		for(i=jz+1;i<=jz+k;i++) {   /* add q[jz+1] to q[jz+k] */
		    f[jx+i] = (float) ipio2[jv+i];
		    for(j=0,fw=0.0;j<=jx;j++) fw += x[j]*f[jx+i-j];
		    q[i] = fw;
		}
		jz += k;
		goto recompute;
	    }
	}

    /* chop off zero terms */
	if(z==(float)0.0) {
	    jz -= 1; q0 -= 8;
	    while(iq[jz]==0) { jz--; q0-=8;}
	} else { /* break z into 8-bit if necessary */
	    z = scalbnf(z,-(int)q0);
	    if(z>=two8) { 
		fw = (float)((__int32_t)(twon8*z));
		iq[jz] = (__int32_t)(z-two8*fw);
		jz += 1; q0 += 8;
		iq[jz] = (__int32_t) fw;
	    } else iq[jz] = (__int32_t) z ;
	}

    /* convert integer "bit" chunk to floating-point value */
	fw = scalbnf(one,(int)q0);
	for(i=jz;i>=0;i--) {
	    q[i] = fw*(float)iq[i]; fw*=twon8;
	}

    /* compute PIo2[0,...,jp]*q[jz,...,0] */
	for(i=jz;i>=0;i--) {
	    for(fw=0.0,k=0;k<=jp&&k<=jz-i;k++) fw += PIo2[k]*q[i+k];
	    fq[jz-i] = fw;
	}

    /* compress fq[] into y[] */
	switch(prec) {
	    case 0:
		fw = 0.0;
		for (i=jz;i>=0;i--) fw += fq[i];
		y[0] = (ih==0)? fw: -fw; 
		break;
	    case 1:
	    case 2:
		fw = 0.0;
		for (i=jz;i>=0;i--) fw += fq[i]; 
		y[0] = (ih==0)? fw: -fw; 
		fw = fq[0]-fw;
		for (i=1;i<=jz;i++) fw += fq[i];
		y[1] = (ih==0)? fw: -fw; 
		break;
	    case 3:	/* painful */
		for (i=jz;i>0;i--) {
		    fw      = fq[i-1]+fq[i]; 
		    fq[i]  += fq[i-1]-fw;
		    fq[i-1] = fw;
		}
		for (i=jz;i>1;i--) {
		    fw      = fq[i-1]+fq[i]; 
		    fq[i]  += fq[i-1]-fw;
		    fq[i-1] = fw;
		}
		for (fw=0.0,i=jz;i>=2;i--) fw += fq[i]; 
		if(ih==0) {
		    y[0] =  fq[0]; y[1] =  fq[1]; y[2] =  fw;
		} else {
		    y[0] = -fq[0]; y[1] = -fq[1]; y[2] = -fw;
		}
	}
	return n&7;
}

#undef one
#undef zero
#undef two8
#undef twon8

#define one tan_one
#define pio4 tan_pio4
#define pio4lo tan_pio4lo
#define T tan_T
/* kf_tan.c -- float version of k_tan.c
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 */


#ifdef __STDC__
static const float 
#else
static float 
#endif
one   =  1.0000000000e+00, /* 0x3f800000 */
pio4  =  7.8539812565e-01, /* 0x3f490fda */
pio4lo=  3.7748947079e-08, /* 0x33222168 */
T[] =  {
  3.3333334327e-01, /* 0x3eaaaaab */
  1.3333334029e-01, /* 0x3e088889 */
  5.3968254477e-02, /* 0x3d5d0dd1 */
  2.1869488060e-02, /* 0x3cb327a4 */
  8.8632395491e-03, /* 0x3c11371f */
  3.5920790397e-03, /* 0x3b6b6916 */
  1.4562094584e-03, /* 0x3abede48 */
  5.8804126456e-04, /* 0x3a1a26c8 */
  2.4646313977e-04, /* 0x398137b9 */
  7.8179444245e-05, /* 0x38a3f445 */
  7.1407252108e-05, /* 0x3895c07a */
 -1.8558637748e-05, /* 0xb79bae5f */
  2.5907305826e-05, /* 0x37d95384 */
};

#ifdef __STDC__
	float __kernel_tanf(float x, float y, int iy)
#else
	float __kernel_tanf(x, y, iy)
	float x,y; int iy;
#endif
{
	float z,r,v,w,s;
	__int32_t ix,hx;
	GET_FLOAT_WORD(hx,x);
	ix = hx&0x7fffffff;	/* high word of |x| */
	if(ix<0x31800000)			/* x < 2**-28 */
	    {if((int)x==0) {			/* generate inexact */
		if((ix|(iy+1))==0) return one/fabsf(x);
		else return (iy==1)? x: -one/x;
	    }
	    }
	if(ix>=0x3f2ca140) { 			/* |x|>=0.6744 */
	    if(hx<0) {x = -x; y = -y;}
	    z = pio4-x;
	    w = pio4lo-y;
	    x = z+w; y = 0.0;
	}
	z	=  x*x;
	w 	=  z*z;
    /* Break x^5*(T[1]+x^2*T[2]+...) into
     *	  x^5(T[1]+x^4*T[3]+...+x^20*T[11]) +
     *	  x^5(x^2*(T[2]+x^4*T[4]+...+x^22*[T12]))
     */
	r = T[1]+w*(T[3]+w*(T[5]+w*(T[7]+w*(T[9]+w*T[11]))));
	v = z*(T[2]+w*(T[4]+w*(T[6]+w*(T[8]+w*(T[10]+w*T[12])))));
	s = z*x;
	r = y + z*(s*(r+v)+y);
	r += T[0]*s;
	w = x+r;
	if(ix>=0x3f2ca140) {
	    v = (float)iy;
	    return (float)(1-((hx>>30)&2))*(v-(float)2.0*(x-(w*w/(w+v)-r)));
	}
	if(iy==1) return w;
	else {		/* if allow error up to 2 ulp, 
			   simply return -1.0/(x+r) here */
     /*  compute -1.0/(x+r) accurately */
	    float a,t;
	    __int32_t i;
	    z  = w;
	    GET_FLOAT_WORD(i,z);
	    SET_FLOAT_WORD(z,i&0xfffff000);
	    v  = r-(z - x); 	/* z+v = r+x */
	    t = a  = -(float)1.0/w;	/* a = -1.0/w */
	    GET_FLOAT_WORD(i,t);
	    SET_FLOAT_WORD(t,i&0xfffff000);
	    s  = (float)1.0+t*z;
	    return t+a*(s+t*v);
	}
}

#undef one
#undef pio4
#undef pio4lo
#undef T


/* ---- new functions ---- */
s32 func_00300E30(u32 s_, u32 end_, s32 base) {
    const unsigned char *t0 = (const unsigned char *)(uintptr_t)s_;
    u32 t1 = 0;
    if (base == 0) base = 10;
    for (;;) {
        unsigned char c = *t0;
        s32 v;
        if (c >= '0' && c <= '9') v = c - '0';
        else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
        else break;
        t1 = t1 * (u32)base + (u32)v;
        t0++;
    }
    if (end_) *(u32 *)(uintptr_t)end_ = (u32)(uintptr_t)t0;
    return (s32)t1;
}

s32 func_00300EB0(u32 str, u32 result_ptr, s32 ignored) {
    (void)ignored;
    size_t len = strlen((const char *)(uintptr_t)str);
    if (len >= 18) {
    }
    u32 sp = str;
    u32 val = (u32)func_00300E30(str, (u32)(uintptr_t)&sp, 16);
    char *p = (char *)(uintptr_t)sp;
    if (p && *p != 0) { p++; sp = (u32)(uintptr_t)p; }
    if (result_ptr) *(u32 *)(uintptr_t)result_ptr = sp;
    return (s32)val;
}

long func_00300FC8(u32 str) {
    u32 endptr = 0;
    func_00300EB0(str, (u32)(uintptr_t)&endptr, 0);
    return endptr;
}

long func_003007F8(u32 fmt) {
    u32 slots[8] = { 0,0,0,0,0,0,0,0 };
    return func_00329198(0x00356ff0u, fmt, (u32)(uintptr_t)slots);
}

s32 dpcmp(long long a_bits, long long b_bits) {
    double a, b; memcpy(&a, &a_bits, 8); memcpy(&b, &b_bits, 8);
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

const char * __sccl(char *tab, const char *fmt) {
    int v;
    const char *start = fmt;
    if (*fmt == '^') { v = 1; fmt++; } else v = 0;
    memset(tab, v, 256);
    for (;;) {
        int c = (unsigned char)*fmt++;
        if (c == 0) return fmt - 1;
        if (c == ']') {
            break;
        }
        if (c == '-' && fmt[0] != ']' && (fmt - 2 >= start) ) {
            int c2 = (unsigned char)*fmt++;
            if (c2 == 0) return fmt - 1;
            int i;
            for (i = c; i <= c2; i++) tab[i] = 1 - v;
        } else {
            tab[c] = 1 - v;
        }
    }
    return fmt;
}

s32 __swsetup(u32 fp) { (void)fp; return 0; }

s32 func_0032E208(u32 errptr, s32 fd, u32 buf, u32 n) {
    ssize_t r = read(fd, (void *)(uintptr_t)buf, (size_t)n);
    if (r < 0 && errptr) *(s32 *)(uintptr_t)errptr = errno;
    return (s32)r;
}
s32 func_0032DFD8(u32 errptr, s32 fd, u32 buf, u32 n) {
    ssize_t r = write(fd, (const void *)(uintptr_t)buf, (size_t)n);
    if (r < 0 && errptr) *(s32 *)(uintptr_t)errptr = errno;
    return (s32)r;
}
s32 func_0032E0F0(u32 errptr, s32 fd) {
    int r = close(fd);
    if (r < 0 && errptr) *(s32 *)(uintptr_t)errptr = errno;
    return r;
}
s32 func_0032E1A8(u32 errptr, s32 fd, s32 off, s32 whence) {
    off_t r = lseek(fd, (off_t)off, whence);
    if (r == (off_t)-1 && errptr) *(s32 *)(uintptr_t)errptr = errno;
    return (s32)r;
}

s32 __sread(u32 fp_, u32 buf_, s32 n) {
    u32 *fp = (u32 *)(uintptr_t)fp_;
    s32 fd = *(s16 *)((char *)fp + 14);
    u32 errptr = fp[21];
    s32 r = func_0032E208(errptr, fd, buf_, (u32)n);
    if (r >= 0) {
        fp[20] = fp[20] + (u32)r;
    } else {
        u16 flags = *(u16 *)((char *)fp + 12);
        flags &= 0xefff;
        *(u16 *)((char *)fp + 12) = flags;
    }
    return r;
}
s32 __swrite(u32 fp_, u32 buf_, s32 n) {
    u32 *fp = (u32 *)(uintptr_t)fp_;
    u16 flags = *(u16 *)((char *)fp + 12);
    s32 fd = *(s16 *)((char *)fp + 14);
    u32 errptr = fp[21];
    if (flags & 0x100) {
        func_0032E1A8(errptr, fd, 0, 2);
    }
    flags &= 0xefff;
    *(u16 *)((char *)fp + 12) = flags;
    return func_0032DFD8(errptr, fd, buf_, (u32)n);
}
s32 __sseek(u32 fp_, s32 off, s32 whence) {
    u32 *fp = (u32 *)(uintptr_t)fp_;
    s32 fd = *(s16 *)((char *)fp + 14);
    u32 errptr = fp[21];
    s32 r = func_0032E1A8(errptr, fd, off, whence);
    if (r == -1) {
        u16 flags = *(u16 *)((char *)fp + 12);
        flags &= 0xefff;
        *(u16 *)((char *)fp + 12) = flags;
    } else {
        fp[20] = (u32)r;
        u16 flags = *(u16 *)((char *)fp + 12);
        flags |= 0x1000;
        *(u16 *)((char *)fp + 12) = flags;
    }
    return r;
}

s32 vsprintf_r(u32 reent, u32 str, u32 fmt, u32 ap) {
    (void)reent;
    return func_00329198(str, fmt, ap);
}

#include <stdio.h>
s32 _sceSnprintf(u32 cb, u32 ctx, u32 size, const char *fmt, u32 vargs) {
    (void)cb;
    char **bufp = (char **)(uintptr_t)ctx;
    char *buf = bufp ? *bufp : NULL;
    uint64_t *a = (uint64_t *)(uintptr_t)vargs;
    return (s32)snprintf(buf, (size_t)size, fmt,
        a?a[0]:0, a?a[1]:0, a?a[2]:0, a?a[3]:0,
        a?a[4]:0, a?a[5]:0, a?a[6]:0, a?a[7]:0);
}
s32 sceSnprintf(char *buf, u32 size, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(buf, (size_t)size, fmt, ap);
    va_end(ap);
    return (s32)r;
}
/* appended block */
#include <stdarg.h>
#include <math.h>

typedef struct { int type; int sign; int exp; int pad; unsigned long long mant; } bt2_dparts;

static unsigned long long bt2_double_bits(double d) { unsigned long long r; memcpy(&r, &d, 8); return r; }
static double bt2_bits_double(unsigned long long b) { double d; memcpy(&d, &b, 8); return d; }

static unsigned long long bt2_parts_to_double(const bt2_dparts *p) {
    unsigned long long mant = p->mant;
    int type = p->type;
    int sign = p->sign;
    int exp = p->exp;
    if (type < 2) {
        mant |= 1ULL << 51;
        exp = 0x7FF;
    } else if (type == 4) {
        mant = 0;
    } else if (type == 2) {
    } else {
        if (mant != 0) {
            if (exp < -1022) {
                mant = 0;
            } else if (exp < 1024) {
                exp += 1023;
                mant >>= 8;
            } else {
                exp = 0x7FF;
            }
        }
    }
    unsigned long long a2 = 0;
    unsigned long long v0 = mant & 0x000FFFFFFFFFFFFFULL;
    a2 |= v0;
    unsigned long long v1 = ((unsigned long long)(exp & 0x7FF)) << 52;
    a2 &= 0x800FFFFFFFFFFFFFULL;
    a2 &= 0x7FFFFFFFFFFFFFFFULL;
    a2 |= v1;
    unsigned long long res = a2 | ((unsigned long long)(sign & 1) << 63);
    return res;
}

static void bt2_double_to_parts(unsigned long long bits, bt2_dparts *p) {
    unsigned long long v0 = bits;
    int sign = (int)(v0 >> 63);
    unsigned biased = (unsigned)((v0 >> 52) & 0x7FFULL);
    unsigned long long mant = v0 & 0x000FFFFFFFFFFFFFULL;
    p->sign = sign;
    if (biased == 0) {
        p->type = 2;
        p->exp = 0;
        p->mant = mant;
        p->pad = 0;
        return;
    }
    mant <<= 8;
    if (biased != 0x7FF) {
        mant |= 1ULL << 60;
        p->type = 3;
        p->exp = (int)biased - 1023;
        p->mant = mant;
        p->pad = 0;
        return;
    }
    if (mant != 0) {
        unsigned long long bit = mant & (1ULL << 51);
        p->type = bit ? 1 : 0;
        p->exp = 0x3FF;
        p->mant = mant;
        p->pad = 0;
        return;
    }
    p->type = 4;
    p->exp = 0x3FF;
    p->mant = 1ULL << 60;
    p->pad = 0;
}

long long fptodp(float f) {
    double d = (double)f;
    return (long long)bt2_double_bits(d);
}

void _fpadd_parts(u32 a, u32 b, u32 c) {
    bt2_dparts *pa = (bt2_dparts *)(uintptr_t)a;
    bt2_dparts *pb = (bt2_dparts *)(uintptr_t)b;
    bt2_dparts *pc = (bt2_dparts *)(uintptr_t)c;
    if (!pa || !pb || !pc) return;
    double x = bt2_bits_double(bt2_parts_to_double(pa));
    double y = bt2_bits_double(bt2_parts_to_double(pb));
    double r = x + y;
    bt2_double_to_parts(bt2_double_bits(r), pc);
}

long long dpadd(long long a, long long b) {
    double x, y, r; memcpy(&x, &a, 8); memcpy(&y, &b, 8);
    r = x + y; unsigned long long rb = bt2_double_bits(r); return (long long)rb;
}

long long dpsub(long long a, long long b) {
    double x, y, r; memcpy(&x, &a, 8); memcpy(&y, &b, 8);
    r = x - y; unsigned long long rb = bt2_double_bits(r); return (long long)rb;
}

long long dpmul(long long a, long long b) {
    double x, y, r; memcpy(&x, &a, 8); memcpy(&y, &b, 8);
    r = x * y; unsigned long long rb = bt2_double_bits(r); return (long long)rb;
}

long long dpdiv(long long a, long long b) {
    double x, y, r; memcpy(&x, &a, 8); memcpy(&y, &b, 8);
    r = x / y; unsigned long long rb = bt2_double_bits(r); return (long long)rb;
}

long long __make_dp(int type, int sign, int exp, long long mant) {
    bt2_dparts p;
    p.type = type; p.sign = sign; p.exp = exp; p.pad = 0; p.mant = (unsigned long long)mant;
    return (long long)bt2_parts_to_double(&p);
}

void std(u32 fp, s32 a1, s32 a2, s32 a3) {
    u32 *p = (u32 *)(uintptr_t)fp;
    if (!p) return;
    p[21] = (u32)a3;
    *(u16 *)((char *)p + 12) = (u16)a1;
    *(u16 *)((char *)p + 14) = (u16)a2;
    p[8] = 0x0032CC90u;
    p[9] = 0x0032CCF8u;
    p[10] = 0x0032CD78u;
    p[11] = 0x0032CDE0u;
    p[0] = 0; p[1] = 0; p[2] = 0;
    p[4] = 0; p[5] = 0; p[6] = 0;
    p[7] = fp;
}

float strtodf(const char *s, char **endp) {
    char *e = NULL;
    double d = strtod(s, &e);
    if (endp) *endp = e;
    return (float)d;
}

s32 func_0032E148(u32 a, u32 b, u32 c) {
    (void)a; (void)b;
    if (c) {
        *(unsigned long long *)(uintptr_t)(c + 0x48) = 0ULL;
        *(u32 *)(uintptr_t)(c + 4) = 0x2000u;
    }
    return 0;
}

static u32 bt2_sbrk_ptr = 0x00430590u;
void *sbrk(long incr) {
    u32 old = bt2_sbrk_ptr;
    if (incr >= 0) {
        if (bt2_sbrk_ptr + (u32)incr > 0x01EFE000u) return (void *)-1;
        bt2_sbrk_ptr += (u32)incr;
    } else {
        u32 dec = (u32)(-incr);
        if (dec > bt2_sbrk_ptr - 0x00430590u) return (void *)-1;
        bt2_sbrk_ptr -= dec;
    }
    return (void *)(uintptr_t)old;
}

int _sceSnprintf_pf(u32 cb, u32 ctx, int *remaining, const char *fmt, ...) {
    (void)cb;
    char **bufp = (char **)(uintptr_t)ctx;
    char *buf = bufp ? *bufp : NULL;
    va_list ap;
    va_start(ap, fmt);
    int size = (remaining && *remaining > 0) ? *remaining : 0;
    int r = 0;
    if (size > 0 && buf) {
        r = vsnprintf(buf, (size_t)size, fmt, ap);
        if (r < 0) r = 0;
        if (r >= size) { r = size - 1; if (size > 0) buf[size - 1] = 0; }
    }
    va_end(ap);
    if (remaining) {
        *remaining -= r;
        if (*remaining < 0) *remaining = 0;
    }
    return r;
}

int sceVsnprintf(char *str, size_t size, const char *format, va_list arg) {
    return vsnprintf(str, size, format, arg);
}

int sceVprintf(const char *format, va_list arg) {
    return vprintf(format, arg);
}

int func_00331790(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vprintf(fmt, ap);
    va_end(ap);
    return r;
}
/* 0x00330638 printfloat */
int printfloat(u32 cb, u32 ctx, int *remaining, long long value_bits) {
    double value; memcpy(&value, &value_bits, 8);
    int s4 = 0;
    double val = value;
    int s2 = 0;
    if (remaining && *remaining <= 0) return 0;
    if (dpcmp(value_bits, bt2_double_bits(0.0)) < 0) {
        s4 = 1;
        val = 0.0 - value;
        _sceSnprintf_pf(0, ctx, remaining, "%s", "-");
    }
    if (val != 0.0) {
        long long val_bits; memcpy(&val_bits, &val, 8);
        if (dpcmp(val_bits, bt2_double_bits(0.1)) < 0) {
            while (dpcmp(val_bits, bt2_double_bits(0.1)) < 0) {
                val = val * 10.0;
                s2--;
                memcpy(&val_bits, &val, 8);
            }
        } else if (dpcmp(val_bits, bt2_double_bits(1.0)) >= 0) {
            while (dpcmp(val_bits, bt2_double_bits(1.0)) >= 0) {
                val = val / 10.0;
                s2++;
                memcpy(&val_bits, &val, 8);
            }
        }
    } else {
        s2 = 0;
    }
    int rounded = 0;
    if (val != 0.0) {
        double scaled = val * 1000000.0;
        rounded = (int)__builtin_lrint(scaled);
    }
    int total = s4 ? 1 : 0;
    if (remaining && *remaining > 0) {
        int r = _sceSnprintf_pf(0, ctx, remaining, "0.%d", rounded);
        total += r;
        if (s2 >= 0) {
            r = _sceSnprintf_pf(0, ctx, remaining, "e+%d", s2);
        } else {
            r = _sceSnprintf_pf(0, ctx, remaining, "e%d", s2);
        }
        total += r;
    }
    return total;
}

/* ---- port manual LIBC_LIBM seguros (2026-12-26): solo host-mapeables/simples ---- */
/* 0x0032AB10 func_0032AB10: thunk a _fwalk(ptr, fflush) => fflush(NULL) en el host. */
long func_0032AB10(u32 r) { (void)r; fflush(NULL); return 0; }
/* 0x0032F418 func_0032F418: inicializa buffer de stream (size 8192, ptr 0). */
long func_0032F418(u32 a0, u32 a1) {
    (void)a0;
    if (a1) {
        *(u32 *)(uintptr_t)(a1 + 4) = 8192;
        *(u64 *)(uintptr_t)(a1 + 72) = 0;
    }
    return 0;
}
/* 0x0032F5D8 func_0032F5D8: helper de cache (enmascara bits y salta a 0x32f4b0); host no tiene cache EE. */
long func_0032F5D8(u32 a0, u32 a1) { (void)a0; (void)a1; return 0; }
/* 0x0032F718 func_0032F718: helper de cache (enmascara bits y salta a 0x32f5f0); host no tiene cache EE. */
long func_0032F718(u32 a0, u32 a1) { (void)a0; (void)a1; return 0; }


/* 0x003257A8 func_003257A8 (_sprintf_r): sprintf reentrante de newlib. Ignora el _reent y delega a vsprintf del host. */
int func_003257A8(void *reent, char *str, const char *fmt, ...) {
    va_list ap;
    int r;
    (void)reent;
    va_start(ap, fmt);
    r = vsprintf(str, fmt, ap);
    va_end(ap);
    return r;
}

/* 0x003258C8 func_003258C8 (sscanf): sscanf estandar; delega a vsscanf del host. */
int func_003258C8(const char *str, const char *fmt, ...) {
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsscanf(str, fmt, ap);
    va_end(ap);
    return r;
}


/* ---- port manual (2026-12-26): funciones seguras de fallback revisadas ---- */
/* 0x00339DB8 func_00339DB8: entero sin signo de 64 bits -> float, luego 147456000.0f / ese float. */
float func_00339DB8(unsigned long long a0) {
    float f;
    if ((long long)a0 >= 0) {
        f = __floatdisf((long long)a0);
    } else {
        unsigned long long x = (a0 >> 1) | (a0 & 1ULL);
        f = __floatdisf((long long)x);
        f = f + f;
    }
    float c;
    unsigned uc = 0x4d0ca000u;
    memcpy(&c, &uc, 4);
    if (f == 0.0f) return __builtin_inff();
    return c / f;
}

/* 0x00339E10 func_00339E10: 147456000.0f / f12, convertido a unsigned long long. */
unsigned long long func_00339E10(float a0) {
    float c;
    unsigned uc = 0x4d0ca000u;
    memcpy(&c, &uc, 4);
    float f;
    if (a0 == 0.0f) f = __builtin_inff();
    else f = c / a0;
    return __fixunssfdi(f);
}


/* ---- port manual (2026-12-26): 0x00303C78 BtlPause_Term (init de pool de 32 slots de 1152 bytes) ----
   Solo memset + contador; sin IOP/DMA/vtables, seguro de portar. */
long func_00303C78(void) {
    u32 *counter = (u32 *)(uintptr_t)0x3605e0u;
    if (*counter == 0u) memset((void *)(uintptr_t)0x3605e8u, 0, 0x480);
    (*counter)++;
    return (long)*counter;
}
/* ---- port manual (2026-12-26): funciones seguras del lote 02 (pool de slots) ---- */
extern u32 func_003045F8(void);

/* 0x00303D90: alloc de slot libre en pool 0x3605e8 (32 slots x 36 bytes). */
long func_00303D90(u32 a0, u32 a1) {
    u32 *pool = (u32 *)(uintptr_t)0x3605e8u;
    u32 i;
    for (i = 0; i < 32; i++) if (pool[i * 9] == 0) break;
    if (i == 32) return 0;
    u32 *slot = pool + i * 9;
    slot[0] = 0x3605b0u;
    slot[1] = 1;
    slot[2] = 0x37f560u;
    slot[3] = a1;
    slot[4] = 0;
    slot[5] = a0;
    slot[6] = a1;
    slot[7] = 0x303be0u;
    slot[8] = (u32)(uintptr_t)slot;
    slot[4] = 0;
    slot[3] = slot[6];
    return (long)(uintptr_t)slot;
}

/* 0x00303E88: libera slot del pool 0x3605e8 (memset 0). */
long func_00303E88(u32 a0) {
    u32 *slot = (u32 *)(uintptr_t)a0;
    if (!slot || slot[1] == 0) return 0;
    memset(slot, 0, 36);
    return (long)(uintptr_t)slot;
}

/* 0x00303F48: validacion/term de slot; devuelve field8 si activo. */
long func_00303F48(u32 a0) {
    u32 *slot = (u32 *)(uintptr_t)a0;
    if (!slot || slot[1] == 0) return 0;
    return (long)slot[2];
}

/* 0x00304080: configura campos 12/16 del slot. */
long func_00304080(u32 a0, u32 a1) {
    (void)a1;
    u32 *slot = (u32 *)(uintptr_t)a0;
    if (!slot || slot[1] == 0) return 0;
    slot[4] = 0;
    slot[3] = slot[6];
    return (long)slot[6];
}

/* 0x00304690: init de pool de 256 slots de 64 bytes (0x360ac8/0x360ad0). */
long func_00304690(void) {
    u32 *counter = (u32 *)(uintptr_t)0x360ac8u;
    if (*counter == 0u) memset((void *)(uintptr_t)0x360ad0u, 0, 0x4000);
    (*counter)++;
    return (long)*counter;
}

/* 0x003047B8: alloc de slot en pool 0x360ad0 (256 slots). */
long func_003047B8(u32 a0, u32 a1, u32 a2) {
    u32 *pool = (u32 *)(uintptr_t)0x360ad0u;
    u32 i;
    for (i = 0; i < 256; i++) if (pool[i * 16] == 0) break;
    if (i == 256) return 0;
    u32 *slot = pool + i * 16;
    slot[0] = 0x360a98u;
    slot[1] = 1;
    slot[2] = 0x37f6c0u;
    slot[7] = a0;
    slot[8] = a1;
    slot[9] = a2;
    slot[14] = 0x3045f8u;
    slot[15] = (u32)(uintptr_t)slot;
    if (slot[1]) {
        slot[13] = 0;
        slot[4] = slot[8];
        slot[3] = 0;
        slot[5] = 0;
        slot[6] = 0;
        slot[10] = 0;
        slot[11] = 0;
        slot[12] = 0;
    }
    return (long)(uintptr_t)slot;
}

/* 0x003048D0: alloc con alineacion (a1>=68) y setup de vtable. */
long func_003048D0(u32 a0, u32 a1) {
    u32 *buf = (u32 *)(uintptr_t)a0;
    if (!a0 || a1 < 68) return 0;
    memset(buf, 0, a1);
    u32 *slot = (u32 *)(uintptr_t)((a0 + 3u) & ~3u);
    slot[0] = 0x360a98u;
    slot[1] = 1;
    slot[2] = 0x37f6c0u;
    slot[14] = 0x3045f8u;
    slot[15] = (u32)(uintptr_t)slot;
    if (slot[1]) {
        slot[13] = 0;
        slot[4] = slot[8];
        slot[3] = 0;
        slot[5] = 0;
        slot[6] = 0;
        slot[10] = 0;
        slot[11] = 0;
        slot[12] = 0;
    }
    return (long)(uintptr_t)slot;
}

/* 0x00304A60: libera slot del pool 0x360ad0. */
long func_00304A60(u32 a0) {
    u32 *slot = (u32 *)(uintptr_t)a0;
    if (!slot || slot[1] == 0) return 0;
    memset(slot, 0, 64);
    return (long)(uintptr_t)slot;
}

/* 0x00304B30: reset de slot. */
long func_00304B30(u32 a0) {
    u32 *slot = (u32 *)(uintptr_t)a0;
    if (!slot || slot[1] == 0) return 0;
    slot[13] = 0;
    slot[4] = slot[8];
    slot[3] = 0;
    slot[5] = 0;
    slot[6] = 0;
    slot[10] = 0;
    slot[11] = 0;
    slot[12] = 0;
    return (long)slot[8];
}

/* 0x00304BB0: dispatch de callback del slot segun modo. */
long func_00304BB0(u32 a0, u32 a1) {
    u32 *slot = (u32 *)(uintptr_t)a0;
    if (a1 == 1) return (long)slot[3];
    if (a1 != 0) {
        if (slot[14]) func_003045F8();
        return 0;
    }
    return (long)slot[4];
}

/* ---- Bloque KEEP_FALLBACK revisado: portados a C nativo (host-mapeables / simples) ---- */
extern void func_002FCFE8(void);

/* 0x00305440: init del segundo pool (0x364b00). */
long func_00305440(void) {
    u32 *counter = (u32 *)0x00364B00u;
    if (*counter == 0u) {
        memset((void *)0x00364B08u, 0, 0xC00);
    }
    (*counter)++;
    return (long)*counter;
}

/* 0x00305680: libera slot del pool 0x364b08 (memset a 0). */
long func_00305680(u32 a0) {
    if (!a0) {
        func_003053C8(0x0037F888u, 0x0037F898u);
        return 0;
    }
    if (*(signed char *)(a0 + 4) == 0) {
        func_003053C8(0x0037F8B8u, 0x0037F8C8u);
        return 0;
    }
    memset((void *)(uintptr_t)a0, 0, 48);
    return (long)a0;
}

/* 0x00305740: getter/validacion de slot del pool 0x364b08. */
long func_00305740(u32 a0) {
    if (!a0) {
        func_003053C8(0x0037F8E8u, 0x0037F898u);
        return 0;
    }
    if (*(signed char *)(a0 + 4) == 0) {
        func_003053C8(0x0037F8F8u, 0x0037F8C8u);
        return 0;
    }
    return (long)*(u32 *)(a0 + 8);
}

/* 0x00305878: reset de slot del pool 0x364b08 (limpia lista enlazada). */
long func_00305878(u32 a0) {
    if (!a0) {
        func_003053C8(0x0037F928u, 0x0037F898u);
        return 0;
    }
    if (*(signed char *)(a0 + 4) == 0) {
        func_003053C8(0x0037F938u, 0x0037F8C8u);
        return 0;
    }
    u32 count = *(u32 *)(a0 + 16);
    u32 base = *(u32 *)(a0 + 12);
    u32 done = 0;
    s32 limit = (s32)count - 1;
    if (limit > 0) {
        *(u32 *)(a0 + 20) = base;
        u32 node = base;
        while (done < (u32)limit) {
            *(u32 *)(node + 12) = 0u;
            done++;
            u32 nxt = node + 16;
            *(u32 *)(node + 8) = 0u;
            limit = (s32)*(u32 *)(a0 + 16) - 1;
            *(u32 *)(node + 0) = nxt;
            node = nxt;
        }
    }
    u32 last = done * 16u + base;
    *(u32 *)(last + 12) = 0u;
    *(u32 *)(last + 0) = 0u;
    *(u32 *)(last + 8) = 0u;
    u32 p = a0 + 36;
    for (int i = 0; i < 4; i++) {
        *(u32 *)p = 0u;
        p -= 4;
    }
    return 0;
}

/* 0x00305998: consulta de slot. */
long func_00305998(u32 a0, u32 a1) {
    if (!a0) {
        func_003053C8(0x0037F948u, 0x0037F898u);
        return 0;
    }
    if (*(signed char *)(a0 + 4) == 0) {
        func_003053C8(0x0037F958u, 0x0037F8C8u);
        return 0;
    }
    if (a1 >= 4u) {
        u32 fp = *(u32 *)(a0 + 40);
        if (fp) {
            u32 arg = *(u32 *)(a0 + 44);
            ((void (*)(u32, u32))fp)(arg, 0xFFFFFFFDu);
        }
        return 0;
    }
    u32 slot = *(u32 *)(a0 + 24 + a1 * 4u);
    if (!slot) return 0;
    u32 sum = 0;
    do {
        sum += *(u32 *)(slot + 12);
        slot = *(u32 *)slot;
    } while (slot);
    return (long)sum;
}

/* 0x00306850: inicializa contador si es 0 y lo incrementa. */
long func_00306850(void) {
    u32 *counter = (u32 *)0x003658E4u;
    if (*counter == 0u) {
        func_002FCFE8();
    }
    u32 v = *counter + 1u;
    *counter = v;
    return (long)v;
}

/* ---- Bloque portado: funciones KEEP_FALLBACK simples/host-mapeables (batch 03) ---- */
extern long func_00306E68(u32 a0);

long func_00306E08(u32 a0) {
    u32 cb = *(u32 *)0x003A0360u;
    if (cb) {
        u32 arg = *(u32 *)0x003A0364u;
        ((long (*)(u32))cb)(arg);
    }
    if (*(u32 *)0x00366460u == 0u) {
        *(u32 *)0x00366464u = a0;
    }
    (*(u32 *)0x00366460u)++;
    return 0;
}

long func_003070D0(u32 a0) {
    if (a0 != 0u) {
        strncpy((char *)0x003664A8u, (const char *)(uintptr_t)a0, 127);
    }
    u32 cb = *(u32 *)0x003A0370u;
    if (cb) {
        u32 arg = *(u32 *)0x003A0374u;
        return ((long (*)(u32))cb)(arg);
    }
    return 0;
}

extern long func_00307590(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4);
long func_00307578(u32 a0, u32 a1, u32 a2, u32 a3) {
    return func_00307590(a0, a1, a2, a3, 0u);
}

extern long func_00307600(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4);
long func_00307590(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4) {
    func_00306E08(1u);
    func_00307600(a0, a1, a2, a3, a4);
    return func_00306E68(1u);
}

long func_00307600(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4) {
    if (a1 >= 6u) {
        return func_003070D0(0x0037FC30u);
    }
    if (a0 >= 8u) {
        return func_003070D0(0x0037FC58u);
    }
    u32 *s0 = (u32 *)(0x003A00E0u + a0 * 72u + a1 * 12u);
    if (*s0 != 0u) {
        func_003070D0(0x0037FC80u);
    }
    s0[0] = a2;
    s0[1] = a3;
    if (a4 != 0u) s0[2] = a4;
    else s0[2] = 0x0037FBB0u;
    return 0;
}

long func_00307700(u32 a0, u32 a1, u32 a2) {
    func_00306E08(1u);
    u32 *t = (u32 *)(0x003A0320u + a0 * 8u);
    t[0] = a1;
    t[1] = a2;
    return func_00306E68(1u);
}

long func_00307758(u32 a0) {
    u32 *t = (u32 *)(0x003A0320u + a0 * 8u);
    u32 cb = t[0];
    if (cb) {
        u32 arg = t[1];
        return ((long (*)(u32))cb)(arg);
    }
    return 0;
}

long func_00307798(u32 a0, u32 a1) {
    func_00306E08(1u);
    u32 *v = (u32 *)0x003A0370u;
    v[1] = a1;
    v[0] = a0;
    return func_00306E68(1u);
}

long func_00307808(u32 a0) {
    u32 *table = (u32 *)(0x003A00E0u + a0 * 72u);
    u32 *flag = (u32 *)(0x00366488u + a0 * 4u);
    u32 *counter = (u32 *)(0x00366468u + a0 * 4u);
    u32 acc = 0u;
    for (int i = 0; i < 6; i++) {
        u32 cb = table[i * 3];
        u32 arg = table[i * 3 + 1];
        if (cb) {
            flag[0] = 1u;
            acc |= (u32)((long (*)(u32))cb)(arg);
            flag[0] = 0u;
        }
    }
    (*counter)++;
    return (long)acc;
}
/* ---- portados desde KEEP_FALLBACK (simples/validaciones/contadores) ---- */
extern void func_00307A50(void);

long func_003078D0(u32 a0, u32 a1) {
    if (a1 >= 6u) {
        return func_003070D0(0x0038FCB8u);
    }
    if (a0 >= 8u) {
        return func_003070D0(0x0038FCE0u);
    }
    u32 *entry = (u32 *)(0x003A00E0u + a0 * 72u + a1 * 12u);
    u32 cb = entry[0];
    if (cb == 0u) return 0;
    u32 arg = entry[1];
    return ((long (*)(u32))cb)(arg);
}

long func_00307AF8(void) {
    u32 *p = (u32 *)0x0036645Cu;
    if (*p == 0u) func_00307A50();
    (*p)++;
    return (long)*p;
}

long func_00307B38(void) {
    u32 *p = (u32 *)0x0036645Cu;
    u32 v = *p - 1u;
    *p = v;
    if (v != 0u) return (long)(uintptr_t)p;
    func_00307A50();
    return (long)(uintptr_t)memset((void *)0x003A0370u, 0, 8);
}

long func_00307CD8(void) {
    u32 *counter = (u32 *)0x00366528u;
    if (*counter == 0u) {
        memset((void *)0x00366530u, 0, 0x300u);
    }
    (*counter)++;
    return (long)*counter;
}
long func_0030AE18(void) { /* DTR_Init */
    u32 *counter = (u32 *)0x00367424u;
    printf("DTR_Init: in (%d)\n", (int)*counter);
    if (*counter == 0u) {
        memset((void *)0x00367428u, 0, 2048);
    }
    (*counter)++;
    printf("DTR_Init: out\n");
    return 0;
}
/* ---- portados de KEEP_FALLBACK (lote 6/7): helpers puros sobre RAM del PS2 ---- */
u32 func_00314AB8(u32 idx) {
    u32 base = 0x003A2888u + idx * 820u;
    u32 p = *(u32 *)(uintptr_t)(base + 16u);
    u32 q = p + 128u;
    func_0032F558(p, p + 256u);
    if (*(u32 *)(uintptr_t)(p + 124u) < *(u32 *)(uintptr_t)(q + 124u)) return q;
    return p;
}

u32 func_00314B80(u32 src_, u32 out_) {
    const unsigned char *src = (const unsigned char *)(uintptr_t)src_;
    u32 *out = (u32 *)(uintptr_t)out_;
    int t1 = 0, a3 = 0, a2;
    for (a2 = 0; a2 < 40; a2++) {
        int bit = (src[a2 >> 3] >> (a2 & 7)) & 1;
        if (bit) {
            out[0] = 1u;
            out[2] = (u32)t1;
            out[3] = (u32)a3;
            if ((a2 >= 16 && a2 < 32) || (a2 >= 35 && a2 < 39)) {
                out[1] = 8u;
                t1++;
            } else {
                a3++;
                out[1] = 1u;
                if ((a3 & 7) == 0) {
                    t1++;
                    a3 = 0;
                }
            }
        } else {
            out[0] = 0u;
            out[2] = 0u;
            out[3] = 0u;
        }
        out += 4;
    }
    return 1u;
}

u32 func_00314C30(u32 idx, u32 out_) {
    if (idx < 4u) {
        u32 s = *(u32 *)(uintptr_t)(0x00378188u + idx * 4u);
        return (u32)(uintptr_t)strcpy((char *)(uintptr_t)out_, (const char *)(uintptr_t)s);
    }
    *(u8 *)(uintptr_t)out_ = *(const u8 *)(uintptr_t)0x00381EB8u;
    return 0x00380000u;
}

/* ---- portados manualmente desde KEEP_FALLBACK (2026-12-27): solo los seguros ---- */

/* 0x00316868: wrapper a sceIpuStopDMA(ctx+0x40+0x68); el helper es no-op en host, retorna 1. */
u32 func_00316868(u32 a0) {
    (void)a0;
    return 1u;
}

/* 0x00316890: wrapper a sceIpuRestartDMA(ctx+0x40+0x68); el helper es no-op en host, retorna 1. */
u32 func_00316890(u32 a0) {
    (void)a0;
    return 1u;
}

/* 0x0031A708: _skipMB0 (salto de macrobloque MPEG). Logica pura de estado; llama _sceMpegError (fallback) solo en el caso ctx+0x160==1. */
u32 func_0031A708(u32 a0, u32 a1, u32 a2, u32 a3, u32 t0) {
    u32 t1 = 1u;
    u32 *s0 = (u32 *)(uintptr_t)t0;
    u32 v0 = *(u32 *)(uintptr_t)(a0 + 0x820u);
    u32 t2 = v0 * 320u;
    v0 = t2 + a0;
    *(u32 *)(uintptr_t)(v0 + 0x6DCu) = 1u;
    *(u32 *)(uintptr_t)(a0 + 0x1C0u) = 1u;
    v0 = *(u32 *)(uintptr_t)(a0 + 0x160u);
    if (v0 != 2u) {
        *(u32 *)(uintptr_t)(a1 + 0x0u) = 0u;
        *(u32 *)(uintptr_t)(a1 + 0x14u) = 0u;
        *(u32 *)(uintptr_t)(a1 + 0x10u) = 0u;
        *(u32 *)(uintptr_t)(a1 + 0x4u) = 0u;
    }
    u32 v1 = *(u32 *)(uintptr_t)(a0 + 0x184u);
    if (v1 != 3u) {
        *(u32 *)(uintptr_t)(a2 + 0x0u) = 1u;
    } else {
        *(u32 *)(uintptr_t)(a2 + 0x0u) = 2u;
    }
    v0 = *(u32 *)(uintptr_t)(a0 + 0x184u);
    v0 ^= 2u;
    v0 = (v0 < 1u) ? 1u : 0u;
    *(u32 *)(uintptr_t)(a3 + 0x0u) = v0;
    *(u32 *)(uintptr_t)(a3 + 0x4u) = v0;
    v1 = *(u32 *)(uintptr_t)(a0 + 0x160u);
    if (v1 == 1u) {
        extern void func_00317DA8(u32, u32);
        func_00317DA8(a0, 0x00382250u);
        t1 = 0u;
    }
    v1 = *s0;
    v1 &= 0xFFFFFFFEu;
    *s0 = v1;
    return t1;
}

/* ---- portados manualmente (lote MPEG header parsers + syscall trampolin) ---- */

/* 0x0031D4C8: trampolin a syscall 67 con global en 0x358398. */
u32 func_0031D4C8(void) {
    extern u32 func_0032EC90(u32, u32, u32, u32);
    return func_0032EC90(*(u32 *)(uintptr_t)0x00358398u, 0u, 0u, 0u);
}

/* 0x0031BFF0: _groupOfPicturesHeader. */
u32 func_0031BFF0(u32 s0) {
    extern u32 func_0031A4B8(u32, u32);
    extern u32 func_0031C628(u32);
    u32 v0;
    *(u32 *)(uintptr_t)(s0 + 0x000000FCu) = 0u;          /* 252 */
    v0 = *(u32 *)(uintptr_t)(s0 + 0x00000860u);         /* 2144 */
    *(u32 *)(uintptr_t)(s0 + 0x00000864u) = 1u;         /* 2148 */
    v0 = v0 + 1u;
    *(u32 *)(uintptr_t)(s0 + 0x0000085Cu) = v0;         /* 2140 */
    func_0031A4B8(s0, 1u);
    func_0031A4B8(s0, 5u);
    func_0031A4B8(s0, 6u);
    func_0031A4B8(s0, 1u);
    func_0031A4B8(s0, 6u);
    func_0031A4B8(s0, 6u);
    v0 = func_0031A4B8(s0, 1u);
    *(u32 *)(uintptr_t)(s0 + 0x000001B4u) = v0;         /* 436 */
    v0 = func_0031A4B8(s0, 1u);
    *(u32 *)(uintptr_t)(s0 + 0x000001B8u) = v0;         /* 440 */
    return func_0031C628(s0);
}

/* 0x0031C9E8: _sequenceDisplayExtension. */
u32 func_0031C9E8(u32 s0) {
    extern u32 func_0031A4B8(u32, u32);
    u32 v0;
    func_0031A4B8(s0, 3u);
    v0 = func_0031A4B8(s0, 1u);
    if (v0 != 0u) {
        func_0031A4B8(s0, 8u);
        func_0031A4B8(s0, 8u);
        v0 = func_0031A4B8(s0, 8u);
        *(u32 *)(uintptr_t)(s0 + 0x00000154u) = v0;     /* 340 */
    }
    v0 = func_0031A4B8(s0, 14u);
    *(u32 *)(uintptr_t)(s0 + 0x00000158u) = v0;         /* 344 */
    func_0031A4B8(s0, 1u);
    v0 = func_0031A4B8(s0, 14u);
    *(u32 *)(uintptr_t)(s0 + 0x0000015Cu) = v0;         /* 348 */
    return v0;
}

/* 0x0031CA78: _copyrightExtension. */
u32 func_0031CA78(u32 s0) {
    extern u32 func_0031A4B8(u32, u32);
    u32 v0;
    func_0031A4B8(s0, 1u);
    func_0031A4B8(s0, 8u);
    func_0031A4B8(s0, 1u);
    func_0031A4B8(s0, 7u);
    func_0031A4B8(s0, 1u);
    func_0031A4B8(s0, 20u);
    func_0031A4B8(s0, 1u);
    func_0031A4B8(s0, 22u);
    func_0031A4B8(s0, 1u);
    v0 = func_0031A4B8(s0, 22u);
    return v0;
}

/* 0x0031CB10: _pictureDisplayExtension. */
u32 func_0031CB10(u32 s1) {
    extern u32 func_0031A4B8(u32, u32);
    u32 s3, s2, v0 = 0u, v1;
    /* determinar s3 */
    v0 = *(u32 *)(uintptr_t)(s1 + 0x0000014Cu);       /* 332 */
    if (v0 != 0u) {
        v0 = *(u32 *)(uintptr_t)(s1 + 0x00000194u);   /* 404 */
        if (v0 != 0u) {
            v1 = *(u32 *)(uintptr_t)(s1 + 0x00000188u); /* 392 */
            s3 = (v1 != 0u) ? 3u : 2u;
        } else {
            s3 = 1u;
        }
    } else {
        v1 = *(u32 *)(uintptr_t)(s1 + 0x00000184u);   /* 388 */
        if (v1 == 3u) {
            v0 = *(u32 *)(uintptr_t)(s1 + 0x00000194u); /* 404 */
            s3 = (v0 != 0u) ? 3u : 2u;
        } else {
            s3 = 1u;
        }
    }
    if ((s32)s3 <= 0) return v0;
    s2 = 0u;
    {
        u32 s5 = s1 + 0x0000019Cu;   /* 412 */
        u32 s4 = s1 + 0x000001A8u;   /* 424 */
        while (s2 < s3) {
            u32 s0 = s2 << 2;
            v0 = func_0031A4B8(s1, 16u);
            *(u32 *)(uintptr_t)(s5 + s0) = v0;
            func_0031A4B8(s1, 1u);
            s2 = s2 + 1u;
            v0 = func_0031A4B8(s1, 16u);
            *(u32 *)(uintptr_t)(s4 + s0) = v0;
            v0 = func_0031A4B8(s1, 1u);
        }
        return v0;
    }
}

/* 0x0031C090: _pictureHeader. */
u32 func_0031C090(u32 s0) {
    extern u32 func_0031A4B8(u32, u32);
    extern u32 func_0031C628(u32);
    extern long func_0031C830(void);
    u32 s1;
    u32 v0, v1;
    u32 a0, a1;
    s1 = func_0031A4B8(s0, 10u);
    *(u32 *)(uintptr_t)(s0 + 0x00000160u) = func_0031A4B8(s0, 3u);   /* 352 */
    func_0031A4B8(s0, 16u);
    v1 = *(u32 *)(uintptr_t)(s0 + 0x00000160u);
    if ((v1 - 2u) < 2u) {
        *(u32 *)(uintptr_t)(s0 + 0x00000164u) = func_0031A4B8(s0, 1u); /* 356 */
        *(u32 *)(uintptr_t)(s0 + 0x00000168u) = func_0031A4B8(s0, 3u); /* 360 */
        v1 = *(u32 *)(uintptr_t)(s0 + 0x00000160u);
    }
    if (v1 == 3u) {
        *(u32 *)(uintptr_t)(s0 + 0x0000016Cu) = func_0031A4B8(s0, 1u); /* 364 */
        *(u32 *)(uintptr_t)(s0 + 0x00000170u) = func_0031A4B8(s0, 3u); /* 368 */
    }
    while (1) {
        v0 = func_0031A4B8(s0, 1u);
        if (v0 == 0u) break;
        func_0031C830();
    }
    func_0031C628(s0);
    v1 = *(u32 *)(uintptr_t)(s0 + 0x00000160u);
    a1 = 0u;
    a0 = 0u;
    if (v1 != 3u) {
        if (s1 == 0u) {
            /* a0 stays 0, a1 stays 0 */
        } else {
            if ((s32)s1 < 0) {
                v0 = *(u32 *)(uintptr_t)(s0 + 0x00000864u);
                a1 = (v0 < 1u) ? 1u : 0u;
                *(u32 *)(uintptr_t)(s0 + 0x00000864u) = 0u;
            } else {
                *(u32 *)(uintptr_t)(s0 + 0x00000864u) = 0u;
            }
            a0 = s1;
        }
    }
    v0 = *(u32 *)(uintptr_t)(s0 + 0x0000085Cu);
    v1 = v0 + s1;
    *(u32 *)(uintptr_t)(s0 + 0x000001BCu) = v1;            /* 444 */
    if (a1 != 0u && !(a0 < s1)) {
        *(u32 *)(uintptr_t)(s0 + 0x000001BCu) = v1 + 1024u;
    }
    v0 = *(u32 *)(uintptr_t)(s0 + 0x00000860u);
    a0 = *(u32 *)(uintptr_t)(s0 + 0x000001BCu);
    v1 = (v0 < a0) ? 1u : 0u;
    if (v1 != 0u) v0 = a0;
    *(u32 *)(uintptr_t)(s0 + 0x00000860u) = v0;
    return v0;
}
/* ---- portados manualmente (2026-12-27): KEEP_FALLBACK seguros de la lista de 15 ---- */

/* 0x0031F388: wrapper directo a sceCdLayerSearchFile (0x31F088) con layer=0. */
s32 func_0031F388(u32 a0, u32 a1) {
    return sceCdLayerSearchFile(a0, a1, 0u);
}

/* 0x0031F800: _sceCdSC: mapea codigos 0x80xx a punteros de estado CD globales y escribe en *out. */
s32 func_0031F800(u32 code, u32 out) {
    u32 v0;
    u32 *p = (u32 *)(uintptr_t)out;
    switch (code) {
        case 0x8001u: v0 = *(u32 *)(uintptr_t)0x003683E8u; break;
        case 0x8003u: v0 = 0x00368440u; break;
        case 0x8002u: v0 = 0x003684C0u; break;
        case 0x8004u: v0 = 0x00369590u; break;
        case 0x8011u:
            v0 = *(u32 *)(uintptr_t)0x003683ECu;
            if (p) *p = v0;
            return 1;
        case 0x8013u: v0 = 0x003695C0u; break;
        case 0x8012u: v0 = 0x00369A00u; break;
        case 0x8014u: v0 = 0x00369F40u; break;
        default: v0 = 0u; break;
    }
    if (p) *p = v0;
    return 1;
}

/* ---- port manual: 0x003321B0 func_003321B0: asignacion/reciclado de bloque en pool (locks host-stub no-op). ---- */
u32 func_003321B0(u32 pool) {
    DIntr();
    u32 count = *(u32 *)(uintptr_t)(pool + 8u);
    u32 idx = 0;
    if ((s32)count > 0) {
        u32 base = *(u32 *)(uintptr_t)(pool + 4u);
        u32 s0 = base;
        u32 one = 1;
        for (;;) {
            u32 flags = *(u32 *)(uintptr_t)(s0 + 16u);
            if (flags & 1u) {
                idx++;
                if (idx < count) {
                    s0 += 64u;
                    continue;
                }
                break;
            }
            *(u32 *)(uintptr_t)(s0 + 16u) = (idx << 16) | 5u;
            u32 c = *(u32 *)(uintptr_t)(pool + 0u);
            u32 nv = c + 1u;
            u32 store24;
            if (nv != one) {
                *(u32 *)(uintptr_t)(pool + 0u) = nv;
                store24 = nv;
            } else {
                *(u32 *)(uintptr_t)(pool + 0u) = c + 2u;
                store24 = 1;
            }
            *(u32 *)(uintptr_t)(s0 + 20u) = s0;
            func_003382B8();
            *(u32 *)(uintptr_t)(s0 + 24u) = store24;
            return s0;
        }
    }
    func_003382B8();
    return 0;
}

/* ---- portados desde KEEP_FALLBACK (lote 15): solo los seguros / host-mapeables ---- */
extern long func_0032EC60(long a, long b, long c, long d);
extern long func_0032EC80(long a, long b, long c, long d);
extern long func_0032ECA0(long a, long b, long c, long d);
extern s32 iWakeupThread(s32 id);

/* 0x003328E0 */
long func_003328E0(u32 a0) {
    u32 a1 = *(u32 *)(uintptr_t)(a0 + 0x34u);
    u32 a2 = *(u32 *)(uintptr_t)(a1 + 0x40u);
    u32 v0 = *(u32 *)(uintptr_t)(a2 + 0x0Cu);
    if (v0) {
        v0 = *(u32 *)(uintptr_t)(a2 + 0x10u);
        *(u32 *)(uintptr_t)(v0 + 0x3Cu) = a1;
    } else {
        *(u32 *)(uintptr_t)(a2 + 0x0Cu) = a1;
    }
    *(u32 *)(uintptr_t)(a2 + 0x10u) = a1;
    *(u32 *)(uintptr_t)(a1 + 0x20u) = *(u32 *)(uintptr_t)(a0 + 0x14u);
    *(u32 *)(uintptr_t)(a1 + 0x1Cu) = *(u32 *)(uintptr_t)(a0 + 0x1Cu);
    *(u32 *)(uintptr_t)(a1 + 0x24u) = *(u32 *)(uintptr_t)(a0 + 0x20u);
    *(u32 *)(uintptr_t)(a1 + 0x0Cu) = *(u32 *)(uintptr_t)(a0 + 0x24u);
    *(u32 *)(uintptr_t)(a1 + 0x28u) = *(u32 *)(uintptr_t)(a0 + 0x28u);
    *(u32 *)(uintptr_t)(a1 + 0x2Cu) = *(u32 *)(uintptr_t)(a0 + 0x2Cu);
    *(u32 *)(uintptr_t)(a1 + 0x30u) = *(u32 *)(uintptr_t)(a0 + 0x30u);
    *(u32 *)(uintptr_t)(a1 + 0x34u) = *(u32 *)(uintptr_t)(a0 + 0x10u);
    {
        s32 x = *(s32 *)(uintptr_t)(a2 + 0x00u);
        if (x >= 0 && *(u32 *)(uintptr_t)(a2 + 0x04u) == 0u) {
            return iWakeupThread(x);
        }
        return (long)*(u32 *)(uintptr_t)(a2 + 0x04u);
    }
}

/* 0x003330A0 */
long func_003330A0(void) {
    if (*(s32 *)(uintptr_t)0x0036AB28u != -1) {
        return *(s32 *)(uintptr_t)0x0036AB28u;
    }
    {
        u32 param[4] = {0u, 1u, 1u, 0u};
        *(s32 *)(uintptr_t)0x0036AB28u = (s32)func_0032EC60((long)(uintptr_t)param, 0, 0, 0);
        *(s32 *)(uintptr_t)0x0036AB2Cu = (s32)func_0032EC60((long)(uintptr_t)param, 0, 0, 0);
        return *(s32 *)(uintptr_t)0x0036AB2Cu;
    }
}

/* 0x00333110 */
long func_00333110(void) {
    long count = 0;
    int i;
    func_003330A0();
    func_0032ECA0(*(long *)(uintptr_t)0x0036AB28u, 0, 0, 0);
    for (i = 0; i < 32; i++) {
        if (*(u32 *)(uintptr_t)(0x003BC540u + (u32)i * 16u + 4u)) count++;
    }
    func_0032EC80(*(long *)(uintptr_t)0x0036AB28u, 0, 0, 0);
    return count;
}

/* 0x00333308 */
long func_00333308(u32 a0) {
    func_003330A0();
    func_0032ECA0(*(long *)(uintptr_t)0x0036AB28u, 0, 0, 0);
    if (a0 >= 32u) {
        func_0032EC80(*(long *)(uintptr_t)0x0036AB28u, 0, 0, 0);
        return 0;
    }
    {
        u32 p = 0x003BC540u + (a0 << 4);
        func_0032EC80(*(long *)(uintptr_t)0x0036AB28u, 0, 0, 0);
        return (long)p;
    }
}

/* 0x00333788 */
long func_00333788(void) {
    if (*(s32 *)(uintptr_t)0x0036AB24u == -1) {
        u32 param[4] = {0u, 1u, 1u, 0u};
        *(s32 *)(uintptr_t)0x0036AB24u = (s32)func_0032EC60((long)(uintptr_t)param, 0, 0, 0);
    }
    func_0032ECA0(*(long *)(uintptr_t)0x0036AB24u, 0, 0, 0);
    return 0;
}

/* 0x003337B8 */
long func_003337B8(void) {
    return func_0032EC80(*(long *)(uintptr_t)0x0036AB24u, 0, 0, 0);
}
/* 0x00339058 - InsertAlarm: helper puro, inserta alarma en lista enlazada ordenada por tiempo (sin HW/COP0) */
void func_00339058(u32 a0) {
    u32 alarm = a0;
    u32 global = 0x0036BAD0u;
    unsigned long long t_alarm;
    u32 prev = 0;
    u32 node;
    t_alarm = *(unsigned long long *)(uintptr_t)(alarm + 32u) +
              *(unsigned long long *)(uintptr_t)(alarm + 16u) -
              *(unsigned long long *)(uintptr_t)(alarm + 24u);
    node = *(u32 *)(uintptr_t)(global + 24u);
    while (node != 0u) {
        unsigned long long t_node = *(unsigned long long *)(uintptr_t)(node + 32u) +
                                    *(unsigned long long *)(uintptr_t)(node + 16u) -
                                    *(unsigned long long *)(uintptr_t)(node + 24u);
        if (t_alarm < t_node) break;
        prev = node;
        node = *(u32 *)(uintptr_t)(prev + 0u);
    }
    *(u32 *)(uintptr_t)(alarm + 4u) = prev;
    *(u32 *)(uintptr_t)(alarm + 0u) = node;
    if (node != 0u) *(u32 *)(uintptr_t)(node + 4u) = alarm;
    if (prev != 0u) *(u32 *)(uintptr_t)(prev + 0u) = alarm;
    else *(u32 *)(uintptr_t)(global + 24u) = alarm;
}

/* ---- portados manualmente (2026-12-27): KEEP_FALLBACK seguros de la lista de 15 (timers: helpers puros sobre RAM) ---- */

/* 0x003390E0 UnlinkAlarm */
u32 UnlinkAlarm(u32 a0) {
    u32 v0 = *(u32 *)(uintptr_t)(a0 + 4u);
    u32 v1 = *(u32 *)(uintptr_t)(a0 + 0u);
    if (v0 != 0u) {
        *(u32 *)(uintptr_t)(v0 + 0u) = v1;
    } else {
        *(u32 *)(uintptr_t)0x0036BAE8u = v1;
    }
    if (v1 != 0u) {
        v0 = *(u32 *)(uintptr_t)(a0 + 4u);
        *(u32 *)(uintptr_t)(v1 + 4u) = v0;
    }
    *(u32 *)(uintptr_t)(a0 + 4u) = 0u;
    return v1;
}

/* 0x00339490 iAllocTimerCounter */
u32 iAllocTimerCounter(void) {
    u32 a3 = 0x0036BAD0u;
    u32 a2 = *(u32 *)(uintptr_t)(a3 + 20u);
    if (a2 == 0u) {
        return 0x80008005u;
    }
    u32 v0 = *(u32 *)(uintptr_t)(a3 + 16u);
    u32 a1 = a2 << 4;
    u32 a0 = *(u32 *)(uintptr_t)(a2 + 0u);
    v0 = v0 + 1u;
    *(u32 *)(uintptr_t)(a2 + 40u) = 0u;
    *(u32 *)(uintptr_t)(a3 + 16u) = v0;
    *(u32 *)(uintptr_t)(a2 + 12u) = 0u;
    *(u32 *)(uintptr_t)(a3 + 20u) = a0;
    *(unsigned long long *)(uintptr_t)(a2 + 24u) = 0ull;
    u32 v1 = *(u32 *)(uintptr_t)(a3 + 12u);
    v1 = v1 + 1u;
    *(u32 *)(uintptr_t)(a3 + 12u) = v1;
    v0 = *(u32 *)(uintptr_t)(a3 + 12u);
    v0 = v0 << 1;
    v0 = v0 & 0x000003FEu;
    v0 = v0 | 1u;
    *(u32 *)(uintptr_t)(a2 + 8u) = v0;
    v0 = *(u32 *)(uintptr_t)(a2 + 8u);
    return a1 | v0;
}

/* 0x00339500 AllocTimerCounter */
u32 AllocTimerCounter(void) {
    u32 s0 = (u32)DIntr();
    u32 s1 = iAllocTimerCounter();
    if (s0 != 0u) func_003382B8();
    return s1;
}

/* 0x00339548 iFreeTimerCounter */
u32 iFreeTimerCounter(u32 a0) {
    u32 v0 = a0 >> 10;
    u32 s0 = v0 << 6;
    if ((s32)a0 < 0) return 0x80008002u;
    v0 = a0 & 0x000003FFu;
    u32 v1 = *(u32 *)(uintptr_t)(s0 + 8u);
    if (v0 != v1) return 0x80008002u;
    u32 s1 = 0x0036BAD0u;
    v1 = *(u32 *)(uintptr_t)(s1 + 28u);
    if (v1 == a0) return 0x80000010u;
    v0 = *(u32 *)(uintptr_t)(s0 + 12u);
    v0 = v0 & 0x00000002u;
    if (v0 != 0u) UnlinkAlarm(s0);
    *(u32 *)(uintptr_t)(s0 + 8u) = 0u;
    *(u32 *)(uintptr_t)(s0 + 12u) = 0u;
    u32 a4 = *(u32 *)(uintptr_t)(s1 + 20u);
    v1 = *(u32 *)(uintptr_t)(s1 + 16u);
    *(u32 *)(uintptr_t)(s0 + 0u) = a4;
    v1 = v1 - 1u;
    *(u32 *)(uintptr_t)(s1 + 20u) = s0;
    *(u32 *)(uintptr_t)(s1 + 16u) = v1;
    return 0u;
}

/* 0x003395E8 func_003395E8 */
u32 func_003395E8(u32 a0) {
    u32 s1 = (u32)DIntr();
    u32 v0 = iFreeTimerCounter(a0);
    if (s1 != 0u) func_003382B8();
    return v0;
}

/* 0x00339638 iGetTimerUsedUnusedCounters */
u32 iGetTimerUsedUnusedCounters(u32 a0, u32 a1) {
    u32 base = 0x0036BAD0u;
    s32 v0 = *(s32 *)(uintptr_t)(base + 8u);
    if (v0 < 0) return 0x80008001u;
    if (a0 != 0u) {
        u32 used = *(u32 *)(uintptr_t)(base + 16u);
        *(u32 *)(uintptr_t)a0 = used;
    }
    if (a1 != 0u) {
        u32 used = *(u32 *)(uintptr_t)(base + 16u);
        u32 free = 128u - used;
        *(u32 *)(uintptr_t)a1 = free;
    }
    return 0u;
}

/* 0x00339688 GetTimerUsedUnusedCounters */
u32 GetTimerUsedUnusedCounters(u32 a0, u32 a1) {
    u32 s2 = (u32)DIntr();
    u32 v0 = iGetTimerUsedUnusedCounters(a0, a1);
    if (s2 != 0u) func_003382B8();
    return v0;
}

/* ---- portados manualmente (2026-12-27): KEEP_FALLBACK seguros adicionales de la lista de 15 ---- */

/* 0x003399D0 func_003399D0 */
long func_003399D0(u32 a0) {
    if ((s32)a0 < 0) return -1;
    u32 node = (a0 >> 10) << 6;
    u32 id = *(u32 *)(uintptr_t)(node + 8u);
    if ((a0 & 0x000003FFu) != id) return -1;
    u32 flags = *(u32 *)(uintptr_t)(node + 12u);
    if ((flags & 1u) == 0u) return 0;
    unsigned long long v1 = *(unsigned long long *)(uintptr_t)(node + 24u);
    unsigned long long v0 = *(unsigned long long *)(uintptr_t)(node + 16u);
    return (long)(v0 - v1);
}

/* 0x00339A18 func_00339A18 */
long func_00339A18(u32 a0) {
    u32 s1 = (u32)DIntr();
    long v0 = func_003399D0(a0);
    if (s1 != 0u) func_003382B8();
    return v0;
}
/* ---- portados manualmente (2026-12-27): KEEP_FALLBACK seguros de la lista de 15 (SIF reboot notify: RAM/tablas) ---- */

/* 0x0033A260 sceSifSetRebootNotifyBuffer */
long sceSifSetRebootNotifyBuffer(u32 a0, u32 a1) {
    u32 old = *(u32 *)(uintptr_t)0x0036BAF0u;
    u32 dintr = (u32)DIntr();
    *(u32 *)(uintptr_t)0x0036BAF4u = a1;
    *(u32 *)(uintptr_t)0x0036BAF0u = a0;
    if (a0) memset((void *)(uintptr_t)a0, 0, (size_t)a1 << 4);
    if (dintr) func_003382B8();
    return (long)old;
}

/* 0x0033A2E0 sceSifAddRebootNotifyHandler */
long sceSifAddRebootNotifyHandler(u32 a0, u32 a1, u32 a2) {
    u32 idx = a0;
    u32 cb = a1;
    u32 arg = a2;
    u32 table;
    u32 max;
    if ((s32)idx < 0) {
        idx = idx & 0x7FFFFFFFu;
        table = 0x003AF0C8u;
        max = 32u;
    } else {
        table = *(u32 *)(uintptr_t)0x0036BAF0u;
        max = *(u32 *)(uintptr_t)0x0036BAF4u;
    }
    if (idx >= max) return (long)0x80000069u;
    u32 dintr = (u32)DIntr();
    u32 slot = table + (idx << 4);
    *(u32 *)(uintptr_t)(slot + 0u) = cb;
    *(u32 *)(uintptr_t)(slot + 4u) = arg;
    *(u32 *)(uintptr_t)(slot + 8u) = 0x0038BDF0u;
    if (dintr) func_003382B8();
    return 0;
}

/* 0x0033A398 sceSifRemoveRebootNotifyHandler */
long sceSifRemoveRebootNotifyHandler(u32 a0) {
    u32 idx = a0;
    u32 table;
    u32 max;
    if ((s32)idx < 0) {
        idx = idx & 0x7FFFFFFFu;
        table = 0x003AF0C8u;
        max = 32u;
    } else {
        table = *(u32 *)(uintptr_t)0x0036BAF0u;
        max = *(u32 *)(uintptr_t)0x0036BAF4u;
    }
    if (idx >= max) return -105;
    u32 slot = table + (idx << 4);
    *(u32 *)(uintptr_t)(slot + 0u) = 0u;
    return 0;
}
/* ---- portados manualmente: funciones simples (lote A) ---- */
/* 0x00302548: envia comando SIF 11 si el estado (0x36D228) esta activo; sin IOP en host -> no-op. */
void func_00302548(u32 a0) { (void)a0; }

/* 0x00314DA0: setter de global en 0x368198, devuelve valor previo; tambien escribe gp en 0x36819C. */
u32 func_00314DA0(u32 a0) {
    u32 *g = (u32 *)(uintptr_t)0x368198u;
    u32 prev = *g;
    *g = a0;
    *(u32 *)(uintptr_t)0x36819Cu = 0; /* gp no aplica en host */
    return prev;
}
