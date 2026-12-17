/*
 * Envoltorios sysv_abi para las funciones de libc que PS2Recomp/el relleno llama por la direccion PS2
 * (tabla full_funcs: memset, memcpy, atanf...). En Windows el C del juego y el puente del relleno usan la ABI
 * System V; la libc de mingw (UCRT) usa ms_abi. Un wrapper sysv_abi recibe los argumentos en registros SysV y llama
 * a la funcion importada con la ABI de Microsoft. (En Linux los bt2l_* de stubs.c ya son SysV y esto no se compila.)
 */
#if defined(_WIN32)
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BT2_SYSV __attribute__((sysv_abi))

BT2_SYSV void *bt2l_memset(void *d, int c, size_t n) { return memset(d, c, n); }
BT2_SYSV void *bt2l_memcpy(void *d, const void *s, size_t n) { return memcpy(d, s, n); }
BT2_SYSV void *bt2l_memmove(void *d, const void *s, size_t n) { return memmove(d, s, n); }
BT2_SYSV void *bt2l_memchr(const void *s, int c, size_t n) { return memchr(s, c, n); }
BT2_SYSV int bt2l_memcmp(const void *a, const void *b, size_t n) { return memcmp(a, b, n); }
BT2_SYSV size_t bt2l_strlen(const char *s) { return strlen(s); }
BT2_SYSV int bt2l_strcmp(const char *a, const char *b) { return strcmp(a, b); }
BT2_SYSV int bt2l_strncmp(const char *a, const char *b, size_t n) { return strncmp(a, b, n); }
BT2_SYSV int bt2l_strcasecmp(const char *a, const char *b) {
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (;; x++, y++) {
        int cx = (*x >= 'A' && *x <= 'Z') ? *x + 32 : *x;
        int cy = (*y >= 'A' && *y <= 'Z') ? *y + 32 : *y;
        if (cx != cy) return cx - cy;
        if (!cx) return 0;
    }
}
BT2_SYSV char *bt2l_strcpy(char *d, const char *s) { return strcpy(d, s); }
BT2_SYSV char *bt2l_strncpy(char *d, const char *s, size_t n) { return strncpy(d, s, n); }
BT2_SYSV char *bt2l_strcat(char *d, const char *s) { return strcat(d, s); }
BT2_SYSV char *bt2l_strncat(char *d, const char *s, size_t n) { return strncat(d, s, n); }
BT2_SYSV char *bt2l_strstr(const char *h, const char *n) { return strstr(h, n); }
BT2_SYSV int bt2l_atoi(const char *s) { return atoi(s); }
BT2_SYSV int bt2l_rand(void) { return rand(); }
BT2_SYSV float bt2l_atanf(float x) { return atanf(x); }
BT2_SYSV float bt2l_ceilf(float x) { return ceilf(x); }
BT2_SYSV float bt2l_cosf(float x) { return cosf(x); }
BT2_SYSV float bt2l_sinf(float x) { return sinf(x); }
BT2_SYSV float bt2l_tanf(float x) { return tanf(x); }
BT2_SYSV int bt2l_ungetc(int c, FILE *f) { return ungetc(c, f); }
#endif
