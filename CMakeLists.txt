cmake_minimum_required(VERSION 3.27)
project(Skelenimator C)

set(CMAKE_C_STANDARD 99)

set(SOURCE
    src/main.c
    src/Math2D.c
    src/Skeleton.c
    src/Renderer.h
    src/RaylibRenderer.c
    src/Interaction.c
    src/Loader.c
    src/Skinning.c
)

add_executable(Skelenimator ${SOURCE})

find_package(raylib REQUIRED)

target_link_libraries(Skelenimator raylib m)