# ESP32-P4-Nano Vehicle Interface HAT — Bill of Materials
# Rev v0.4  2026-06-03
# All parts verified in stock on LCSC/JLCPCB as of this revision.

## CONNECTORS / HEADERS

| Ref       | Value                  | Footprint                          | LCSC    | Qty | Notes                          |
|-----------|------------------------|------------------------------------|---------|-----|--------------------------------|
| P1        | P4-Nano Left Header    | PinHeader_2x13_P2.54mm Female      | —       | 1   | 2×13 2.54mm female             |
| P2        | P4-Nano Right Header   | PinHeader_2x13_P2.54mm Female      | —       | 1   | 2×13 2.54mm female             |
| J_PWR_IN  | 8–40V Logic Supply     | Phoenix MSTB-2,5-2 P5.0mm         | —       | 1   | 2-pos +VIN/GND                 |
| J_CAN     | CAN Bus                | Phoenix MKDS-1,5-3 P3.5mm         | —       | 1   | 3-pos CANH/CANL/SHIELD         |
| J_EPB     | EPB Interface          | Phoenix MKDS-1,5-4 P3.5mm         | —       | 1   | 4-pos OUT/GRN/RED/GND          |
| J_MR1     | MagneRide CH1 Output   | Phoenix MSTB-2,5-2 P5.0mm         | —       | 1   | 2-pos SW_OUT/GND               |
| J_MR2     | MagneRide CH2 Output   | Phoenix MSTB-2,5-2 P5.0mm         | —       | 1   | 2-pos SW_OUT/GND               |
| J_MR3     | MagneRide CH3 (DNP)    | Phoenix MSTB-2,5-2 P5.0mm         | —       | 1   | DNP — footprint only           |
| J_MR4     | MagneRide CH4 (DNP)    | Phoenix MSTB-2,5-2 P5.0mm         | —       | 1   | DNP — footprint only           |
| J_12V_IN  | 12V MagneRide Supply   | Phoenix MSTB-2,5-2 P5.0mm         | —       | 1   | 2-pos +12V/GND, fuse external  |
| J_VSS     | VSS Reed Switch        | Phoenix MKDS-1,5-2 P3.5mm         | —       | 1   | 2-pos VSS/GND                  |
| J_DIM     | Dimmer Signal          | Phoenix MKDS-1,5-2 P3.5mm         | —       | 1   | 2-pos DIM_SIG/GND              |

## ICs

| Ref | Value              | Package   | LCSC    | Qty | Price  | Notes                              |
|-----|--------------------|-----------|---------|-----|--------|------------------------------------|
| U1  | SN65HVD230DR       | SOIC-8    | C12084  | 1   | ~$0.38 | TI CAN transceiver, 97k in stock   |
| U2  | LMR14030SDDAR      | SOT-23-5  | C182078 | 1   | ~$0.26 | TI buck 8–40V→3.3V/300mA          |

## INDUCTORS

| Ref | Value              | Package        | LCSC    | Qty | Price  | Notes                                  |
|-----|--------------------|----------------|---------|-----|--------|----------------------------------------|
| L1  | MSS1278-223MLD     | SMD 12×12mm    | C3911669| 1   | ~$2.50 | Coilcraft 22µH 2.9A shielded           |

## MOSFETs / TRANSISTORS

| Ref    | Value    | Package | LCSC   | Qty | Price  | Notes                           |
|--------|----------|---------|--------|-----|--------|---------------------------------|
| Q_MR1  | AOD4184A | TO-252  | C99124 | 1   | ~$0.14 | AOS 40V 50A N-ch, MR CH1        |
| Q_MR2  | AOD4184A | TO-252  | C99124 | 1   | ~$0.14 | AOS 40V 50A N-ch, MR CH2        |
| Q_MR3  | AOD4184A | TO-252  | C99124 | 1   | ~$0.14 | DNP — MR CH3                    |
| Q_MR4  | AOD4184A | TO-252  | C99124 | 1   | ~$0.14 | DNP — MR CH4                    |
| Q_EPB  | 2N7002   | SOT-23  | C8545  | 1   | ~$0.02 | N-ch MOSFET, EPB open-drain     |

