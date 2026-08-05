/* @file IrrigationController.h
 * @brief Calibrated, filtered irrigation control for ESP32.
 */

#ifndef IRRIGATIONCONTROLLER_H
#define IRRIGATIONCONTROLLER_H

#include <Arduino.h>
#include "PinsConfig.h"

class IrrigationController {
public:
    IrrigationController(uint8_t sensorPin, uint8_t relayPin, uint8_t samples);

    void begin();
    bool update();

    // Serial Monitor: d=dry calibration, w=wet calibration, p=status, x=erase.
    void processConsole();

    bool isPumpOn() const;
    bool isCalibrated() const;
    bool hasReading() const;
    int lastMoisture() const;
    int drynessPercent() const;

private:
    enum CalibrationState { CALIBRATION_IDLE, CALIBRATION_DRY, CALIBRATION_WET };

    const uint8_t _sensorPin;
    const uint8_t _relayPin;
    const uint8_t _numSamples;
    bool _pumpState;
    bool _hasReading;
    bool _calibrated;
    bool _hasDryReference;
    bool _hasWetReference;
    int _lastMoisture;
    int _dryReference;
    int _wetReference;
    unsigned long _lastSampleTime;
    int _sampleHistory[MOISTURE_FILTER_WINDOW];
    uint8_t _historyCount;
    uint8_t _historyNextIndex;
    CalibrationState _calibrationState;
    long _calibrationSum;
    uint8_t _calibrationCount;

    int readRawAverage();
    void addSample(int rawSample);
    int filteredSample() const;
    void evaluateIrrigation();
    void setRelay(bool on);
    void startCalibration(CalibrationState state);
    void recordCalibrationSample();
    void loadCalibration();
    void saveCalibration();
    void clearCalibration();
    void printStatus() const;
};

#endif  // IRRIGATIONCONTROLLER_H
