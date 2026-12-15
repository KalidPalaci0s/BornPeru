#include "VaultSentinel.h"
#include <WiFi.h>
#include <cmath>
#include <cstdio>
#include <ctime>

const char* toLabel(const OperationMode mode) {
    return mode == OperationMode::Active ? Config::ACTIVE_LABEL : Config::STAND_BY_LABEL;
}

const char* toLabel(const SystemState state) {
    switch (state) {
        case SystemState::Active: return Config::ACTIVE_LABEL;
        case SystemState::StandBy: return Config::STAND_BY_LABEL;
        case SystemState::Fault: return Config::FAULT_LABEL;
        case SystemState::Error: return Config::ERROR_LABEL;
    }
    return Config::STAND_BY_LABEL;
}

float ArchiveEnvironmentIndexCalculator::calculate(const float temperatureInCelsius,
                                                   const float relativeHumidityInPercentage) {
    const float temperatureDeviation = std::fabs(temperatureInCelsius - Config::NOMINAL_TEMPERATURE_IN_CELSIUS);
    const float baseScore = temperatureDeviation >= Config::TEMPERATURE_TOLERANCE_IN_CELSIUS
        ? Config::MINIMUM_SCORE
        : Config::MAXIMUM_SCORE - (temperatureDeviation / Config::TEMPERATURE_TOLERANCE_IN_CELSIUS) * Config::MAXIMUM_SCORE;
    const float humidityPenalty = std::fmax(
        Config::MINIMUM_SCORE,
        (relativeHumidityInPercentage - Config::HUMIDITY_PENALTY_THRESHOLD_IN_PERCENTAGE) * Config::HUMIDITY_PENALTY_FACTOR);
    return clampToScoreRange(baseScore - humidityPenalty);
}

int32_t ArchiveEnvironmentIndexCalculator::toDisplayPercentage(const float archiveEnvironmentIndex) {
    return static_cast<int32_t>(clampToScoreRange(archiveEnvironmentIndex) + Config::ROUNDING_OFFSET);
}

float ArchiveEnvironmentIndexCalculator::clampToScoreRange(const float score) {
    if (score < Config::MINIMUM_SCORE) return Config::MINIMUM_SCORE;
    if (score > Config::MAXIMUM_SCORE) return Config::MAXIMUM_SCORE;
    return score;
}

ConditionAssessment VaultConditionEvaluator::evaluate(const VaultReadings& readings) {
    const bool vaultOpen =
        (readings.hasVaultDoorReading && readings.vaultDoorDistanceInCentimeters > Config::VAULT_OPEN_DISTANCE_IN_CENTIMETERS) ||
        (readings.hasAirDuctReading && readings.airDuctDistanceInCentimeters > Config::VAULT_OPEN_DISTANCE_IN_CENTIMETERS);
    const bool moldRisk = readings.hasClimateReading &&
        readings.relativeHumidityInPercentage > Config::MOLD_RISK_HUMIDITY_IN_PERCENTAGE &&
        readings.temperatureInCelsius > Config::MOLD_RISK_TEMPERATURE_IN_CELSIUS;
    const bool climateCritical = readings.hasClimateReading &&
        (readings.temperatureInCelsius > Config::CRITICAL_MAXIMUM_TEMPERATURE_IN_CELSIUS ||
         readings.temperatureInCelsius < Config::CRITICAL_MINIMUM_TEMPERATURE_IN_CELSIUS);

    if (climateCritical) return {ConditionSeverity::Error, AlertCause::CriticalClimate};
    if (vaultOpen && moldRisk) return {ConditionSeverity::Error, AlertCause::VaultFailure};
    if (vaultOpen) return {ConditionSeverity::Fault, AlertCause::VaultOpen};
    if (moldRisk) return {ConditionSeverity::Fault, AlertCause::MoldRisk};
    return {ConditionSeverity::Normal, AlertCause::None};
}

SamplingCadencePolicy::SamplingCadencePolicy(const uint8_t activeStride, const uint8_t standByStride)
    : activeStride(activeStride), standByStride(standByStride) {}

