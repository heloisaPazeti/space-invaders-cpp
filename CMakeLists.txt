cmake_minimum_required(VERSION 3.16)
project(space_invaders LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Lets editors/LSP servers (clangd) find the include paths and flags.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build optimized by default; use -DCMAKE_BUILD_TYPE=Debug for debugging.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# SDL2 handles only window, input, drawing and audio output.
# All game logic is ours.
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)

# CONFIGURE_DEPENDS makes CMake notice new .cpp files automatically.
file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(${PROJECT_NAME} ${SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE include)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2 SDL2_image::SDL2_image)

# On Windows, SDL2 needs its own "main" wrapper.
if(TARGET SDL2::SDL2main)
    target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2main)
endif()

# Copy the assets folder next to the executable on every build.
# (A custom target with ALL runs each time, so newly added files are picked up.)
# Note: using $<TARGET_FILE_DIR:...> already makes this target depend on the
# executable, so no add_dependencies() is needed (it would create a cycle).
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets
    COMMENT "Copying assets")
