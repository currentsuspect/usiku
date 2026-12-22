cmake_minimum_required(VERSION 3.20)
project(usiku CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -g1")
add_compile_options(-march=native -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers)

# Sound blocks shared with Aestra. They belong to neither project; see that folder's README.
set(AESTRA_SOUND "${CMAKE_SOURCE_DIR}/libs/aestra-sound" CACHE PATH "The shared sound library")

# The car, the road and the sound know nothing about graphics, so the tools can drive without a window.
add_library(usiku_core STATIC src/track.cpp src/car.cpp src/sound.cpp)
target_include_directories(usiku_core PUBLIC src ${AESTRA_SOUND}/include)
set_source_files_properties(src/sound.cpp PROPERTIES COMPILE_OPTIONS "-ffast-math;-fno-finite-math-only")
foreach(tool drive listen track_check)
  add_executable(${tool} tools/${tool}.cpp)
  target_link_libraries(${tool} usiku_core)
endforeach()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
pkg_check_modules(FT REQUIRED IMPORTED_TARGET freetype2)
add_executable(usiku src/main.cpp src/shapes.cpp)
target_link_libraries(usiku usiku_core PkgConfig::SDL3 PkgConfig::FT)
target_compile_definitions(usiku PRIVATE USIKU_ROOT="${CMAKE_SOURCE_DIR}")
