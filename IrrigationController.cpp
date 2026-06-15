/* @file IrrigationController.cpp
 * @brief Implementation of irrigation control logic with hysteresis.
 * @date 2026-06-15
 */

#include "IrrigationController.h"
#include "PinsConfig.h"

IrrigationController::IrrigationController(uint8_t sensorPin, uint8_t relayPin,
                                           int dryThres, int wetThres, uint8_t samples)
    : _sensorPin(sensorPin), _relayPin(relayPin),
      _dryThreshold(dryThres), _wetThreshold(wetThres),
      _numSamples(samples), _pumpState(false) {}

void IrrigationController::begin() {
    pinMode(_relayPin, OUTPUT);
    setRelay(false);  // ensure pump starts OFF
}

bool IrrigationController::update() {
    int moisture = readAverageMoisture();
    bool newState = _pumpState;   // default: maintain current

    if (moisture < _dryThreshold) {
        newState = true;   // dry -> turn pump ON
    } 
    else if (moisture > _wetThreshold) {
        newState = false;  // wet -> turn pump OFF
    }
    // else in hysteresis band: keep existing _pumpState

    if (newState != _pumpState) {
        _pumpState = newState;
        setRelay(_pumpState);
    }
    return _pumpState;
}

bool IrrigationController::isPumpOn() const {
    return _pumpState;
}

int IrrigationController::readAverageMoisture() {
    long sum = 0;
    for (uint8_t i = 0; i < _numSamples; i++) {
        sum += analogRead(_sensorPin);
        delay(1);  // small settling time between samples
    }
    return (int)(sum / _numSamples);
}

void IrrigationController::setRelay(bool on) {
    if (on) {
        digitalWrite(_relayPin, RELAY_ON);
    } else {
        digitalWrite(_relayPin, RELAY_OFF);
    }
}