# Virtual display UX on COSMIC — design notes

Goal: connecting a client should put the user straight onto the virtual display, the way Windows
behaves — no typing on the physical screen, no dragging, no scripting.

Three pieces are needed. Two are implemented on this branch; the third needs a build loop.

## 1. Place the virtual output cardinally — done

`fix(wayland): place the virtual output against the reference output's y`

The virtual head was placed at `(right_edge, 0)`. `y = 0` only yields a shared vertical edge when
the reference output is itself at y=0, but compositors persist arrangements per output set, so the
physical display is often left below another output. Placement then touches the physical output at
a single corner and the pointer cannot cross it.

The y of the output that defines the right edge is now the virtual output's origin.

## 2. Make the virtual output Xwayland's primary — done

`feat(wayland): make the virtual output Xwayland's primary on activation`

X11 clients — Proton games included — enumerate monitors through XRandR and prefer the primary one.
COSMIC's only primary concept is `xwayland_primary`, requested through
`zcosmic_output_manager_v1.set_xwayland_primary` (protocol v3), persisted per output set.

The extension is bound when present, the previous primary is remembered, the virtual head is given
the flag once its configuration is applied, and the flag is handed back on disconnect.

## 3. Put the pointer inside the virtual output — REJECTED (kept for the analysis)

**Decision (2026-11-19): not doing this.** Moving the user's pointer as a side effect of connecting
a client is implicit behaviour. COSMIC's model is that the user decides where windows go, and
`active_output` following the cursor is part of that model — overriding it from the streaming host
is an anti-pattern that would not survive upstream review. The intended usage is simpler: the
virtual display is just another screen under COSMIC, and the user places windows on it.

This section is kept because the mechanism below explains observed behaviour and still matters for
understanding where windows land.

### The mechanism

Placement is decided by the cursor, not by the randr primary. In cosmic-comp:

- `active_output()` is documented as *the output that contains the cursor*
  (`src/shell/seats.rs:310`), and is updated when the pointer crosses an output boundary
  (`src/input/mod.rs:743`, `:827`).
- A mapping X11 fullscreen window is assigned `seat.active_output()`
  (`src/xwayland.rs:816`).
- An X11 fullscreen request uses the output where the window is visible, falling back to
  `focused_or_active_output()` (`src/xwayland.rs:1172`).

So a game launched while the pointer sits on the physical display lands there, regardless of the
primary flag. Confirmed by experiment: the game follows the cursor, not the terminal that started it.
With H-006 fixed the two displays share a full edge, so moving the pointer across is a single
gesture and this needs no automation.

### Previous design sketch (not implemented)

Inside `configure_virtual_output()` in `src/platform/linux/wayland.cpp`, immediately after
`set_xwayland_primary(*virtual_head)`, where the applied layout and the head geometry are both in
scope:

```cpp
int vw = 0, vh = 0;
logical_size(virtual_head->current_mode->width, virtual_head->current_mode->height,
             virtual_head->transform, virtual_head->scale, vw, vh);
int dw = 0, dh = 0;
for (const auto &head : control.heads) {          // desktop envelope
  int w = 0, h = 0;
  logical_size(head->current_mode->width, head->current_mode->height,
               head->transform, head->scale, w, h);
  dw = std::max(dw, head->x + w);
  dh = std::max(dh, head->y + h);
}
warp_pointer_to(virtual_head->x + vw / 2, virtual_head->y + vh / 2, dw, dh);
```

### How to warp

Three options, in order of preference:

1. **Reuse the session's absolute pointer.** `virtualhid_mouse.cpp` already implements
   `move_absolute(x, y, width, height)` through libvirtualhid, and `kwin_input.cpp` shows the
   precedent (`pointer_absolute`). Needs an `input_raw_t`, so either thread a pointer into the
   activation path or expose a free function in `platf::input` that the session registers once.
2. **Short-lived absolute pointer.** Factor a `platf::virtualhid::warp_absolute(x, y, w, h)` that
   creates a runtime and mouse, emits one absolute move, and tears down. Self-contained, ~50 ms per
   activation, but adds a transient uinput device to the input stack.
3. **`zwlr_virtual_pointer_v1`** with `motion_absolute`. No uinput device, but `wayland.cpp` does
   not bind `wl_seat` yet, so it needs a seat object and one more protocol.

Option 1 is the cleanest fit if the activation path can reach the session input; option 2 is the
smallest change if it cannot.

### Caveat in the existing absolute path

`mouse::move_abs()` adds `touch_port.offset_x/offset_y` to the coordinates but passes
`touch_port.width/height` as the device range, so it only describes a display starting at (0,0). A
virtual display placed to the right of a physical one needs the desktop envelope as the range.
Worth fixing in the same change if option 1 is taken.

## Verifying any of this

No build has been attempted on this branch: `third-party/` submodules are empty in this clone
(`wlr-protocols`, `build-deps`), so a compile needs `git submodule update --init --recursive` plus
the Linux build dependencies. Until then both commits are reviewable but unbuilt.
