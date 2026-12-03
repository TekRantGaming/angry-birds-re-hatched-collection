#include "settings.h"

#include <string>
#include <utility>

#include <rex/logging/logger.h>
#include <rex/utility.h>

namespace ab {

AbSettings& Settings() {
  static AbSettings settings;
  return settings;
}

void RegisterAliases(rex::SettingsRegistry& registry) {
  // The collection's own keys, as the launcher writes them (setting_prefix "ab_").
  for (const auto* s : Settings().GetOwnedSettings()) {
    std::string name = s->GetName();  // "ab.frame_rate"
    const auto dot = name.find('.');
    const std::string member = dot == std::string::npos ? name : name.substr(dot + 1);
    registry.AddAlias("ab_" + member, "ab." + member);
  }
  // SDK settings the launcher writes under their pre v0.11 names that v0.12 no longer knows, and v0.1.0's settings
  // that have gone.
  static const std::pair<const char*, const char*> kOld[] = {
      {"resolution_scale", "ab.resolution_scale"},
      {"swap_post_effect", "gpu.xenos.swap_post_effect"},
      {"anisotropic_override", "gpu.anisotropic_override"},
      {"present_letterbox", "gpu.xenos.present_letterbox"},
      {"vsync", "gpu.vsync"},
      {"d3d12_allow_variable_refresh_rate_and_tearing", "gpu.d3d12.allow_tearing"},
      {"vulkan_allow_present_mode_immediate", "gpu.vulkan.allow_present_mode_immediate"},
      {"vulkan_allow_present_mode_mailbox", "gpu.vulkan.allow_present_mode_mailbox"},
      {"vulkan_allow_present_mode_fifo_relaxed", "gpu.vulkan.allow_present_mode_fifo_relaxed"},
      {"license_mask", "kernel.license_mask"},
      {"user_language", "kernel.user_language"},
      {"video_mode_width", "ui.video_mode_width"},
      {"video_mode_height", "ui.video_mode_height"},
      {"video_mode_refresh_rate", "ui.video_mode_refresh_rate"},
      {"render_target_path_d3d12", "gpu.d3d12.render_target_path"},
      {"render_target_path_vulkan", "gpu.vulkan.render_target_path"},
      {"present_effect", ""},       // removed in v0.12 (bilinear is the only scaler)
      {"ab_render_quality", ""},    // v0.1.0's upscaler modes, gone with the upscalers
      {"ab_achievement_toasts", ""},  // v0.1.0 drew its own pop up; v0.12's is the SDK's
      {"mnk_mode", ""},             // controller only (the runtime's keyboard emulation stays off)
  };
  for (const auto& [old_name, new_name] : kOld) registry.AddAlias(old_name, new_name);
}

rex::Result<void> ApplyPortDefaults(rex::SettingsRegistry& registry, const char* title) {
  using rex::SettingLayer;
  static const std::pair<const char*, const char*> kDefaults[] = {
      // Prepared shaders are kept beside the game (portable), under cache/.
      {"app.cache_root", "{app.root}/cache"},
      // Wait for a shader the first time it is seen rather than skipping the draw: nothing goes missing, and the
      // prepared cache makes it a one time pause.
      {"gpu.xenos.async_shader_compilation", "false"},
      // The games are 720p: report that whatever the window size (v0.1.0's render_quality.cpp did the same).
      {"ui.video_mode_width", "1280"},
      {"ui.video_mode_height", "720"},
      // FXAA on by default, as in v0.1.0 (the launcher's Graphics page turns it off).
      {"gpu.xenos.swap_post_effect", "fxaa"},
  };
  for (const auto& [name, value] : kDefaults) {
    if (auto r = registry.SetText(SettingLayer::kTitle, name, value); !r)
      REXLOG_WARN(AB_TAG ": could not set the default {} = {}", name, value);
  }
  if (auto r = registry.SetText(SettingLayer::kTitle, "ui.title", title); !r)
    REXLOG_WARN(AB_TAG ": could not set the window title");
  return {};
}

void ApplyDerived(rex::SettingsRegistry& registry) {
  // One draw scale for both axes, as the launcher's Resolution row writes it.
  static rex::ScopeGuard watch = Settings().resolution_scale.Bind([&registry](const i32& scale) {
    if (scale <= 0) return;
    const std::string text = std::to_string(scale);
    (void)registry.SetText(rex::SettingLayer::kFile, "gpu.resolution_scale_x", text);
    (void)registry.SetText(rex::SettingLayer::kFile, "gpu.resolution_scale_y", text);
  });
}

}  // namespace ab
