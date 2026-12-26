// chassis_ecu firmware.  Spec: ../SPEC.md
//
// 10 ms loop: debounce inputs, read CAN, step the pawl, drive the BTN8982, send status.
// 100 ms: measure CP / PP, step J1772, drive S2.
// OTA: Wi-Fi only while parked + plugged in (ota.cpp).
// Deep sleep when CAN has been idle 30 s (sleep.cpp).
// Weld judgement and IMU are not implemented yet.
#include <Arduino.h>
#include "driver/twai.h"
#include "esp_timer.h"
#include "pins.h"
#include "pawl.h"
#include "j1772.h"
#include "ota.h"
#include "sleep.h"

#if __has_include("secrets.h")
#include "secrets.h"
#endif
#if __has_include(<secrets/secrets.h>)	/* $HOME/.config/secrets, overrides */
#include <secrets/secrets.h>
#endif

#define CAN_ID_CPC_TX	0x357	// Zombie CPC: we send
#define CAN_ID_CPC_RX	0x358	// Zombie CPC: 0x01 allow / 0x02 stop
#define CAN_ID_VCU1	0x510	// Zombie canmap: speed@0/16(s) dir@16/8(s)
#define CAN_ID_STATUS	0x530
#define CAN_ID_ANALOG	0x531

#define DEBOUNCE_N	3	// samples (10 ms each) an input must hold to change
#define CP_SAMPLE_US	1200	// CP_LVL burst: > 1 PWM period (1 kHz)
#define PWM_LOST_US	5000	// no CP_DUTY edge for this long = no PWM

struct debounce {
	bool	state;
	uint8_t	n;
};

static struct pawl pawl;
static struct pawl_in pin;
static struct j1772 evse;
static struct j1772_in jin;
static struct debounce db_p, db_brake, db_weld1, db_weld2;
static uint32_t t_vcu1, t_can_any;

// CP_DUTY edge capture (comparator out high = CP high)
static volatile int64_t cp_rise, cp_edge;
static volatile uint32_t cp_high_us, cp_period_us;

