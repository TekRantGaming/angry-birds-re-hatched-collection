// The collection's own settings (scope "ab", shared by both games) and its defaults for SDK settings.
//
// The collection launcher (TRG Launcher 2.0) writes each game's settings file as flat keys from before SDK v0.11
// (ab_frame_rate, resolution_scale, swap_post_effect, ...), as v0.1.0 did. RegisterAliases maps each of them to its
// v0.12 name, so the launcher, the settings files players already have and the game agree.

#pragma once

#include <string>

#include <rex/setting.h>
#include <rex/settings_registry.h>
#include <rex/types.h>

namespace ab {

class AbSettings : public rex::SettingOwner {
 public:
  AbSettings() : SettingOwner("ab") {}

  // The launcher contract (TRG Launcher 2.0, setting_prefix "ab_").
  REX_SETTING(bool, from_launcher, false, "Started by the launcher", rex::kNoSave);
  REX_SETTING(bool, prepare_shaders, false, "Build the shader cache, then exit", rex::kNoSave);
  REX_SETTING(std::string, shader_progress, "", "Where the shader screen reads progress from", rex::kNoSave);

  // Gameplay and display.
  REX_SETTING(i32, frame_rate, 60, "Frame rate: 30, 60, 90, 120, or 0 for no limit", rex::Range{0, 1000});
  REX_SETTING(bool, skip_intros, true, "Skip the logos and intro movies at startup");
  REX_SETTING(bool, show_fps, false, "Frame counter in the corner (F3 shows and hides it)");

  // Achievement pop ups: the SDK draws them; the chime is the collection's.
  REX_SETTING(bool, achievement_sound, true, "Play the achievement sound");
  REX_SETTING(i32, achievement_volume, 80, "Achievement sound volume in percent", rex::Range{0, 100});

  // The launcher writes a single draw scale; the SDK has one per axis.
  REX_SETTING(i32, resolution_scale, 0, "Draw scale from 720p for both axes (0 keeps the SDK's)", rex::Range{0, 8});
};

AbSettings& Settings();

// Old flat names (the launcher's and SDK v0.10's) for the v0.12 settings.
void RegisterAliases(rex::SettingsRegistry& registry);

// The collection's defaults, written at the title layer so the settings file and the command line still win.
// `title` is the window's title.
rex::Result<void> ApplyPortDefaults(rex::SettingsRegistry& registry, const char* title);

// Values derived from the settings file once it is read (the draw scale, the frame rate's guest refresh rate).
void ApplyDerived(rex::SettingsRegistry& registry);

}  // namespace ab