bool SamplingCadencePolicy::shouldSample(const OperationMode mode) {
    if (immediateReadingPending) {
        immediateReadingPending = false;
        elapsedTicks = 0;
        return true;
    }
    const uint8_t stride = mode == OperationMode::Active ? activeStride : standByStride;
    if (++elapsedTicks >= stride) {
        elapsedTicks = 0;
        return true;
    }
    return false;
}

void SamplingCadencePolicy::requestImmediateReading() {
    immediateReadingPending = true;
}

uint32_t SamplingCadencePolicy::getEffectivePeriodInMilliseconds(const OperationMode mode,
                                                                 const uint32_t scheduledPeriodInMilliseconds) const {
    return scheduledPeriodInMilliseconds * (mode == OperationMode::Active ? activeStride : standByStride);
}

AccessSessionCommandHandler::AccessSessionCommandHandler(VaultSentinelState& state, EventHandler& eventSink)
    : state(state), eventSink(eventSink) {}

void AccessSessionCommandHandler::handle(const Command command) {
    if (command.identifier == VaultSentinelCommands::START_ACCESS_SESSION_COMMAND_IDENTIFIER) {
        applyAccessState(true);
    } else if (command.identifier == VaultSentinelCommands::END_ACCESS_SESSION_COMMAND_IDENTIFIER) {
        applyAccessState(false);
    }
}

void AccessSessionCommandHandler::applyAccessState(const bool accessActive) {
    const OperationMode requestedMode = accessActive ? OperationMode::Active : OperationMode::StandBy;
    if (state.accessActive == accessActive && state.operationMode == requestedMode) return;
    state.accessActive = accessActive;
    state.operationMode = requestedMode;
    eventSink.on(VaultSentinelEvents::OPERATION_MODE_CHANGED_EVENT);
}

VaultConditionCommandHandler::VaultConditionCommandHandler(VaultSentinelState& state, const DhtSensor& climateSensor,
                                                           const UltrasonicSensor& vaultDoorSensor,
                                                           const UltrasonicSensor& airDuctSensor,
                                                           EventHandler& eventSink)
    : state(state), climateSensor(climateSensor), vaultDoorSensor(vaultDoorSensor),
      airDuctSensor(airDuctSensor), eventSink(eventSink) {}

void VaultConditionCommandHandler::handle(const Command command) {
    if (command.identifier != VaultSentinelCommands::EVALUATE_VAULT_CONDITIONS_COMMAND_IDENTIFIER) return;

    state.readings = captureReadings();
    const bool indexChanged = refreshArchiveEnvironmentIndex(state.readings);
    const ConditionAssessment assessment = VaultConditionEvaluator::evaluate(state.readings);
    const bool assessmentChanged = assessment != state.assessment;
    state.assessment = assessment;

    if (assessmentChanged) {
        eventSink.on(VaultSentinelEvents::SYSTEM_STATE_CHANGED_EVENT);
    } else if (indexChanged) {
        eventSink.on(VaultSentinelEvents::ENVIRONMENT_INDEX_UPDATED_EVENT);
    }
}

VaultReadings VaultConditionCommandHandler::captureReadings() const {
    VaultReadings readings;
    readings.hasClimateReading = climateSensor.hasValidReading();
    readings.temperatureInCelsius = climateSensor.getTemperatureInCelsius();
    readings.relativeHumidityInPercentage = climateSensor.getRelativeHumidityInPercentage();
    readings.hasVaultDoorReading = vaultDoorSensor.hasValidReading();
    readings.vaultDoorDistanceInCentimeters = vaultDoorSensor.getDistanceInCentimeters();
    readings.hasAirDuctReading = airDuctSensor.hasValidReading();
    readings.airDuctDistanceInCentimeters = airDuctSensor.getDistanceInCentimeters();
    return readings;
}