static void IRAM_ATTR
cp_isr(void)
{
	int64_t t;

	t = esp_timer_get_time();
	if (gpio_get_level((gpio_num_t)PIN_CP_DUTY)) {
		if (cp_rise != 0)
			cp_period_us = t - cp_rise;
		cp_rise = t;
	} else if (cp_rise != 0)
		cp_high_us = t - cp_rise;
	cp_edge = t;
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

// Active-low opto input, debounced -> true when 12 V is present
static bool
opto(struct debounce *d, int pin)
{
	bool raw;

	raw = digitalRead(pin) == LOW;
	if (raw == d->state)
		d->n = 0;
	else if (++d->n >= DEBOUNCE_N) {
		d->state = raw;
		d->n = 0;
	}
	return d->state;
}

static void
can_send(uint32_t id, const uint8_t *data)
{
	twai_message_t m;

	memset(&m, 0, sizeof(m));
	m.identifier = id;
	m.data_length_code = 8;
	memcpy(m.data, data, 8);
	twai_transmit(&m, 0);
}

static void
can_poll(uint32_t now)
{
	twai_message_t m;

	while (twai_receive(&m, 0) == ESP_OK) {
		t_can_any = now;
		if (m.identifier == CAN_ID_VCU1 && m.data_length_code >= 3) {
			pin.rpm = (int16_t)(m.data[0] | m.data[1] << 8);
			pin.dir = (int8_t)m.data[2];
			t_vcu1 = now;
		} else if (m.identifier == CAN_ID_CPC_RX && m.data_length_code >= 1) {
			jin.zombie_seen = true;
			jin.zombie_cmd = m.data[0];
		}
	}
	pin.can_ok = t_vcu1 != 0 && now - t_vcu1 < PAWL_CAN_TIMEOUT_MS;
}

static void
put16(uint8_t *b, uint16_t v)
{
	b[0] = v & 0xff;
	b[1] = v >> 8;
}

// 0x530: B0 pawl state, B1 fault, B2 flags, B3 CP state, B4 PP state, B5 station A,
// B6 flags2, B7 0
static void
send_status(void)
{
	uint8_t b[8] = { 0 };

	b[0] = pawl.state;
	b[1] = pawl.fault;
	b[2] = db_p.state | db_brake.state << 1 | db_weld1.state << 2 |
	    db_weld2.state << 3 | pin.can_ok << 4 | pawl.motor << 5 |
	    pawl.p_lost << 6;
	b[3] = evse.cp;
	b[4] = evse.pp;
	b[5] = evse.amps;
	b[6] = evse.s2_open | jin.pwm << 1 | (evse.t_zombie != 0) << 2;
	can_send(CAN_ID_STATUS, b);
}

// CP high level = max of a burst longer than one PWM period; duty from the edge capture
static void
measure_evse(uint32_t now)
{
	int64_t t0, edge;
	uint32_t hi, per;
	uint16_t mv, max;

	max = 0;
	for (t0 = esp_timer_get_time(); esp_timer_get_time() - t0 < CP_SAMPLE_US;) {
		mv = analogReadMilliVolts(PIN_CP_LVL);
		if (mv > max)
			max = mv;
	}
	noInterrupts();
	edge = cp_edge;
	hi = cp_high_us;
	per = cp_period_us;
	interrupts();

	jin.now = now;
	jin.cp_hi_mv = max;
	jin.pwm = edge != 0 && esp_timer_get_time() - edge < PWM_LOST_US && per > 0;
	jin.duty_pm = jin.pwm ? (uint32_t)hi * 1000 / per : 0;
	jin.pp_mv = analogReadMilliVolts(PIN_PP_SENSE);
}

// 0x531: 12 V, AIN1, AIN2 in 10 mV; pawl IS in mV.  All uint16 LE.
static void
send_analog(void)
{
	uint8_t b[8];

	put16(b, analogReadMilliVolts(PIN_VSENSE_12V) * 11 / 10);
	put16(b + 2, analogReadMilliVolts(PIN_AIN1) * 122 / 220);
	put16(b + 4, analogReadMilliVolts(PIN_AIN2) * 122 / 220);
	put16(b + 6, pin.is_mv);
	can_send(CAN_ID_ANALOG, b);
}

// OTA flash starting: the loop stops while it writes, then the board reboots.  Motor off,
// and the Zombie must not be left latched on "ready" (CPC.cpp has no 0x357 timeout).
static void
ota_start(void)
{
	uint8_t b[8];
	int i;

	digitalWrite(PIN_PAWL_DRV, LOW);
	digitalWrite(PIN_PAWL_INH, LOW);
	j1772_frame357(&evse, b);
	if (b[3] == CPC_ST_READY)
		b[3] = CPC_ST_PLUGGED;
	for (i = 0; i < 3; i++) {
		can_send(CAN_ID_CPC_TX, b);
		delay(20);
	}
}

// Parked and plugged in (charging or not)
static bool
ota_allowed(void)
{
	return pawl.state == PAWL_PARKED && evse.pp == PP_PLUG &&
	    (evse.cp == CP_B || evse.cp == CP_C);
}

// Truck asleep (CAN idle), nothing moving, no OTA, latch not pressed
static bool
may_sleep(uint32_t now)
{
	return now - t_can_any >= SLEEP_CAN_IDLE_MS && !pawl.motor &&
	    (pawl.state == PAWL_PARKED || pawl.state == PAWL_RELEASED ||
	    pawl.state == PAWL_FAULT) && !ota_active() && evse.pp != PP_LATCH;
}

void
setup(void)
{
	bool zombie_stop;

	// Motor off, CAN transceiver running, S2 as before sleep (closed on a cold boot)
	zombie_stop = sleep_boot();
	pinMode(PIN_LED1, OUTPUT);
	pinMode(PIN_LED2, OUTPUT);
	pinMode(PIN_P_SENSE, INPUT);
	pinMode(PIN_BRAKE, INPUT);
	pinMode(PIN_WELD1, INPUT);
	pinMode(PIN_WELD2, INPUT);
	analogReadResolution(12);

	Serial.begin(115200);
	Serial.printf("chassis_ecu: CAN %s\n", can_start() ? "up" : "FAILED");

	// Start the debouncers at the current levels: the pawl's boot state comes from P_SENSE
	db_p.state = digitalRead(PIN_P_SENSE) == LOW;
	db_brake.state = digitalRead(PIN_BRAKE) == LOW;
	db_weld1.state = digitalRead(PIN_WELD1) == LOW;
	db_weld2.state = digitalRead(PIN_WELD2) == LOW;
	pin.now = millis();
	pin.p_sense = db_p.state;
	pin.dir = DIR_PARK;
	pawl_init(&pawl, &pin);

	j1772_init(&evse);
	evse.zombie_stop = zombie_stop;
	evse.s2_open = zombie_stop;
	pinMode(PIN_CP_DUTY, INPUT);
	attachInterrupt(PIN_CP_DUTY, cp_isr, CHANGE);

	ota_init(ota_start);
	t_can_any = millis();
	Serial.printf("chassis_ecu: boot (wake cause %d), zombie stop held %d\n",
	    (int)esp_sleep_get_wakeup_cause(), zombie_stop);
}

void
loop(void)
{
	static uint32_t t_step, t_evse, t_cpc, t_status, t_analog, t_print;
	uint8_t b[8];
	uint32_t now;

	now = millis();
	can_poll(now);
	ota_poll(now, ota_allowed());
	if (now - t_step < 10)
		return;
	t_step = now;

	pin.now = now;
	pin.p_sense = opto(&db_p, PIN_P_SENSE);
	pin.brake = opto(&db_brake, PIN_BRAKE);
	opto(&db_weld1, PIN_WELD1);
	opto(&db_weld2, PIN_WELD2);
	pin.is_mv = analogReadMilliVolts(PIN_PAWL_IS);

	pawl_step(&pawl, &pin);
	digitalWrite(PIN_PAWL_INH, pawl.motor);
	digitalWrite(PIN_PAWL_DRV, pawl.motor);
	digitalWrite(PIN_LED2, pawl.state == PAWL_FAULT);

	if (now - t_evse >= 100) {
		t_evse = now;
		measure_evse(now);
		j1772_step(&evse, &jin);
		jin.zombie_seen = false;
		digitalWrite(PIN_CP_S2_OPEN, evse.s2_open);
		if (may_sleep(now)) {
			Serial.println("chassis_ecu: CAN idle, deep sleep");
			sleep_enter(evse.zombie_stop, evse.s2_open, evse.pp == PP_PLUG);
		}
	}
	if (now - t_cpc >= 200) {
		t_cpc = now;
		j1772_frame357(&evse, b);
		can_send(CAN_ID_CPC_TX, b);
	}
	if (now - t_status >= 100) {
		t_status = now;
		send_status();
	}
	if (now - t_analog >= 500) {
		t_analog = now;
		send_analog();
	}
	if (now - t_print >= 1000) {
		t_print = now;
		digitalWrite(PIN_LED1, !digitalRead(PIN_LED1));
		Serial.printf("pawl %d fault %d motor %d  P=%d BRK=%d can=%d dir=%d rpm=%d IS=%u  "
		    "CP %d %umV pwm=%d %u%% %uA PP %d %umV S2open=%d st=%02x\n",
		    pawl.state, pawl.fault, pawl.motor, pin.p_sense, pin.brake,
		    pin.can_ok, pin.dir, pin.rpm, pin.is_mv,
		    evse.cp, jin.cp_hi_mv, jin.pwm, jin.duty_pm / 10, evse.amps,
		    evse.pp, jin.pp_mv, evse.s2_open, evse.st);
	}
}