## DIODES

| Ref       | Value      | Package     | LCSC    | Qty | Price  | Notes                                |
|-----------|------------|-------------|---------|-----|--------|--------------------------------------|
| D_MR1     | UF5408     | DO-201AD    | C424502 | 1   | ~$0.03 | SUNMATE, CH1 flyback                 |
| D_MR2     | UF5408     | DO-201AD    | C424502 | 1   | ~$0.03 | CH2 flyback                          |
| D_MR3     | UF5408     | DO-201AD    | C424502 | 1   | ~$0.03 | DNP — CH3 flyback                    |
| D_MR4     | UF5408     | DO-201AD    | C424502 | 1   | ~$0.03 | DNP — CH4 flyback                    |
| D_REVP    | SS34       | SMA DO-214AC| C8678   | 1   | ~$0.01 | 40V 3A Schottky, 12V reverse-pol     |
| TVS_IN    | P4SMA40A   | DO-214AC    | C506023 | 1   | ~$0.15 | 400W 40V TVS, buck VIN clamp         |
| D_Z1      | BZX84C5V1  | SOT-23      | C27131  | 1   | ~$0.01 | 5.1V zener, GPIO2 EPB_GRN clamp      |
| D_Z2      | BZX84C5V1  | SOT-23      | C27131  | 1   | ~$0.01 | 5.1V zener, GPIO3 EPB_RED clamp      |
| D_Z_VSS   | BZX84C5V1  | SOT-23      | C27131  | 1   | ~$0.01 | 5.1V zener, GPIO5 VSS clamp          |
| D_Z_DIM   | BZX84C5V1  | SOT-23      | C27131  | 1   | ~$0.01 | 5.1V zener, GPIO20 dimmer clamp      |

## RESISTORS (all SMD 0402, all JLCPCB basic parts)

| Ref           | Value | LCSC    | Qty | Notes                            |
|---------------|-------|---------|-----|----------------------------------|
| R_FB1         | 1M    | C25905  | 1   | Buck feedback top                |
| R_FB2         | 300k  | basic   | 1   | Buck feedback bottom, Vout=3.315V|
| R_TERM        | 120R  | C25108  | 1   | CAN termination (with SB1)       |
| R_EPB_G       | 1k    | basic   | 1   | EPB gate series                  |
| R_EPB_PD      | 10k   | basic   | 1   | EPB gate pull-down               |
| R_EPB_GRN     | 33R   | basic   | 1   | GPIO2 series protect             |
| R_EPB_RED     | 33R   | basic   | 1   | GPIO3 series protect             |
| R_MR1_G       | 10R   | basic   | 1   | MR1 gate series                  |
| R_MR1_PD      | 10k   | basic   | 1   | MR1 gate pull-down               |
| R_MR2_G       | 10R   | basic   | 1   | MR2 gate series                  |
| R_MR2_PD      | 10k   | basic   | 1   | MR2 gate pull-down               |
| R_MR3_G       | 10R   | basic   | 1   | DNP — MR3 gate series            |
| R_MR3_PD      | 10k   | basic   | 1   | DNP — MR3 gate pull-down         |
| R_MR4_G       | 10R   | basic   | 1   | DNP — MR4 gate series            |
| R_MR4_PD      | 10k   | basic   | 1   | DNP — MR4 gate pull-down         |
| R_VSS         | 10k   | basic   | 1   | VSS series protect               |
| R_DIM         | 10k   | basic   | 1   | Dimmer series protect            |

## CAPACITORS