bool VaultConditionCommandHandler::refreshArchiveEnvironmentIndex(const VaultReadings& readings) {
    if (!readings.hasClimateReading) return false;
    const float updatedIndex = ArchiveEnvironmentIndexCalculator::calculate(
        readings.temperatureInCelsius, readings.relativeHumidityInPercentage);
    const bool displayedIndexChanged = !state.hasArchiveEnvironmentIndex ||
        ArchiveEnvironmentIndexCalculator::toDisplayPercentage(updatedIndex) !=
        ArchiveEnvironmentIndexCalculator::toDisplayPercentage(state.archiveEnvironmentIndex);
    state.archiveEnvironmentIndex = updatedIndex;
    state.hasArchiveEnvironmentIndex = true;
    return displayedIndexChanged;
}

VaultSentinelQueryHandler::VaultSentinelQueryHandler(const VaultSentinelState& state, const RelayActuator& relayModule)
    : state(state), relayModule(relayModule) {}

OperationMode VaultSentinelQueryHandler::getOperationMode() const {
    return state.operationMode;
}

SystemState VaultSentinelQueryHandler::getSystemState() const {
    if (state.assessment.severity == ConditionSeverity::Error) return SystemState::Error;
    if (state.assessment.severity == ConditionSeverity::Fault) return SystemState::Fault;
    return state.operationMode == OperationMode::Active ? SystemState::Active : SystemState::StandBy;
}

bool VaultSentinelQueryHandler::isRelayEngagementRequired() const {
    return getSystemState() == SystemState::Error;
}

DisplayFrame VaultSentinelQueryHandler::getDisplayFrame() const {
    DisplayFrame frame;
    const SystemState systemState = getSystemState();
    frame.backlightOn = systemState != SystemState::StandBy;

    char indexText[Config::INDEX_TEXT_BUFFER_SIZE];
    formatArchiveEnvironmentIndex(indexText, sizeof(indexText));

    if (systemState == SystemState::Error) {
        snprintf(frame.primaryLine, sizeof(frame.primaryLine), "%s", getAlertText());
        snprintf(frame.secondaryLine, sizeof(frame.secondaryLine), Config::ERROR_DETAIL_FORMAT, indexText);
        return frame;
    }

    const bool active = state.operationMode == OperationMode::Active;
    snprintf(frame.primaryLine, sizeof(frame.primaryLine),
             active ? Config::ACTIVE_LINE_FORMAT : Config::STAND_BY_LINE_FORMAT, indexText);
    const char* secondaryText = systemState == SystemState::Fault
        ? getAlertText()
        : (active ? Config::ACTIVE_STATUS_TEXT : Config::STAND_BY_STATUS_TEXT);
    snprintf(frame.secondaryLine, sizeof(frame.secondaryLine), "%s", secondaryText);
    return frame;
}

TelemetrySnapshot VaultSentinelQueryHandler::getTelemetrySnapshot() const {
    TelemetrySnapshot snapshot;
    snapshot.operationMode = state.operationMode;
    snapshot.accessActive = state.accessActive;
    snapshot.archiveEnvironmentIndex = state.archiveEnvironmentIndex;
    snapshot.systemState = getSystemState();
    snapshot.relayEngaged = relayModule.isActive();
    return snapshot;
}

void VaultSentinelQueryHandler::formatArchiveEnvironmentIndex(char* buffer, const size_t bufferSize) const {
    if (!state.hasArchiveEnvironmentIndex) {
        snprintf(buffer, bufferSize, "%s", Config::INDEX_UNKNOWN_TEXT);
        return;
    }
    snprintf(buffer, bufferSize, Config::INDEX_VALUE_FORMAT,
             static_cast<int>(ArchiveEnvironmentIndexCalculator::toDisplayPercentage(state.archiveEnvironmentIndex)));
}

const char* VaultSentinelQueryHandler::getAlertText() const {
    switch (state.assessment.cause) {
        case AlertCause::VaultOpen: return Config::VAULT_OPEN_ALERT_TEXT;
        case AlertCause::MoldRisk: return Config::MOLD_RISK_ALERT_TEXT;
        case AlertCause::CriticalClimate: return Config::CRITICAL_CLIMATE_TEXT;
        case AlertCause::VaultFailure: return Config::VAULT_FAILURE_TEXT;
        case AlertCause::None: break;
    }
    return "";
}

