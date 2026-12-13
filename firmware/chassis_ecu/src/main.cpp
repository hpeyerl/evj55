// chassis_ecu firmware.  Spec: ../SPEC.md
//
// Scaffold: safe output states, CAN1 up, inputs and analogs printed once a second.
// Pawl / J1772 state machines are not implemented yet.
#include <Arduino.h>
#include "driver/twai.h"
#include "pins.h"

#if __has_include("secrets.h")
#include "secrets.h"
#endif

static void
safe_outputs(void)
{
	// Motor off, BTN8982 disabled
	digitalWrite(PIN_PAWL_DRV, LOW);
	pinMode(PIN_PAWL_DRV, OUTPUT);
	digitalWrite(PIN_PAWL_INH, LOW);
	pinMode(PIN_PAWL_INH, OUTPUT);
	// S2 closed = state C, same as an unpowered board
	digitalWrite(PIN_CP_S2_OPEN, LOW);
	pinMode(PIN_CP_S2_OPEN, OUTPUT);
	// CAN transceiver run (pull-down already holds it low)
	digitalWrite(PIN_CAN_RS, LOW);
	pinMode(PIN_CAN_RS, OUTPUT);

	pinMode(PIN_LED1, OUTPUT);
	pinMode(PIN_LED2, OUTPUT);
}

static bool
can_start(void)
{
	twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)PIN_CAN_TX,
	    (gpio_num_t)PIN_CAN_RX, TWAI_MODE_NORMAL);
	twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
	twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

	if (twai_driver_install(&g, &t, &f) != ESP_OK)
		return false;
	return twai_start() == ESP_OK;
}

// Active-low opto input -> true when 12 V is present
static bool
opto(int pin)
{
	return digitalRead(pin) == LOW;
}

void
setup(void)
{
	safe_outputs();
	pinMode(PIN_P_SENSE, INPUT);
	pinMode(PIN_BRAKE, INPUT);
	pinMode(PIN_WELD1, INPUT);
	pinMode(PIN_WELD2, INPUT);
	analogReadResolution(12);

	Serial.begin(115200);
	Serial.printf("chassis_ecu: CAN %s\n", can_start() ? "up" : "FAILED");
}

void
loop(void)
{
	static uint32_t last;
	twai_message_t m;

	while (twai_receive(&m, 0) == ESP_OK) {
		if (m.identifier == 0x358)
			Serial.printf("0x358 b0=%02x\n", m.data[0]);
	}

	if (millis() - last < 1000)
		return;
	last = millis();
	digitalWrite(PIN_LED1, !digitalRead(PIN_LED1));

	Serial.printf("P=%d BRK=%d W1=%d W2=%d  12V=%.2f AIN1=%.2f AIN2=%.2f  "
	    "CP=%.2f PP=%.2f IS=%d mV\n",
	    opto(PIN_P_SENSE), opto(PIN_BRAKE), opto(PIN_WELD1), opto(PIN_WELD2),
	    analogReadMilliVolts(PIN_VSENSE_12V) * 11.0 / 1000,
	    analogReadMilliVolts(PIN_AIN1) * (122.0 / 22.0) / 1000,
	    analogReadMilliVolts(PIN_AIN2) * (122.0 / 22.0) / 1000,
	    analogReadMilliVolts(PIN_CP_LVL) / 1000.0,
	    analogReadMilliVolts(PIN_PP_SENSE) / 1000.0,
	    analogReadMilliVolts(PIN_PAWL_IS));
}
