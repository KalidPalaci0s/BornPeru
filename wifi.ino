#include <Arduino.h>
#include <ModestIoT.h>
#include "VaultSentinel.h"

static VaultSentinelDevice* vaultSentinelDevice = nullptr;

static void printCompanyAndDeveloperInformation() {
    Serial.println(Config::SEPARATOR_LINE);
    Serial.printf(" Company   : %s\n", Config::COMPANY_NAME);
    Serial.printf(" Website   : %s\n", Config::COMPANY_WEBSITE);
    Serial.printf(" Business  : %s\n", Config::COMPANY_BUSINESS);
    Serial.printf(" Product   : %s (%s)\n", Config::PRODUCT_NAME, Config::FIRMWARE_VERSION);
    Serial.printf(" Developer : %s (%s)\n", Config::DEVELOPER_FULL_NAME, Config::DEVELOPER_STUDENT_CODE);
    Serial.println(Config::SEPARATOR_LINE);
    Serial.println(" Boot: STAND_BY | StartAccess (green): ACTIVE | EndAccess (red): STAND_BY");
    Serial.println(" FAULT: HC-SR04 > 45 cm or RH > 60 % with T > 22 C");
    Serial.println(" ERROR: T > 26 C or T < 10 C, or vault open + mold risk (relay ON)");
    Serial.println(Config::SEPARATOR_LINE);
}

void setup() {
    Serial.begin(Config::SERIAL_BAUD_RATE);
    printCompanyAndDeveloperInformation();
    Device::setFirmwareVersion(Config::FIRMWARE_VERSION);
    vaultSentinelDevice = new VaultSentinelDevice();
    if (!vaultSentinelDevice->start()) {
        delete vaultSentinelDevice;
        vaultSentinelDevice = nullptr;
    }
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(Config::MAIN_LOOP_DELAY_IN_MILLISECONDS));
}
