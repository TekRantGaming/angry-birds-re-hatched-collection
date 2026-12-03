#pragma once

namespace rex::ui {
class IUISystem;
}

namespace ab {

// AB_TEST_BACKGROUND is set: a test run, which never takes the screen or the keyboard focus.
bool TestInBackground();

// Started by the launcher: the game's window comes to the front once it is open (OnInit).
void BringWindowForward(rex::ui::IUISystem& ui);

}  // namespace ab
