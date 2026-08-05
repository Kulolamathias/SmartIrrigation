/* @file PinsConfig.h
 * @brief Central pin mapping and constant definitions for the irrigation system.
 * @date 2026-06-15
 */

#ifndef PINSCONFIG_H
#define PINSCONFIG_H

#include <Arduino.h>

// ========================
//  HARDWARE PIN ASSIGNMENTS
// ========================
static const uint8_t MOISTURE_SENSOR_PIN = A0;
static const uint8_t IRRIGATION_RELAY_PIN = 7;
static const uint8_t FERTIGATION_RELAY_PIN = 8;

// GSM SIM800C (SoftwareSerial)
static const uint8_t GSM_RX_PIN = 10;   // Arduino RX ← GSM TX
static const uint8_t GSM_TX_PIN = 11;   // Arduino TX → GSM RX

// ========================
//  RELAY LOGIC (active LOW typical)
// ========================
static const uint8_t RELAY_ON = HIGH;
static const uint8_t RELAY_OFF = LOW;

// ========================
//  SOIL MOISTURE THRESHOLDS
// ========================
static const int SOIL_DRY_THRESHOLD = 410;
static const int SOIL_WET_THRESHOLD = 424;
static const uint8_t SENSOR_SAMPLES = 5;

// ========================
//  FERTIGATION TIMING (ms)
// ========================
static const unsigned long FERT_OFF_DURATION_MS = 2UL * 60UL * 1000UL;
static const unsigned long FERT_ON_DURATION_MS  = 1UL * 60UL * 1000UL;

// ========================
//  GSM CONFIGURATION
// ========================
static const long GSM_BAUD_RATE = 9600;                 // SIM800C default
static const String TARGET_PHONE_NUMBER = "+255740591352";
// static const String TARGET_PHONE_NUMBER = "+255688173415";
static const unsigned int GSM_COMMAND_TIMEOUT_MS = 1000; // Max wait per AT response
static const unsigned int GSM_NETWORK_WAIT_MS = 5000;    // Initial network registration wait

#endif // PINSCONFIG_H