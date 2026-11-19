/**
 * @file src/platform/linux/pointer_warp.h
 * @brief One-shot request to move the pointer onto the virtual output at session start.
 *
 * Why relative motion and not absolute: cosmic-comp maps absolute pointer events
 * from a libinput/uinput device into the *currently active output*
 * (src/input/mod.rs, `PointerMotionAbsolute`), so an absolute move can never
 * reach another display - it is scaled into the one the cursor already occupies.
 * Relative motion does cross output boundaries, so a large positive delta lands
 * the pointer at the right edge of the rightmost output, which is where the
 * virtual display is placed.
 *
 * Why a request rather than a direct call: the display layer knows when the
 * virtual output was activated but owns no input device, and the input layer
 * owns the device but is created separately. The request bridges the two.
 *
 * This runs once per client session, at connect. It is a deliberate convenience
 * for a user who is not at the desk: without it, a fullscreen app launched right
 * after connecting lands on whichever display the cursor was left on.
 */
#pragma once

namespace platf::pointer_warp {
  /**
   * @brief Ask for the pointer to be nudged onto the virtual output.
   *
   * Replaces any previous request; only the most recent activation matters.
   */
  void request();

  /**
   * @brief Consume the pending request.
   *
   * @return true when a warp was requested and should be performed now.
   */
  bool take();
}  // namespace platf::pointer_warp
