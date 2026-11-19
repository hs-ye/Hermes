/**
 * @file src/platform/linux/pointer_warp.h
 * @brief One-shot request to move the pointer onto the virtual output at session start.
 *
 * Why relative motion and not absolute: cosmic-comp maps absolute pointer events
 * from a libinput/uinput device into the *currently active output*
 * (src/input/mod.rs, `PointerMotionAbsolute`), so an absolute move can never
 * reach another display - it is scaled into the one the cursor already occupies.
 * Relative motion does cross output boundaries.
 *
 * Why a delta rather than a computed target: neither uinput nor the compositor
 * exposes the global cursor position on Linux (`platf::mouse::get_location()`
 * returns {0,0}), so the distance cannot be computed. A delta larger than any
 * desktop instead runs into the compositor's clamp at the edge of the pointer
 * space, which lands the cursor inside whichever display lies in that direction.
 *
 * The display layer decides the direction from the real geometry, so a virtual
 * output placed on any side of the reference output still works.
 *
 * This runs once per client session, at connect. It is a deliberate convenience
 * for a user who is not at the desk: without it, a fullscreen app launched right
 * after connecting lands on whichever display the cursor was left on.
 */
#pragma once

namespace platf::pointer_warp {
  /**
   * @brief Ask for the pointer to be nudged by (@p dx, @p dy) device units.
   *
   * One of the two is normally a magnitude large enough to reach the edge of the
   * pointer space; the other is zero. Replaces any previous request.
   */
  void request(int dx, int dy);

  /**
   * @brief Consume the pending request.
   *
   * @param dx Receives the horizontal nudge.
   * @param dy Receives the vertical nudge.
   * @return true when a warp was requested and should be performed now.
   */
  bool take(int &dx, int &dy);
}  // namespace platf::pointer_warp
