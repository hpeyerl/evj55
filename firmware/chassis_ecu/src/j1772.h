// J1772 car side (SPEC.md "J1772").  Pure logic, host-tested.  Call j1772_step() with fresh
// measurements (every 100 ms is plenty); it sets S2 and the Zombie CPC 0x357 fields.
#pragma once
#include <stdbool.h>
#include <stdint.h>

// CP_LVL (mV at the ADC) band edges: +12 / +9 / +6 / +3 / 0 V = 2950 / 2610 / 2270 / 1930 / 1590
#define CP_A_MV		2780
#define CP_B_MV		2440
#define CP_C_MV		2100
#define CP_D_MV		1760
#define CP_E_MV		600	// above: ~0 V = no pilot; below: -12 V DC (state F)

// PP_SENSE (mV): open 3300, plug 430, latch pressed 1070
#define PP_PLUG_MV	750
#define PP_LATCH_MV	1600
#define PP_OPEN_MV	2500

#define ZOMBIE_TIMEOUT_MS	1500	// 0x358 every 400 ms; "seen" flag only

enum cp_state { CP_NONE = 0, CP_A, CP_B, CP_C, CP_D, CP_ERR };
enum pp_state { PP_OPEN = 0, PP_PLUG, PP_LATCH, PP_ERR };

// 0x357 byte 3 / byte 4
#define CPC_ST_NONE	0x00
#define CPC_ST_PLUGGED	0x01
#define CPC_ST_READY	0x03
#define CPC_ST_ERROR	0x07
#define CPC_PLUG_NONE	0
#define CPC_PLUG_IN	2
#define CPC_PLUG_ERR	3

struct j1772_in {
	uint32_t	now;		// ms
	uint16_t	cp_hi_mv;	// CP_LVL max over >= 1 PWM period
	bool		pwm;		// CP_DUTY edges seen recently
	uint16_t	duty_pm;	// duty, per mille (valid when pwm)
	uint16_t	pp_mv;
	bool		zombie_seen;	// a 0x358 arrived this step
	uint8_t		zombie_cmd;	// its byte 0: 0x01 allow, 0x02 stop
};

struct j1772 {
	enum cp_state	cp;
	enum pp_state	pp;
	uint8_t		amps;		// station limit
	bool		s2_open;	// output: CP_S2_OPEN
	bool		zombie_stop;	// 0x358 said stop; held until allow or unplug
	uint32_t	t_zombie;	// last 0x358, 0 = never
	uint8_t		st;		// 0x357 byte 3
	uint8_t		plug;		// 0x357 byte 4
};

void	j1772_init(struct j1772 *);
void	j1772_step(struct j1772 *, const struct j1772_in *);
uint8_t	j1772_duty_to_amps(uint16_t duty_pm);
void	j1772_frame357(const struct j1772 *, uint8_t b[8]);
