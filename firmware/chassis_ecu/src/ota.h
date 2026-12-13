// Wi-Fi OTA (SPEC.md "Radio").  STA only, joining the truck's CM3 AP.  The radio is on only
// while ota_poll() is told OTA is allowed (parked + plugged in), and off again 5 s after.
// Without src/secrets.h (STA_SSID / STA_PASSWORD / OTA_PASSWORD) this is a no-op.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define OTA_HOSTNAME_DEFAULT	"chassis-ecu"
#define OTA_OFF_DELAY_MS	5000

// Called once when a flash begins: make the board safe and tell the Zombie "not ready".
typedef void (*ota_start_fn)(void);

void	ota_init(ota_start_fn);
void	ota_poll(uint32_t now, bool allowed);
bool	ota_active(void);	// Wi-Fi is on
