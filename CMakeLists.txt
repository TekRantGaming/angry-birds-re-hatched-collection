# Angry Birds: The Re-Hatched Collection's launcher (TRG Launcher 2.0, trg-launcher/launcher2): portable, with
# RecompLauncher's --prepare and --play.
cmake_minimum_required(VERSION 3.25)
project(angry_birds_launcher LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)  # the launcher is C++17 (u8string is std::string there)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# The C runtime linked in, so the launcher runs on its own.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(TRG_LAUNCHER_STANDALONE ON CACHE BOOL "" FORCE)
set(TRG_LAUNCHER_BUILD_DEMO OFF CACHE BOOL "" FORCE)
set(TRG_LAUNCHER_2 ON CACHE BOOL "" FORCE)
set(TRG_LAUNCHER2_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
# SDL2 stays inside the launcher: a DLL of our own would be one more unsigned binary for Smart App Control.
set(TRG_LAUNCHER_SDL2_SHARED OFF CACHE BOOL "" FORCE)
# Only the SDL the launcher uses (video, events, game controllers, audio playback).
foreach(_off SDL_HAPTIC SDL_POWER SDL_SENSOR SDL_LOCALE SDL_MISC SDL_RENDER SDL_RENDER_D3D SDL_FILESYSTEM)
  set(${_off} OFF CACHE BOOL "" FORCE)
endforeach()
# Built like ordinary release software, which machine learning antivirus scores compare against: Control Flow Guard
# and CET shadow stacks, a PE checksum, a CodeView debug record naming the PDB (the PDB is not shipped), and
# optimised for size (/O1): an /O2 build was flagged "obfuscated" by one scanner where the /O1 build of the same code
# was clean (Earthworm Jim HD v2.0.0).
if(MSVC)
  add_compile_options(/guard:cf /Zi)
  add_link_options(/guard:cf /CETCOMPAT /RELEASE /DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%_PDB%)
  set(CMAKE_C_FLAGS_RELEASE "/O1 /Ob1 /DNDEBUG" CACHE STRING "" FORCE)
  set(CMAKE_CXX_FLAGS_RELEASE "/O1 /Ob1 /DNDEBUG" CACHE STRING "" FORCE)
endif()
add_subdirectory(third_party/trg-launcher)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" AB_VERSION)
string(STRIP "${AB_VERSION}" AB_VERSION)
string(REPLACE "." "," _commas "${AB_VERSION}")

if(WIN32)
  add_executable(angry_birds_launcher WIN32 src/project.cpp src/launcher.rc src/launcher.manifest)
  # The icon is read by the resource compiler, which does not tell Ninja: a new icon would not be rebuilt in.
  set_source_files_properties(src/launcher.rc PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/icon.ico")
  target_link_libraries(angry_birds_launcher PRIVATE shell32 ole32)  # v0.1.0's Documents folder (project.cpp)
else()
  add_executable(angry_birds_launcher src/project.cpp)
endif()
target_link_libraries(angry_birds_launcher PRIVATE trg::launcher2)
target_compile_definitions(angry_birds_launcher PRIVATE PROJECT_VERSION="${AB_VERSION}"
  PROJECT_VERSION_COMMAS=${_commas},0)
if(MSVC)
  target_compile_options(angry_birds_launcher PRIVATE /W4 /utf-8 /permissive-)
  # A WIN32 program (no console window) that starts at main().
  target_link_options(angry_birds_launcher PRIVATE /ENTRY:mainCRTStartup)
endif()
