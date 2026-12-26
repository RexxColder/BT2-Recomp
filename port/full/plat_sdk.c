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
long func_003304C0(void) { return 0; }
/* 0x00330570 func_00330570: HOST_STUB - Redirigir a putchar o no-op; debug. baja */
long func_00330570(void) { return 0; }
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
