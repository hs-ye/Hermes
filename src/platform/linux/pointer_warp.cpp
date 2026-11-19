/**
 * @file src/platform/linux/pointer_warp.cpp
 * @brief See pointer_warp.h.
 */
#include "pointer_warp.h"

#include <mutex>

namespace platf::pointer_warp {
  namespace {
    std::mutex request_mutex;
    int pending_dx {0};
    int pending_dy {0};
  }  // namespace

  void request(int dx, int dy) {
    if (dx == 0 && dy == 0) {
      return;
    }
    std::lock_guard lock {request_mutex};
    pending_dx = dx;
    pending_dy = dy;
  }

  bool take(int &dx, int &dy) {
    std::lock_guard lock {request_mutex};
    if (pending_dx == 0 && pending_dy == 0) {
      return false;
    }
    dx = pending_dx;
    dy = pending_dy;
    pending_dx = 0;
    pending_dy = 0;
    return true;
  }
}  // namespace platf::pointer_warp
