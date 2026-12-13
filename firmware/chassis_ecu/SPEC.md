# chassis_ecu firmware spec

Board: `kicad_projects/chassis_ecu` (ESP32-S3-WROOM-1-N4, 4 MB flash). Board requirements and
circuit values: that README. This file = what the firmware does. TBD = not decided yet.

## Build
- PlatformIO, Arduino framework (ESP-IDF APIs used directly for TWAI, MCPWM capture, OTA).
- Partitions: `min_spiffs` (2 x ~1.9 MB OTA slots).
- `src/secrets.h` (git-ignored): `STA_SSID`, `STA_PASSWORD`, `AP_SSID`, `AP_PASSWORD`, `OTA_PASSWORD`.
  Template: `src/secrets.h.template`. The build works without it (OTA disabled).

## Pins
| GPIO | Net | Use |
|---|---|---|
| IO14 | OPTO_IN1 | P_SENSE: actuator in P. Active-low. |
| IO13 | OPTO_IN2 | BRAKE: brake pedal pressed. Active-low. |
| IO12 / IO11 | OPTO_IN3 / 4 | WELD1 / WELD2: contactor aux contact. Active-low. |
| IO48 | PAWL_DRV | BTN8982 IN. High = motor on (with INH high). |
| IO39 | PAWL_INH | BTN8982 INH. High = enabled. 10k pull-down. |
| IO6 | PAWL_IS | Motor current (ADC1). 1k sense R, IS ratio 14k-25k, offset up to 385 uA. |
| IO1 | CP_LVL | CP level (ADC1). +12 / +9 / +6 V = 2.95 / 2.61 / 2.27 V (state A / B / C). |
| IO41 | CP_DUTY | CP comparator out (MCPWM capture). 1 kHz. |
| IO42 | CP_S2_OPEN | High = K1 open = state B. Low / unpowered = K1 closed = state C. |
| IO2 | PP_SENSE | PP (ADC1). Open 3.3 V, plug ~0.43 V, latch pressed ~1.07 V. |
| IO7 | VSENSE_12V | Logic supply (ADC1). 100k / 10k: 12 V = 1.09 V. |
| IO8 / IO9 | AIN1 / AIN2 | 0-15 V (ADC1). 100k / 22k: 15 V = 2.7 V. |
| IO40 / IO21 | CAN1_TXD / RXD | TWAI, 500 kbit/s. |
| IO37 | CAN1_RS | Low = run, high = standby. 10k pull-down. |
| IO15 / IO16 | I2C SDA / SCL | LSM6DSOX at 0x6A. |
| IO47 | IMU_INT1 | |
| IO17 / IO18 | LED_STAT1 / 2 | High = on. |
| IO4 / IO5 / IO10, IO35 / IO36 | J10 | ANA1-3, EXP_GPIO1 / 2 (not fitted). |

## CAN (CAN1, 500 kbit/s, 11-bit IDs)
| ID | Dir | Content |
|---|---|---|
| 0x357 | TX, 200 ms | Zombie CPC (interface=CPC). B0 IsoStop, B1-2 AC limit A (LE), B3 status (0x03 = ready to charge, 0x07 = error, other non-zero = plugged), B4 plug (0 none, 2 inserted, 3 error), B5 lock. |
| 0x358 | RX, 400 ms | Zombie CPC. B0 0x01 = allow charge, 0x02 = stop. |
| TBD | RX | Zombie `canmap` frame: `dir` (-1 R, 0 N, 1 D, 2 P), `speed` (motor rpm). |
| TBD | TX | chassis_ecu status: pawl state + faults, P_SENSE, BRAKE, WELD1 / 2, J1772 state, AIN1 / 2, 12 V, IMU. |

- Zombie keeps the last 0x357 status if the board goes silent (no timeout in `CPC.cpp`): send
  status != 0x03 before any planned reset or OTA.

## Pawl
Actuator turns one way only: P -> other positions -> P. Only P is sensed (P_SENSE).

| State | Motor | Leaves when |
|---|---|---|
| PARKED | off | `dir` != P and BRAKE on and speed ~0 -> RELEASING |
| RELEASING | on | P_SENSE clears -> dwell TBD ms -> RELEASED; timeout -> FAULT |
| RELEASED | off | `dir` == P and speed ~0 -> ENGAGING |
| ENGAGING | on | P_SENSE set -> PARKED; timeout -> FAULT |
| FAULT | off | latched; cleared by TBD |

- Boot: P_SENSE set -> PARKED; clear -> RELEASED (never move at boot).
- Never leave P on a fault or on lost CAN. Lost `dir` frame (timeout TBD) while RELEASED: no
  automatic engage (TBD: engage at speed ~0?).
- Stall: current plateau / over-threshold during a move -> stop -> FAULT. Threshold TBD (stall
  current not measured; IS ratio varies per chip).
- Speed ~0 threshold: TBD rpm.
- Timeouts: TBD (measure the actuator's full-cycle time).

## J1772 (car side, never generates the pilot)
- CP state from CP_LVL sampled in the high phase: A / B / C bands; no pilot / -12 V = no EVSE.
- Duty from CP_DUTY capture -> station current: duty <= 85 %: A = duty x 0.6 (10-85 %); 85-96 %:
  A = (duty - 64) x 2.5.
- PP: open / plug inserted / latch pressed (ADC bands).
- S2 (CP_S2_OPEN):
  - Default after boot: closed (state C), same as unpowered.
  - Open (state B) when 0x358 says stop, the latch button is pressed, or a fault.
- 0x357 status: 0x03 only when plug inserted, PWM present, S2 closed, latch not pressed.
- Latch pressed: open S2 and drop 0x357 status before the plug comes out.

## Weld sense
- WELD1 / WELD2 state -> status frame. The firmware does not judge welds (needs the commanded
  contactor state); TBD who compares.

## Radio
- Wi-Fi / BT off in normal running (LDO dissipation). OTA: on request only (TBD trigger: CAN
  command or a boot-time input), parked / bench.

## Open (TBD)
- CAN IDs for the canmap frame and the status frame (check free IDs on CAN1).
- Pawl timeouts, dwell, stall threshold, speed ~0 threshold, fault clear.
- OTA trigger.
- IMU use (logging / tilt for park?).
