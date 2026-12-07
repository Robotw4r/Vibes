cmake_minimum_required(VERSION 3.25)
project(vibes C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu99 -Wall -Wextra")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -ffast-math -march=native")

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
pkg_check_modules(JACK REQUIRED jack)
pkg_check_modules(FFTW3 REQUIRED fftw3)

# Inclure les headers
include_directories(
        ${GTK3_INCLUDE_DIRS}
        ${JACK_INCLUDE_DIRS}
        ${FFTW3_INCLUDE_DIRS}
)

# Ajouter les flags spécifiques à GTK
add_definitions(${GTK3_CFLAGS_OTHER})

# Fichiers sources
set(SOURCES
        src/main.c
        src/model/jack_control.c
        src/model/jack_control.h

        src/frontend/app.c
        src/frontend/app.h

        src/model/fft.c
        src/model/fft.h

        src/frontend/app.h
        src/frontend/app.c
)

add_executable(vibes ${SOURCES})

# Link toutes les libs en une seule commande
target_link_libraries(vibes PRIVATE
        ${GTK3_LIBRARIES}
        ${JACK_LIBRARIES}
        ${FFTW3_LIBRARIES}
        m
)
