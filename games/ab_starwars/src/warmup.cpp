// The shader warm-up's walk (shader_prepare.cpp): run once after setup, muted and hidden, so the shaders of the
// menus and of a level are built on the player's PC before the first play. Counted from the first pad read; the
// intros are skipped as in play and the menus pressed through to the episode select. Then the first episode and its
// first level, A; a shot fired (A held and the stick pulled back).

#include "shader_prepare.h"

namespace ab {

const Warmup& GameWarmup() {
  static const Warmup warmup{
      // Start, Single Player (the intro skip's taps), Tatooine, level 1, its story panels, two shots.
      "12:a;16:a;20:a;26:a;30:a;36:a/2;36.2:lleft/1.8;44:a/2;44.2:lleft/1.8",
      54,
  };
  return warmup;
}

}  // namespace ab
