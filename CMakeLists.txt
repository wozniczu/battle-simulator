cmake_minimum_required(VERSION 3.28)
project(BattleSimulator
  VERSION 2.0.0
  DESCRIPTION "Battle simulator: headless C++17 engine + console and SFML front-ends"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(BATTLESIM_BUILD_GUI   "Build the SFML front-end (downloads SFML via FetchContent)" ON)
option(BATTLESIM_BUILD_TESTS "Build the GoogleTest suite (downloads GoogleTest)" ON)
option(BATTLESIM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# All executables land in <build>/bin (per configuration for multi-config generators).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Shared warning settings for first-party targets.
add_library(battlesim_warnings INTERFACE)
if(MSVC)
  target_compile_options(battlesim_warnings INTERFACE /W4 /permissive- /utf-8)
  if(BATTLESIM_WARNINGS_AS_ERRORS)
    target_compile_options(battlesim_warnings INTERFACE /WX)
  endif()
else()
  target_compile_options(battlesim_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
  if(BATTLESIM_WARNINGS_AS_ERRORS)
    target_compile_options(battlesim_warnings INTERFACE -Werror)
  endif()
endif()

include(FetchContent)

add_subdirectory(engine)
add_subdirectory(apps/cli)

if(BATTLESIM_BUILD_GUI)
  add_subdirectory(apps/gui)
endif()

if(BATTLESIM_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# `cmake --build build --target docs` generates the API documentation (needs Doxygen).
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
  add_custom_target(docs
    COMMAND Doxygen::doxygen "${PROJECT_SOURCE_DIR}/doxy/Doxyfile"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Generating Doxygen documentation into docs/doxygen"
    VERBATIM)
endif()
