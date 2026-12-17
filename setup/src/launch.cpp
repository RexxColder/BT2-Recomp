#include "launch.h"
#include "win_compat.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

static int file_ok(const char *path)
{
    bt2_stat_t st;
    if (path == NULL || path[0] == '\0' || bt2_stat_path(path, &st) != 0 || !BT2_S_ISREG(st.st_mode) ||
        st.st_size <= 0) {
        return 0;
    }
#ifndef _WIN32
    if (access(path, X_OK) != 0) {
        return 0;
    }
#endif
    return 1;
}

int bt2_find_game(const char *root, char *out, size_t outsz)
{
    const char *env = getenv("BT2_GAME");
    char candidates[16][4096];
    int i, n = 0;

    if (env != NULL && env[0] != '\0') {
        snprintf(candidates[n++], 4096, "%s", env);
    }
#ifdef _WIN32
    if (root != NULL && root[0] != '\0') {
        snprintf(candidates[n++], 4096, "%s/bt2full.exe", root); /* producto Windows: el juego al lado del setup */
        snprintf(candidates[n++], 4096, "%s/port/build/win/full/bt2full.exe", root);
    }
    snprintf(candidates[n++], 4096, "port/build/win/full/bt2full.exe");
#else
    if (root != NULL && root[0] != '\0') {
        snprintf(candidates[n++], 4096, "%s/BT2", root); /* producto Linux: el juego al lado del setup */
        snprintf(candidates[n++], 4096, "%s/port/build/full/bt2full", root);
        snprintf(candidates[n++], 4096, "%s/../BT2-test/bin/bt2", root);
        snprintf(candidates[n++], 4096, "%s/BT2-test/bin/bt2", root);
        snprintf(candidates[n++], 4096, "%s/bt2full", root);
        snprintf(candidates[n++], 4096, "%s/bt2", root);
    }
    snprintf(candidates[n++], 4096, "port/build/full/bt2full");
#endif
    for (i = 0; i < n; i++) {
        if (file_ok(candidates[i])) {
            if (bt2_realpath(candidates[i], out, outsz) == 0) {
                return 1;
            }
            snprintf(out, outsz, "%s", candidates[i]);
            return 1;
        }
    }
    return 0;
}

#ifdef _WIN32
/* CreateProcess espera rutas con '\' en el ejecutable y el directorio de trabajo. */
static void to_backslashes(const char *in, char *out, size_t outsz)
{
    size_t i;
    for (i = 0; in[i] != '\0' && i + 1 < outsz; i++) {
        out[i] = in[i] == '/' ? '\\' : in[i];
    }
    out[i] = '\0';
}
#endif

int bt2_launch_game(const char *root, const char *dest, char *err, size_t errsz)
{
    char game[4096];
    char data[4096];
    char elf[4096];
    char absdest[4096];
    char workdir[4096];
#ifdef _WIN32
    char game_arg[4096];
#endif
    const char *args[2];
    SDL_PropertiesID props;
    SDL_Environment *env;
    SDL_Process *proc;

    if (!bt2_find_game(root, game, sizeof(game))) {
        snprintf(err, errsz,
                 "No encontré el binario del juego. Compilá el port (bt2full / bt2full.exe) o definí BT2_GAME.");
        return -1;
    }
    if (dest == NULL || dest[0] == '\0') {
        snprintf(err, errsz, "No hay carpeta de datos para el juego.");
        return -1;
    }
    if (bt2_realpath(dest, absdest, sizeof(absdest)) != 0) {
        snprintf(err, errsz, "La carpeta de datos no existe: %s", dest);
        return -1;
    }
    snprintf(data, sizeof(data), "%s", absdest);
    if (snprintf(elf, sizeof(elf), "%s/SLUS_214.41", absdest) >= (int)sizeof(elf)) {
        snprintf(err, errsz, "La ruta de los datos es demasiado larga.");
        return -1;
    }
    {
        bt2_stat_t st;
        if (bt2_stat_path(elf, &st) != 0 || !BT2_S_ISREG(st.st_mode)) {
            snprintf(err, errsz, "Faltan los datos del juego en %s (no está SLUS_214.41).", absdest);
            return -1;
        }
    }
#ifdef _WIN32
    to_backslashes(game, game_arg, sizeof(game_arg));
    to_backslashes(root != NULL && root[0] != '\0' ? root : ".", workdir, sizeof(workdir));
    args[0] = game_arg;
#else
    snprintf(workdir, sizeof(workdir), "%s", root != NULL && root[0] != '\0' ? root : ".");
    args[0] = game;
#endif
    args[1] = NULL;
    props = SDL_CreateProperties();
    if (props == 0) {
        snprintf(err, errsz, "SDL: %s", SDL_GetError());
        return -1;
    }
    env = SDL_CreateEnvironment(true);
    if (env == NULL) {
        SDL_DestroyProperties(props);
        snprintf(err, errsz, "SDL: %s", SDL_GetError());
        return -1;
    }
    SDL_SetEnvironmentVariable(env, "BT2_DATA", data, true);
    SDL_SetEnvironmentVariable(env, "BT2_ELF", elf, true);
    SDL_UnsetEnvironmentVariable(env, "BT2_DEMO");
    SDL_UnsetEnvironmentVariable(env, "BT2_REPLAY");
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, env);
    SDL_SetStringProperty(props, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, workdir);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_INHERITED);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_INHERITED);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
    proc = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    SDL_DestroyEnvironment(env);
    if (proc == NULL) {
        snprintf(err, errsz, "No se pudo lanzar el juego: %s", SDL_GetError());
        return -1;
    }
    SDL_DestroyProcess(proc); /* en segundo plano: sigue solo aunque se cierre el setup */
    return 0;
}
