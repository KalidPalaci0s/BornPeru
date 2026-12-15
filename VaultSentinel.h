#ifndef VAULT_SENTINEL_H
#define VAULT_SENTINEL_H

#include <Arduino.h>
#include <ModestIoT.h>
#include <memory>

namespace Config {
    constexpr const char* COMPANY_NAME = "Iron Mountain Incorporated";
    constexpr const char* COMPANY_WEBSITE = "https://www.ironmountain.com/";
    constexpr const char* COMPANY_BUSINESS = "Information management and secure storage of physical and digital assets";
    constexpr const char* PRODUCT_NAME = "VaultSentinel Edge Monitor";
    constexpr const char* FIRMWARE_VERSION = "VSEM-FW-1.0.0";
    constexpr const char* TELEMETRY_SCHEMA_VERSION = "1.0";
    constexpr const char* DEVELOPER_FULL_NAME = "Kalid Palacios Jauregui";
    constexpr const char* DEVELOPER_STUDENT_CODE = "u201913639";

    constexpr unsigned long SERIAL_BAUD_RATE = 115200;
    constexpr unsigned long MAIN_LOOP_DELAY_IN_MILLISECONDS = 60000;
    constexpr const char* LOG_PREFIX = "[VaultSentinel]";
    constexpr const char* SEPARATOR_LINE = "==========================================================";

    constexpr int START_ACCESS_BUTTON_PIN = 32;
    constexpr int END_ACCESS_BUTTON_PIN = 33;
    constexpr int CLIMATE_SENSOR_PIN = 15;
    constexpr int VAULT_DOOR_TRIGGER_PIN = 5;
    constexpr int VAULT_DOOR_ECHO_PIN = 18;
    constexpr int AIR_DUCT_TRIGGER_PIN = 19;
    constexpr int AIR_DUCT_ECHO_PIN = 23;
    constexpr int RELAY_MODULE_PIN = 26;
    constexpr int I2C_SDA_PIN = 21;
    constexpr int I2C_SCL_PIN = 22;

    constexpr float VAULT_OPEN_DISTANCE_IN_CENTIMETERS = 45.0f;
    constexpr float MOLD_RISK_HUMIDITY_IN_PERCENTAGE = 60.0f;
    constexpr float MOLD_RISK_TEMPERATURE_IN_CELSIUS = 22.0f;
    constexpr float CRITICAL_MAXIMUM_TEMPERATURE_IN_CELSIUS = 26.0f;
    constexpr float CRITICAL_MINIMUM_TEMPERATURE_IN_CELSIUS = 10.0f;

    constexpr float NOMINAL_TEMPERATURE_IN_CELSIUS = 18.0f;
    constexpr float TEMPERATURE_TOLERANCE_IN_CELSIUS = 8.0f;
    constexpr float HUMIDITY_PENALTY_THRESHOLD_IN_PERCENTAGE = 50.0f;
    constexpr float HUMIDITY_PENALTY_FACTOR = 0.5f;
    constexpr float MAXIMUM_SCORE = 100.0f;
    constexpr float MINIMUM_SCORE = 0.0f;
    constexpr float ROUNDING_OFFSET = 0.5f;

    constexpr unsigned long DEVICE_BASE_TICK_IN_MILLISECONDS = 100;
    constexpr uint8_t HARDWARE_TIMER_INDEX = 0;
    constexpr uint8_t ASYNC_ENGINE_QUEUE_DEPTH = 10;
    constexpr uint32_t CLIMATE_SAMPLING_PERIOD_IN_MILLISECONDS = 2000;
    constexpr uint32_t SEAL_SAMPLING_PERIOD_IN_MILLISECONDS = 500;
    constexpr uint32_t TELEMETRY_PUBLISH_PERIOD_IN_MILLISECONDS = 15000;
    constexpr uint8_t ACTIVE_SAMPLING_STRIDE = 1;
    constexpr uint8_t STAND_BY_CLIMATE_SAMPLING_STRIDE = 5;
    constexpr uint8_t STAND_BY_SEAL_SAMPLING_STRIDE = 6;
    constexpr unsigned long BUTTON_DEBOUNCE_IN_MILLISECONDS = 150;
    constexpr uint8_t SENSOR_FAULT_THRESHOLD = 3;
    constexpr uint32_t INVALID_TRIGGER_HANDLE = 0;

