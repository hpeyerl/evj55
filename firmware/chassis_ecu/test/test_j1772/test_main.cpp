// Host tests for the J1772 logic:  pio test -e native
#include <unity.h>
#include "j1772.h"

static struct j1772 j;
static struct j1772_in in;

// EVSE + plug scenarios
static void
unplugged(void)
{
	in.cp_hi_mv = 1590;	// no pilot seen (CP floating at 0 V)
	in.pwm = false;
	in.pp_mv = 3300;
}

static void
plugged_charging(void)
{
	in.cp_hi_mv = 2270;	// state C
	in.pwm = true;
	in.duty_pm = 534;	// 32 A
	in.pp_mv = 430;
}

void
setUp(void)
{
	j1772_init(&j);
	in.now = 1000;
	in.zombie_seen = false;
	in.zombie_cmd = 0;
	unplugged();
}

void
tearDown(void)
{
}

static void
duty_to_amps(void)
{
	TEST_ASSERT_EQUAL(0, j1772_duty_to_amps(50));	// 5 %: digital comms only
	TEST_ASSERT_EQUAL(6, j1772_duty_to_amps(90));
	TEST_ASSERT_EQUAL(6, j1772_duty_to_amps(100));
	TEST_ASSERT_EQUAL(16, j1772_duty_to_amps(267));
	TEST_ASSERT_EQUAL(31, j1772_duty_to_amps(533));	// truncates: never over the limit
	TEST_ASSERT_EQUAL(32, j1772_duty_to_amps(534));
	TEST_ASSERT_EQUAL(51, j1772_duty_to_amps(850));
	TEST_ASSERT_EQUAL(65, j1772_duty_to_amps(900));
	TEST_ASSERT_EQUAL(80, j1772_duty_to_amps(960));
	TEST_ASSERT_EQUAL(0, j1772_duty_to_amps(1000));	// 100 %: no PWM
}

static void
unplugged_is_status_0_s2_closed(void)
{
	j1772_step(&j, &in);
	TEST_ASSERT_EQUAL(CPC_ST_NONE, j.st);
	TEST_ASSERT_EQUAL(CPC_PLUG_NONE, j.plug);
	TEST_ASSERT_FALSE(j.s2_open);
}

static void
charging_is_ready_with_limit(void)
{
	uint8_t b[8];

	plugged_charging();
	j1772_step(&j, &in);
	TEST_ASSERT_EQUAL(CP_C, j.cp);
	TEST_ASSERT_EQUAL(CPC_ST_READY, j.st);
	TEST_ASSERT_EQUAL(CPC_PLUG_IN, j.plug);
	j1772_frame357(&j, b);
	TEST_ASSERT_EQUAL(32, b[1]);
	TEST_ASSERT_EQUAL(0, b[2]);
	TEST_ASSERT_EQUAL(CPC_ST_READY, b[3]);
	TEST_ASSERT_EQUAL(CPC_PLUG_IN, b[4]);
}

static void
no_pwm_is_plugged_not_ready(void)
{
	plugged_charging();
	in.pwm = false;
	in.cp_hi_mv = 2270;
	j1772_step(&j, &in);
	TEST_ASSERT_EQUAL(CPC_ST_PLUGGED, j.st);
	TEST_ASSERT_EQUAL(0, j.amps);
}

static void
latch_opens_s2_and_drops_ready(void)
{
	plugged_charging();
	in.pp_mv = 1070;
	j1772_step(&j, &in);
	TEST_ASSERT_TRUE(j.s2_open);
	TEST_ASSERT_EQUAL(CPC_ST_PLUGGED, j.st);
}

static void
zombie_stop_held_until_allow(void)
{
	plugged_charging();
	in.zombie_seen = true;
	in.zombie_cmd = 0x02;
	j1772_step(&j, &in);
	TEST_ASSERT_TRUE(j.s2_open);
	TEST_ASSERT_EQUAL(CPC_ST_PLUGGED, j.st);

	in.zombie_seen = false;
	in.cp_hi_mv = 2610;	// EVSE now sees state B
	in.now += 1000;
	j1772_step(&j, &in);
	TEST_ASSERT_TRUE(j.s2_open);

	in.now += 60000;	// Zombie asleep: stop still held (no wake loop)
	j1772_step(&j, &in);
	TEST_ASSERT_TRUE(j.s2_open);

	in.zombie_seen = true;
	in.zombie_cmd = 0x01;
	j1772_step(&j, &in);
	TEST_ASSERT_FALSE(j.s2_open);
}

static void
unplug_clears_held_stop(void)
{
	plugged_charging();
	in.zombie_seen = true;
	in.zombie_cmd = 0x02;
	j1772_step(&j, &in);
	TEST_ASSERT_TRUE(j.s2_open);
	in.zombie_seen = false;
	unplugged();
	j1772_step(&j, &in);
	TEST_ASSERT_FALSE(j.s2_open);
	plugged_charging();
	j1772_step(&j, &in);
	TEST_ASSERT_FALSE(j.s2_open);
	TEST_ASSERT_EQUAL(CPC_ST_READY, j.st);
}

static void
cp_minus_12_is_error(void)
{
	plugged_charging();
	in.cp_hi_mv = 230;
	in.pwm = false;
	j1772_step(&j, &in);
	TEST_ASSERT_EQUAL(CP_ERR, j.cp);
	TEST_ASSERT_EQUAL(CPC_ST_ERROR, j.st);
}

static void
pp_between_bands_is_error(void)
{
	in.pp_mv = 2000;
	j1772_step(&j, &in);
	TEST_ASSERT_EQUAL(CPC_PLUG_ERR, j.plug);
	TEST_ASSERT_EQUAL(CPC_ST_ERROR, j.st);
}

int
main(void)
{
	UNITY_BEGIN();
	RUN_TEST(duty_to_amps);
	RUN_TEST(unplugged_is_status_0_s2_closed);
	RUN_TEST(charging_is_ready_with_limit);
	RUN_TEST(no_pwm_is_plugged_not_ready);
	RUN_TEST(latch_opens_s2_and_drops_ready);
	RUN_TEST(zombie_stop_held_until_allow);
	RUN_TEST(unplug_clears_held_stop);
	RUN_TEST(cp_minus_12_is_error);
	RUN_TEST(pp_between_bands_is_error);
	return UNITY_END();
}
