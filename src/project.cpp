// Angry Birds: The Re-Hatched Collection's launcher, a TRG Launcher 2.0 project (trg-launcher/launcher2): everything
// specific to the collection is in this one file. See trg-launcher/launcher2/README.md.
//
// Four games from two discs. Angry Birds Trilogy is one program (ab_trilogy.exe) holding Classic, Seasons and Rio; its
// three tiles share the folder games/ab_trilogy (GameInfo::folder: one disc install, title update, DLC, settings file,
// save and shader cache) and each starts its own game with --abt_start_game (games/ab_trilogy/src/direct_start.cpp).
// Star Wars is ab_starwars.exe.
//
// Portable: the launcher, the games and everything they write stay in the launcher's folder (Windows) or in an
// angry_birds_collection folder beside the AppImage (Linux). Under RecompLauncher everything goes in its data folder
// instead, and its --prepare and --play modes are used (recomplauncher.json).

#include <trg/hub.h>

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#endif


namespace {

namespace fs = std::filesystem;

// Players coming from v0.1.0 (Windows only). v0.1.0's updater installs this release over the v0.1.0 folder: it copies
// the program files beside angry_birds_launcher.exe in the new zip (this launcher) and restarts it; the launcher then
// brings each installed game's program up to this version from packages-v<version>. The installed discs and each
// game's settings file are already where v2 keeps them (games\<folder>). Once, before the launcher starts (never under
// RecompLauncher, whose data folder is its own), for each game folder:
//  - v0.1.0's saves are COPIED in from Documents\<folder> (read only) to games\<folder>\user, when this copy has
//    none of its own;
//  - v0.1.0's runtime files (rexruntime.dll, rexgpu-xenos.dll) go.
// What happened is written to games\<folder>\v0-import.txt. Trilogy then asks for its title update, which v2 is
// built on.
#if defined(_WIN32)
fs::path DocumentsFolder() {
  // Test aid: a stand-in for Documents, so the move can be tested without the real one.
  if (const char* test = std::getenv("AB_TEST_V010_DOCUMENTS"); test && *test) return fs::u8path(test);
  PWSTR docs = nullptr;
  fs::path out;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs)) && docs) out = fs::path(docs);
  CoTaskMemFree(docs);
  return out;
}

// A profile folder (B13EBABEBABEBABE and the like): 16 hex digits.
bool IsProfileFolder(const fs::path& p) {
  const std::string n = p.filename().string();
  if (n.size() != 16 || n == "0000000000000000") return false;
  for (char c : n)
    if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
  return true;
}

