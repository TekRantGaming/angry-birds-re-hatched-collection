// Angry Birds Star Wars for PC: the disc's game (it has no title update), recompiled with the ReXGlue SDK v0.12.0.
//
// The collection launcher (TRG Launcher 2.0, ../../src) installs the player's disc into games/ab_starwars, prepares
// the shaders and starts this program with --ab_from_launcher=true.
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
#include "generated/default/ab_starwars_init.h"
#include "paths.h"
#include "settings.h"
#include "shader_prepare.h"
#include "starwars.h"

namespace {

// Exit codes the launchers explain to the player (recomplauncher.json exit_codes).
constexpr rex::i32 kExitNoGameFiles = 4;

std::filesystem::path SettingPath(rex::SettingsRegistry& registry, std::string_view name) {
  auto s = registry.Find(name);
  return s && *s ? std::filesystem::path((*s)->GetText()) : std::filesystem::path();
}

}  // namespace

class AbStarWarsApp : public rex::app::TitleApp {
 public:
  AbStarWarsApp() : TitleApp("ab_starwars", kPPCImageConfig) {}

 protected:
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    ab::HideWindowsFromStart();
    if (auto r = settings.Register(ab::Settings()); !r) return r;
    ab::RegisterAliases(settings);
    ab::ApplyPortableRoot(settings);
    if (auto r = ab::ApplyPortDefaults(settings, AB_TITLE); !r) return r;
    // The game asks for a frame on every vblank, but its main thread spent the frame waiting in the D3D swap while
    // the runtime sent the host GPU many small command lists (one per guest ring buffer section): play ran at 45 to
    // 50 FPS. One submission per frame holds 60 (v0.1.0, 27 Oct 2026).
    if (auto r = settings.SetText(rex::SettingLayer::kTitle, "gpu.d3d12.submit_on_primary_buffer_end", "false"); !r)
      REXLOG_WARN("ABSW: could not set gpu.d3d12.submit_on_primary_buffer_end");
    ab::ApplyDerived(settings);
    absw::ApplyFrameRate(settings);
    absw::SetRegistry(&settings);
    registry_ = &settings;
    return TitleApp::OnConfigure(settings);
  }

  rex::Result<void> OnInit() override {
    if (auto r = TitleApp::OnInit(); !r) return r;
    REXLOG_INFO("ABSW: Angry Birds Star Wars {} (ReXGlue {})", AB_VERSION, "0.12.0");
    const std::filesystem::path game = SettingPath(*registry_, "title.game_root");
    std::error_code ec;
    if (game.empty() || !std::filesystem::exists(game / "default.xex", ec)) {
      Refuse(kExitNoGameFiles, "Game files needed",
             "Angry Birds Star Wars needs your own copy of the game. Start it from the Angry Birds collection's "
             "launcher and install your disc there.");
      return {};
    }
    if (!GetUI().IsHeadless()) ab::StyleAchievementPopUp(GetUI());
    ab::PrepareShaderCache();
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
    REXLOG_WARN("ABSW: {}: {}", heading, body);
    if (!ab::Settings().from_launcher.Get() && !ab::PreparingShaders())
      GetUI().ShowMessage(rex::MessageType::kError, heading, body);
    rex::app::RequestShutdown(code);
  }

  rex::SettingsRegistry* registry_ = nullptr;
  rex::ScopeGuard* achievements_ = nullptr;
};

REX_TITLE_APP(AbStarWarsApp)
