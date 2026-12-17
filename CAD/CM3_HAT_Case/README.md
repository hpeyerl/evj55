# CM3 + HAT case

Rear case for the dashboard assembly: Waveshare 12.3-DSI-TOUCH-A, printed bezel, CM4IO + Radxa CM3,
Waveshare 2-CH CAN HAT+, EVJ55 HAT. Designed for the **first-fab HAT** (RJ45 faces inward, over the board).

- `bezel.*`: the printed bezel, rebuilt from the Onshape sketches as a parametric SolidCraft part. 5 mm thick,
  tabs included. Z 0 = front face. The two vehicle mounting holes have a 9 dia x 2 deep recess for the bolt
  head on the front. Outer corner radius (5) is scaled from a screenshot, not a given dimension.
- `stack_reference.*`: what the case has to fit around. It is not the case. Depths updated 2026-12-16 from
  ruler photos of the assembled stack.
- `back_shell.*`: the case. One piece, 199.3 x 114.1 x 49.5, over the CM4IO and HATs only. `back_shell.sc` also
  holds the stack it was fitted to. `back_shell_print.stl` is already turned lid-down for printing.

## Back shell
- Held by four of the existing display screws (bezel x 125 and 315, top and bottom), each 3 mm longer. No bezel reprint, no inserts.
- All slots are open at the rim, so the shell lifts off over the wires. HD15 unplugs from outside.
- CAT6: 10 wide slot, bottom. Power/MagneRide pigtail: 16 wide slot, top. Both sized for grommets.
- Also: opening for HDMI0, notch for the display flex and 5 V wires, vents in both lids. No barrel jack opening.
- Printing: lid down. Only the underside of the low lid needs support (26 above the bed). ASA/ABS rather than PLA.
- Draft: not test-fitted.

## Rear camera adapter (CVBS to USB)
- 40.5 x 18 (ruler photo 2026-12-16). Slides into rails under the low lid, camera end toward the bottom edge,
  held by a zip tie through the two lid slots. Rails take a PCB up to 2 thick; part heights are estimates.
- Camera cable leaves through the 8 wide bottom slot at glass x 257. The long run (18 ft) is CVBS, not USB.
- USB goes to CM4IO header J14 ("External USB"), from the CM4IO datasheet schematic (Figure 7):

| Pins | 1, 2 | 3, 4 | 5, 6 | 7, 8 | 9, 10 |
|---|---|---|---|---|---|
| Signal | 5 V | D- | D+ | GND | not connected |

  Odd pins are one port, even pins the other. Which end is pin 1 is not confirmed: find it with a meter.

Coordinates: mm, viewed from the rear. Origin = lower-left corner of the display glass, Z toward the rear.

| Item | Value | Source |
|---|---|---|
| Glass | 322.63 x 142.11, 8x M2.5 posts on 280 x 100 | Waveshare outline drawing |
| Bezel | 350 x 145, lower-left at (-13.68, -0.94) | Onshape sketch |
| Bezel opening | 309 x 90, 18 from left, 28 from top | Onshape sketch |
| Vehicle mounting holes | 2x 6 dia (9 outer), 330 apart, 10 from top | Onshape sketch |
| CM4IO | 160 x 90, lower-left at (123.32, 26.06), on the bezel tabs | Onshape sketch + CM4IO datasheet |
| HAT | 99.1 x 89.8 | KiCad backup 2026-08-20 (the fabbed board) |
| Tallest HAT part | 50 from bezel front face | Measured 2026-12-05 |
| CM4IO underside | 0.8 above bezel rear face | Ruler photo 2026-12-16 |
| CAN HAT underside | 17.3 above bezel rear face | Ruler photo 2026-12-16 |
| HAT underside | 31.4 above bezel rear face | Ruler photo 2026-12-16 |
| HD15 backshell | ends about 40-44 past the HAT edge (modelled at 43.6), before the cable bend | Ruler photo 2026-12-16 |
| CAT6 | leaves over the bottom edge, about 34 in from the HAT's left edge | Ruler photo 2026-12-16 |

Photo readings are good to about 1 mm in depth and 3-4 mm across the board (parallax).
Depth cross-check: the modelled diodes and HD15 top out 45.5 above the bezel rear face; measured is 45.

## Barrel jack
The plug in J19 sticks out about 29 mm past the CM4IO's bottom edge; the bezel only extends 27 mm there.
The case leaves no opening for it. 12 V goes in through J20 instead (see HAT_CONTEXT.md, "CM4IO power input").

## Not verified
- Assumes the glass is flush with the bezel front.
- Bodies named `_est`: XY is from drawings or photos, heights are estimates. HD15 backshell thickness (16) is a guess.
- RJ45 jack height (13.4). KiCad has no 3D model for it.
- J1 is drawn as the KiCad shrouded header; the real part is a stacking header.
- J_CAN_WS1 is in the model but not fitted on the board. The CAT6 plug occupies its space, so the overlap is expected.
