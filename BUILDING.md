# Building the collection

One repo holds the launcher and both programs:

| Path | What |
|---|---|
| `src/`, `CMakeLists.txt`, `build.bat` | The launcher (TRG Launcher 2.0 in `third_party/trg-launcher`: Dear ImGui, SDL2, OpenGL) |
| `games/ab_trilogy` | Angry Birds Trilogy: Classic, Seasons and Rio in one program, built on Title Update 2 |
| `games/ab_starwars` | Angry Birds Star Wars |
| `games/shared` | What both games share: settings, portable paths, the launcher link, shader warm-up, DLC, achievements, the frame counter |
| `tools/` | The release script, the Linux scripts, the icon and Add to Steam artwork scripts |
| `docs/steam/` | The Add to Steam artwork, shipped beside the launcher as `steam-art/` |
| `recomplauncher.json` | RecompLauncher's description of the collection (the launcher's `--prepare` and `--play`) |

`third_party/trg-launcher` is TRG Launcher 2.0 with this collection's additions, which keep every other project's
behaviour: games that share one program and disc (`GameInfo::folder`), a game's own arguments for Play
(`GameInfo::launch_args`), one Resolution row (`Features::output_resolution`), the Frame rate row's choices for each
tile (`ProjectConfig::frame_rates`), a controller only project (`Features::keyboard_mouse`), Add to Steam artwork and
Home's logo from files beside the launcher (`steam_art_base`, `ProjectConfig::logo_file`), and RecompLauncher's
`--prepare` and `--play` for several programs at once.

## Requirements

* Windows: Visual Studio 2022 with the C++ tools and its LLVM clang (or Clang 20 in `tools/llvm`), CMake 3.25+,
  Ninja, Python 3 with `pefile` and Pillow.
* The [ReXGlue SDK v0.12.0](https://github.com/rexglue/rexglue-sdk/releases/tag/v0.12.0) release, unpacked to
  `tools/rexglue/win-amd64` (and `tools/rexglue/linux-amd64` for Linux).
* Linux builds: WSL Ubuntu 24.04 (or any Linux) with clang-20, CMake and Ninja, and
  [appimagetool](https://github.com/AppImage/appimagetool/releases) for the AppImage.

## The launcher

```
build.bat
```

Output: `build/angry_birds_launcher.exe`, built for size (`/O1`) with Control Flow Guard and CET. Its icon
(`src/icon.ico`, made by `tools/make_ico.py`) holds bitmaps only, and Home's logo ships beside it as `art/logo.png`:
nothing packed into the exe looks like compressed data to antivirus scores. `tools/check_exe.py` checks it.

## A game

Each game needs code generated from your own disc (never committed: it is derived from the game):

1. Extract the disc image into `games/<game>/assets` (the folder that holds `default.xex`), for example with
   `python games/<game>/tools/xiso_extract.py <image.iso> games/<game>/assets`.
2. Trilogy only: put Title Update 2's `default.xexp` beside `default.xex` (`python tools/stfs_extract.py` on the
   update's `TU_10LC274_0000008000000.00000000000G2`). The program is built from the updated code.
3. Run the codegen: `tools\rexglue\win-amd64\bin\rexglue.exe codegen <game>_manifest.toml` in `games/<game>`.
4. Build: `games/<game>/build.bat <short>-release`, where short is `abt` (Trilogy) or `absw` (Star Wars).

Output: `games/<game>/out/build/<short>-release/<game>.exe` and the SDK's modules beside it.

## The folder players get

```
angry_birds_launcher.exe       the launcher (portable: everything it writes stays in this folder)
recomplauncher.json
art/logo.png                   Home's logo
steam-art/                     cover.png, wide.png, hero.png, logo.png, icon.png (from docs/steam)
licenses/
games/ab_trilogy/              ab_trilogy.exe, SDL3.dll and the SDK's rex*.dll modules, licenses/
games/ab_starwars/             ab_starwars.exe, SDL3.dll and the SDK's rex*.dll modules, licenses/
```

Each folder also holds the Visual C++ runtime DLLs and its update list (`update-files.txt`). The launcher installs
each disc into `games/<game>/game` (Trilogy's title update over it, the originals kept aside), the DLC into
`games/<game>/addons`, and keeps each game's settings in `games/<game>/<game>.toml`, its saves in
`games/<game>/user` and its shader cache in `games/<game>/cache`. No game files are ever in a release.

## Releases

1. Set `VERSION`, then build both games' release presets and the launcher.
2. `tools\make_release.ps1 -Version X -Earlier <previous>` writes `dist\vX`: the players' zip
   `AngryBirdsCollection-vX-windows-x64.zip` for the release tagged `vX`, and in `packages\` the launcher's downloads
   (its own update and `AngryBirdsTrilogy-` and `AngryBirdsStarWars-vX-windows-x64.zip`) for the release tagged
   `packages-vX`, with `SHA256SUMS.txt` in each. `-Earlier` retires files the previous version shipped and this one
   does not (`-EarlierDir` when its packages are not in `dist`).
3. Linux, in WSL: `tools/linux/build_linux.sh`, then `tools/linux/build_appimage.sh X <appimagetool> <dist>`, which
   adds the AppImage and `.tar.xz` to both release folders and writes both `SHA256SUMS.txt` again.
4. Publish `packages-vX` first (never marked latest), then `vX` as latest.

## Developer aids

Release builds leave them out; the RelWithDebInfo presets (`abt-relwithdebinfo`, `absw-relwithdebinfo`) build them
(`AB_DEV_AIDS`). `AB_DEV_PAD` then plays a scripted controller ("seconds:button;..."), and `AB_TEST_BACKGROUND=1`
keeps a test run's window from taking the screen. The launcher's `--screenshot`, `--view`, `--test-install` and
`AB_RELEASE_SERVER` are for tests too. Trilogy's `tools/luadis.py` lists the game's Lua menu scripts and
`tools/find_lua_regs.py` maps their Lua functions to the game's code.
