cmake_minimum_required(VERSION 3.21)
project(Aperantosini LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Use the system raylib (MSYS2: pacman -S mingw-w64-x86_64-raylib).
# If it isn't installed, fall back to downloading and building raylib 5.5.
find_package(raylib 5.5 QUIET)
if(NOT raylib_FOUND)
    message(STATUS "System raylib not found - fetching raylib 5.5")
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.5
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/class_implementations/Asteroid.cpp
    src/class_implementations/AstralBody.cpp
    src/class_implementations/CreatorMovement.cpp
    src/class_implementations/Forest.cpp
    src/class_implementations/Lighting.cpp
    src/class_implementations/Planet.cpp
    src/class_implementations/Sky.cpp
    src/class_implementations/Star.cpp
    src/class_implementations/TerrainNoise.cpp
)

# src so main.cpp can say "classes/Planet.hpp", src/classes so the files in
# class_implementations can just say "Planet.hpp".
target_include_directories(${PROJECT_NAME} PRIVATE src src/classes src/third_party)
target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

# Keep the console attached so printf/TraceLog output is visible while developing.
# Flip to TRUE for a windows-only release build.
set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE FALSE)
