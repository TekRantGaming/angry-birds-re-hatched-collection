# Angry Birds Star Wars: the disc's game (it has no title update), recompiled by the ReXGlue SDK v0.12. The collection
# launcher (../../src) installs the player's disc and starts this program.

cmake_minimum_required(VERSION 3.25)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/../../VERSION" AB_VERSION)
string(STRIP "${AB_VERSION}" AB_VERSION)
project(ab_starwars VERSION ${AB_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(rexglue 0.12.0 REQUIRED CONFIG)
rexglue_project(ab_starwars OUTPUT_DIR generated/default)

include(../shared/shared.cmake)
ab_game(ab_starwars
  TAG "ABSW"
  TITLE "Angry Birds Star Wars"
  TITLE_ID "41560901"
  SOURCES
    src/hooks_input.cpp
    src/frame_rate.cpp
    src/skip_intros.cpp
    src/no_multiplayer.cpp
    src/live_notices.cpp
    src/guest_exceptions.cpp
    src/xam_quiet.cpp
    src/warmup.cpp
    src/registry.cpp
)
