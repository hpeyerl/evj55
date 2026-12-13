// Host tests for the pawl state machine:  pio test -e native
#include <unity.h>
#include "pawl.h"

static struct pawl p;
static struct pawl_in in;

// Advance time in 10 ms steps
static void
run(uint32_t ms)
{
	uint32_t end;

	for (end = in.now + ms; in.now < end; in.now += 10)
		pawl_step(&p, &in);
}

void
setUp(void)
{
	in.now = 1000;
	in.p_sense = true;
	in.brake = false;
	in.can_ok = true;
	in.dir = DIR_PARK;
	in.rpm = 0;
	in.is_mv = 200;
	pawl_init(&p, &in);
}

void
tearDown(void)
{
}

static void
boot_state_follows_p_sense(void)
{
	TEST_ASSERT_EQUAL(PAWL_PARKED, p.state);
	in.p_sense = false;
	pawl_init(&p, &in);
	TEST_ASSERT_EQUAL(PAWL_RELEASED, p.state);
	TEST_ASSERT_FALSE(p.motor);
}

static void
release_needs_brake(void)
{
	in.dir = 1;
	run(100);
	TEST_ASSERT_EQUAL(PAWL_PARKED, p.state);
	TEST_ASSERT_FALSE(p.motor);
	in.brake = true;
	run(10);
	TEST_ASSERT_EQUAL(PAWL_RELEASING, p.state);
	TEST_ASSERT_TRUE(p.motor);
}

static void
release_runs_dwell_after_p_clears(void)
{
	in.dir = 1;
	in.brake = true;
	run(500);
	in.p_sense = false;
	run(100);
	TEST_ASSERT_TRUE(p.motor);
	run(100);
	TEST_ASSERT_EQUAL(PAWL_RELEASED, p.state);
	TEST_ASSERT_FALSE(p.motor);
}

static void
no_release_when_moving(void)
{
	in.dir = 1;
	in.brake = true;
	in.rpm = 300;
	run(100);
	TEST_ASSERT_EQUAL(PAWL_PARKED, p.state);
}

static void
engage_on_park_when_stopped(void)
{
	in.p_sense = false;
	in.dir = 1;
	pawl_init(&p, &in);
	in.dir = DIR_PARK;
	in.rpm = -300;
	run(100);
	TEST_ASSERT_EQUAL(PAWL_RELEASED, p.state);
	in.rpm = 100;
	run(10);
	TEST_ASSERT_EQUAL(PAWL_ENGAGING, p.state);
	run(1000);
	in.p_sense = true;
	run(10);
	TEST_ASSERT_EQUAL(PAWL_PARKED, p.state);
	TEST_ASSERT_FALSE(p.motor);
}

static void
can_loss_mid_release_goes_back_to_p(void)
{
	in.dir = 1;
	in.brake = true;
	run(300);
	in.p_sense = false;
	run(50);
	in.can_ok = false;
	run(10);
	TEST_ASSERT_EQUAL(PAWL_ENGAGING, p.state);
	TEST_ASSERT_TRUE(p.motor);
	in.p_sense = true;
	run(10);
	TEST_ASSERT_EQUAL(PAWL_PARKED, p.state);
}

static void
no_moves_without_can(void)
{
	in.can_ok = false;
	in.dir = 1;
	in.brake = true;
	run(100);
	TEST_ASSERT_EQUAL(PAWL_PARKED, p.state);
}

static void
timeout_faults_then_clears_on_new_request(void)
{
	in.p_sense = false;
	in.dir = 1;
	pawl_init(&p, &in);
	in.dir = DIR_PARK;
	run(PAWL_MOVE_TIMEOUT_MS + 20);
	TEST_ASSERT_EQUAL(PAWL_FAULT, p.state);
	TEST_ASSERT_EQUAL(PAWL_F_TIMEOUT, p.fault);
	TEST_ASSERT_FALSE(p.motor);
	run(1000);
	TEST_ASSERT_EQUAL(PAWL_FAULT, p.state);
	in.dir = 0;
	run(10);
	TEST_ASSERT_EQUAL(PAWL_RELEASED, p.state);
}

static void
second_fault_latches(void)
{
	in.p_sense = false;
	in.dir = 1;
	pawl_init(&p, &in);
	in.dir = DIR_PARK;
	run(PAWL_MOVE_TIMEOUT_MS + 20);
	in.dir = 0;
	run(10);
	in.dir = DIR_PARK;
	run(PAWL_MOVE_TIMEOUT_MS + 20);
	TEST_ASSERT_EQUAL(PAWL_F_LATCHED, p.fault);
	in.dir = 1;
	run(5000);
	TEST_ASSERT_EQUAL(PAWL_FAULT, p.state);
	TEST_ASSERT_FALSE(p.motor);
}

static void
stall_ignores_inrush_then_faults(void)
{
	in.p_sense = false;
	in.dir = 1;
	pawl_init(&p, &in);
	in.dir = DIR_PARK;
	in.is_mv = 2000;
	run(PAWL_INRUSH_MS);
	TEST_ASSERT_EQUAL(PAWL_ENGAGING, p.state);
	run(PAWL_STALL_MS + 20);
	TEST_ASSERT_EQUAL(PAWL_FAULT, p.state);
	TEST_ASSERT_EQUAL(PAWL_F_STALL, p.fault);
	// New request inside the hold-off does not clear it
	in.is_mv = 200;
	in.dir = 0;
	run(500);
	TEST_ASSERT_EQUAL(PAWL_FAULT, p.state);
	run(PAWL_STALL_HOLDOFF_MS);
	TEST_ASSERT_EQUAL(PAWL_RELEASED, p.state);
}

static void
p_lost_flag_while_parked(void)
{
	in.p_sense = false;
	run(10);
	TEST_ASSERT_EQUAL(PAWL_PARKED, p.state);
	TEST_ASSERT_TRUE(p.p_lost);
	TEST_ASSERT_FALSE(p.motor);
	in.p_sense = true;
	run(10);
	TEST_ASSERT_FALSE(p.p_lost);
}

int
main(void)
{
	UNITY_BEGIN();
	RUN_TEST(boot_state_follows_p_sense);
	RUN_TEST(release_needs_brake);
	RUN_TEST(release_runs_dwell_after_p_clears);
	RUN_TEST(no_release_when_moving);
	RUN_TEST(engage_on_park_when_stopped);
	RUN_TEST(can_loss_mid_release_goes_back_to_p);
	RUN_TEST(no_moves_without_can);
	RUN_TEST(timeout_faults_then_clears_on_new_request);
	RUN_TEST(second_fault_latches);
	RUN_TEST(stall_ignores_inrush_then_faults);
	RUN_TEST(p_lost_flag_while_parked);
	return UNITY_END();
}
