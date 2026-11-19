/**
 * @file src/platform/linux/pointer_warp.cpp
 * @brief See pointer_warp.h.
 */
#include "pointer_warp.h"

#include <mutex>

namespace platf::pointer_warp {
  namespace {
    std::mutex request_mutex;
    bool pending {false};
  }  // namespace

  void request() {
    std::lock_guard lock {request_mutex};
    pending = true;
  }

  bool take() {
    std::lock_guard lock {request_mutex};
    const bool taken = pending;
    pending = false;
    return taken;
  }
}  // namespace platf::pointer_warp
