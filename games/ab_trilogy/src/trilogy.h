// Angry Birds Trilogy's own parts (Classic, Seasons and Rio behind one menu), on its Title Update 2 (0.0.2.2).
// Every guest address in these files is the title-updated game's.

#pragma once

#include <cstdint>
#include <string>

#include <rex/ppc/recompiled_code.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>

namespace abt {

class TrilogySettings : public rex::SettingOwner {
 public:
  TrilogySettings() : SettingOwner("abt") {}
  // The launcher starts each game of the three with --abt_start_game=classic|seasons|rio.
  REX_SETTING(std::string, start_game, "", "Start straight into one game: classic, seasons or rio (empty: the menu)",
              rex::kNoSave);
};
TrilogySettings& Trilogy();

// Registers abt.* with its old flat name (abt_start_game), and ties the frame rate to the guest refresh rate.
rex::Result<void> RegisterTrilogySettings(rex::SettingsRegistry& registry);
void ApplyFrameRate(rex::SettingsRegistry& registry);  // frame_rate.cpp

// skip_intros.cpp
void TitleShown();
uint16_t SkipIntroButtons();

// direct_start.cpp
uint16_t DirectStartButtons();
bool RunLuaChunk(PPCContext& ctx, uint8_t* base, uint32_t L, const std::string& source);
int32_t LuaGlobalType(PPCContext& ctx, uint8_t* base, uint32_t L, const char* name);

}  // namespace abt
