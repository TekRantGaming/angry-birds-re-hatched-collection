// Controller input.
//
// sub_826C0370 is the XDK's XInputGetState(user, state) (0x826D4CA8 before the title update): it tail calls
// XamInputGetState(user, 1, state). Its only caller, the game's pad poll sub_826AD430, keeps the previous state at +64
// and reads the new one into the same 16 bytes. A failed read leaves them untouched under ReXGlue, where the console
// zeroes them, so a pad that is not there (or stops answering) would keep its last buttons held. The state is zeroed
// on any failed read (playbook: "A failed pad read must still clear the state").
//
// Presses added on user 0, as a connected pad:
//   * the shader warm-up's walk through the menus (prepare mode only, warmup.cpp);
//   * AB_DEV_PAD="<seconds>:<input>[*<amount>][/<hold seconds>],..." in test builds, counted from the first pad read
//     and held 0.2 s unless given, e.g. AB_DEV_PAD=10:start,14:a/2,14.5:lleft/1. Inputs: a b x y start back up down
//     left right lb rb, and lleft lright lup ldown (the left stick, all the way or by *<fraction>);
//   * the direct start's Start taps (direct_start.cpp) and the intro skip's A taps (skip_intros.cpp).
// Then Back and Start held returns to the launcher (launcher_link.cpp).
//
// XINPUT_STATE, big endian: +0 packet number, +4 buttons, +6/+7 triggers, +8/+10 left stick, +12/+14 right stick.

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include <rex/logging/logger.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "launcher_link.h"
#include "shader_prepare.h"
#include "trilogy.h"

namespace abt {
namespace {

std::mutex g_xam_input;  // the runtime's input system is not safe to call from two threads at once

struct Press {
  double at, hold;
  uint16_t buttons;
  float lx, ly;
};

uint16_t ButtonBits(const std::string& name) {
  static const struct {
    const char* name;
    uint16_t bits;
  } kButtons[] = {{"up", 0x0001},    {"down", 0x0002}, {"left", 0x0004}, {"right", 0x0008},
                  {"dpad_up", 0x0001}, {"dpad_down", 0x0002}, {"dpad_left", 0x0004}, {"dpad_right", 0x0008},
                  {"start", 0x0010}, {"back", 0x0020}, {"lb", 0x0100},   {"rb", 0x0200},
                  {"a", 0x1000},     {"b", 0x2000},    {"x", 0x4000},    {"y", 0x8000}};
  for (const auto& b : kButtons)
    if (name == b.name) return b.bits;
  return 0;
}

std::vector<Press> Parse(const char* text) {
  std::vector<Press> presses;
  if (!text) return presses;
  const std::string s = text;
  for (size_t pos = 0; pos < s.size();) {
    size_t end = s.find_first_of(",;", pos);
    if (end == std::string::npos) end = s.size();
    const std::string item = s.substr(pos, end - pos);
    pos = end + 1;
    const size_t colon = item.find(':');
    if (colon == std::string::npos) continue;
    std::string name = item.substr(colon + 1);
    double hold = 0.2;
    if (const size_t slash = name.find('/'); slash != std::string::npos) {
      hold = std::atof(name.substr(slash + 1).c_str());
      name = name.substr(0, slash);
    }
    float amount = 1.0f;
    if (const size_t star = name.find('*'); star != std::string::npos) {
      amount = float(std::atof(name.substr(star + 1).c_str()));
      name = name.substr(0, star);
    }
    const float lx = name == "lleft" ? -amount : name == "lright" ? amount : 0.0f;
    const float ly = name == "ldown" ? -amount : name == "lup" ? amount : 0.0f;
    presses.push_back({std::atof(item.substr(0, colon).c_str()), hold, ButtonBits(name), lx, ly});
  }
  return presses;
}

const std::vector<Press>& Script() {
  static const std::vector<Press> script = [] {
    const char* env = nullptr;
#if AB_DEV_AIDS  // test builds only (RelWithDebInfo)
    env = std::getenv("AB_DEV_PAD");
#endif
    if (!env) env = ab::WarmupScript();  // building shaders: the warm-up's presses
    return Parse(env);
  }();
  return script;
}

struct Scripted {
  bool active = false;
  uint16_t buttons = 0;
  float lx = 0.0f, ly = 0.0f;
};

Scripted ScriptedInput() {
  Scripted in;
  const auto& script = Script();
  if (script.empty()) return in;
  using Clock = std::chrono::steady_clock;
  static const Clock::time_point start = Clock::now();
  const double t = std::chrono::duration<double>(Clock::now() - start).count();
  in.active = true;  // a connected pad for the whole run, pressed or not
  for (const Press& p : script) {
    if (t < p.at || t >= p.at + p.hold) continue;
    in.buttons |= p.buttons;
    if (p.lx) in.lx = p.lx;
    if (p.ly) in.ly = p.ly;
  }
  static uint16_t last = 0;
  if (in.buttons != last) REXLOG_INFO("ABT: scripted input {:04X} at {:.2f}s", in.buttons, t);
  last = in.buttons;
  return in;
}

uint16_t Load16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }
void Store16(uint8_t* p, int v) {
  p[0] = uint8_t(uint16_t(v) >> 8);
  p[1] = uint8_t(v);
}

}  // namespace
}  // namespace abt

REX_EXTERN(__imp__sub_826C0370);
REX_HOOK_RAW(sub_826C0370) {
  const uint32_t user = ctx.r3.u32, state_ptr = ctx.r4.u32;
  {
    std::lock_guard lock(abt::g_xam_input);
    __imp__sub_826C0370(ctx, base);
  }
  if (ctx.r3.u32 != 0 && state_ptr) std::memset(base + state_ptr, 0, 16);  // not ERROR_SUCCESS
  if (user == 0 && state_ptr) {
    uint8_t* s = base + state_ptr;
    uint16_t add = abt::DirectStartButtons() | abt::SkipIntroButtons();
    if (const abt::Scripted in = abt::ScriptedInput(); in.active) {
      add |= in.buttons;
      if (in.lx != 0.0f) abt::Store16(s + 8, int(in.lx * 32767));
      if (in.ly != 0.0f) abt::Store16(s + 10, int(in.ly * 32767));
      ctx.r3.u64 = 0;
    }
    if (add) {
      abt::Store16(s + 4, abt::Load16(s + 4) | add);
      ctx.r3.u64 = 0;  // a connected pad
    }
  }
  const bool connected = ctx.r3.u32 == 0 && state_ptr;
  ab::ReturnToLauncherTick(user, connected, connected ? abt::Load16(base + state_ptr + 4) : 0);
}
