// Deep sleep.  See sleep.h.
//
// Held through sleep (digital pad hold): motor off (DRV / INH low), CAN transceiver in
// standby (RS high), S2 as it was.  Wake: CAN RX low (bus activity, ext0 on IO21) or PP
// changing (ext1 on IO2).  The opto inputs are not wake sources: P_SENSE can sit active
// all night while parked.
#include <Arduino.h>
#include "driver/gpio.h"
#include "esp_sleep.h"
#include "pins.h"
#include "sleep.h"

RTC_DATA_ATTR static bool rtc_zombie_stop;

static const gpio_num_t held[] = {
	(gpio_num_t)PIN_PAWL_DRV, (gpio_num_t)PIN_PAWL_INH,
	(gpio_num_t)PIN_CAN_RS, (gpio_num_t)PIN_CP_S2_OPEN,
	(gpio_num_t)PIN_LED1, (gpio_num_t)PIN_LED2,
};
#define NHELD	(sizeof(held) / sizeof(held[0]))

bool
sleep_boot(void)
{
	bool stop;
	size_t i;

	stop = esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_UNDEFINED && rtc_zombie_stop;
	// Drive each held pad to its held level before releasing the hold (gpio.h)
	digitalWrite(PIN_CP_S2_OPEN, stop);
	pinMode(PIN_CP_S2_OPEN, OUTPUT);
	digitalWrite(PIN_PAWL_DRV, LOW);
	pinMode(PIN_PAWL_DRV, OUTPUT);
	digitalWrite(PIN_PAWL_INH, LOW);
	pinMode(PIN_PAWL_INH, OUTPUT);
	digitalWrite(PIN_CAN_RS, LOW);
	pinMode(PIN_CAN_RS, OUTPUT);
	for (i = 0; i < NHELD; i++)
		gpio_hold_dis(held[i]);
	gpio_deep_sleep_hold_dis();
	return stop;
}

void
sleep_enter(bool zombie_stop, bool s2_open, bool plugged)
{
	size_t i;

	rtc_zombie_stop = zombie_stop;
	digitalWrite(PIN_PAWL_DRV, LOW);
	digitalWrite(PIN_PAWL_INH, LOW);
	digitalWrite(PIN_CAN_RS, HIGH);
	digitalWrite(PIN_CP_S2_OPEN, s2_open);
	digitalWrite(PIN_LED1, LOW);
	digitalWrite(PIN_LED2, LOW);
	for (i = 0; i < NHELD; i++)
		gpio_hold_en(held[i]);
	gpio_deep_sleep_hold_en();

	esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_CAN_RX, 0);
	esp_sleep_enable_ext1_wakeup(1ULL << PIN_PP_SENSE,
	    plugged ? ESP_EXT1_WAKEUP_ANY_HIGH : ESP_EXT1_WAKEUP_ANY_LOW);
	// ext0 needs the RTC peripherals powered
	esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);

	Serial.flush();
	esp_deep_sleep_start();
}
