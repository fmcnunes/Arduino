const unsigned long FULL_CLEAN_TIME = 45000;
const unsigned long QUARTER_ROTATION_TIME = FULL_CLEAN_TIME / 4;
const unsigned long SENSOR_IGNORE_TIME = 5000;
const unsigned long CLEAN_COOLDOWN_TIME = 60000;
const unsigned long FILTER_PAUSE_TIME = 600000;
const unsigned long FAST_CLEAN_LIMIT = 180000;
const unsigned long PUMP_MIN_SWITCH_INTERVAL = 60000;

#define CLEAN_HISTORY_LIMIT 3

FilterState state = STATE_NORMAL;
uint8_t pumpRelayState = HIGH;
unsigned long lastPumpRelayChangeMs = -1000000;
bool scheduledPauseActive = false;
unsigned long stateStartMs = 0;
uint8_t quarterRotations = 0;
unsigned long ignoreSensorUntil = 0;
unsigned long lastCleanTriggerMs = 0;
unsigned long lastCleanDurationMs = 0;
unsigned long cleanHistory[CLEAN_HISTORY_LIMIT] = { 0, 0, 0 };
uint8_t cleanHistoryIndex = 0;
unsigned long filterPauseUntil = 0;

const char* filterStateName(FilterState filterState) {
  switch (filterState) {
    case STATE_NORMAL:
      return "STATE_NORMAL";
    case STATE_QUARTER_ROTATION:
      return "STATE_QUARTER_ROTATION";
    case STATE_CLEAN:
      return "STATE_CLEAN";
    case STATE_PAUSED:
      return "STATE_PAUSED";
  }

  return "STATE_UNKNOWN";
}

void setFilterState(FilterState newState) {
  if (state == newState)
    return;

  const FilterState previousState = state;
  state = newState;
  log("State changed: %s -> %s",
      filterStateName(previousState),
      filterStateName(newState));
}

void setupWorkflow() {
  lastCleanTriggerMs = millis();
}

bool pressureMeasurementsLow() {
  for (int i = 0; i < PREASSURE_HISTORY_LIMIT; i++) {
    if (pressureHistory[i] < 0)
      return false;

    if (pressureHistory[i] > WATER_PREASSURE_LIMIT)
      return false;
  }

  return true;
}

bool lastThreeCleansTooFast() {
  for (int i = 0; i < CLEAN_HISTORY_LIMIT; i++) {
    if (cleanHistory[i] == 0)
      return false;

    if (cleanHistory[i] >= FAST_CLEAN_LIMIT)
      return false;
  }

  return true;
}

void updateScheduledPauseWorkflow(unsigned long now) {
  const bool wasScheduledPauseActive = scheduledPauseActive;
  bool currentScheduledPauseActive;
  const bool scheduleStatusAvailable =
    getScheduledPauseStatus(currentScheduledPauseActive);

  static bool scheduleTimeUnavailableLogged = false;

  if (scheduleStatusAvailable) {
    scheduledPauseActive = currentScheduledPauseActive;
    scheduleTimeUnavailableLogged = false;
  } else if (!scheduleTimeUnavailableLogged) {
    log("Scheduled pause time unavailable; retaining previous status");
    scheduleTimeUnavailableLogged = true;
  }

  if (scheduleStatusAvailable &&
      scheduledPauseActive != wasScheduledPauseActive) {
    log(scheduledPauseActive
          ? "Scheduled pause started"
          : "Scheduled pause ended");
  }

  if (scheduledPauseActive && state != STATE_PAUSED) {
    setFilterState(STATE_PAUSED);
    stateStartMs = now;
  }
}

void updateWorkflow(unsigned long now, bool levelTriggered) {
  if (millis() < ignoreSensorUntil)
    levelTriggered = false;

  switch (state) {
    case STATE_NORMAL:
      if (levelTriggered) {
        if (quarterRotations >= 3) {
          quarterRotations = 0;
          setFilterState(STATE_CLEAN);
          stateStartMs = now;
          lastCleanDurationMs = now - lastCleanTriggerMs;
          lastCleanTriggerMs = now;

          cleanHistory[cleanHistoryIndex] = lastCleanDurationMs;
          cleanHistoryIndex++;

          if (cleanHistoryIndex >= CLEAN_HISTORY_LIMIT)
            cleanHistoryIndex = 0;

          if (pressureMeasurementsLow()) {
            setFilterState(STATE_PAUSED);
            log("Filter Paused due to low water pressure Low");
          }
        } else {
          setFilterState(STATE_QUARTER_ROTATION);
          quarterRotations++;
          stateStartMs = now;
        }
      }

      break;

    case STATE_PAUSED:
      if (!scheduledPauseActive && !pressureMeasurementsLow()) {
        setFilterState(STATE_CLEAN);
        stateStartMs = now;
        log("Pause ended, next cleaning...");
      }
      break;

    case STATE_QUARTER_ROTATION:
      if (millis() - stateStartMs > QUARTER_ROTATION_TIME) {
        setFilterState(STATE_NORMAL);
        stateStartMs = millis();
        ignoreSensorUntil = millis() + SENSOR_IGNORE_TIME;
      }
      break;

    case STATE_CLEAN:
      if (millis() - stateStartMs > FULL_CLEAN_TIME) {
        setFilterState(STATE_NORMAL);
        stateStartMs = millis();
      }
      break;
  }

  updateRelays();
}

void updatePumpRelay(uint8_t requestedState) {
  const unsigned long now = millis();

  if (requestedState == pumpRelayState)
    return;

  if (now - lastPumpRelayChangeMs < PUMP_MIN_SWITCH_INTERVAL)
    return;
      
  mqttlog("Pump relay change: state=%s requestedState=%s scheduledPauseActive=%s",
      filterStateName(state),
      requestedState == LOW ? "LOW/ON" : "HIGH/OFF",
      scheduledPauseActive ? "true" : "false");

  digitalWrite(relays[RELAY_PUMP], requestedState);
  pumpRelayState = requestedState;
  lastPumpRelayChangeMs = now;
}

void updateRelays() {
  switch (state) {
    case STATE_PAUSED:
      updatePumpRelay(HIGH);
      digitalWrite(relays[RELAY_MOTOR], HIGH);
      digitalWrite(relays[RELAY_CLEAN], HIGH);
      break;

    case STATE_NORMAL:
      updatePumpRelay(LOW);
      digitalWrite(relays[RELAY_MOTOR], HIGH);
      digitalWrite(relays[RELAY_CLEAN], HIGH);
      break;

    case STATE_QUARTER_ROTATION:
      updatePumpRelay(LOW);
      digitalWrite(relays[RELAY_MOTOR], LOW);
      digitalWrite(relays[RELAY_CLEAN], HIGH);
      break;

    case STATE_CLEAN:
      updatePumpRelay(LOW);
      digitalWrite(relays[RELAY_MOTOR], LOW);
      digitalWrite(relays[RELAY_CLEAN], LOW);
      break;
  }
}
