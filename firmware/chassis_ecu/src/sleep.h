// Deep sleep (SPEC.md "Power").  The board is on permanent B+ and sleeps when the truck does.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SLEEP_CAN_IDLE_MS	30000	// no CAN frame for this long = truck asleep

// Call first in setup(), before any pin is configured.  Returns the J1772 "Zombie stop"
// latch saved by sleep_enter() (false on a cold boot) and releases the pad holds without
// glitching S2.
bool	sleep_boot(void);

// Pins safe + held, wake sources armed, deep sleep.  Does not return.
//   zombie_stop: saved for sleep_boot()
//   s2_open:     CP_S2_OPEN level to hold
//   plugged:     PP currently low -> wake when it goes high (unplug), else when low (plug)
void	sleep_enter(bool zombie_stop, bool s2_open, bool plugged);