VaultSentinelTelemetryPackage::VaultSentinelTelemetryPackage(const char* deviceMacAddress,
                                                             const TelemetrySnapshot& snapshot)
    : operationModeLabel(toLabel(snapshot.operationMode)),
      accessActive(snapshot.accessActive),
      archiveEnvironmentIndex(snapshot.archiveEnvironmentIndex),
      systemStateLabel(toLabel(snapshot.systemState)),
      relayEngaged(snapshot.relayEngaged) {
    schemaVersionValue = String(Config::TELEMETRY_SCHEMA_VERSION);
    snprintf(this->deviceMacAddress, sizeof(this->deviceMacAddress), "%s", deviceMacAddress);
    const time_t currentTime = time(nullptr);
    struct tm utcTime = {};
    gmtime_r(&currentTime, &utcTime);
    strftime(createdAt, sizeof(createdAt), Config::CREATED_AT_FORMAT, &utcTime);
}

void VaultSentinelTelemetryPackage::write(TelemetryWriter& writer) const {
    writer.field(Config::DEVICE_MAC_ADDRESS_KEY, deviceMacAddress);
    writer.field(Config::OPERATION_MODE_KEY, operationModeLabel);
    writer.field(Config::ACCESS_ACTIVE_KEY, accessActive);
    writer.field(Config::ARCHIVE_ENVIRONMENT_INDEX_KEY, archiveEnvironmentIndex);
    writer.field(Config::SYSTEM_STATE_KEY, systemStateLabel);
    writer.field(Config::RELAY_ENGAGED_KEY, relayEngaged);
    writer.field(Config::CREATED_AT_KEY, createdAt);
}

VaultSentinelDevice::VaultSentinelDevice()
    : Device(Config::DEVICE_BASE_TICK_IN_MILLISECONDS, Config::HARDWARE_TIMER_INDEX),
      transportDriver(Config::WIFI_SSID, Config::WIFI_PASSWORD),
      gatewayClient(transportDriver, transportDriver.getNetworkSocket(), Config::MQTT_BROKER_HOST,
                    Config::MQTT_BROKER_PORT, Config::MQTT_TELEMETRY_TOPIC, Config::MQTT_CLIENT_IDENTIFIER),
      i2cBus(),
      startAccessButton(Config::START_ACCESS_BUTTON_PIN, Config::BUTTON_DEBOUNCE_IN_MILLISECONDS, this),
      endAccessButton(Config::END_ACCESS_BUTTON_PIN, Config::BUTTON_DEBOUNCE_IN_MILLISECONDS, this),
      climateSensor(Config::CLIMATE_SENSOR_PIN, DhtSensor::SENSOR_MODEL_DHT22, this),
      vaultDoorSensor(Config::VAULT_DOOR_TRIGGER_PIN, Config::VAULT_DOOR_ECHO_PIN, this),
      airDuctSensor(Config::AIR_DUCT_TRIGGER_PIN, Config::AIR_DUCT_ECHO_PIN, this),
      relayModule(Config::RELAY_MODULE_PIN, false, nullptr),
      statusDisplay(i2cBus, Config::LCD_I2C_ADDRESS, Config::LCD_COLUMN_COUNT, Config::LCD_ROW_COUNT,
                    Config::BACKLIGHT_INITIAL_STATE, nullptr),
      state(),
      accessSessionCommandHandler(state, *this),
      vaultConditionCommandHandler(state, climateSensor, vaultDoorSensor, airDuctSensor, *this),
      queryHandler(state, relayModule),
      climateSamplingCadence(Config::ACTIVE_SAMPLING_STRIDE, Config::STAND_BY_CLIMATE_SAMPLING_STRIDE),
      sealSamplingCadence(Config::ACTIVE_SAMPLING_STRIDE, Config::STAND_BY_SEAL_SAMPLING_STRIDE) {}

VaultSentinelDevice::~VaultSentinelDevice() {
    stopAsynchronousEngine();
}

