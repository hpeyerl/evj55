// chassis_ecu ESP32-S3 pin map (kicad_projects/chassis_ecu README, "ESP32-S3 pin map").
#pragma once

// Opto inputs, active-low
#define PIN_P_SENSE     14      // OPTO_IN1: actuator in P
#define PIN_BRAKE       13      // OPTO_IN2
#define PIN_WELD1       12      // OPTO_IN3
#define PIN_WELD2       11      // OPTO_IN4

// Pawl (BTN8982TA high-side)
#define PIN_PAWL_DRV    48      // IN: high = motor on (INH high)
#define PIN_PAWL_INH    39      // INH: high = enabled; 10k pull-down
#define PIN_PAWL_IS     6       // ADC1: current sense, 1k

// J1772
#define PIN_CP_LVL      1       // ADC1: CP level
#define PIN_CP_DUTY     41      // comparator out, 1 kHz
#define PIN_CP_S2_OPEN  42      // high = K1 open = state B
#define PIN_PP_SENSE    2       // ADC1

// Analog
#define PIN_VSENSE_12V  7       // ADC1: 100k / 10k
#define PIN_AIN1        8       // ADC1: 100k / 22k
#define PIN_AIN2        9       // ADC1: 100k / 22k

// CAN1 (TWAI)
#define PIN_CAN_TX      40
#define PIN_CAN_RX      21
#define PIN_CAN_RS      37      // low = run, high = standby; 10k pull-down

// I2C, IMU (LSM6DSOX 0x6A)
#define PIN_SDA         15
#define PIN_SCL         16
#define PIN_IMU_INT1    47
#define IMU_ADDR        0x6A

// LEDs, high = on
#define PIN_LED1        17
#define PIN_LED2        18
