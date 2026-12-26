// BackingScale.hpp — the live Retina scale of the window an editor is in (macOS; see
// BackingScale_mac.mm, which CMakeLists.txt adds to the target that links uw::ui).

#pragma once

#include <cstdint>

#ifdef __APPLE__
extern "C" __attribute__((visibility("hidden"))) double uw_ui_backing_scale(uintptr_t nsView);
#endif
