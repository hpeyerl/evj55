// Parking pawl state machine.  See pawl.h and SPEC.md "Pawl".
//
// The actuator turns one way only: P -> other positions -> P.  Releasing runs until P_SENSE
// clears plus a dwell; engaging runs until P_SENSE sets.  An aborted release therefore
// becomes an engage (keep turning back round to P).
#include "pawl.h"

static bool
stopped(const struct pawl_in *in)
{
	return in->rpm >= -PAWL_STOPPED_RPM && in->rpm <= PAWL_STOPPED_RPM;
}

static void
start_move(struct pawl *p, const struct pawl_in *in, enum pawl_state s)
{
	p->state = s;
	p->motor = true;
	p->t_move = in->now;
	p->t_dwell = 0;
	p->t_stall = 0;
}

static void
stop_move(struct pawl *p, enum pawl_state s)
{
	p->state = s;
	p->motor = false;
	p->nfault = 0;
}

static void
fault(struct pawl *p, const struct pawl_in *in, enum pawl_fault f)
{
	p->motor = false;
	p->state = PAWL_FAULT;
	p->t_fault = in->now;
	p->last_dir = in->dir;
	p->fault = ++p->nfault >= 2 ? PAWL_F_LATCHED : f;
}

// Timeout or stall while moving.  Returns true if it faulted.
static bool
move_fault(struct pawl *p, const struct pawl_in *in)
{
	uint32_t t;

	t = in->now - p->t_move;
	if (t >= PAWL_MOVE_TIMEOUT_MS) {
		fault(p, in, PAWL_F_TIMEOUT);
		return true;
	}
	if (t < PAWL_INRUSH_MS || in->is_mv <= PAWL_STALL_MV) {
		p->t_stall = 0;
		return false;
	}
	if (p->t_stall == 0)
		p->t_stall = in->now;
	else if (in->now - p->t_stall >= PAWL_STALL_MS) {
		fault(p, in, PAWL_F_STALL);
		return true;
	}
	return false;
}

void
pawl_init(struct pawl *p, const struct pawl_in *in)
{
	p->state = in->p_sense ? PAWL_PARKED : PAWL_RELEASED;
	p->fault = PAWL_F_NONE;
	p->motor = false;
	p->p_lost = false;
	p->last_dir = in->dir;
	p->nfault = 0;
	p->t_move = p->t_dwell = p->t_stall = p->t_fault = 0;
}

void
pawl_step(struct pawl *p, const struct pawl_in *in)
{
	switch (p->state) {
	case PAWL_PARKED:
		p->p_lost = !in->p_sense;
		if (in->can_ok && in->dir != DIR_PARK && in->brake && stopped(in))
			start_move(p, in, PAWL_RELEASING);
		break;

	case PAWL_RELEASING:
		if (move_fault(p, in))
			break;
		// Lost CAN or P requested again: never leave P, go back round
		if (!in->can_ok || in->dir == DIR_PARK) {
			if (in->p_sense)
				stop_move(p, PAWL_PARKED);
			else
				start_move(p, in, PAWL_ENGAGING);
			break;
		}
		if (in->p_sense)
			p->t_dwell = 0;
		else if (p->t_dwell == 0)
			p->t_dwell = in->now;
		else if (in->now - p->t_dwell >= PAWL_DWELL_MS)
			stop_move(p, PAWL_RELEASED);
		break;

	case PAWL_RELEASED:
		if (in->p_sense) {
			p->state = PAWL_PARKED;
			p->p_lost = false;
		} else if (in->can_ok && in->dir == DIR_PARK && stopped(in))
			start_move(p, in, PAWL_ENGAGING);
		break;

	case PAWL_ENGAGING:
		if (move_fault(p, in))
			break;
		if (in->p_sense)
			stop_move(p, PAWL_PARKED);
		break;

	case PAWL_FAULT:
		p->motor = false;
		if (p->fault == PAWL_F_LATCHED)
			break;
		if (in->dir == p->last_dir)
			break;
		if (p->fault == PAWL_F_STALL &&
		    in->now - p->t_fault < PAWL_STALL_HOLDOFF_MS)
			break;
		// New shift request: resume from where the actuator is.  nfault is kept
		// until a move completes, so a second failure latches.
		p->fault = PAWL_F_NONE;
		p->state = in->p_sense ? PAWL_PARKED : PAWL_RELEASED;
		break;
	}
	if (p->state != PAWL_FAULT)
		p->last_dir = in->dir;
}
