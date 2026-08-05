/* @file SmartIrrigation.ino
 * @brief ESP32 Smart Irrigation entry point.
 */

#include "PinsConfig.h"
#include "IrrigationController.h"
#include "FertigationController.h"
#include "GSMController.h"

IrrigationController irrigation(MOISTURE_SENSOR_PIN, IRRIGATION_RELAY_PIN, SENSOR_SAMPLES);
FertigationController fertigation(FERTIGATION_RELAY_PIN, FERT_OFF_DURATION_MS, FERT_ON_DURATION_MS);
GSMController gsm(GSM_RX_PIN, GSM_TX_PIN, TARGET_PHONE_NUMBER);

bool lastIrrigationState = false;
bool lastFertigationState = false;
unsigned long lastSensorDebugTime = 0;

void setup() {
    Serial.begin(115200);
    analogReadResolution(12);
    analogSetPinAttenuation(MOISTURE_SENSOR_PIN, ADC_11db);

    irrigation.begin();
    fertigation.begin();
    gsm.begin();
    Serial.println("System started.");
}

void loop() {
    irrigation.processConsole();
    irrigation.update();
    fertigation.update();
    gsm.update();

    if (ENABLE_SENSOR_DEBUG && irrigation.hasReading() &&
        millis() - lastSensorDebugTime >= SENSOR_DEBUG_INTERVAL_MS) {
        lastSensorDebugTime = millis();
        Serial.print("Moisture (12-bit): ");
        Serial.print(irrigation.lastMoisture());
        Serial.print(" | Dryness: ");
        if (irrigation.isCalibrated()) {
            Serial.print(irrigation.drynessPercent());
            Serial.print('%');
        } else {
            Serial.print("not calibrated");
        }
        Serial.print(" | Irrigation: ");
        Serial.println(irrigation.isPumpOn() ? "ON" : "OFF");
    }

    const bool nowIrrigation = irrigation.isPumpOn();
    const bool nowFertigation = fertigation.isPumpOn();

    if (nowIrrigation != lastIrrigationState && gsm.isReady()) {
        gsm.sendSms(nowIrrigation ? "Irrigation pump TURNED ON" : "Irrigation pump TURNED OFF");
    }
    if (nowFertigation != lastFertigationState && gsm.isReady()) {
        gsm.sendSms(nowFertigation ? "Fertigation pump TURNED ON" : "Fertigation pump TURNED OFF");
    }

    lastIrrigationState = nowIrrigation;
    lastFertigationState = nowFertigation;
}
