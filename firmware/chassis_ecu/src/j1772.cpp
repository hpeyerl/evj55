// J1772 car side.  See j1772.h and SPEC.md "J1772".
//
// S2 (form-B, closed = state C) is closed by default, as on an unpowered board.  It opens
// (state B) when the Zombie says stop (held until it allows or the plug comes out) or the
// plug latch button is pressed.  Status 0x03 (the only value the Zombie charges on) needs
// plug in, PWM, state C seen by us, S2 closed.
#include <string.h>
#include "j1772.h"

static enum cp_state
cp_band(const struct j1772_in *in)
{
	if (in->cp_hi_mv >= CP_A_MV)
		return CP_A;
	if (in->cp_hi_mv >= CP_B_MV)
		return CP_B;
	if (in->cp_hi_mv >= CP_C_MV)
		return CP_C;
	if (in->cp_hi_mv >= CP_D_MV)
		return CP_D;
	// 0 V: no pilot (EVSE off or not connected)
	if (in->cp_hi_mv >= CP_E_MV && !in->pwm)
		return CP_NONE;
	return CP_ERR;
}

static enum pp_state
pp_band(uint16_t mv)
{
	if (mv < PP_PLUG_MV)
		return PP_PLUG;
	if (mv < PP_LATCH_MV)
		return PP_LATCH;
	if (mv >= PP_OPEN_MV)
		return PP_OPEN;
	return PP_ERR;
}

// SAE J1772: 10-85 % -> duty x 0.6 A; 85-96 % -> (duty - 64) x 2.5 A; else 0 (no charge)
uint8_t
j1772_duty_to_amps(uint16_t pm)
{
	if (pm < 80 || pm > 970)
		return 0;
	if (pm < 100)
		return 6;
	if (pm <= 850)
		return pm * 6 / 100;
	if (pm > 960)
		pm = 960;
	return (pm - 640) / 4;
}

void
j1772_init(struct j1772 *j)
{
	memset(j, 0, sizeof(*j));
	j->cp = CP_NONE;
	j->pp = PP_OPEN;
}

void
j1772_step(struct j1772 *j, const struct j1772_in *in)
{
	if (in->zombie_seen) {
		j->t_zombie = in->now ? in->now : 1;
		j->zombie_stop = in->zombie_cmd == 0x02;
	}
	if (j->t_zombie != 0 && in->now - j->t_zombie >= ZOMBIE_TIMEOUT_MS)
		j->t_zombie = 0;

	j->cp = cp_band(in);
	j->pp = pp_band(in->pp_mv);
	// A stop holds (through Zombie sleep and our deep sleep) until 0x358 allows or the
	// plug comes out.  Releasing it on Zombie silence would loop: S2 closes -> EVSE
	// re-applies AC -> truck wakes -> Zombie says stop again.
	if (j->pp == PP_OPEN)
		j->zombie_stop = false;
	j->amps = in->pwm ? j1772_duty_to_amps(in->duty_pm) : 0;
	j->s2_open = j->zombie_stop || j->pp == PP_LATCH;

	switch (j->pp) {
	case PP_OPEN:
		j->plug = CPC_PLUG_NONE;
		j->st = CPC_ST_NONE;
		break;
	case PP_ERR:
		j->plug = CPC_PLUG_ERR;
		j->st = CPC_ST_ERROR;
		break;
	default:
		j->plug = CPC_PLUG_IN;
		if (j->cp == CP_ERR)
			j->st = CPC_ST_ERROR;
		else if (j->pp == PP_PLUG && !j->s2_open && in->pwm &&
		    j->cp == CP_C && j->amps > 0)
			j->st = CPC_ST_READY;
		else
			j->st = CPC_ST_PLUGGED;
		break;
	}
}

// 0x357: B0 IsoStop, B1-2 AC limit A (LE), B3 status, B4 plug, B5 lock
void
j1772_frame357(const struct j1772 *j, uint8_t b[8])
{
	memset(b, 0, 8);
	b[1] = j->amps;
	b[3] = j->st;
	b[4] = j->plug;
}
