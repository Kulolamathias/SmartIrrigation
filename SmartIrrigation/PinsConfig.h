/* @file PinsConfig.h
 * @brief ESP32 pin mapping and system constants for Smart Irrigation.
 */

#ifndef PINSCONFIG_H
#define PINSCONFIG_H

#include <Arduino.h>

// ========================
//  ESP32 DEV MODULE PINS
// ========================
static const uint8_t MOISTURE_SENSOR_PIN = 34;
static const uint8_t IRRIGATION_RELAY_PIN = 18;
static const uint8_t FERTIGATION_RELAY_PIN = 19;

// SIM800C on ESP32 UART2: ESP32 RX <- GSM TX, ESP32 TX -> GSM RX.
static const uint8_t GSM_RX_PIN = 16;
static const uint8_t GSM_TX_PIN = 17;

// ========================
//  RELAY OUTPUT LEVELS
// ========================
static const uint8_t RELAY_ON = 1;
static const uint8_t RELAY_OFF = 0;

// ========================
//  SOIL MOISTURE CONTROL
// ========================
// ESP32 ADC readings are native 12-bit: 0-4095. Dry and wet raw references
// are captured from Serial Monitor once, then stored in ESP32 flash.
static const uint8_t SENSOR_SAMPLES = 5;
static const unsigned long MOISTURE_SAMPLE_INTERVAL_MS = 1000UL;
static const uint8_t MOISTURE_FILTER_WINDOW = 5;
static const uint8_t CALIBRATION_STABLE_SAMPLES = 15;
static const int MINIMUM_CALIBRATION_SPAN = 250;

// 0% is the saved wet reference and 100% is the saved dry reference.
// This is the only irrigation switching threshold: at or above 60% dryness
// the pump is ON; below 60% dryness the pump is OFF.
static const int IRRIGATION_DRYNESS_THRESHOLD_PERCENT = 60;

static const bool ENABLE_SENSOR_DEBUG = true;
static const unsigned long SENSOR_DEBUG_INTERVAL_MS = 2000UL;

// ========================
//  FERTIGATION TIMING (ms)
// ========================
// Existing test timing retained.
static const unsigned long FERT_OFF_DURATION_MS   = 2UL * 60UL * 1000UL;
static const unsigned long FERT_ON_DURATION_MS    = 1UL * 60UL * 1000UL;

// ========================
//  OPTIONAL GSM CONFIGURATION
// ========================
static const long GSM_BAUD_RATE = 9600;
// static const String TARGET_PHONE_NUMBER = "+255688173415";
static const String TARGET_PHONE_NUMBER = "+255740591352";
static const unsigned long GSM_COMMAND_TIMEOUT_MS = 2000UL;
static const uint8_t GSM_INITIALIZATION_ATTEMPTS = 3;
static const size_t GSM_MAX_RESPONSE_BYTES = 256;

#endif  // PINSCONFIG_H
