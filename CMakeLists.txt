cmake_minimum_required(VERSION 3.20)
project(usiku CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -g1")
add_compile_options(-Wall -Wextra -Wno-missing-field-initializers)

# Released builds must run on any 64-bit PC, so tuning for this exact machine is a choice, not a default.
option(USIKU_NATIVE "Tune for the machine that builds it" OFF)
option(USIKU_WERROR "Treat warnings as errors" OFF)
option(USIKU_GAME "Build the game itself; the simulation and its tests need no graphics" ON)
if(USIKU_NATIVE)
  add_compile_options(-march=native)
endif()
if(USIKU_WERROR)
  add_compile_options(-Werror)
endif()

find_package(Threads REQUIRED)

# The car, the world and the sound know nothing about graphics, so tests can drive without a window.
add_library(usiku_core STATIC src/world/world.cpp src/world/heights.cpp src/world/route.cpp
  src/world/scatter.cpp src/sim/car.cpp src/sim/traffic.cpp src/sim/folk.cpp src/sim/fight.cpp src/sim/minds.cpp src/audio/sound.cpp src/audio/foley.cpp
  src/game/career.cpp src/game/events.cpp src/game/race.cpp
  src/game/game.cpp src/game/places.cpp src/game/guide.cpp src/game/foot.cpp src/game/jobs.cpp)
target_include_directories(usiku_core PUBLIC src libs/aestra-sound/include)
target_link_libraries(usiku_core PUBLIC Threads::Threads)
set_source_files_properties(src/audio/sound.cpp src/audio/foley.cpp PROPERTIES COMPILE_OPTIONS "-ffast-math;-fno-finite-math-only")
# Making the land's shapes needs no graphics card either, so it is tested with the rest.
add_library(usiku_shapes STATIC src/render/shapes.cpp src/render/carshape.cpp src/render/buildings.cpp
  src/render/nature.cpp src/render/ground.cpp src/render/stance.cpp src/render/figure.cpp)
target_link_libraries(usiku_shapes PUBLIC usiku_core)
add_executable(tile_check tools/tile_check.cpp)
target_link_libraries(tile_check usiku_shapes)
add_executable(body_check tools/body_check.cpp)
target_link_libraries(body_check usiku_shapes)

foreach(tool drive corners listen world_check race_check guide_check job_check fight_check)
  add_executable(${tool} tools/${tool}.cpp)
  target_link_libraries(${tool} usiku_core)
endforeach()

if(USIKU_GAME)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
  pkg_check_modules(FT REQUIRED IMPORTED_TARGET freetype2)
  add_executable(usiku src/app/main.cpp src/app/hud.cpp src/app/hud_foot.cpp src/app/street.cpp src/app/menu.cpp src/app/icons.cpp src/app/atlas.cpp src/render/scene.cpp
    src/render/effects.cpp src/render/crowd.cpp src/render/tiles.cpp src/render/gpu.cpp src/render/canvas.cpp
    src/render/art.cpp src/render/facades.cpp src/render/logo.cpp)
  target_link_libraries(usiku usiku_shapes PkgConfig::SDL3 PkgConfig::FT)
  target_compile_definitions(usiku PRIVATE USIKU_ROOT="${CMAKE_SOURCE_DIR}")
  add_executable(art_check tools/art_check.cpp src/render/art.cpp src/render/facades.cpp)
  target_include_directories(art_check PRIVATE src)
  target_link_libraries(art_check PkgConfig::FT)
  target_compile_definitions(art_check PRIVATE USIKU_ROOT="${CMAKE_SOURCE_DIR}")
endif()

enable_testing()
add_test(NAME world COMMAND world_check)
foreach(part feel laps town wall)
  add_test(NAME drive_${part} COMMAND drive ${part})
endforeach()
foreach(way 0 1 2)
  add_test(NAME corners_${way} COMMAND corners ${way})
endforeach()
add_test(NAME races COMMAND race_check)
add_test(NAME guide COMMAND guide_check)
add_test(NAME bodies COMMAND body_check)
add_test(NAME jobs COMMAND job_check)
foreach(fight 0 1 2 3)
  add_test(NAME fight_${fight} COMMAND fight_check ${fight})
endforeach()
add_test(NAME tiles COMMAND tile_check)
add_test(NAME sound COMMAND listen ${CMAKE_BINARY_DIR}/listen.wav)
add_test(NAME guard_file_size COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/tools/guards/file_size.cmake)
