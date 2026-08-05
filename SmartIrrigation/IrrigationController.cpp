/* @file IrrigationController.cpp
 * @brief Calibrated and noise-tolerant irrigation control for ESP32.
 */

#include "IrrigationController.h"
#include "PinsConfig.h"
#include <Preferences.h>

namespace {
const char* const CALIBRATION_NAMESPACE = "irrigation";
const char* const DRY_REFERENCE_KEY = "dry_ref";
const char* const WET_REFERENCE_KEY = "wet_ref";
}

IrrigationController::IrrigationController(uint8_t sensorPin, uint8_t relayPin, uint8_t samples)
    : _sensorPin(sensorPin), _relayPin(relayPin), _numSamples(samples),
      _pumpState(false), _hasReading(false), _calibrated(false),
      _hasDryReference(false), _hasWetReference(false), _lastMoisture(0),
      _dryReference(0), _wetReference(0), _lastSampleTime(0), _historyCount(0),
      _historyNextIndex(0), _calibrationState(CALIBRATION_IDLE),
      _calibrationSum(0), _calibrationCount(0) {}

void IrrigationController::begin() {
    pinMode(_relayPin, OUTPUT);
    digitalWrite(_relayPin, RELAY_OFF);
    _pumpState = false;
    _lastSampleTime = millis();
    loadCalibration();

    Serial.println();
    Serial.println("Irrigation commands: d=dry calibration, w=wet calibration, p=status, x=erase.");
    printStatus();
}

bool IrrigationController::update() {
    const unsigned long now = millis();
    if (now - _lastSampleTime < MOISTURE_SAMPLE_INTERVAL_MS) {
        return _pumpState;
    }

    _lastSampleTime = now;
    addSample(readRawAverage());
    _lastMoisture = filteredSample();
    _hasReading = true;

    if (_calibrationState != CALIBRATION_IDLE) {
        recordCalibrationSample();
        return _pumpState;
    }
    if (!_calibrated) {
        if (_pumpState) {
            setRelay(false);
        }
        return false;
    }

    evaluateIrrigation();
    return _pumpState;
}

void IrrigationController::processConsole() {
    while (Serial.available()) {
        const char command = static_cast<char>(Serial.read());
        switch (command) {
            case 'd': case 'D': startCalibration(CALIBRATION_DRY); break;
            case 'w': case 'W': startCalibration(CALIBRATION_WET); break;
            case 'p': case 'P': printStatus(); break;
            case 'x': case 'X': clearCalibration(); break;
            default: break;  // Ignore line endings and other input.
        }
    }
}

bool IrrigationController::isPumpOn() const { return _pumpState; }
bool IrrigationController::isCalibrated() const { return _calibrated; }
bool IrrigationController::hasReading() const { return _hasReading; }
int IrrigationController::lastMoisture() const { return _lastMoisture; }

int IrrigationController::drynessPercent() const {
    if (!_calibrated || _dryReference == _wetReference) {
        return -1;
    }
    const long span = static_cast<long>(_dryReference) - _wetReference;
    long dryness = (static_cast<long>(_lastMoisture) - _wetReference) * 100L / span;
    if (dryness < 0) return 0;
    if (dryness > 100) return 100;
    return static_cast<int>(dryness);
}

int IrrigationController::readRawAverage() {
    uint32_t sum = 0;
    for (uint8_t i = 0; i < _numSamples; ++i) {
        sum += analogRead(_sensorPin);
        delayMicroseconds(200);
    }
    return static_cast<int>(sum / _numSamples);
}

void IrrigationController::addSample(int rawSample) {
    _sampleHistory[_historyNextIndex] = rawSample;
    _historyNextIndex = (_historyNextIndex + 1) % MOISTURE_FILTER_WINDOW;
    if (_historyCount < MOISTURE_FILTER_WINDOW) ++_historyCount;
}

int IrrigationController::filteredSample() const {
    int values[MOISTURE_FILTER_WINDOW];
    for (uint8_t i = 0; i < _historyCount; ++i) values[i] = _sampleHistory[i];
    for (uint8_t i = 1; i < _historyCount; ++i) {
        const int value = values[i];
        int j = i - 1;
        while (j >= 0 && values[j] > value) {
            values[j + 1] = values[j];
            --j;
        }
        values[j + 1] = value;
    }
    return values[_historyCount / 2];
}

