/* @file IrrigationController.h
 * @brief Manages soil moisture sensing and irrigation pump control.
 * @date 2026-06-15
 */

#ifndef IRRIGATIONCONTROLLER_H
#define IRRIGATIONCONTROLLER_H

#include <Arduino.h>

class IrrigationController {
public:
    /** @brief Constructor – stores pin assignments and thresholds.
     *  @param sensorPin  Analog pin connected to moisture sensor.
     *  @param relayPin   Digital pin controlling irrigation relay.
     *  @param dryThres   Raw ADC value below which soil is considered dry.
     *  @param wetThres   Raw ADC value above which soil is considered wet.
     *  @param samples    Number of readings to average per measurement.
     */
    IrrigationController(uint8_t sensorPin, uint8_t relayPin, 
                         int dryThres, int wetThres, uint8_t samples);

    /** @brief Initialises the relay pin and ensures pump starts OFF.
     *  @return None.
     */
    void begin();

    /** @brief Main update function – reads sensor and controls pump.
     *  Should be called frequently in loop().
     *  @return Current pump state (true = ON, false = OFF).
     */
    bool update();

    /** @brief Returns current pump state without updating.
     *  @return true if irrigation pump is ON, false otherwise.
     */
    bool isPumpOn() const;

private:
    const uint8_t _sensorPin;
    const uint8_t _relayPin;
    const int _dryThreshold;
    const int _wetThreshold;
    const uint8_t _numSamples;

    bool _pumpState;   // true = ON, false = OFF

    /** @brief Reads sensor and returns averaged raw value.
     *  @return Averaged ADC reading (0-1023).
     */
    int readAverageMoisture();

    /** @brief Physically sets relay to given state.
     *  @param on  true = pump ON, false = pump OFF.
     */
    void setRelay(bool on);
};

#endif // IRRIGATIONCONTROLLER_H