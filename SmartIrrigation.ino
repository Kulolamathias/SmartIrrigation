/* @file smart_irrigation.ino
 * @brief Main entry point – integrates irrigation, fertigation and GSM SMS.
 * @date 2026-06-15
 */

#include "PinsConfig.h"
#include "IrrigationController.h"
#include "FertigationController.h"
#include "GSMController.h"

// Create controller instances
IrrigationController irrigation(MOISTURE_SENSOR_PIN,
                                IRRIGATION_RELAY_PIN,
                                SOIL_DRY_THRESHOLD,
                                SOIL_WET_THRESHOLD,
                                SENSOR_SAMPLES);

FertigationController fertigation(FERTIGATION_RELAY_PIN,
                                  FERT_OFF_DURATION_MS,
                                  FERT_ON_DURATION_MS);

GSMController gsm(GSM_RX_PIN, GSM_TX_PIN, TARGET_PHONE_NUMBER);

// State tracking for SMS triggers
bool lastIrrigationState = false;
bool lastFertigationState = false;

void setup() {
    Serial.begin(9600);      // optional debug
    irrigation.begin();
    fertigation.begin();
    gsm.begin();

    Serial.println("System started. Irrigation, Fertigation & GSM active.");
}

void loop() {
    // Update all controllers
    irrigation.update();
    fertigation.update();
    gsm.update();

    // Detect pump state changes and send SMS (only when GSM ready)
    bool nowIrrigation = irrigation.isPumpOn();
    bool nowFertigation = fertigation.isPumpOn();

    if (nowIrrigation != lastIrrigationState && gsm.isReady()) {
        String msg;
        if (nowIrrigation) msg = "Irrigation pump TURNED ON";
        else msg = "Irrigation pump TURNED OFF";
        gsm.sendSms(msg);
    }

    if (nowFertigation != lastFertigationState && gsm.isReady()) {
        String msg;
        if (nowFertigation) msg = "Fertigation pump TURNED ON";
        else msg = "Fertigation pump TURNED OFF";
        gsm.sendSms(msg);
    }

    lastIrrigationState = nowIrrigation;
    lastFertigationState = nowFertigation;
}