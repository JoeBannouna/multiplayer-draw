cmake_minimum_required(VERSION 3.20)
project(myproject C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)  # enables gnu11 (GNU extensions)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.4
)
FetchContent_MakeAvailable(SDL3)

# FetchContent_Declare(
#     HARF_BUZZ
#     GIT_REPOSITORY https://github.com/harfbuzz/harfbuzz.git
#     GIT_TAG 14.2.1
# )
# FetchContent_MakeAvailable(HARF_BUZZ)
# Fetch Harfbuzz and intercept any subproject "find_package" calls
# FetchContent_Declare(
#     HARF_BUZZ
#     GIT_REPOSITORY https://github.com
#     GIT_TAG 14.2.1
#     OVERRIDE_FIND_PACKAGE
# )
# FetchContent_MakeAvailable(HARF_BUZZ)
# 
# # Note: You will also need to fetch FreeType here with OVERRIDE_FIND_PACKAGE 
# # because your logs show SDL3_ttf is failing on FreeType as well.
# 
# # Disable vendoring so it relies on your overrides
# set(SDLTTF_VENDORED OFF CACHE BOOL "" FORCE)

# 2. Tell SDL3_ttf to use its bundled internal third-party libraries
set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    SDL3_TTF
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
    GIT_TAG release-3.2.2
)
FetchContent_MakeAvailable(SDL3_TTF)

# --- Shared compiler flags ---
set(COMMON_FLAGS
    -Wall -Wextra -Werror -O2
)

# --- Sanitizer build type ---
# Use: cmake -B build -DSANITIZE=ON
option(SANITIZE "Enable AddressSanitizer and UBSan" OFF)
if(SANITIZE)
    list(APPEND COMMON_FLAGS -fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

# --- Client ---
add_executable(client client/main.c)
target_compile_options(client PRIVATE ${COMMON_FLAGS})
target_link_libraries(client PRIVATE SDL3::SDL3 SDL3_ttf::SDL3_ttf m pthread)

# --- Server ---
add_executable(server server/app.c)
target_compile_options(server PRIVATE ${COMMON_FLAGS})
target_link_libraries(server PRIVATE m pthread)

# --- Tests ----
add_executable(test tests/test.c)
target_compile_options(test PRIVATE ${COMMON_FLAGS})
target_sources(test
    PRIVATE "$<$<CONFIG:Debug>:${CMAKE_CURRENT_SOURCE_DIR}/core/*.c>"
)
