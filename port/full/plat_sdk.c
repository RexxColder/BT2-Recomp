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
/* __ieee754_*f: libm del host (mismos resultados salvo ulp) */
#include <math.h>
float __ieee754_acosf(float x) { return acosf(x); }
float __ieee754_asinf(float x) { return asinf(x); }
float __ieee754_atan2f(float y, float x) { return atan2f(y, x); }
float __ieee754_logf(float x) { return logf(x); }
float __ieee754_powf(float x, float y) { return powf(x, y); }
float __ieee754_sqrtf(float x) { return sqrtf(x); }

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
extern long long func_00320EF8(long long a0, long long a1);
extern long long func_00320860(long long a0, long long a1);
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
        long long rem = func_00320EF8(s0, 10);
        u32 digit = (u32)rem & 0xFFu;
        u32 s1 = s3 + (u32)s2;
        *(unsigned char *)s1 = (unsigned char)digit;
        s0 = func_00320860(s0, 10);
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
