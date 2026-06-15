/* @file GSMController.h
 * @brief Non‑blocking GSM SIM800C control for sending SMS.
 * @date 2026-06-15
 */

#ifndef GSMCONTROLLER_H
#define GSMCONTROLLER_H

#include <Arduino.h>
#include <SoftwareSerial.h>

class GSMController {
public:
    /** @brief Constructor.
     *  @param rxPin SoftwareSerial RX pin (to GSM TX).
     *  @param txPin SoftwareSerial TX pin (to GSM RX).
     *  @param phone Destination phone number for SMS.
     */
    GSMController(uint8_t rxPin, uint8_t txPin, const String& phone);

    /** @brief Initialises GSM module (non‑blocking state machine).
     *  Must be called once in setup().
     *  @return None.
     */
    void begin();

    /** @brief Updates GSM state machine – call frequently in loop().
     *  Handles initialisation and sending queued SMS.
     *  @return None.
     */
    void update();

    /** @brief Request to send an SMS.
     *  If no SMS is currently being sent, it will be queued.
     *  @param message Text content (max 160 characters).
     *  @return true if message was queued, false if busy.
     */
    bool sendSms(const String& message);

    /** @brief Returns true if GSM module is ready to send.
     *  @return true if initialised and idle.
     */
    bool isReady() const;

private:
    enum GsmState {
        STATE_POWER_ON,
        STATE_WAIT_NETWORK,
        STATE_SET_TEXT_MODE,
        STATE_IDLE,
        STATE_SEND_START,
        STATE_SEND_CMD,
        STATE_SEND_MSG,
        STATE_SEND_CTRLZ,
        STATE_WAIT_RESPONSE
    };

    SoftwareSerial _serial;
    String _phoneNumber;
    GsmState _state;
    unsigned long _stateEnterTime;
    String _pendingMessage;
    bool _ready;
    String _responseBuffer;

    void transitionTo(GsmState newState);
    void processPowerOn();
    void processWaitNetwork();
    void processSetTextMode();
    void processSendStart();
    void processSendCmd();
    void processSendMsg();
    void processSendCtrlZ();
    void processWaitResponse();
    void sendNextCommand(const String& cmd);
    bool checkResponse(const String& expected);
    void readSerial();
};

#endif // GSMCONTROLLER_H