    constexpr uint8_t LCD_I2C_ADDRESS = 0x27;
    constexpr uint8_t LCD_COLUMN_COUNT = 16;
    constexpr uint8_t LCD_ROW_COUNT = 2;
    constexpr uint32_t I2C_FREQUENCY_IN_HERTZ = 100000;
    constexpr bool BACKLIGHT_INITIAL_STATE = false;
    constexpr uint8_t PRIMARY_LINE_INDEX = 0;
    constexpr uint8_t SECONDARY_LINE_INDEX = 1;
    constexpr size_t LINE_BUFFER_SIZE = 24;
    constexpr size_t INDEX_TEXT_BUFFER_SIZE = 8;
    constexpr const char* ACTIVE_LINE_FORMAT = "ACCESS ON | %s%%";
    constexpr const char* STAND_BY_LINE_FORMAT = "STAND_BY | %s%%";
    constexpr const char* ERROR_DETAIL_FORMAT = "AEI %s%% RLY ON";
    constexpr const char* INDEX_VALUE_FORMAT = "%d";
    constexpr const char* INDEX_UNKNOWN_TEXT = "--";
    constexpr const char* ACTIVE_STATUS_TEXT = "MODE: ACTIVE";
    constexpr const char* STAND_BY_STATUS_TEXT = "MODE: STAND_BY";
    constexpr const char* VAULT_OPEN_ALERT_TEXT = "ALERT: VAULT OPEN";
    constexpr const char* MOLD_RISK_ALERT_TEXT = "ALERT: MOLD RISK";
    constexpr const char* CRITICAL_CLIMATE_TEXT = "!! CRIT CLIMATE !!";
    constexpr const char* VAULT_FAILURE_TEXT = "!! VAULT FAIL !!";

    constexpr const char* WIFI_SSID = "Wokwi-GUEST";
    constexpr const char* WIFI_PASSWORD = "";
    constexpr unsigned long WIFI_CONNECTION_TIMEOUT_IN_MILLISECONDS = 15000;
    constexpr const char* MQTT_BROKER_HOST = "broker.hivemq.com";
    constexpr uint16_t MQTT_BROKER_PORT = 1883;
    constexpr const char* MQTT_TELEMETRY_TOPIC = "ironmountain/vaultsentinel/telemetry";
    constexpr const char* MQTT_CLIENT_IDENTIFIER = "vault-sentinel-edge-u20XXXXXXXX";
    constexpr const char* TIME_ZONE = "UTC0";
    constexpr const char* PRIMARY_NTP_SERVER = "pool.ntp.org";
    constexpr const char* SECONDARY_NTP_SERVER = "time.google.com";
    constexpr size_t MAC_ADDRESS_BUFFER_SIZE = 18;

    constexpr const char* DEVICE_MAC_ADDRESS_KEY = "deviceMacAddress";
    constexpr const char* OPERATION_MODE_KEY = "operationMode";
    constexpr const char* ACCESS_ACTIVE_KEY = "accessActive";
    constexpr const char* ARCHIVE_ENVIRONMENT_INDEX_KEY = "archiveEnvironmentIndex";
    constexpr const char* SYSTEM_STATE_KEY = "systemState";
    constexpr const char* RELAY_ENGAGED_KEY = "relayEngaged";
    constexpr const char* CREATED_AT_KEY = "createdAt";
    constexpr const char* CREATED_AT_FORMAT = "%Y-%m-%dT%H:%M:%SZ";
    constexpr size_t CREATED_AT_BUFFER_SIZE = 25;

    constexpr const char* ACTIVE_LABEL = "ACTIVE";
    constexpr const char* STAND_BY_LABEL = "STAND_BY";
    constexpr const char* FAULT_LABEL = "FAULT";
    constexpr const char* ERROR_LABEL = "ERROR";
}

