# CAD files used on this vehicle

-- 
* **L110F Bellhousing lockout plate.step** - This is the plate that mounts to the front of the bellhousing and provides a location to weld a lockout shaft.  This model was created by @jrbe from a 3D scan provided by Thomas Moland.
* **oil pump adapter.step** - This is an adapter flange that removes the L110F/L110 electric oil pump and adapts it to 1/4" NPT fittings for running to an external oil pump.  Made by scanning the oil pump and creating a sketch.  It uses #114 O-rings.
* **HF2A-L110F Adapter.step** - This is an adapter plate to allow mounting an HF2A (HF2AV and HF1A as well theoretically) to the back of the L110F transmission.  The first version of this file is the version which was cut out using an ArcDroid CNC Plasma; then holes reamed out, minor adjustments made, and used on my truck.  The latest version here has some of those adjustments made to the model but has not been cut out to steel yet.
* **CM3_HAT_Case/** - Dashboard display mount and case.  See the [README](CM3_HAT_Case/README.md) in that folder for dimensions and printing notes.
  * **bezel** - Bezel that mounts the Waveshare 12.3-DSI-TOUCH-A display and the CM4IO to the vehicle.  350 x 145 mm, 5 mm thick.  It is too long for a 256 mm print bed so it has to be cut in half and printed in two pieces.
  * **back_shell** - Backshell case for CM4IO with CM3 and Dual-CAN hat and CM3_HAT.  Bolts to the back of the bezel using four of the display screws.  `back_shell_print.stl` is already turned lid-down for printing.  Draft; not test-fitted yet.
  * **stack_reference** - Model of the board stack that the case was designed around.  Not a part to print.
* **Pull_Knob_Cap/** - Caps for the dash pull knobs, in the style of the original "FRESH PULL" and "WARM PULL" caps.  0.810" flange, 0.752" body, with a slanted face (0.208" to 0.350" tall, thick edge at the bottom of the lettering).  Letters are engraved 1 mm deep for paint fill.  The orientation nubbin on the original is not modelled.  Not test-fitted yet.
  * **knob_cap_DEF_PULL** - "DEF PULL"
  * **knob_cap_HEAT** - "HEAT"
  * **knob_cap_blank** - No lettering.

The `.sc` files are SolidCraft models.  Use the `.stl` for printing and the `.step` for other CAD programs.