bool HasSaves(const fs::path& user) {
  std::error_code ec;
  for (auto it = fs::directory_iterator(user, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
    if (IsProfileFolder(it->path())) return true;
  return false;
}

void MigrateFromV010() {
  if (const char* rl = std::getenv("RECOMPLAUNCHER"); rl && *rl) return;
  wchar_t exe[MAX_PATH];
  if (!GetModuleFileNameW(nullptr, exe, MAX_PATH)) return;
  const fs::path root = fs::path(exe).parent_path(), docs = DocumentsFolder();
  for (const char* folder : {"ab_trilogy", "ab_starwars"}) {
    std::error_code ec;
    const fs::path game = root / "games" / folder, report = game / "v0-import.txt";
    if (fs::exists(report, ec) || !fs::exists(game, ec)) continue;  // done before, or nothing installed yet
    std::string done;
    const fs::path from = docs.empty() ? fs::path() : docs / folder, user = game / "user";
    if (!from.empty() && fs::is_directory(from, ec) && !HasSaves(user)) {
      for (auto it = fs::directory_iterator(from, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        if (!IsProfileFolder(it->path())) continue;  // the profile's saves; not v0.1.0's shader cache
        std::error_code e;
        fs::create_directories(user / it->path().filename(), e);
        fs::copy(it->path(), user / it->path().filename(),
                 fs::copy_options::recursive | fs::copy_options::skip_existing, e);
        done += (e ? "could not copy " : "saves copied from ") + it->path().u8string() + "\n";
      }
    }
    for (const char* f : {"rexruntime.dll", "rexgpu-xenos.dll", "rexruntime.dll.old", "rexgpu-xenos.dll.old"})
      if (fs::remove(game / f, ec)) done += std::string("removed v0.1.0's ") + f + "\n";
    std::ofstream(report) << "Angry Birds: The Re-Hatched Collection " PROJECT_VERSION ": moving in from v0.1.0\n"
                          << (done.empty() ? std::string("nothing from v0.1.0 to move\n") : done);
  }
}
#endif

trg::hub::ProjectConfig AngryBirds() {
  using trg::hub::GameInfo;
  using trg::hub::InstallSource;

  trg::hub::ProjectConfig p;
  p.name = "Angry Birds: The Re-Hatched Collection";
  p.id = "angry_birds";
  p.version = PROJECT_VERSION;  // from CMake (the VERSION file)
  p.home_line = "Classic, Seasons, Rio and Star Wars";
  p.about = "One launcher for four Angry Birds games from the Xbox 360: Angry Birds Classic, Seasons and Rio from "
            "Angry Birds Trilogy, and Angry Birds Star Wars. Each is a native PC recompilation and needs your own "
            "disc.";
  p.made_by = "Rovio with Housemarque (Trilogy, 2012) and Exient (Star Wars, 2013), for Activision";
  p.region = "USA (NTSC)";
  // Home's logo ships beside the launcher (src/logo.png): packed into the exe it raised the antivirus scores.
  p.logo_file = "art/logo.png";

  // Art from each game's SteamGridDB page (https://www.steamgriddb.com/game/<id>): the part of an image's address
  // after https://cdn2.steamgriddb.com/. The most liked of each kind; others on those pages, for swapping:
  //   Classic   grids bf45563e1c0e8847f218b75bc72a62a3.png, 31eeeb84dd7a35b048c071c63eead7e1.png;
  //             heroes 1fd22b5a1bab767b6650d0290cec2e0b.png, 59843bfb2ca080a23bcbbc5278fa6982.png
  //   Seasons   grids ca73fd0a8a9c9263c48e2029e77a4c40.png, ba50580b3b51d85c69fb484502f9c691.png;
  //             heroes ab1ab2e705f17b51638e0f78ce3bdd83.png, fb30d3b7fa58e575c4bf59bb899c314d.jpg
  //   Rio       grids e3479eb78b49041b1ae76cfe93232e59.png, 7a9f1ac9e589b25c03c62d73c601fa0b.png;
  //             heroes f2bd2dc4768de1aadf66b36c31e29e7c.png
  //   Star Wars grids 2093e245fbe93dad5fff155f253813b0.png; heroes e03936e26cd0d5496431ed281e35dacb.png
  // The disc facts come from the images the ports were made with and their default.xex.
  const char* trilogy_iso = "Angry Birds Trilogy (USA, Europe) (En,Fr,De,Es,It).iso";
  GameInfo classic = {
      "ab_classic", "Angry Birds Classic", "ab_trilogy.exe", "AngryBirdsTrilogy", 0x415608E4,
      ImVec4(0.89f, 0.14f, 0.10f, 1.0f), "The original: Poached Eggs and on.", InstallSource::kDisc,
      5256824, "grid/a654ee305bc41e098906b48bf7596a1c.png", "hero/5da361ad62b75317c5c92cc168f95877.png",
      "logo/b20bd2a22c7f0aef29ab5a4cb1934f71.png",
      "0.0.0.2", trilogy_iso, "7,838,695,424 bytes", "AA9F23082753DCF7FA7A43C1E336BA0FB898F03B",
      "4B32990FFCE22F1DA3064D3AEB89C59A", "278C93DE", "1A15DA04", "about 1.3 GB"};
  classic.folder = "ab_trilogy";
  // The port is built on Title Update 2 (games/ab_trilogy/ab_trilogy_manifest.toml), so Play waits for it.
  classic.title_update.name = "Title Update 2";
  classic.title_update.version = "0.0.2.2";
  classic.title_update.required = true;
  classic.title_update.note = "The port is built on this update, so the game needs it.";
  classic.title_update.copy_name = "TU_10LC274_0000008000000.00000000000G2";
  classic.title_update.copy_size = "4,104,192 bytes";
  classic.title_update.copy_sha1 = "20E00E11E8894A981F752AA10B331F4F106B9397";
  // Both packs add episodes to more than one of the three games (checked 3 Dec 2026).
  classic.dlc = {
      trg::hub::DlcInfo{"anger_management", "Anger Management", "Anger Management",
                        "C2182949630398901A867FF2368C26EAB40FB82341", false,
                        "Extra episodes for the Trilogy's games."},
      trg::hub::DlcInfo{"fowl_tempered", "Fowl Tempered Pack", "Fowl Tempered",
                        "90055EFF8E23C2089DC82F835C46985B9ADCE86441", false,
                        "Extra episodes for the Trilogy's games."},
  };
  classic.console_frame_rate = 60;
  // Shaders are built on the player's PC: the game plays a short walk through its menus and into a first level,
  // hidden and muted, with a throwaway save folder (games/shared/src/shader_prepare.cpp), then writes a manifest the
  // launcher checks before every Play. Once per program: the three tiles share it.
  classic.prepares_shaders = true;
  classic.verifies_shaders = true;
  classic.shader_args = {"--app.user_root={dir}/cache/shader-warmup", "--ui.fullscreen=false",
                         "--ui.window_width=640", "--ui.window_height=360"};
  classic.launch_args = "--abt_start_game=classic";
  // The frame counter (games/shared/src/frame_counter.cpp), in place of v0.1.0's F3 overlay. Shared by the program's
  // tiles, as its settings file is.
  const trg::hub::ExtraSection frame_counter{
      "Display", nullptr,
      {trg::hub::ExtraToggle{"Frame counter", "Shows the game's frame rate in the corner. F3 shows and hides it while "
                             "you play.", "show_fps", false}}};
  classic.extra_sections = {frame_counter};
  // native_heights stays at its default (720): Trilogy does draw at 1080p itself in a 1080p video mode, but there its
  // menus run at about 49 FPS, while 720p times the draw scale holds 60 at 1440p and 4K too (28 Oct 2026).
  GameInfo seasons = classic;
  seasons.id = "ab_seasons";
  seasons.title = "Angry Birds Seasons";
  seasons.accent = ImVec4(0.95f, 0.55f, 0.10f, 1.0f);
  seasons.tagline = "A year of holidays, from Trick or Treat on.";
  seasons.steamgriddb_id = 5256825;
  seasons.art_grid = "grid/b079d4eaa47388a928f09ede6aa04b6b.png";
  seasons.art_hero = "hero/a8de839ca3b50ef2eac03640ccf56afd.png";
  seasons.art_logo = "logo/54b1d475ba3398d7bfd516304215d53d.png";
  seasons.launch_args = "--abt_start_game=seasons";
  GameInfo rio = classic;
  rio.id = "ab_rio";
  rio.title = "Angry Birds Rio";
  rio.accent = ImVec4(0.15f, 0.55f, 0.85f, 1.0f);
  rio.tagline = "Free the caged birds of Rio.";
  rio.steamgriddb_id = 5258598;
  rio.art_grid = "grid/98d757b427efcfc1420b1aca6af8a006.png";
  rio.art_hero = "hero/5732c8f48b699d91047d62ad16125a72.png";
  rio.art_logo = "logo/564ed2dbdd6f0567500e8a1b7981f28b.png";
  rio.launch_args = "--abt_start_game=rio";
  GameInfo star_wars = {
      "ab_starwars", "Angry Birds Star Wars", "ab_starwars.exe", "AngryBirdsStarWars", 0x41560901,
      ImVec4(0.95f, 0.75f, 0.15f, 1.0f), "A long time ago, in a galaxy of pigs.", InstallSource::kDisc,
      34986, "grid/e6e7f1b78581818a296d2078d51d497b.png", "hero/7ce1b2bc1baf1b4ea2027e15fc2ed397.jpg",
      "logo/b578f2a52a0229873fefc2a4b06377fa.png",
      "0.0.0.2", "Angry Birds Star Wars (USA, Europe) (En,Fr,De,Es,It,Pt).iso", "7,838,695,424 bytes",
      "076C847F6CCE7BB536D42937C05CB5EA2D02123A", "DE6427E7EE6B2A3381EA2D708381B6FC", "DAA8E8B0", "116000C4",
      "about 1.3 GB"};
  star_wars.console_frame_rate = 60;
  star_wars.prepares_shaders = true;
  star_wars.verifies_shaders = true;
  star_wars.shader_args = classic.shader_args;
  star_wars.extra_sections = {frame_counter};
  p.games = {classic, seasons, rio, star_wars};

  // Releases: vX for players, packages-vX for the launcher's downloads (launcher2/README.md).
  p.repo = "TekRantGaming/angry-birds-re-hatched-collection";
  p.packages_tag_prefix = "packages-v";
  p.launcher_zip = "AngryBirdsCollection";
  p.launcher_exe = "angry_birds_launcher";  // the name v0.1.0 had: its updater installs this release
  p.linux_data_folder = "angry_birds_collection";

  // The game side (games/shared/src): settings start with ab_, --ab_from_launcher=true turns on return to launcher.
  p.setting_prefix = "ab_";
  p.from_launcher_flag = "--ab_from_launcher=true";
  p.test_background_env = "AB_TEST_BACKGROUND";
  p.release_server_env = "AB_RELEASE_SERVER";
  p.frame_rates = {"30", "60", "90", "120", "0"};  // owner's choice (28 Oct 2026)
  p.features.output_resolution = true;            // one Resolution row: what the game draws at and shows
  p.features.render_quality = false;  // no upscaler modes: SDK v0.12 has no FSR or NIS
  p.features.upscaler = false;        // (present_effect is gone)
  p.features.controller_options = false;
  p.features.keyboard_mouse = false;      // controller only (owner, 28 Oct 2026)
  p.features.achievement_toasts = false;  // the SDK's own achievement pop up...
  p.features.achievement_chime = true;    // ...with the TRG chime (games/shared/src/achievement_chime.cpp)

  p.discord_url = "https://discord.gg/8eakYSvBZS";
  // Add to Steam: the collection's own artwork (tools/make_steam_art.py) ships beside the launcher in steam-art/.
  p.steam_art_base = "steam-art/";

  p.portable = true;
  p.recomplauncher = true;
  return p;
}

}  // namespace

int main(int argc, char** argv) {
#if defined(_WIN32)
  MigrateFromV010();
#endif
  return trg::hub::Run(AngryBirds(), argc, argv);
}
