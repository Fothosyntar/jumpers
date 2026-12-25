cmake_minimum_required(VERSION 3.26)
project(untitled C)

set(CMAKE_C_STANDARD 11)

# --- raylib vía FetchContent ---
include(FetchContent)
set(RAYLIB_VERSION 5.5)

FetchContent_Declare(
        raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/${RAYLIB_VERSION}.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
)

set(BUILD_EXAMPLES OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(raylib)

# --- Ejecutable con los dos .c ---
add_executable(untitled Raylib_p.c menu.c)

target_include_directories(untitled PRIVATE ${raylib_SOURCE_DIR}/src)
target_link_libraries(untitled PRIVATE raylib)

# --- Copiar resources/ junto al ejecutable ---
add_custom_command(TARGET untitled POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/resources
        $<TARGET_FILE_DIR:untitled>/resources
)