#include "starwars.h"

namespace absw {
namespace {
rex::SettingsRegistry* g_registry = nullptr;
}
void SetRegistry(rex::SettingsRegistry* registry) { g_registry = registry; }
rex::SettingsRegistry* Registry() { return g_registry; }
}  // namespace absw
