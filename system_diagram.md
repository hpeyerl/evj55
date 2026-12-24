# FJ55 EV — System Diagram

## CAN buses (all 500 kbps)

Drawn in [system_diagram.svg](system_diagram.svg).

```
CAN1 ──┬──────────┬────────────┬───────────┬───────────┬───────────┬───────────┬──
       │          │            │           │           │           │           │
    M5Dial   Chassis ECU   BMW i3 CSC   ISA shunt     BMS     ZombieVerter    CM3
    shifter  + IMU (I2C)       ×3      HV current  T-2CAN if1   CAN EXT     HAT_CAN1

CAN2 ──┬──────────────┬──────────────┬──
       │              │              │
  ZombieVerter  Dilong charger      CM3
   CAN EXT 2     OBC + DC-DC      HAT_CAN2

CAN3 ──┬──────────────┬──      (private to the BMS)
       │              │
      BMS        BMW i3 CSC
   T-2CAN if2        ×7
```

| Node | CAN1 | CAN2 | CAN3 |
|------|:----:|:----:|:----:|
| M5Dial (shifter, center dash) | x | | |
| Chassis ECU (ESP32-S3, with IMU) | x | | |
| BMS (Lilygo T-2CAN) | x | | x |
| BMW i3 CSCs (10 total) | 3 (CSC 0, 3, 4) | | 7 (CSC 1-7) |
| ISA shunt | x | | |
| ZombieVerter | x | x | |
| Dilong charger | | x | |
| CM3 dashboard (dual-CAN HAT+) | x | x | |

CSC numbers are the ones PolyBMS shows. PolyBMS names its own interfaces: its CAN0 is the truck's CAN1,
and its CAN1 is the truck's CAN3. IDs 3 and 4 are used on both buses.

CM3 local I/O: Waveshare 12.3" DSI, headlight pot, VSS sensor, EPB sense (Grn/Red LEDs only),
rear camera (CVBS through a USB video capture adapter), air suspension (on the CM3 HAT, 2 corners).

## WiFi Network

The CM3 dashboard is the truck's WiFi access point and NAT router. There is no separate router board.

```
Upstream WiFi ←→ CM3 (dashboard + AP + NAT router) ←→ Zombieverter web UI
                                                   ←→ BMS web UI
                                                   ←→ Shifter (M5Dial) web UI
                                                   ←→ Chassis ECU (OTA)
```

## Hardware Selection

| # | Component | Hardware | Status |
|---|-----------|----------|--------|
| 1 | Shifter (center dash) | M5Dial | ✅ Done |
| 2 | BMS interface | Lilygo T-2CAN | ✅ Done |
| 3 | WiFi AP + NAT router | Radxa CM3 (same board as the dashboard) | ⏳ TBD |
| 4 | Dashboard (bench/dev) | M5Stack Tab5 (ESP32-P4) | ⚠️ Superseded |
| 5 | Dashboard (production) | Radxa CM3 + dual-CAN HAT+ + Waveshare 12.3" DSI | ⏳ In progress (CM3 booted, CAN dts pending) |
| 6 | Rear camera | CVBS camera into a USB video capture adapter on the CM3 (CSI too short for 14ft run) | ⏳ TBD |
| 7 | EPB | RevUS controller drives caliper; CM3 senses Grn/Red only, no auto-cmd | ✅ Decided |
| 8 | Chassis ECU | ESP32-S3 board (pawl, J1772 pilot, IMU), on CAN1 | ⏳ In progress |
| 9 | Air suspension | CM3 HAT, 2 corners | ⏳ In progress |

## CAN Signal Map

| Signal | CAN ID | Source | Notes |
|--------|--------|--------|-------|
| Motor temp | 0x125 | Zombieverter (tmpm) | oic mapping |
| Inverter temp | 0x126 | Zombieverter (tmphs) | oic mapping |
| Vehicle speed | 0x257 | Zombieverter (Veh_Speed) | oic, x10 gain |
| SOC | 0x355 | BMS (SOC) | oic mapping |
| Pack volts | 0x356 | Zombieverter (udc) | oic, x10 gain |
| Pack amps | 0x356 | Zombieverter (idc) | oic, x10 gain |
| Battery temp | 0x356 | BMS (BMS_Tmax) | oic, x10 gain |
| 12V aux | 0x210 | Zombieverter (uaux) | oic, x10 gain |
| Gear (PRND) | 0x312 | M5Dial shifter | direct, no oic needed |
| Cruise speed | 0xDEAD | Zombieverter (cruisespeed) | TODO: assign CAN ID |
| Cruise state | 0xDEAD | Zombieverter (cruisestt) | TODO: assign CAN ID |

## Dashboard I/O (Radxa CM3 HAT — see evj55-cm3-hat notes for the full pin map)

| Signal | Type | Notes |
|--------|------|-------|
| CAN1/CAN2 | SPI3 → MCP2515 dual-CAN HAT+ | HAT_CAN1↔Zombie CAN EXT (SDO poll), HAT_CAN2↔CAN EXT 2 (vehicle+charger) |
| Headlight pot | ADC input | Backlight + CAN dimming master |
| VSS | Pulse input (Block A front-end) | Cross-check speed |
| EPB green LED | GPIO input (Block A, active-high) | Reflects latched released state |
| EPB red LED | GPIO input (Block A, active-high) | Reflects latched applied state |
| Backlight PWM | PWM output | Waveshare 12.3" DSI panel |

## Diagnostic Access

No OBD/diagnostic connector. All buses are reached as socketcan on the CM3 dashboard.

| Bus | Path to CM3 | Direction |
|-----|-------------|-----------|
| CAN1 | CM3 CAN HAT+ (native) | RX/TX |
| CAN2 | CM3 CAN HAT+ (native) | RX/TX |
| CAN3 | PolyBMS (T-2CAN) -> cannelloni (UDP over the CM3 WiFi AP) -> vcan on CM3 | RX only |

Physical fallback: the CAN1/CAN2/CAN3 choc strips in the cancan (the BMS/T-2CAN lives in the cancan, so CAN3 is tapped there too).

## Pending Items

- [ ] CM3 CAN HAT+ device-tree work (board booted, ssh'd in, hostname ev-dashboard; CAN dts still needed)
- [ ] Waveshare 12.3" DSI bring-up on CM3
- [ ] PolyBMS cannelloni sender (CAN3, RX only) + CM3 cannelloni/vcan service
- [ ] VSS pulse counter code (exists in another chat, needs integration)
- [ ] Headlight pot ADC + CAN dimming broadcast
- [ ] EPB sense-only GPIO task (no auto-engage — dropped as a safety call, driver uses the physical button)
- [ ] CM3 WiFi access point + NAT router setup
- [ ] Remote telemetry: own mosquitto MQTT on the VPS + wss page (design only, nothing built; see HANDOFF.md)
- [ ] Zombieverter oic CAN mappings (script: scripts/setup_can_mappings.sh)
- [ ] Cruise control CAN IDs (currently 0xDEAD stubs)
- [ ] RFID immobilizer on M5Dial (hotel key card UID whitelist)
- [ ] dir_confirmed cross-check (Zombieverter dir vs M5Dial gear request)
- [ ] Montserrat 72pt font (working, gen script at scripts/gen_font.sh)
- [ ] Power arc regen direction fix (filled from center downward)