bool VaultSentinelDevice::start() {
    initializeConnectivity();
    if (!initializeDisplay()) return false;

    if (!registerSamplingSources()) {
        rollbackSensorRegistrations();
        Serial.printf("%s Sampling source registration failed.\n", Config::LOG_PREFIX);
        return false;
    }

    applyOutputInvariants();

    if (!initializeAsynchronousEngine(Config::ASYNC_ENGINE_QUEUE_DEPTH)) {
        rollbackSensorRegistrations();
        Serial.printf("%s Asynchronous engine startup failed.\n", Config::LOG_PREFIX);
        return false;
    }

    Serial.printf("%s Running. Initial state: %s (accessActive=false).\n",
                  Config::LOG_PREFIX, toLabel(queryHandler.getSystemState()));
    return true;
}

void VaultSentinelDevice::initializeConnectivity() {
    Serial.printf("%s Connecting to Wi-Fi '%s'...\n", Config::LOG_PREFIX, Config::WIFI_SSID);
    transportDriver.connect();
    if (transportDriver.waitForConnection(Config::WIFI_CONNECTION_TIMEOUT_IN_MILLISECONDS)) {
        Serial.printf("%s Wi-Fi connected.\n", Config::LOG_PREFIX);
        TimeSynchronizationDriver::initialize(Config::TIME_ZONE, Config::PRIMARY_NTP_SERVER, Config::SECONDARY_NTP_SERVER);
    } else {
        Serial.printf("%s Wi-Fi not available yet; telemetry will retry.\n", Config::LOG_PREFIX);
    }
    snprintf(deviceMacAddress, sizeof(deviceMacAddress), "%s", WiFi.macAddress().c_str());
    Serial.printf("%s Device MAC address: %s\n", Config::LOG_PREFIX, deviceMacAddress);
    setTelemetryGateway(&gatewayClient);
}

bool VaultSentinelDevice::initializeDisplay() {
    const I2cBusConfiguration busConfiguration{Config::I2C_SDA_PIN, Config::I2C_SCL_PIN, Config::I2C_FREQUENCY_IN_HERTZ};
    if (i2cBus.start(busConfiguration) != I2cStatus::Ok || !statusDisplay.start()) {
        Serial.printf("%s LCD startup failed.\n", Config::LOG_PREFIX);
        return false;
    }
    return true;
}

bool VaultSentinelDevice::registerSamplingSources() {
    climateSensor.setFaultThreshold(Config::SENSOR_FAULT_THRESHOLD);
    vaultDoorSensor.setFaultThreshold(Config::SENSOR_FAULT_THRESHOLD);
    airDuctSensor.setFaultThreshold(Config::SENSOR_FAULT_THRESHOLD);

    const bool climateRegistered = appendSensorToScheduler(
        this, VaultSentinelEvents::CLIMATE_SAMPLING_REQUESTED_EVENT_IDENTIFIER,
        Config::CLIMATE_SAMPLING_PERIOD_IN_MILLISECONDS,
        climateSensor.getEffectiveMinimalSamplingIntervalInMilliseconds());
    const bool sealRegistered = appendSensorToScheduler(
        this, VaultSentinelEvents::SEAL_SAMPLING_REQUESTED_EVENT_IDENTIFIER,
        Config::SEAL_SAMPLING_PERIOD_IN_MILLISECONDS,
        vaultDoorSensor.getEffectiveMinimalSamplingIntervalInMilliseconds());
    const bool telemetryRegistered = appendSensorToScheduler(
        this, VaultSentinelEvents::TELEMETRY_PUBLISH_REQUESTED_EVENT_IDENTIFIER,
        Config::TELEMETRY_PUBLISH_PERIOD_IN_MILLISECONDS);
    const bool startButtonRegistered = appendSensorToTriggeringScheduler(
        &startAccessButton, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER, FALLING) != Config::INVALID_TRIGGER_HANDLE;
    const bool endButtonRegistered = appendSensorToTriggeringScheduler(
        &endAccessButton, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER, FALLING) != Config::INVALID_TRIGGER_HANDLE;

    return climateRegistered && sealRegistered && telemetryRegistered && startButtonRegistered && endButtonRegistered;
}

