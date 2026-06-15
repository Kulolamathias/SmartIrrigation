/* @file FertigationController.h
 * @brief Manages timed fertigation pump (off 2min / on 1min repeating).
 * @date 2026-06-15
 */

#ifndef FERTIGATIONCONTROLLER_H
#define FERTIGATIONCONTROLLER_H

#include <Arduino.h>

class FertigationController {
public:
    /** @brief Constructor.
     *  @param relayPin     Digital pin controlling fertigation relay.
     *  @param offDuration  Milliseconds pump stays OFF.
     *  @param onDuration   Milliseconds pump stays ON.
     */
    FertigationController(uint8_t relayPin, unsigned long offDuration, unsigned long onDuration);

    /** @brief Initialises relay and starts with OFF phase.
     */
    void begin();

    /** @brief Updates pump state based on elapsed time. Call frequently.
     *  @return Current pump state (true = ON, false = OFF).
     */
    bool update();

    /** @brief Returns true if pump is currently ON.
     */
    bool isPumpOn() const;

private:
    const uint8_t _relayPin;
    const unsigned long _offDuration;
    const unsigned long _onDuration;

    enum Phase { PHASE_OFF, PHASE_ON };
    Phase _currentPhase;
    unsigned long _phaseStartTime;   // millis() at beginning of current phase
    bool _pumpState;

    void setRelay(bool on);
    void switchPhase(Phase newPhase);
};

#endif // FERTIGATIONCONTROLLER_H