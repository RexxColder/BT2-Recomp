#include "paths.h"
#include "win_compat.h"

#include <SDL3/SDL.h>

#include <cctype>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static std::string norm_slashes(std::string s)
{
#ifdef _WIN32
    for (char &c : s) {
        if (c == '\\') {
            c = '/';
        }
    }
#endif
    return s;
}

static std::string trim_trailing_slashes(std::string s)
{
    while (s.size() > 1 && s.back() == '/') {
        s.pop_back();
    }
    return s;
}

static bool is_abs_path(const std::string &p)
{
    if (p.empty()) {
        return false;
    }
    if (p[0] == '/') {
        return true;
    }
#ifdef _WIN32
    if (p.size() >= 2 && std::isalpha((unsigned char)p[0]) && p[1] == ':') {
        return true;
    }
#endif
    return false;
}

static bool is_dir(const std::string &p)
{
    bt2_stat_t st;
    return !p.empty() && bt2_stat_path(p.c_str(), &st) == 0 && BT2_S_ISDIR(st.st_mode);
}

static bool is_file(const std::string &p)
{
    bt2_stat_t st;
    return !p.empty() && bt2_stat_path(p.c_str(), &st) == 0 && BT2_S_ISREG(st.st_mode);
}

std::string bt2_exe_dir()
{
    const char *base = SDL_GetBasePath();
    if (base != nullptr && base[0] != '\0') {
        std::string s = norm_slashes(base);
        if (!s.empty() && s.back() != '/') {
            s += '/';
        }
        return s;
    }
    return "./";
}

std::string bt2_absolute(const std::string &path)
{
    if (path.empty()) {
        return path;
    }
    std::string p = norm_slashes(path);
    if (is_abs_path(p)) {
        return p;
    }
    char *cwd = SDL_GetCurrentDirectory();
    std::string base = cwd != nullptr ? norm_slashes(cwd) + "/" : std::string("./");
    SDL_free(cwd);
    return base + p;
}

std::string bt2_root()
{
    const char *env = getenv("BT2_SETUP_ROOT");
    std::vector<std::string> candidates;

    if (env != nullptr && env[0] != '\0') {
        /* BT2_SETUP_ROOT manda (AppImage: el setup vive en la imagen de sólo lectura y la carpeta del juego es la del
           .AppImage, que fija AppRun). */
        std::string abs = bt2_absolute(env);
        char resolved[PATH_MAX];
        if (bt2_realpath(abs.c_str(), resolved, sizeof(resolved)) == 0) {
            return trim_trailing_slashes(resolved);
        }
        candidates.push_back(abs);
    }
    std::string exe = bt2_exe_dir();
    /* Producto: BT2-setup al lado del juego (BT2/BT2 en Linux; BT2/bt2full.exe en Windows). Esa carpeta es la raíz. */
    {
        char resolved[PATH_MAX];
        if (bt2_realpath(exe.c_str(), resolved, sizeof(resolved)) == 0) {
            std::string r = trim_trailing_slashes(resolved);
            if (is_file(r + "/BT2") || is_file(r + "/bt2full.exe")) {
                return r;
            }
        }
    }
    candidates.push_back(exe);
    candidates.push_back(exe + "..");
    candidates.push_back(exe + "../..");
    candidates.push_back(exe + "../../..");
    if (char *cwd = SDL_GetCurrentDirectory()) {
        std::string c = norm_slashes(cwd);
        SDL_free(cwd);
        candidates.push_back(c);
        candidates.push_back(c + "/..");
    }
    for (const std::string &c : candidates) {
        char resolved[PATH_MAX];
        if (bt2_realpath(c.c_str(), resolved, sizeof(resolved)) != 0) {
            continue;
        }
        std::string r = trim_trailing_slashes(resolved);
        if (is_file(r + "/setup/install.py") || (is_dir(r + "/port/full") && is_file(r + "/README.md"))) {
            return r;
        }
    }
    if (char *cwd = SDL_GetCurrentDirectory()) {
        std::string r = trim_trailing_slashes(norm_slashes(cwd));
        SDL_free(cwd);
        return r;
    }
    return ".";
}
