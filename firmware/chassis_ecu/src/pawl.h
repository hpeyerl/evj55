// Parking pawl state machine (SPEC.md "Pawl").  Pure logic: no Arduino calls, so the
// native unit tests run it on the host.  Call pawl_step() every 10 ms.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define DIR_PARK		2

#define PAWL_STOPPED_RPM	220	// |speed| at or below = stopped (3 km/h, high range)
#define PAWL_MOVE_TIMEOUT_MS	5000
#define PAWL_DWELL_MS		150	// run on after P_SENSE clears (release)
#define PAWL_STALL_MV		750	// PAWL_IS, ~15 A at the typical IS ratio
#define PAWL_STALL_MS		200
#define PAWL_INRUSH_MS		300	// stall check ignored at the start of a move
#define PAWL_STALL_HOLDOFF_MS	2000	// stall fault clears no sooner than this
#define PAWL_CAN_TIMEOUT_MS	500

enum pawl_state {
	PAWL_PARKED = 0,
	PAWL_RELEASING,
	PAWL_RELEASED,
	PAWL_ENGAGING,
	PAWL_FAULT,
};

enum pawl_fault {
	PAWL_F_NONE = 0,
	PAWL_F_TIMEOUT,
	PAWL_F_STALL,
	PAWL_F_LATCHED,		// 2nd fault with no good move between: power cycle
};

struct pawl_in {
	uint32_t	now;		// ms
	bool		p_sense;	// actuator in P (debounced)
	bool		brake;
	bool		can_ok;		// 0x510 seen within PAWL_CAN_TIMEOUT_MS
	int8_t		dir;		// Zombie dir: -1 R, 0 N, 1 D, 2 P
	int16_t		rpm;		// Zombie speed (motor rpm)
	uint16_t	is_mv;		// PAWL_IS
};

struct pawl {
	enum pawl_state	state;
	enum pawl_fault	fault;
	bool		motor;		// output: run the actuator
	bool		p_lost;		// flag: P_SENSE cleared while PARKED, no move
	int8_t		last_dir;	// dir at the last fault / step, for "new request"
	uint8_t		nfault;		// faults since the last completed move
	uint32_t	t_move;		// move start
	uint32_t	t_dwell;	// P_SENSE cleared (release), 0 = not yet
	uint32_t	t_stall;	// over-current start, 0 = not over
	uint32_t	t_fault;
};

void	pawl_init(struct pawl *, const struct pawl_in *);
void	pawl_step(struct pawl *, const struct pawl_in *);