namespace VaultSentinelEvents {
    constexpr int CLIMATE_SAMPLING_REQUESTED_EVENT_IDENTIFIER = 1001;
    constexpr int SEAL_SAMPLING_REQUESTED_EVENT_IDENTIFIER = 1002;
    constexpr int TELEMETRY_PUBLISH_REQUESTED_EVENT_IDENTIFIER = 1003;
    constexpr int OPERATION_MODE_CHANGED_EVENT_IDENTIFIER = 1010;
    constexpr int SYSTEM_STATE_CHANGED_EVENT_IDENTIFIER = 1011;
    constexpr int ENVIRONMENT_INDEX_UPDATED_EVENT_IDENTIFIER = 1012;
    constexpr Event OPERATION_MODE_CHANGED_EVENT{OPERATION_MODE_CHANGED_EVENT_IDENTIFIER};
    constexpr Event SYSTEM_STATE_CHANGED_EVENT{SYSTEM_STATE_CHANGED_EVENT_IDENTIFIER};
    constexpr Event ENVIRONMENT_INDEX_UPDATED_EVENT{ENVIRONMENT_INDEX_UPDATED_EVENT_IDENTIFIER};
}

namespace VaultSentinelCommands {
    constexpr int START_ACCESS_SESSION_COMMAND_IDENTIFIER = 1100;
    constexpr int END_ACCESS_SESSION_COMMAND_IDENTIFIER = 1101;
    constexpr int EVALUATE_VAULT_CONDITIONS_COMMAND_IDENTIFIER = 1102;
    constexpr Command START_ACCESS_SESSION_COMMAND{START_ACCESS_SESSION_COMMAND_IDENTIFIER};
    constexpr Command END_ACCESS_SESSION_COMMAND{END_ACCESS_SESSION_COMMAND_IDENTIFIER};
    constexpr Command EVALUATE_VAULT_CONDITIONS_COMMAND{EVALUATE_VAULT_CONDITIONS_COMMAND_IDENTIFIER};
}

enum class OperationMode : uint8_t { Active, StandBy };
enum class ConditionSeverity : uint8_t { Normal, Fault, Error };
enum class SystemState : uint8_t { Active, StandBy, Fault, Error };
enum class AlertCause : uint8_t { None, VaultOpen, MoldRisk, CriticalClimate, VaultFailure };

const char* toLabel(OperationMode mode);
const char* toLabel(SystemState state);

struct VaultReadings {
    bool hasClimateReading = false;
    float temperatureInCelsius = 0.0f;
    float relativeHumidityInPercentage = 0.0f;
    bool hasVaultDoorReading = false;
    float vaultDoorDistanceInCentimeters = 0.0f;
    bool hasAirDuctReading = false;
    float airDuctDistanceInCentimeters = 0.0f;
};

struct ConditionAssessment {
    ConditionSeverity severity = ConditionSeverity::Normal;
    AlertCause cause = AlertCause::None;
    bool operator==(const ConditionAssessment& other) const { return severity == other.severity && cause == other.cause; }
    bool operator!=(const ConditionAssessment& other) const { return !(*this == other); }
};

struct VaultSentinelState {
    bool accessActive = false;
    OperationMode operationMode = OperationMode::StandBy;
    ConditionAssessment assessment{};
    VaultReadings readings{};
    bool hasArchiveEnvironmentIndex = false;
    float archiveEnvironmentIndex = 0.0f;
};

struct DisplayFrame {
    char primaryLine[Config::LINE_BUFFER_SIZE] = {};
    char secondaryLine[Config::LINE_BUFFER_SIZE] = {};
    bool backlightOn = false;
};

struct TelemetrySnapshot {
    OperationMode operationMode = OperationMode::StandBy;
    bool accessActive = false;
    float archiveEnvironmentIndex = 0.0f;
    SystemState systemState = SystemState::StandBy;
    bool relayEngaged = false;
};

class ArchiveEnvironmentIndexCalculator {
public:
    static float calculate(float temperatureInCelsius, float relativeHumidityInPercentage);
    static int32_t toDisplayPercentage(float archiveEnvironmentIndex);
private:
    static float clampToScoreRange(float score);
};

class VaultConditionEvaluator {
public:
    static ConditionAssessment evaluate(const VaultReadings& readings);
};

