/* @file GSMController.h
 * @brief Non-blocking, fail-isolated SIM800C SMS controller for ESP32.
 */

#ifndef GSMCONTROLLER_H
#define GSMCONTROLLER_H

#include <Arduino.h>

class GSMController {
public:
    GSMController(uint8_t rxPin, uint8_t txPin, const String& phone);

    // Starts ESP32 UART2 and probes the SIM800C without blocking setup().
    void begin();

    // Performs a bounded amount of GSM work. Safe to call every loop().
    void update();

    // Queues one SMS only while GSM is ready; otherwise silently discards it.
    bool sendSms(const String& message);

    // True only when GSM completed setup and is idle.
    bool isReady() const;

private:
    enum GsmState {
        STATE_PROBE_SEND,
        STATE_PROBE_WAIT,
        STATE_TEXT_MODE_SEND,
        STATE_TEXT_MODE_WAIT,
        STATE_IDLE,
        STATE_SMS_RECIPIENT_SEND,
        STATE_SMS_PROMPT_WAIT,
        STATE_SMS_BODY_SEND,
        STATE_SMS_RESULT_WAIT,
        STATE_DISABLED
    };

    HardwareSerial _serial;
    const uint8_t _rxPin;
    const uint8_t _txPin;
    String _phoneNumber;
    GsmState _state;
    unsigned long _stateEnterTime;
    String _pendingMessage;
    bool _ready;
    uint8_t _initializationAttempts;
    String _responseBuffer;

    void transitionTo(GsmState newState);
    void disable();
    void processProbeWait();
    void processTextModeWait();
    void processSmsPromptWait();
    void processSmsResultWait();
    bool hasResponse(const char* expected) const;
    bool hasError() const;
    void readSerial();
};

#endif  // GSMCONTROLLER_H
