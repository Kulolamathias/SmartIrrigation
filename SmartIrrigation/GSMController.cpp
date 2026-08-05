/* @file GSMController.cpp
 * @brief Non-blocking, fail-isolated SMS implementation for SIM800C on ESP32.
 */

#include "GSMController.h"
#include "PinsConfig.h"

GSMController::GSMController(uint8_t rxPin, uint8_t txPin, const String& phone)
    : _serial(2), _rxPin(rxPin), _txPin(txPin), _phoneNumber(phone),
      _state(STATE_DISABLED), _stateEnterTime(0), _ready(false),
      _initializationAttempts(0) {}

void GSMController::begin() {
    // UART2 is independent from USB Serial used for optional diagnostics.
    _serial.begin(GSM_BAUD_RATE, SERIAL_8N1, _rxPin, _txPin);
    _initializationAttempts = 0;
    transitionTo(STATE_PROBE_SEND);
}

void GSMController::update() {
    // This is intentionally bounded so GSM cannot delay pump control.
    readSerial();

    switch (_state) {
        case STATE_PROBE_SEND:
            _serial.println("AT");
            ++_initializationAttempts;
            transitionTo(STATE_PROBE_WAIT);
            break;

        case STATE_PROBE_WAIT:
            processProbeWait();
            break;

        case STATE_TEXT_MODE_SEND:
            _serial.println("AT+CMGF=1");
            transitionTo(STATE_TEXT_MODE_WAIT);
            break;

        case STATE_TEXT_MODE_WAIT:
            processTextModeWait();
            break;

        case STATE_IDLE:
            break;

        case STATE_SMS_RECIPIENT_SEND:
            _serial.print("AT+CMGS=\"");
            _serial.print(_phoneNumber);
            _serial.println("\"");
            transitionTo(STATE_SMS_PROMPT_WAIT);
            break;

        case STATE_SMS_PROMPT_WAIT:
            processSmsPromptWait();
            break;

        case STATE_SMS_BODY_SEND:
            _serial.print(_pendingMessage);
            _serial.write(static_cast<uint8_t>(26));  // Ctrl+Z submits the SMS.
            transitionTo(STATE_SMS_RESULT_WAIT);
            break;

        case STATE_SMS_RESULT_WAIT:
            processSmsResultWait();
            break;

        case STATE_DISABLED:
            break;
    }
}

bool GSMController::sendSms(const String& message) {
    if (!_ready || _state != STATE_IDLE || message.length() == 0) {
        return false;
    }

    _pendingMessage = message;
    transitionTo(STATE_SMS_RECIPIENT_SEND);
    return true;
}

bool GSMController::isReady() const {
    return _ready;
}

void GSMController::transitionTo(GsmState newState) {
    _state = newState;
    _stateEnterTime = millis();
    _responseBuffer = "";
}

void GSMController::disable() {
    // GSM failure is contained here: no more commands or messages are sent.
    _ready = false;
    _pendingMessage = "";
    transitionTo(STATE_DISABLED);
}

void GSMController::processProbeWait() {
    if (hasResponse("OK")) {
        transitionTo(STATE_TEXT_MODE_SEND);
    } else if (hasError() || millis() - _stateEnterTime >= GSM_COMMAND_TIMEOUT_MS) {
        if (_initializationAttempts >= GSM_INITIALIZATION_ATTEMPTS) {
            disable();
        } else {
            transitionTo(STATE_PROBE_SEND);
        }
    }
}

void GSMController::processTextModeWait() {
    if (hasResponse("OK")) {
        _ready = true;
        transitionTo(STATE_IDLE);
    } else if (hasError() || millis() - _stateEnterTime >= GSM_COMMAND_TIMEOUT_MS) {
        disable();
    }
}

void GSMController::processSmsPromptWait() {
    if (hasResponse(">")) {
        transitionTo(STATE_SMS_BODY_SEND);
    } else if (hasError() || millis() - _stateEnterTime >= GSM_COMMAND_TIMEOUT_MS) {
        disable();
    }
}

void GSMController::processSmsResultWait() {
    if (hasResponse("OK")) {
        _pendingMessage = "";
        transitionTo(STATE_IDLE);
    } else if (hasError() || millis() - _stateEnterTime >= GSM_COMMAND_TIMEOUT_MS) {
        disable();
    }
}

bool GSMController::hasResponse(const char* expected) const {
    return _responseBuffer.indexOf(expected) >= 0;
}

bool GSMController::hasError() const {
    return hasResponse("ERROR") || hasResponse("+CMS ERROR");
}

void GSMController::readSerial() {
    // Limit processing to one short chunk per loop, even on a noisy UART.
    size_t bytesRead = 0;
    while (_serial.available() && bytesRead < GSM_MAX_RESPONSE_BYTES) {
        if (_responseBuffer.length() >= GSM_MAX_RESPONSE_BYTES) {
            _responseBuffer = "";
        }
        _responseBuffer += static_cast<char>(_serial.read());
        ++bytesRead;
    }
}
