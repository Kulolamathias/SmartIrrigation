/* @file FertigationController.cpp
 * @brief Implementation of repeating timed pump (non‑blocking).
 * @date 2026-06-15
 */

#include "FertigationController.h"
#include "PinsConfig.h"

FertigationController::FertigationController(uint8_t relayPin, unsigned long offDuration, unsigned long onDuration)
    : _relayPin(relayPin), _offDuration(offDuration), _onDuration(onDuration),
      _currentPhase(PHASE_OFF), _phaseStartTime(0), _pumpState(false) {}

void FertigationController::begin() {
    pinMode(_relayPin, OUTPUT);
    _phaseStartTime = millis();
    setRelay(false);   // start OFF
}

bool FertigationController::update() {
    unsigned long now = millis();
    unsigned long elapsed = now - _phaseStartTime;

    if (_currentPhase == PHASE_OFF && elapsed >= _offDuration) {
        switchPhase(PHASE_ON);
    }
    else if (_currentPhase == PHASE_ON && elapsed >= _onDuration) {
        switchPhase(PHASE_OFF);
    }
    return _pumpState;
}

bool FertigationController::isPumpOn() const {
    return _pumpState;
}

void FertigationController::setRelay(bool on) {
    _pumpState = on;
    if (on) {
        digitalWrite(_relayPin, RELAY_ON);
    } else {
        digitalWrite(_relayPin, RELAY_OFF);
    }
}

void FertigationController::switchPhase(Phase newPhase) {
    _currentPhase = newPhase;
    _phaseStartTime = millis();
    bool newPumpState = (newPhase == PHASE_ON);
    setRelay(newPumpState);
}