void VaultSentinelDevice::on(const Event event) {
    switch (event.identifier) {
        case Button::BUTTON_PRESSED_EVENT_IDENTIFIER:
            onAccessButtonPressed(event);
            break;
        case VaultSentinelEvents::CLIMATE_SAMPLING_REQUESTED_EVENT_IDENTIFIER:
            onClimateSamplingRequested();
            break;
        case VaultSentinelEvents::SEAL_SAMPLING_REQUESTED_EVENT_IDENTIFIER:
            onSealSamplingRequested();
            break;
        case VaultSentinelEvents::TELEMETRY_PUBLISH_REQUESTED_EVENT_IDENTIFIER:
            publishTelemetry();
            break;
        case Sensor::DATA_READ_EVENT_IDENTIFIER:
            onSensorDataRead(event);
            break;
        case Sensor::SENSOR_FAULT_EVENT_IDENTIFIER:
            Serial.printf("%s Sensor read fault on GPIO %d.\n", Config::LOG_PREFIX, event.sourceId);
            break;
        case VaultSentinelEvents::OPERATION_MODE_CHANGED_EVENT_IDENTIFIER:
            onOperationModeChanged();
            break;
        case VaultSentinelEvents::SYSTEM_STATE_CHANGED_EVENT_IDENTIFIER:
            Serial.printf("%s System state -> %s\n", Config::LOG_PREFIX, toLabel(queryHandler.getSystemState()));
            applyOutputInvariants();
            break;
        case VaultSentinelEvents::ENVIRONMENT_INDEX_UPDATED_EVENT_IDENTIFIER:
            applyDisplayInvariant();
            break;
        default:
            break;
    }
}

void VaultSentinelDevice::handle(const Command command) {
    switch (command.identifier) {
        case VaultSentinelCommands::START_ACCESS_SESSION_COMMAND_IDENTIFIER:
        case VaultSentinelCommands::END_ACCESS_SESSION_COMMAND_IDENTIFIER:
            accessSessionCommandHandler.handle(command);
            break;
        case VaultSentinelCommands::EVALUATE_VAULT_CONDITIONS_COMMAND_IDENTIFIER:
            vaultConditionCommandHandler.handle(command);
            break;
        default:
            break;
    }
}

void VaultSentinelDevice::onAccessButtonPressed(const Event& event) {
    if (event.sourceId == Config::START_ACCESS_BUTTON_PIN) {
        Serial.printf("%s StartAccessButton pressed.\n", Config::LOG_PREFIX);
        handle(VaultSentinelCommands::START_ACCESS_SESSION_COMMAND);
    } else if (event.sourceId == Config::END_ACCESS_BUTTON_PIN) {
        Serial.printf("%s EndAccessButton pressed.\n", Config::LOG_PREFIX);
        handle(VaultSentinelCommands::END_ACCESS_SESSION_COMMAND);
    }
}

void VaultSentinelDevice::onClimateSamplingRequested() {
    if (climateSamplingCadence.shouldSample(queryHandler.getOperationMode())) {
        climateSensor.on(Sensor::MEASURE_DATA_REQUESTED_EVENT);
    }
}

void VaultSentinelDevice::onSealSamplingRequested() {
    if (sealSamplingCadence.shouldSample(queryHandler.getOperationMode())) {
        vaultDoorSensor.on(Sensor::MEASURE_DATA_REQUESTED_EVENT);
        airDuctSensor.on(Sensor::MEASURE_DATA_REQUESTED_EVENT);
    }
}

