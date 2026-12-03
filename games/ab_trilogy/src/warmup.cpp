// The shader warm-up's walk (shader_prepare.cpp): run once after setup, muted and hidden, so the shaders of the
// menus and of a level are built on the player's PC before the first play. Counted from the first pad read; the
// intros are skipped as in play. Title, Start; the Xbox LIVE leaderboard notice, A; the menu wheel, A on Classic; its
// first episode and level 1-1, A; the tutorial card, A; two shots (A held and the stick pulled back).

#include "shader_prepare.h"

namespace ab {

const Warmup& GameWarmup() {
  static const Warmup warmup{
      "5:start;9:a;13:a;17:a;21:a;25:a;31:a/2;31.2:lleft/1.8;38:a/2;38.2:lleft/1.8",
      46,
  };
  return warmup;
}

}  // namespace ab
