// Angry Birds Trilogy (Classic, Seasons and Rio) for PC: the disc's game with its Title Update 2 (0.0.2.2),
// recompiled with the ReXGlue SDK v0.12.0.
//
// The collection launcher (TRG Launcher 2.0, ../../src) installs the player's disc, title update and DLC into
// games/ab_trilogy, prepares the shaders and starts this program with
//   --ab_from_launcher=true --abt_start_game=classic|seasons|rio
// It also runs on its own: the settings file, saves, logs and shader cache stay in one folder either way (paths.cpp).

#include <filesystem>
#include <string>

#include <rex/app/title_app.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/logger.h>
#include <rex/settings_registry.h>
#include <rex/ui/ui_system.h>

#include "achievement_chime.h"
#include "achievements_export.h"
#include "addons.h"
#include "frame_counter.h"
#include "game_window.h"
#include "generated/default/ab_trilogy_init.h"
#include "paths.h"
#include "settings.h"
#include "shader_prepare.h"
#include "trilogy.h"

namespace {

// Exit codes the launchers explain to the player (recomplauncher.json exit_codes).
constexpr rex::i32 kExitNoTitleUpdate = 3;
constexpr rex::i32 kExitNoGameFiles = 4;

std::filesystem::path SettingPath(rex::SettingsRegistry& registry, std::string_view name) {
  auto s = registry.Find(name);
  return s && *s ? std::filesystem::path((*s)->GetText()) : std::filesystem::path();
}

}  // namespace

class AbTrilogyApp : public rex::app::TitleApp {
 public:
  AbTrilogyApp() : TitleApp("ab_trilogy", kPPCImageConfig) {}

 protected:
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    ab::HideWindowsFromStart();
    if (auto r = settings.Register(ab::Settings()); !r) return r;
    if (auto r = abt::RegisterTrilogySettings(settings); !r) return r;
    ab::RegisterAliases(settings);
    ab::ApplyPortableRoot(settings);
    if (auto r = ab::ApplyPortDefaults(settings, AB_TITLE); !r) return r;
    // The rasterizer ordered views render target path: with the other one the screen stays black after the Rovio
    // logo (v0.1.0).
    if (auto r = settings.SetText(rex::SettingLayer::kTitle, "gpu.d3d12.render_target_path", "rov"); !r)
      REXLOG_WARN("ABT: could not set the render target path");
    ab::ApplyDerived(settings);
    abt::ApplyFrameRate(settings);
    registry_ = &settings;
    return TitleApp::OnConfigure(settings);
  }

  rex::Result<void> OnInit() override {
    // The launcher lays the title update over the game's files (keeping the disc's own aside), so the update: drive
    // the title update's code reads (patch.dat, speech) is the game folder too.
    if (SettingPath(*registry_, "title.update_root").empty()) {
      const std::filesystem::path root = SettingPath(*registry_, "title.game_root");
      if (!root.empty() && ab::HasTitleUpdate(root))
        (void)registry_->SetText(rex::SettingLayer::kTitle, "title.update_root", root.string());
    }
    if (auto r = TitleApp::OnInit(); !r) return r;
    REXLOG_INFO("ABT: Angry Birds Trilogy {} (ReXGlue {}), start: {}", AB_VERSION, "0.12.0",
                abt::Trilogy().start_game.Get().empty() ? std::string("the menu") : abt::Trilogy().start_game.Get());
    const std::filesystem::path game = SettingPath(*registry_, "title.game_root");
    std::error_code ec;
    if (game.empty() || !std::filesystem::exists(game / "default.xex", ec)) {
      Refuse(kExitNoGameFiles, "Game files needed",
             "Angry Birds Trilogy needs your own copy of the game. Start it from the Angry Birds collection's "
             "launcher and install your disc there.");
      return {};
    }
    if (!ab::HasTitleUpdate(game)) {
      Refuse(kExitNoTitleUpdate, "Title update needed",
             "This port is built on Angry Birds Trilogy's Title Update 2 (version 0.0.2.2). Add it in the launcher: "
             "Settings, Add-ons, Title update.");
      return {};
    }
    if (!GetUI().IsHeadless()) ab::StyleAchievementPopUp(GetUI());
    ab::PrepareShaderCache();
    ab::MountInstalledDlc(game);
    if (ab::PreparingShaders()) {
      (void)registry_->SetText("apu.mute", "true");  // the shader screen is silent
      ab::BeginShaderPreparation();
    } else {
      ab::BringWindowForward(GetUI());
      if (!GetUI().IsHeadless()) ab::AddFrameCounter(GetUI(), *registry_);
    }
    return {};
  }

  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    // Never released: the achievement manager goes with the title and drops its callbacks then.
    if (!achievements_) achievements_ = new rex::ScopeGuard(ab::ListenForAchievements(title.GetAchievementManager()));
    ab::ExportAchievements(title, SettingPath(*registry_, "title.game_root"));  // for the launcher's list
    return TitleApp::OnTitleLaunch(title);
  }

  // After the renderer has closed its shader store: the manifest the launcher checks (shader_prepare.cpp).
  void OnRelease() override {
    TitleApp::OnRelease();
    ab::FinishShaderCache();
  }

 private:
  void Refuse(rex::i32 code, std::string_view heading, std::string_view body) {
    REXLOG_WARN("ABT: {}: {}", heading, body);
    if (!ab::Settings().from_launcher.Get() && !ab::PreparingShaders())
      GetUI().ShowMessage(rex::MessageType::kError, heading, body);
    rex::app::RequestShutdown(code);
  }

  rex::SettingsRegistry* registry_ = nullptr;
  rex::ScopeGuard* achievements_ = nullptr;
};

REX_TITLE_APP(AbTrilogyApp)
