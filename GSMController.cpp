/* @file GSMController.cpp
 * @brief Non‑blocking implementation of SMS sending via SIM800C.
 * @date 2026-06-15
 */

#include "GSMController.h"
#include "PinsConfig.h"

GSMController::GSMController(uint8_t rxPin, uint8_t txPin, const String& phone)
    : _serial(rxPin, txPin), _phoneNumber(phone), _state(STATE_POWER_ON), 
      _stateEnterTime(0), _ready(false) {}

void GSMController::begin() {
    _serial.begin(GSM_BAUD_RATE);
    transitionTo(STATE_POWER_ON);
}

void GSMController::update() {
    readSerial();  // always collect incoming data

    switch (_state) {
        case STATE_POWER_ON:        processPowerOn(); break;
        case STATE_WAIT_NETWORK:    processWaitNetwork(); break;
        case STATE_SET_TEXT_MODE:   processSetTextMode(); break;
        case STATE_IDLE:            break;
        case STATE_SEND_START:      processSendStart(); break;
        case STATE_SEND_CMD:        processSendCmd(); break;
        case STATE_SEND_MSG:        processSendMsg(); break;
        case STATE_SEND_CTRLZ:      processSendCtrlZ(); break;
        case STATE_WAIT_RESPONSE:   processWaitResponse(); break;
    }
}

bool GSMController::sendSms(const String& message) {
    if (!_ready) return false;
    if (_state != STATE_IDLE) return false;  // busy
    _pendingMessage = message;
    transitionTo(STATE_SEND_START);
    return true;
}

bool GSMController::isReady() const {
    return _ready;
}

void GSMController::transitionTo(GsmState newState) {
    _state = newState;
    _stateEnterTime = millis();
    _responseBuffer = "";   // clear buffer on state change
}

void GSMController::processPowerOn() {
    _serial.println("AT");
    transitionTo(STATE_WAIT_NETWORK);
}

void GSMController::processWaitNetwork() {
    if (_responseBuffer.indexOf("OK") >= 0) {
        // Give module extra time to register on network
        if (millis() - _stateEnterTime > GSM_NETWORK_WAIT_MS) {
            transitionTo(STATE_SET_TEXT_MODE);
        }
    } else if (millis() - _stateEnterTime > GSM_COMMAND_TIMEOUT_MS) {
        // Retry
        transitionTo(STATE_POWER_ON);
    }
}

void GSMController::processSetTextMode() {
    _serial.println("AT+CMGF=1");    // Set SMS text mode
    transitionTo(STATE_IDLE);
    _ready = true;
}

void GSMController::processSendStart() {
    // Send command to set recipient
    _serial.print("AT+CMGS=\"");
    _serial.print(_phoneNumber);
    _serial.println("\"");
    transitionTo(STATE_SEND_CMD);
}

void GSMController::processSendCmd() {
    if (_responseBuffer.indexOf('>') >= 0) {
        // Module ready for message content
        _serial.print(_pendingMessage);
        transitionTo(STATE_SEND_MSG);
    } else if (millis() - _stateEnterTime > GSM_COMMAND_TIMEOUT_MS) {
        // Failed – abort
        transitionTo(STATE_IDLE);
    }
}

void GSMController::processSendMsg() {
    // After printing the message, move to send CTRL+Z
    transitionTo(STATE_SEND_CTRLZ);
}

void GSMController::processSendCtrlZ() {
    // Send CTRL+Z (ASCII 26) to indicate end of message
    _serial.write(26);
    transitionTo(STATE_WAIT_RESPONSE);
}

void GSMController::processWaitResponse() {
    if (_responseBuffer.indexOf("OK") >= 0) {
        // SMS sent successfully
        transitionTo(STATE_IDLE);
    } else if (_responseBuffer.indexOf("ERROR") >= 0 || 
               millis() - _stateEnterTime > GSM_COMMAND_TIMEOUT_MS) {
        transitionTo(STATE_IDLE);
    }
}

void GSMController::readSerial() {
    while (_serial.available()) {
        char c = _serial.read();
        _responseBuffer += c;
    }
}