void IrrigationController::evaluateIrrigation() {
    const int dryness = drynessPercent();
    const bool shouldPumpRun = dryness >= IRRIGATION_DRYNESS_THRESHOLD_PERCENT;
    if (shouldPumpRun != _pumpState) {
        setRelay(shouldPumpRun);
    }
}

void IrrigationController::setRelay(bool on) {
    _pumpState = on;
    digitalWrite(_relayPin, on ? RELAY_ON : RELAY_OFF);
}

void IrrigationController::startCalibration(CalibrationState state) {
    _calibrationState = state;
    _calibrationSum = 0;
    _calibrationCount = 0;
    _historyCount = 0;
    _historyNextIndex = 0;
    if (_pumpState) setRelay(false);
    Serial.println(state == CALIBRATION_DRY
        ? "Dry calibration started. Keep sensor in dry soil for 20 seconds."
        : "Wet calibration started. Keep sensor fully wet for 20 seconds.");
}

void IrrigationController::recordCalibrationSample() {
    // First five samples fill the median filter; then capture 15 stable values.
    if (_historyCount < MOISTURE_FILTER_WINDOW) return;
    _calibrationSum += _lastMoisture;
    ++_calibrationCount;
    if (_calibrationCount < CALIBRATION_STABLE_SAMPLES) return;

    const int reference = static_cast<int>(_calibrationSum / _calibrationCount);
    if (_calibrationState == CALIBRATION_DRY) {
        _dryReference = reference;
        _hasDryReference = true;
        Serial.print("Dry reference captured: ");
    } else {
        _wetReference = reference;
        _hasWetReference = true;
        Serial.print("Wet reference captured: ");
    }
    Serial.println(reference);
    _calibrationState = CALIBRATION_IDLE;

    if (_hasDryReference && _hasWetReference &&
        abs(_dryReference - _wetReference) >= MINIMUM_CALIBRATION_SPAN) {
        _calibrated = true;
        saveCalibration();
        Serial.println("Calibration saved. Irrigation control is enabled.");
    } else {
        _calibrated = false;
        Serial.println("Calibration incomplete: capture clearly different dry and wet references.");
    }
}

void IrrigationController::loadCalibration() {
    Preferences preferences;
    if (!preferences.begin(CALIBRATION_NAMESPACE, true)) return;
    _dryReference = preferences.getUShort(DRY_REFERENCE_KEY, 0);
    _wetReference = preferences.getUShort(WET_REFERENCE_KEY, 0);
    preferences.end();
    _hasDryReference = _dryReference > 0;
    _hasWetReference = _wetReference > 0;
    _calibrated = _hasDryReference && _hasWetReference &&
                  abs(_dryReference - _wetReference) >= MINIMUM_CALIBRATION_SPAN;
}

void IrrigationController::saveCalibration() {
    Preferences preferences;
    if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
        Serial.println("Warning: calibration could not be saved.");
        return;
    }
    preferences.putUShort(DRY_REFERENCE_KEY, static_cast<uint16_t>(_dryReference));
    preferences.putUShort(WET_REFERENCE_KEY, static_cast<uint16_t>(_wetReference));
    preferences.end();
}

void IrrigationController::clearCalibration() {
    Preferences preferences;
    if (preferences.begin(CALIBRATION_NAMESPACE, false)) {
        preferences.remove(DRY_REFERENCE_KEY);
        preferences.remove(WET_REFERENCE_KEY);
        preferences.end();
    }
    _calibrated = false;
    _hasDryReference = false;
    _hasWetReference = false;
    _dryReference = 0;
    _wetReference = 0;
    _calibrationState = CALIBRATION_IDLE;
    if (_pumpState) setRelay(false);
    Serial.println("Calibration erased. Irrigation is OFF until recalibrated.");
}

void IrrigationController::printStatus() const {
    if (_calibrated) {
        Serial.print("Calibration: dry=");
        Serial.print(_dryReference);
        Serial.print(", wet=");
        Serial.println(_wetReference);
    } else {
        Serial.println("Calibration: not ready; irrigation remains OFF.");
    }
}