class SamplingCadencePolicy {
private:
    const uint8_t activeStride;
    const uint8_t standByStride;
    uint8_t elapsedTicks = 0;
    bool immediateReadingPending = true;
public:
    SamplingCadencePolicy(uint8_t activeStride, uint8_t standByStride);
    bool shouldSample(OperationMode mode);
    void requestImmediateReading();
    uint32_t getEffectivePeriodInMilliseconds(OperationMode mode, uint32_t scheduledPeriodInMilliseconds) const;
};

class AccessSessionCommandHandler : public CommandHandler {
private:
    VaultSentinelState& state;
    EventHandler& eventSink;
    void applyAccessState(bool accessActive);
public:
    AccessSessionCommandHandler(VaultSentinelState& state, EventHandler& eventSink);
    void handle(Command command) override;
};

class VaultConditionCommandHandler : public CommandHandler {
private:
    VaultSentinelState& state;
    const DhtSensor& climateSensor;
    const UltrasonicSensor& vaultDoorSensor;
    const UltrasonicSensor& airDuctSensor;
    EventHandler& eventSink;
    VaultReadings captureReadings() const;
    bool refreshArchiveEnvironmentIndex(const VaultReadings& readings);
public:
    VaultConditionCommandHandler(VaultSentinelState& state, const DhtSensor& climateSensor,
                                 const UltrasonicSensor& vaultDoorSensor, const UltrasonicSensor& airDuctSensor,
                                 EventHandler& eventSink);
    void handle(Command command) override;
};

class VaultSentinelQueryHandler {
private:
    const VaultSentinelState& state;
    const RelayActuator& relayModule;
    void formatArchiveEnvironmentIndex(char* buffer, size_t bufferSize) const;
    const char* getAlertText() const;
public:
    VaultSentinelQueryHandler(const VaultSentinelState& state, const RelayActuator& relayModule);
    OperationMode getOperationMode() const;
    SystemState getSystemState() const;
    bool isRelayEngagementRequired() const;
    DisplayFrame getDisplayFrame() const;
    TelemetrySnapshot getTelemetrySnapshot() const;
};

class VaultSentinelTelemetryPackage : public TelemetryPackage {
private:
    char deviceMacAddress[Config::MAC_ADDRESS_BUFFER_SIZE] = {};
    const char* operationModeLabel;
    bool accessActive;
    float archiveEnvironmentIndex;
    const char* systemStateLabel;
    bool relayEngaged;
    char createdAt[Config::CREATED_AT_BUFFER_SIZE] = {};
public:
    VaultSentinelTelemetryPackage(const char* deviceMacAddress, const TelemetrySnapshot& snapshot);
    void write(TelemetryWriter& writer) const override;
};

class VaultSentinelDevice : public Device {
private:
    WiFiConnectivityDriver transportDriver;
    mutable MqttGatewayClient gatewayClient;
    ArduinoI2cBus i2cBus;
    Button startAccessButton;
    Button endAccessButton;
    DhtSensor climateSensor;
    UltrasonicSensor vaultDoorSensor;
    UltrasonicSensor airDuctSensor;
    RelayActuator relayModule;
    CharacterLcdDisplay statusDisplay;
    VaultSentinelState state;
    AccessSessionCommandHandler accessSessionCommandHandler;
    VaultConditionCommandHandler vaultConditionCommandHandler;
    VaultSentinelQueryHandler queryHandler;
    SamplingCadencePolicy climateSamplingCadence;
    SamplingCadencePolicy sealSamplingCadence;
    char deviceMacAddress[Config::MAC_ADDRESS_BUFFER_SIZE] = {};

    void initializeConnectivity();
    bool initializeDisplay();
    bool registerSamplingSources();
    void onAccessButtonPressed(const Event& event);
    void onClimateSamplingRequested();
    void onSealSamplingRequested();
    void onSensorDataRead(const Event& event);
    void onOperationModeChanged();
    void publishTelemetry();
    void applyOutputInvariants();
    void applyDisplayInvariant();

protected:
    void processQueuedTelemetryData(const TelemetryPackage* rawQueueItemPayload) const override;
    void maintainNetworkServices() const override;

public:
    VaultSentinelDevice();
    ~VaultSentinelDevice() override;
    bool start();
    void on(Event event) override;
    void handle(Command command) override;
};

#endif