void VaultSentinelDevice::onSensorDataRead(const Event& event) {
    if (event.sourceId == climateSensor.getPin()) {
        Serial.printf("%s DHT22: temperatureC=%.1f humidityPct=%.1f\n", Config::LOG_PREFIX,
                      climateSensor.getTemperatureInCelsius(), climateSensor.getRelativeHumidityInPercentage());
    } else if (event.sourceId == vaultDoorSensor.getPin()) {
        Serial.printf("%s Vault door: %.1f cm\n", Config::LOG_PREFIX, vaultDoorSensor.getDistanceInCentimeters());
    } else if (event.sourceId == airDuctSensor.getPin()) {
        Serial.printf("%s Air duct damper: %.1f cm\n", Config::LOG_PREFIX, airDuctSensor.getDistanceInCentimeters());
    }
    handle(VaultSentinelCommands::EVALUATE_VAULT_CONDITIONS_COMMAND);
}

void VaultSentinelDevice::onOperationModeChanged() {
    const OperationMode mode = queryHandler.getOperationMode();
    if (mode == OperationMode::Active) {
        climateSamplingCadence.requestImmediateReading();
        sealSamplingCadence.requestImmediateReading();
    }
    Serial.printf("%s Operation mode -> %s | DHT22 every %lu ms, HC-SR04 every %lu ms | systemState=%s\n",
                  Config::LOG_PREFIX, toLabel(mode),
                  static_cast<unsigned long>(climateSamplingCadence.getEffectivePeriodInMilliseconds(
                      mode, Config::CLIMATE_SAMPLING_PERIOD_IN_MILLISECONDS)),
                  static_cast<unsigned long>(sealSamplingCadence.getEffectivePeriodInMilliseconds(
                      mode, Config::SEAL_SAMPLING_PERIOD_IN_MILLISECONDS)),
                  toLabel(queryHandler.getSystemState()));
    applyOutputInvariants();
}

void VaultSentinelDevice::publishTelemetry() {
    auto telemetryPackage = std::make_unique<VaultSentinelTelemetryPackage>(
        deviceMacAddress, queryHandler.getTelemetrySnapshot());
    if (!enqueueTelemetryPayload(std::move(telemetryPackage))) {
        Serial.printf("%s Telemetry queue full; snapshot dropped.\n", Config::LOG_PREFIX);
    }
}

void VaultSentinelDevice::applyOutputInvariants() {
    const bool relayRequired = queryHandler.isRelayEngagementRequired();
    if (relayRequired != relayModule.isActive()) {
        relayModule.handle(relayRequired ? RelayActuator::RELAY_ON_COMMAND : RelayActuator::RELAY_OFF_COMMAND);
        Serial.printf("%s RelayModule %s\n", Config::LOG_PREFIX, relayRequired ? "ENERGIZED" : "DE-ENERGIZED");
    }
    applyDisplayInvariant();
}

void VaultSentinelDevice::applyDisplayInvariant() {
    const DisplayFrame frame = queryHandler.getDisplayFrame();
    if (frame.backlightOn != statusDisplay.isBacklightOn()) {
        statusDisplay.handle(frame.backlightOn ? CharacterLcdDisplay::TURN_BACKLIGHT_ON_COMMAND
                                               : CharacterLcdDisplay::TURN_BACKLIGHT_OFF_COMMAND);
    }
    statusDisplay.setLineBuffer(Config::PRIMARY_LINE_INDEX, frame.primaryLine);
    statusDisplay.setLineBuffer(Config::SECONDARY_LINE_INDEX, frame.secondaryLine);
    statusDisplay.handle(CharacterLcdDisplay::UPDATE_TEXT_COMMAND);
    Serial.printf("%s LCD [%s] [%s] backlight=%s\n", Config::LOG_PREFIX,
                  frame.primaryLine, frame.secondaryLine, frame.backlightOn ? "ON" : "OFF");
}

void VaultSentinelDevice::processQueuedTelemetryData(const TelemetryPackage* rawQueueItemPayload) const {
    if (rawQueueItemPayload == nullptr) return;
    Serial.printf("%s Telemetry -> %s\n", Config::LOG_PREFIX, rawQueueItemPayload->toJsonString().c_str());
    gatewayClient.sendTelemetryRecord(*rawQueueItemPayload);
}

void VaultSentinelDevice::maintainNetworkServices() const {
    gatewayClient.service();
}
