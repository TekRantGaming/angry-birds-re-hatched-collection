// Frame rate (ab_frame_rate, set by the collection launcher): 30, 60, 90, 120, or 0 for no limit.
//
// The game asks for a frame on every guest vertical blank (present interval 1) and steps its world by the real time
// that passed, so the vblank rate is its frame rate: 30, 90 and 120 set it to that, no limit to the runtime's highest,
// 240 Hz. Checked at 120 (27 Oct 2026): bird flight and camera at the same speed as at 60, level 1-1 cleared the same
// way.
//
// sub_82396270 is the D3D swap (the one function that calls VdSwap): once per presented frame, for the shader
// warm-up's clock (shader_prepare.cpp).

#include <string>

#include <rex/logging/logger.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "settings.h"
#include "shader_prepare.h"
#include "starwars.h"

namespace absw {
namespace {
int RefreshFor(int rate) { return rate == 30 || rate == 90 || rate == 120 ? rate : rate == 0 ? 240 : 60; }
}  // namespace

void ApplyFrameRate(rex::SettingsRegistry& registry) {
  static rex::ScopeGuard watch = ab::Settings().frame_rate.Bind([&registry](const rex::i32& rate) {
    (void)registry.SetText(rex::SettingLayer::kFile, "ui.video_mode_refresh_rate", std::to_string(RefreshFor(rate)));
    if (rate != 60) REXLOG_INFO("ABSW: frame rate {}", rate ? std::to_string(rate) : std::string("without a limit"));
  });
}

}  // namespace absw

REX_EXTERN(__imp__sub_82396270);
REX_HOOK_RAW(sub_82396270) {
  ab::OnGuestFrame();
  __imp__sub_82396270(ctx, base);
}
