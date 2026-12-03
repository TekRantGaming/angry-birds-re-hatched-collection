# Angry Birds Trilogy (Classic, Seasons and Rio): the disc's game with its Title Update 2, recompiled by the ReXGlue
# SDK v0.12. The collection launcher (../../src) installs the player's disc, title update and DLC and starts this
# program.

cmake_minimum_required(VERSION 3.25)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/../../VERSION" AB_VERSION)
string(STRIP "${AB_VERSION}" AB_VERSION)
project(ab_trilogy VERSION ${AB_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(rexglue 0.12.0 REQUIRED CONFIG)
rexglue_project(ab_trilogy OUTPUT_DIR generated/default)

include(../shared/shared.cmake)
ab_game(ab_trilogy
  TAG "ABT"
  TITLE "Angry Birds Trilogy"
  TITLE_ID "415608E4"
  SOURCES
    src/hooks_input.cpp
    src/frame_rate.cpp
    src/skip_intros.cpp
    src/direct_start.cpp
    src/warmup.cpp
)
