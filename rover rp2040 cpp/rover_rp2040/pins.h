#pragma once
#include <Arduino.h>

// ==============================================================================
// Raspberry Pi Pico (RP2040 DIP-40) Ground Truth Pin Map
// ==============================================================================

// --- UART0: ESP32-C3 SuperMini ESP-NOW Bridge ---
#define PIN_UART0_TX            0   // GP0 -> C3 RX (GPIO 20)
#define PIN_UART0_RX            1   // GP1 <- C3 TX (GPIO 21)
#define ROVER_UART0_BAUD        921600
#define ROVER_UART0_BAUD_ALT    460800

// --- I2C1 -> 7SEMI TCA9548A Multiplexer (0x70, 400 kHz, 3.3V) ---
#define PIN_I2C1_SDA            2   // GP2 (I2C1 SDA)
#define PIN_I2C1_SCL            3   // GP3 (I2C1 SCL)
#define ROVER_I2C_FREQ          400000
#define TCA9548A_ADDR           0x70

// TCA9548A Channel Assignments (0..6)
#define MUX_CH_TOF_LEFT         0   // CH0: VL53L0X #1 Left  (x=0.0, y=+51.5mm, +90 deg)
#define MUX_CH_TOF_RIGHT        1   // CH1: VL53L0X #2 Right (x=0.0, y=-51.5mm, -90 deg)
#define MUX_CH_TOF_RL           2   // CH2: VL53L0X #3 Rear-Left  (x=-80mm, y=+69.6mm, +135 deg)
#define MUX_CH_TOF_RR           3   // CH3: VL53L0X #4 Rear-Right (x=-80mm, y=-69.6mm, -135 deg)
#define MUX_CH_TOF_8X8          4   // CH4: VL53L5CX 8x8 Matrix (x=0.0, y=0.0, z=150mm gnd, 0 deg)
#define MUX_CH_MPU6050          5   // CH5: MPU6050 6-DoF IMU (0x68) + Combined Mag (0x0D/0x1E/0x30)
#define MUX_CH_MAG              5   // CH5: Default shared CH5 (auto-probes CH6 fallback too)
#define MUX_CH_MAG_ALT          6   // CH6: Optional separate Magnetometer channel
#define MUX_CH_SPARE            7   // CH7: Spare

// ROS2 REP-103 Physical Geometry (meters / mm)
#define ROVER_TOF8_MOUNT_X_MM       0.0f
#define ROVER_TOF8_MOUNT_Z_GND_MM   150.0f
#define ROVER_TOF8_MOUNT_Z_BASE_MM  116.5f
#define ROVER_TOF_SIDE_Y_MM         51.5f
#define ROVER_TOF_REAR_X_MM         -80.0f
#define ROVER_TOF_REAR_Y_MM         69.6f
#define ROVER_TOF_INVALID_MM        4000u

// --- Spare GPIOs (Servos, XSHUT, Ultrasonics Removed) ---
#define PIN_SPARE_4             4   // GP4 (Spare - Servo Pan removed)
#define PIN_SPARE_5             5   // GP5 (Spare - Servo Tilt removed)
#define PIN_SPARE_6             6
#define PIN_SPARE_7             7

// --- Dual PWM Motor Drive Pins (20 kHz) ---
// FL (Motor 0): Forward GP9, Backward GP8
#define PIN_MOTOR_FL_BCK        8   // GP8  (PWM4 A)
#define PIN_MOTOR_FL_FWD        9   // GP9  (PWM4 B)

// RL (Motor 2): Forward GP11, Backward GP10
#define PIN_MOTOR_RL_BCK        10  // GP10 (PWM5 A)
#define PIN_MOTOR_RL_FWD        11  // GP11 (PWM5 B)

// FR (Motor 1): Forward GP12, Backward GP13
#define PIN_MOTOR_FR_FWD        12  // GP12 (PWM6 A)
#define PIN_MOTOR_FR_BCK        13  // GP13 (PWM6 B)

// RR (Motor 3): Forward GP14, Backward GP15
#define PIN_MOTOR_RR_FWD        14  // GP14 (PWM7 A)
#define PIN_MOTOR_RR_BCK        15  // GP15 (PWM7 B)

// PWM Specifications
#define MOTOR_PWM_FREQ          20000
#define MOTOR_PWM_MAX_DUTY      65535

// --- Spare Pins (Ultrasonics Removed) ---
#define PIN_SPARE_19            19
#define PIN_SPARE_20            20
#define PIN_SPARE_21            21
#define PIN_SPARE_22            22

// --- Analog Battery & Spare Pins ---
#define PIN_BATTERY_ADC         26  // GP26 / ADC0 (External divider 200k/100k, Vbat = Vadc * 3.0)
#define BATTERY_DIVIDER_RATIO   3.0f

#define PIN_SPARE_27            27  // GP27 (Spare)
#define PIN_ENCODER_OPTIONAL    28  // GP28 (Spare / optional single-encoder pulse, disabled by default)
#define PIN_SPARE_29            29  // GP29 (Spare)

// Onboard LED on Raspberry Pi Pico (GP25)
#define PIN_LED_ONBOARD         25

