cmake_minimum_required(VERSION 3.16)
project(bt2-setup LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de build" FORCE)
endif()

find_package(Threads REQUIRED)

if(WIN32)
    # Cruce mingw-w64: SDL3 sale de scripts/win_deps.sh (port/build/win/SDL3).
    if(NOT BT2_SDL3_WIN_DIR)
        set(BT2_SDL3_WIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../port/build/win/SDL3")
    endif()
    if(NOT EXISTS "${BT2_SDL3_WIN_DIR}/include/SDL3/SDL.h" OR NOT EXISTS "${BT2_SDL3_WIN_DIR}/lib/libSDL3.dll.a")
        message(FATAL_ERROR "No está SDL3 para Windows en ${BT2_SDL3_WIN_DIR}: corré scripts/win_deps.sh")
    endif()
    add_library(bt2_sdl3 SHARED IMPORTED)
    set_target_properties(bt2_sdl3 PROPERTIES
        IMPORTED_LOCATION "${BT2_SDL3_WIN_DIR}/bin/SDL3.dll"
        IMPORTED_IMPLIB "${BT2_SDL3_WIN_DIR}/lib/libSDL3.dll.a"
        INTERFACE_INCLUDE_DIRECTORIES "${BT2_SDL3_WIN_DIR}/include")
    set(BT2_SDL3_TARGET bt2_sdl3)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
    set(BT2_SDL3_TARGET PkgConfig::SDL3)
endif()

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../port/third_party/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    message(FATAL_ERROR "No está Dear ImGui en ${IMGUI_DIR} (se usa el vendorizado del repo).")
endif()

set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/imgui_impl_opengl3.cpp
)
set_source_files_properties(${IMGUI_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
# snprintf trunca a propósito los mensajes que incluyen rutas largas; el warning es un falso positivo.
set_source_files_properties(src/install.c PROPERTIES COMPILE_OPTIONS "-Wno-format-truncation")

add_executable(bt2-setup
    src/main.cpp
    src/gui.cpp
    src/paths.cpp
    src/launch.cpp
    src/iso.c
    src/sha1.c
    src/install.c
    ${IMGUI_SOURCES}
)

target_include_directories(bt2-setup PRIVATE src ${IMGUI_DIR})
if(WIN32)
    # Subsistema GUI: sin ventana de consola al hacer doble clic; el main adjunta la consola del padre si lo
    # lanzan desde cmd/PowerShell (ver main.cpp). SDL_main.h aporta el WinMain y argv UTF-8.
    set_target_properties(bt2-setup PROPERTIES WIN32_EXECUTABLE TRUE)
    target_compile_definitions(bt2-setup PRIVATE __USE_MINGW_ANSI_STDIO=1 _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_definitions(bt2-setup PRIVATE _FILE_OFFSET_BITS=64 _POSIX_C_SOURCE=200809L)
endif()
target_compile_options(bt2-setup PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(bt2-setup PRIVATE ${BT2_SDL3_TARGET} Threads::Threads ${CMAKE_DL_LIBS})

# El binario queda en setup/build/bt2-setup (el directorio de build es setup/build/).
set_target_properties(bt2-setup PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
install(TARGETS bt2-setup RUNTIME DESTINATION bin)