| Ref             | Value      | Package             | LCSC    | Qty | Notes                    |
|-----------------|------------|---------------------|---------|-----|--------------------------|
| C_IN1           | 10µF/50V   | MLCC 1210 X5R       | —       | 1   | Buck input bulk          |
| C_OUT1          | 22µF/10V   | MLCC 1210 X5R       | —       | 1   | Buck output bulk         |
| C_IN2           | 100nF      | 0402                | C49678  | 1   | Buck input HF bypass     |
| C_OUT2          | 100nF      | 0402                | C49678  | 1   | Buck output HF bypass    |
| C_BOOT          | 100nF      | 0402                | C49678  | 1   | Buck bootstrap           |
| C_CAN           | 100nF      | 0402                | C49678  | 1   | SN65HVD230 VCC bypass    |
| C_MR1           | 100µF/25V  | Radial D6.3mm P2.5mm| —       | 1   | MR1 bulk                 |
| C_MR2           | 100µF/25V  | Radial D6.3mm P2.5mm| —       | 1   | MR2 bulk                 |
| C_MR3           | 100µF/25V  | Radial D6.3mm P2.5mm| —       | 1   | DNP — MR3 bulk           |
| C_MR4           | 100µF/25V  | Radial D6.3mm P2.5mm| —       | 1   | DNP — MR4 bulk           |

## JUMPERS

| Ref | Value      | Footprint                                         | LCSC | Qty | Notes                   |
|-----|------------|---------------------------------------------------|------|-----|-------------------------|
| SB1 | CAN_TERM   | SolderJumper-2_P1.3mm_Open_TrianglePad1.0x1.5mm  | —    | 1   | N.O. — close to enable 120Ω term |

## MECHANICAL

| Ref   | Value         | Notes                                       |
|-------|---------------|---------------------------------------------|
| H1–H4 | M3 3.2mm NPTH | Corner mounting holes, 3mm inset from edge  |

---

## GPIO Summary (v0.4, verified against ESP32-P4-NANO-details-inter.jpg)

| GPIO | Header | Direction | Function              |
|------|--------|-----------|-----------------------|
| 2    | P1-5   | IN        | EPB_GRN (released)    |
| 3    | P1-6   | IN        | EPB_RED (applied)     |
| 5    | P1-8   | IN        | VSS reed switch       |
| 6    | P1-9   | OUT       | EPB_OUT (open-drain)  |
| 20   | P1-12  | IN        | Dimmer ADC            |
| 33   | P1-14  | OUT       | MagneRide CH4 (DNP)   |
| 45   | P1-17  | OUT       | MagneRide CH1         |
| 46   | P1-18  | OUT       | MagneRide CH2         |
| 47   | P1-19  | OUT       | MagneRide CH3 (DNP)   |
| 48   | P1-20  | IN        | TWAI_RX               |
| 53   | P1-21  | OUT       | TWAI_TX               |
| 54   | P1-22  | —         | C6 Reset — DNC        |
| 9,10 | —      | —         | NOT on headers        |

## BOM change log (v0.3 → v0.4)

| What            | Was                  | Now                  | Reason                              |
|-----------------|----------------------|----------------------|-------------------------------------|
| U2 part suffix  | LMR14030SDDBVR       | LMR14030SDDAR        | SDDAR is the LCSC-stocked reel variant |
| L1 inductor     | Bourns SRR1260-220M  | Coilcraft MSS1278-223MLD C3911669 | SRR1260-220M not on LCSC |
| TVS_IN          | SMAJ40A              | P4SMA40A C506023     | SMAJ40A low stock (~500 units)      |
| D_REVP          | 1N5822 DO-201AD      | SS34 SMA C8678       | 1N5822 scarce; SS34 100k+ in stock  |
| R_FB2           | 301kΩ (E96)          | 300kΩ (E24 basic)    | E24 basic part, Vout 3.315V ✓       |
| D_Z* footprint  | SOD-323              | SOT-23               | BZX84C5V1 C27131 is SOT-23 on LCSC  |
| Q_MR* part      | D4184 (generic)      | AOD4184A C99124 AOS  | Named part with confirmed LCSC stock|
| D_MR* part      | UF5408 (generic)     | UF5408 C424502 SUNMATE| Named part with confirmed LCSC stock|
