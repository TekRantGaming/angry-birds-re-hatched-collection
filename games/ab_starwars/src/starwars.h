// Angry Birds Star Wars' own parts.

#pragma once

#include <cstdint>

#include <rex/settings_registry.h>

namespace absw {

// The settings registry, for hooks that change an SDK setting for a moment (live_notices.cpp). Set in OnConfigure.
void SetRegistry(rex::SettingsRegistry* registry);
rex::SettingsRegistry* Registry();

void ApplyFrameRate(rex::SettingsRegistry& registry);  // frame_rate.cpp

// skip_intros.cpp (the screens mark themselves from no_multiplayer.cpp)
void TitleShown();
void MenuShown();
uint16_t SkipIntroButtons();

}  // namespace absw
