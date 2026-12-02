#include <EEPROM.h>

#define EEPROM_SCHEDULED_PAUSE_ENABLED_ADDR 20
#define EEPROM_SCHEDULED_PAUSE_START_ADDR 21
#define EEPROM_SCHEDULED_PAUSE_END_ADDR 30

void writeScheduledPauseTime(int address, const char* value) {
  for (size_t i = 0; i < sizeof(SCHEDULED_PAUSE_START_TIME); i++)
    EEPROM.write(address + i, value[i]);
}

void loadScheduledPauseConfiguration() {
  const uint8_t enabled = EEPROM.read(EEPROM_SCHEDULED_PAUSE_ENABLED_ADDR);
  char startTime[sizeof(SCHEDULED_PAUSE_START_TIME)];
  char endTime[sizeof(SCHEDULED_PAUSE_END_TIME)];
  uint32_t startSeconds;
  uint32_t endSeconds;

  for (size_t i = 0; i < sizeof(startTime); i++) {
    startTime[i] = EEPROM.read(EEPROM_SCHEDULED_PAUSE_START_ADDR + i);
    endTime[i] = EEPROM.read(EEPROM_SCHEDULED_PAUSE_END_ADDR + i);
  }
  startTime[sizeof(startTime) - 1] = '\0';
  endTime[sizeof(endTime) - 1] = '\0';

  if (enabled <= 1 &&
      parseTimeOfDay(startTime, startSeconds) &&
      parseTimeOfDay(endTime, endSeconds) &&
      startSeconds != endSeconds) {
    scheduledPauseEnabled = enabled == 1;
    memcpy(SCHEDULED_PAUSE_START_TIME, startTime, sizeof(startTime));
    memcpy(SCHEDULED_PAUSE_END_TIME, endTime, sizeof(endTime));
  } else {
    log("Invalid scheduled pause configuration in EEPROM; using defaults");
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

  const uint8_t enabledValue = enabled ? 1 : 0;
  EEPROM.write(EEPROM_SCHEDULED_PAUSE_ENABLED_ADDR, enabledValue);
  writeScheduledPauseTime(EEPROM_SCHEDULED_PAUSE_START_ADDR, startTime);
  writeScheduledPauseTime(EEPROM_SCHEDULED_PAUSE_END_ADDR, endTime);

  if (!EEPROM.commit()) {
    EEPROM.write(
      EEPROM_SCHEDULED_PAUSE_ENABLED_ADDR,
      scheduledPauseEnabled ? 1 : 0
    );
    writeScheduledPauseTime(
      EEPROM_SCHEDULED_PAUSE_START_ADDR,
      SCHEDULED_PAUSE_START_TIME
    );
    writeScheduledPauseTime(
      EEPROM_SCHEDULED_PAUSE_END_ADDR,
      SCHEDULED_PAUSE_END_TIME
    );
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
