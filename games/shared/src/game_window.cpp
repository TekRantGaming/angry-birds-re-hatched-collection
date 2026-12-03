// The game's window when the collection launcher starts it: it comes to the front over anything open (the launcher
// allows it with AllowSetForegroundWindow before it steps aside), as in v0.1.0. The mouse cursor hides by itself
// while it is still (ui.cursor_timeout, settings.cpp). AB_TEST_BACKGROUND=1 (test runs) leaves the window where it
// opens, so a test never takes the screen.

#include "game_window.h"

#include <cstdlib>

#include <rex/logging/logger.h>
#include <rex/ui/ui_system.h>

#include "settings.h"
#include "shader_prepare.h"

namespace ab {

bool TestInBackground() {
  const char* v = std::getenv("AB_TEST_BACKGROUND");
  return v && *v && *v != '0';
}

void BringWindowForward(rex::ui::IUISystem& ui) {
  if (!Settings().from_launcher.Get() || PreparingShaders() || TestInBackground() || ui.IsHeadless()) return;
  ui.PostTask([&ui] {
    ui.RaiseWindow();
    REXLOG_INFO(AB_TAG ": game window brought to the front");
  });
}

}  // namespace ab
