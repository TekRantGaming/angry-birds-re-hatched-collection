// Frame rate (ab_frame_rate, set by the collection launcher): 30, 60 (the game's own), 90, 120, or 0 for no limit.
//
// Two things hold the game at 60:
//  * the guest vertical blank (60 Hz): the D3D swap holds each frame until the vblanks of the game's present interval
//    (1) have passed;
//  * its main loop, sub_8254E0F8(f1, step, min_frame, max_time) (0x8255F8D0 before the title update), called once a
//    frame with values from its config: the game logic runs in fixed steps of `step` seconds (1/60; up to five a
//    frame, so a slow frame catches up) and a frame never ends before `min_frame` (1/60) has passed.
// 30 only lowers the vblank to 30 Hz: two logic steps a frame keep the game at its speed. 90 and 120 raise the vblank
// and make the step and the minimum frame time one frame at that rate, so every frame shows a new logic step. No limit
// sets the vblank to the runtime's highest, 240 Hz, drops the minimum frame time and steps the logic at 1/120 s. The
// game measures real time for its step count, so it runs at the same speed at every setting. (v0.1.0, measured
// 28 Oct 2026: a 1/240 s step lost time on every frame over 21 ms, as the loop drops what five steps do not cover;
// turning the guest vblank off slowed the videos.)
//
// sub_82265C08 is the title's D3D swap (0x8227C7B0 before the title update): once per presented frame, for the shader
// warm-up's clock (shader_prepare.cpp).

#include <atomic>
#include <cstdint>
#include <string>

#include <rex/logging/logger.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "settings.h"
#include "shader_prepare.h"
#include "trilogy.h"

namespace abt {
namespace {
// Seconds per logic step and minimum seconds per frame for the setting (0 keeps the game's own).
double StepFor(int rate) { return rate == 90 || rate == 120 ? 1.0 / rate : rate == 0 ? 1.0 / 120 : 0.0; }
double MinFrameFor(int rate) { return rate == 90 || rate == 120 ? 1.0 / rate : 0.0; }
int RefreshFor(int rate) { return rate == 30 || rate == 90 || rate == 120 ? rate : rate == 0 ? 240 : 60; }
}  // namespace

void ApplyFrameRate(rex::SettingsRegistry& registry) {
  // The guest vblank follows the setting (read when the GPU starts, after the settings file).
  static rex::ScopeGuard watch = ab::Settings().frame_rate.Bind([&registry](const rex::i32& rate) {
    (void)registry.SetText(rex::SettingLayer::kFile, "ui.video_mode_refresh_rate", std::to_string(RefreshFor(rate)));
    if (rate != 60) REXLOG_INFO("ABT: frame rate {}", rate ? std::to_string(rate) : std::string("without a limit"));
  });
}

}  // namespace abt

REX_EXTERN(__imp__sub_8254E0F8);
REX_HOOK_RAW(sub_8254E0F8) {
  const int rate = ab::Settings().frame_rate.Get();
  if (const double step = abt::StepFor(rate); step > 0.0) {
    static std::atomic<bool> logged{false};
    if (!logged.exchange(true))
      REXLOG_INFO("ABT: game loop step {:.5f} s, minimum frame {:.5f} s, catch up {:.5f} s; now step {:.5f} s",
                  ctx.f2.f64, ctx.f3.f64, ctx.f4.f64, step);
    ctx.f2.f64 = step;
    ctx.f3.f64 = abt::MinFrameFor(rate);
  }
  __imp__sub_8254E0F8(ctx, base);
}

REX_EXTERN(__imp__sub_82265C08);
REX_HOOK_RAW(sub_82265C08) {
  ab::OnGuestFrame();
  __imp__sub_82265C08(ctx, base);
}
