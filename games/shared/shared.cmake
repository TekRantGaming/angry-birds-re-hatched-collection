# The parts both games share (games/shared/src) and how each game's program is put together.
#
#   ab_game(<name> TAG <log tag> TITLE <window title> TITLE_ID <8 hex digits> SOURCES <the game's own sources>)
#
# <name> is the program and the ReXGlue app name (ab_trilogy, ab_starwars): its settings file is <name>.toml and the
# collection launcher keeps it in games/<name>. The game's src/main.cpp and src/game.rc go on the executable.

set(AB_SHARED_DIR "${CMAKE_CURRENT_LIST_DIR}/src")

function(ab_game name)
  cmake_parse_arguments(G "" "TAG;TITLE;TITLE_ID" "SOURCES" ${ARGN})
  add_library(${name}_common OBJECT
    ${G_SOURCES}
    ${AB_SHARED_DIR}/settings.cpp
    ${AB_SHARED_DIR}/paths.cpp
    ${AB_SHARED_DIR}/launcher_link.cpp
    ${AB_SHARED_DIR}/shader_prepare.cpp
    ${AB_SHARED_DIR}/addons.cpp
    ${AB_SHARED_DIR}/achievement_chime.cpp
    ${AB_SHARED_DIR}/achievements_export.cpp
    ${AB_SHARED_DIR}/game_window.cpp
    ${AB_SHARED_DIR}/frame_counter.cpp
  )
  rexglue_setup_host_library(${name}_common)
  target_include_directories(${name}_common PRIVATE ${AB_SHARED_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/src)
  # SDL3 is the SDK's own (SDL3.dll / libSDL3.so ship with it): the chime's sound on Linux, hiding the warm-up's
  # window (shader_prepare.cpp).
  if(TARGET SDL3::SDL3-shared)
    target_link_libraries(${name}_common PRIVATE SDL3::SDL3-shared)
  elseif(TARGET SDL3::SDL3)
    target_link_libraries(${name}_common PRIVATE SDL3::SDL3)
  else()
    message(FATAL_ERROR "The SDK's SDL3 target is missing")
  endif()
  if(WIN32)
    target_link_libraries(${name}_common PRIVATE comctl32)  # the warm-up's window subclass (shader_prepare.cpp)
  endif()
  set(_defs
    AB_GAME_ID="${name}"
    AB_TAG="${G_TAG}"
    AB_TITLE="${G_TITLE}"
    AB_TITLE_ID="${G_TITLE_ID}"
    AB_VERSION="${PROJECT_VERSION}"
    AB_LINUX_DATA_FOLDER="angry_birds_collection"
    AB_DEV_AIDS=$<CONFIG:RelWithDebInfo>)  # test aids (scripted controller, image dump) in test builds only
  target_compile_definitions(${name}_common PRIVATE ${_defs})

  if(WIN32)
    add_executable(${name} WIN32 src/main.cpp src/game.rc)
  else()
    add_executable(${name} src/main.cpp)
    # Libraries beside the program (the AppImage, the tarball, RecompLauncher's unpacked folder).
    set_target_properties(${name} PROPERTIES BUILD_RPATH "$ORIGIN;$ORIGIN/lib" INSTALL_RPATH "$ORIGIN;$ORIGIN/lib")
  endif()
  rexglue_setup_target(${name})
  target_link_libraries(${name} PRIVATE ${name}_common)
  target_include_directories(${name} PRIVATE ${AB_SHARED_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(${name} PRIVATE ${_defs})
  if(WIN32)
    string(REPLACE "." "," _commas "${PROJECT_VERSION}")
    set_source_files_properties(src/game.rc PROPERTIES COMPILE_DEFINITIONS "AB_VERSION_COMMAS=${_commas},0;AB_VERSION=\"${PROJECT_VERSION}\"")
    # UTF-8 as the program's code page (src/<name>.manifest), and a linker map for decoding crash reports.
    target_link_options(${name} PRIVATE "LINKER:/MANIFEST:EMBED" "LINKER:/MANIFESTUAC:NO"
                        "LINKER:/MANIFESTINPUT:${CMAKE_CURRENT_SOURCE_DIR}/src/${name}.manifest" "LINKER:/MAP")
  endif()
endfunction()
