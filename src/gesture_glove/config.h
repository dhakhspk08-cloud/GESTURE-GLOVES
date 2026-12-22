#pragma once
#include <Arduino.h>

// ---------------- Pin configuration ----------------
// Flex sensors: thumb, index, middle, ring, pinky (all ADC1 pins, safe with Wi-Fi/BT)
const uint8_t FLEX_PINS[5] = {36, 39, 34, 35, 32};

// I2C bus shared by MPU6050 and OLED
#define I2C_SDA 21
#define I2C_SCL 22

// DFPlayer Mini on UART2
#define DF_RX_PIN 16   // ESP32 RX2  <- DFPlayer TX
#define DF_TX_PIN 17   // ESP32 TX2  -> DFPlayer RX (via 1K resistor recommended)

// ---------------- OLED ----------------
#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_ADDR    0x3C

// ---------------- Tuning ----------------
#define ADC_SAMPLES      8      // readings averaged per flex sensor
#define MIN_SPAN         250    // min ADC change between flat & fist to accept calibration
#define BEND_HYST        0.08f  // hysteresis around the 50% bend threshold
#define PITCH_ON_DEG     50.0f  // hand tilted beyond this -> Mode B
#define PITCH_OFF_DEG    35.0f  // hand tilted back below this -> Mode A
#define HOLD_MS          700    // gesture must be held this long to trigger
#define COOLDOWN_MS      2000   // minimum time between two spoken phrases
#define DF_VOLUME        25     // 0-30
#define DEBUG_SERIAL     1      // 1 = print raw values to Serial Monitor (115200)
