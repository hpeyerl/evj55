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
| 0x510 | RX | Zombie canmap (VCU1): `speed` B0-1 (motor rpm, signed), `dir` B2 (signed: -1 R, 0 N, 1 D, 2 P). |
| 0x530 | TX, 100 ms | Status. B0 pawl state (0 PARKED, 1 RELEASING, 2 RELEASED, 3 ENGAGING, 4 FAULT). B1 fault (0 none, 1 timeout, 2 stall, 3 latched). B2 flags: b0 P_SENSE, b1 BRAKE, b2 WELD1, b3 WELD2, b4 0x510 ok, b5 motor on, b6 P lost while parked. B3 CP state (0 none, 1 A, 2 B, 3 C, 4 D, 5 error). B4 PP (0 open, 1 plug, 2 latch pressed, 3 error). B5 station A. B6: b0 S2 open, b1 PWM present, b2 0x358 seen. |
| 0x531 | TX, 500 ms | Analog, uint16 LE: B0-1 12 V, B2-3 AIN1, B4-5 AIN2 (10 mV units); B6-7 PAWL_IS (mV). |

- Zombie CAN maps (single list for all consumers): `evj55-dashboard/zombie_can_map.txt`. The board
  needs nothing new there: 0x510 already carries `speed` and `dir`.
- 0x530 / 0x531: no use found in the repos (0x521-0x528 = ISA shunt). Confirm with a candump of CAN1.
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
| FAULT | off | see faults below |

- Boot: P_SENSE set -> PARKED; clear -> RELEASED (never move at boot).
- Never leave P on a fault or on lost CAN.
- Stopped: |`speed`| <= 220 rpm (= 3 km/h in high range with the dashboard's placeholder
  0.0085 mph/rpm; low range is slower at the same rpm). Recalibrate with the dashboard's ratio.
- Starting values, to tune on the truck:
  - move timeout 5 s (ENGAGING / RELEASING)
  - release dwell 150 ms after P_SENSE clears
  - stall: PAWL_IS > 0.75 V (~15 A at the typical IS ratio) for 200 ms, ignored for the first
    300 ms of a move (inrush)
  - 0x510 lost: 500 ms

| Fault | Action | Clears |
|---|---|---|
| Move timeout | motor off | next shift request (`dir` changes) |
| Stall | motor off | next shift request, after 2 s |
| P_SENSE set while RELEASED, no move | none (state -> PARKED) | - |
| P_SENSE clears while PARKED, no move | flag only | P_SENSE set again |
| 0x510 lost | no new moves | 0x510 back |
| 2 faults in a row on one request | motor off, latched | power cycle |

## J1772 (car side, never generates the pilot)
- Every 100 ms: CP high level = max of a 1.2 ms CP_LVL burst; bands A / B / C / D (mV edges
  2780 / 2440 / 2100 / 1760); ~0 V without PWM = no pilot; anything lower = error.
- Duty from CP_DUTY edge timestamps (ISR); no edge for 5 ms = no PWM. Station current: 8-10 % ->
  6 A; 10-85 % -> duty x 0.6; 85-96 % -> (duty - 64) x 2.5; else 0. Truncated (never over).
- PP bands (mV): < 750 plug, < 1600 latch pressed, >= 2500 open, between = error.
- S2 (CP_S2_OPEN):
  - Closed (state C) by default, same as unpowered.
  - Open (state B) after 0x358 says stop (held, through Zombie and board sleep, until 0x358
    allows or the plug comes out), or while the latch button is pressed.
- 0x357 every 200 ms. Status 0x03 only with: plug in, latch not pressed, S2 closed, PWM, CP state
  C, limit > 0. Plug in otherwise: 0x01. CP or PP error: 0x07. Unplugged: 0x00.
- Code: `src/j1772.cpp` (host tests in `test/test_j1772`).

## Weld sense
- WELD1 / WELD2 state -> status frame. The firmware does not judge welds (needs the commanded
  contactor state); TBD who compares.

## Radio
- Wi-Fi / BT off in normal running (LDO dissipation).
- OTA: Wi-Fi STA only (no AP), joining the truck's CM3 AP (`STA_SSID` in `secrets.h`). On while
  PARKED and plugged in (PP plug, CP state B or C, charging or not); off 5 s after either ends.
  ArduinoOTA, host `chassis-ecu.local`, password `OTA_PASSWORD`. Upload:
  `OTA_PASSWORD=... pio run -e chassis_ecu_ota -t upload`. The CM3 must be awake to route it.
- Flash start: motor off, 0x357 status forced to 0x01 (not ready) and sent 3 times, since the
  Zombie keeps the last status while the board reboots.

## Power
- Fed from permanent B+ (J20 A2): stays up with the truck asleep, holds state B after a finished
  charge.
- Deep sleep (`src/sleep.cpp`) when: no CAN frame received for 30 s, pawl not moving, Wi-Fi off,
  latch not pressed.
  - Held through sleep: motor off, CAN transceiver standby (RS high), S2 level, LEDs off.
  - Wake: CAN RX low (bus activity, IO21) or PP change (IO2: wake on plug if unplugged, on unplug
    if plugged). Opto inputs are not wake sources (P_SENSE stays active while parked).
  - The Zombie-stop latch survives sleep (RTC memory), so S2 stays open across wakes; it clears
    on 0x358 allow or unplug. A latched pawl fault does not survive (a wake = power cycle).
  - To verify on the bench: SN65HVD230 receiver active in standby (needed for the CAN wake);
    a short CAN frame triggers the IO21 level wake; sleep current.

## Open (TBD)
- IMU use (logging / tilt for park?).
- Fault clearing per fault type (table above is a starting point).
