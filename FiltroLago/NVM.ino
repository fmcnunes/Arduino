
#include <EEPROM.h>

#define EEPROM_SCHEDULED_VERSION_ADDR        19
#define EEPROM_SCHEDULED_PAUSE_ENABLED_ADDR 20
#define EEPROM_SCHEDULED_PAUSE_START_ADDR   21
#define EEPROM_SCHEDULED_PAUSE_END_ADDR     (EEPROM_SCHEDULED_PAUSE_START_ADDR + SCHEDULED_PAUSE_TIME_LENGTH)

void writeScheduledPauseTime(int address, const char* value) {
  for (size_t i = 0; i < SCHEDULED_PAUSE_TIME_LENGTH; i++) {
    EEPROM.write(address + i, value[i]);
  }
}

void loadScheduledPauseConfiguration() {
  const uint8_t storedVersion = EEPROM.read(EEPROM_SCHEDULED_VERSION_ADDR);
  if (storedVersion != SCHEDULED_VERSION) {
    char firmwareStartTime[SCHEDULED_PAUSE_TIME_LENGTH];
    char firmwareEndTime[SCHEDULED_PAUSE_TIME_LENGTH];
    memcpy(
      firmwareStartTime,
      SCHEDULED_PAUSE_START_TIME,
      sizeof(firmwareStartTime)
    );
    memcpy(
      firmwareEndTime,
      SCHEDULED_PAUSE_END_TIME,
      sizeof(firmwareEndTime)
    );

    log("Scheduled pause version changed; saving firmware defaults");
    if (saveScheduledPauseConfiguration(
          firmwareStartTime,
          firmwareEndTime,
          scheduledPauseEnabled
        )) {
      log("Firmware defaults saved to EEPROM");
    }
    return;
  }

  const uint8_t enabled = EEPROM.read(EEPROM_SCHEDULED_PAUSE_ENABLED_ADDR);

  char startTime[SCHEDULED_PAUSE_TIME_LENGTH];
  char endTime[SCHEDULED_PAUSE_TIME_LENGTH];

  uint32_t startSeconds;
  uint32_t endSeconds;

  for (size_t i = 0; i < SCHEDULED_PAUSE_TIME_LENGTH; i++) {
    startTime[i] = EEPROM.read(EEPROM_SCHEDULED_PAUSE_START_ADDR + i);
    endTime[i] = EEPROM.read(EEPROM_SCHEDULED_PAUSE_END_ADDR + i);
  }

  startTime[SCHEDULED_PAUSE_TIME_LENGTH - 1] = '\0';
  endTime[SCHEDULED_PAUSE_TIME_LENGTH - 1] = '\0';

  if (enabled <= 1 &&
      parseTimeOfDay(startTime, startSeconds) &&
      parseTimeOfDay(endTime, endSeconds) &&
      startSeconds != endSeconds) {

    scheduledPauseEnabled = enabled == 1;

    memcpy(SCHEDULED_PAUSE_START_TIME, startTime, sizeof(startTime));
    memcpy(SCHEDULED_PAUSE_END_TIME, endTime, sizeof(endTime));

    scheduledPauseStartSeconds = startSeconds;
    scheduledPauseEndSeconds = endSeconds;
    scheduledPauseConfigurationValid = true;

  } else {
    log("Invalid scheduled pause configuration in EEPROM; using defaults");
    scheduledPauseConfigurationValid = false;
  }
}

bool saveScheduledPauseConfiguration(
  const char* startTime,
  const char* endTime,
  bool enabled
) {
  uint32_t startSeconds;
  uint32_t endSeconds;

  if (!parseTimeOfDay(startTime, startSeconds) ||
      !parseTimeOfDay(endTime, endSeconds) ||
      startSeconds == endSeconds) {

    log("Invalid scheduled pause configuration");
    return false;
  }

  EEPROM.write(
    EEPROM_SCHEDULED_PAUSE_ENABLED_ADDR,
    enabled ? 1 : 0
  );

  writeScheduledPauseTime(EEPROM_SCHEDULED_PAUSE_START_ADDR, startTime);
  writeScheduledPauseTime(EEPROM_SCHEDULED_PAUSE_END_ADDR, endTime);
  EEPROM.write(EEPROM_SCHEDULED_VERSION_ADDR, SCHEDULED_VERSION);

  if (!EEPROM.commit()) {
    log("Failed to save scheduled pause configuration to EEPROM");
    return false;
  }

  scheduledPauseEnabled = enabled;

  memcpy(SCHEDULED_PAUSE_START_TIME, startTime, sizeof(SCHEDULED_PAUSE_START_TIME));
  memcpy(SCHEDULED_PAUSE_END_TIME, endTime, sizeof(SCHEDULED_PAUSE_END_TIME));

  scheduledPauseStartSeconds = startSeconds;
  scheduledPauseEndSeconds = endSeconds;
  scheduledPauseConfigurationValid = true;

  return true;
}

void setupNvm() {
  EEPROM.begin(512);
  loadScheduledPauseConfiguration();
}
