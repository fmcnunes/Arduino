#include <WiFi.h>
#include <EEPROM.h>
#include <PubSubClient.h>
#include <string.h>
#include <time.h>

static unsigned long debugTime = 0;


// =====================================================
// PROTOTYPES
// =====================================================
void mqttCallback(char* topic, byte* payload, unsigned int length);
void setupWebServer();
void loopWebServer();
void setupWiFi();
void loopWiFi();
bool isWiFiConnected();
int getWiFiRSSI();
String getWiFiSSID();
String getWiFiIP();
void printWiFiStatus();
void loopNtp();
void updateRelays();
void loopLcd();
void publishMQTT();
int log(const __FlashStringHelper* flashStr, ...);
int log(const char *str, ...);
void loopTemperatureSensors();
void setupTemperatureSensors();
bool getNtpTime(struct tm& timeInfo);
extern const char* mqttServer;
extern float waterTempC;
extern bool temperatureValid;


// =====================================================
// Versão de Firmware
// =====================================================

const float FIRMWARE_VERSION = 2.1;

// =====================================================
// RELAYS
// =====================================================
const int relays[] = { 25, 14, 27, 26 };

#define RELAY_CLEAN 3
#define RELAY_MOTOR 1
#define RELAY_PUMP 0

// =====================================================
// Sensor de pressão
// =====================================================

#define PREASSURE_INPUT 34

#define PREASSURE_HISTORY_LIMIT 3

#define PREASSURE_MEASUREMENT_CYCLE 15000

#define WATER_PREASSURE_LIMIT 300


unsigned long lastPressureRead = 0;

int pressureHistory[PREASSURE_HISTORY_LIMIT] = { -1, -1, -1 };
uint8_t pressureHistoryIndex = 0;

// =====================================================
// SENSOR NIVEL
// =====================================================
#define LEVEL_SENSOR_PIN 17

const unsigned long SENSOR_IGNORE_TIME = 5000;
unsigned long ignoreSensorUntil = 0;

bool rawLevel = true;

// =====================================================
// TEMPOS
// =====================================================

const unsigned long FULL_CLEAN_TIME = 45000;
const unsigned long QUARTER_ROTATION_TIME = FULL_CLEAN_TIME / 4;

// Intervalo diário em hora local, sincronizada pelo NTP.
const char SCHEDULED_PAUSE_START_TIME[] = "22:00:00";
const char SCHEDULED_PAUSE_END_TIME[] = "07:00:00";
bool scheduledPauseEnabled = true;
bool scheduledPauseActive = false;
bool scheduledPauseConfigurationValid = false;
uint32_t scheduledPauseStartSeconds = 0;
uint32_t scheduledPauseEndSeconds = 0;

bool parseTimeOfDay(const char* value, uint32_t& secondsSinceMidnight) {
  if (value == nullptr || strlen(value) != 8 ||
      value[2] != ':' || value[5] != ':')
    return false;

  for (int i = 0; i < 8; i++) {
    if (i != 2 && i != 5 && (value[i] < '0' || value[i] > '9'))
      return false;
  }

  const uint32_t hour = (value[0] - '0') * 10U + (value[1] - '0');
  const uint32_t minute = (value[3] - '0') * 10U + (value[4] - '0');
  const uint32_t second = (value[6] - '0') * 10U + (value[7] - '0');

  if (hour > 23 || minute > 59 || second > 59)
    return false;

  secondsSinceMidnight = hour * 3600UL + minute * 60UL + second;
  return true;
}

void setupScheduledPause() {
  if (!scheduledPauseEnabled)
    return;

  scheduledPauseConfigurationValid =
    parseTimeOfDay(SCHEDULED_PAUSE_START_TIME, scheduledPauseStartSeconds) &&
    parseTimeOfDay(SCHEDULED_PAUSE_END_TIME, scheduledPauseEndSeconds) &&
    scheduledPauseStartSeconds != scheduledPauseEndSeconds;

  if (!scheduledPauseConfigurationValid)
    log("Invalid scheduled pause times; schedule disabled");
}

bool isWithinScheduledPause() {
  if (!scheduledPauseEnabled || !scheduledPauseConfigurationValid)
    return false;

  struct tm currentTime;
  if (!getNtpTime(currentTime))
    return false;

  const uint32_t secondsSinceMidnight =
    currentTime.tm_hour * 3600UL +
    currentTime.tm_min * 60UL +
    currentTime.tm_sec;

  if (scheduledPauseStartSeconds < scheduledPauseEndSeconds)
    return secondsSinceMidnight >= scheduledPauseStartSeconds &&
           secondsSinceMidnight < scheduledPauseEndSeconds;

  return secondsSinceMidnight >= scheduledPauseStartSeconds ||
         secondsSinceMidnight < scheduledPauseEndSeconds;
}

// =====================================================
// ESTADOS
// =====================================================
enum FilterState {
  STATE_NORMAL,
  STATE_QUARTER_ROTATION,
  STATE_CLEAN,
  STATE_PAUSED
};

FilterState state = STATE_NORMAL;

unsigned long stateStartMs = 0;

uint8_t quarterRotations = 0;

static bool previousLevelHigh = false;

const unsigned long CLEAN_COOLDOWN_TIME = 60000;  // 60 segundos
unsigned long lastCleanTriggerMs = 0;
unsigned long lastCleanDurationMs = 0;


const unsigned long FILTER_PAUSE_TIME = 600000; // 10 min
const unsigned long FAST_CLEAN_LIMIT = 180000; // 3 min


#define CLEAN_HISTORY_LIMIT 3

unsigned long cleanHistory[CLEAN_HISTORY_LIMIT] = { 0, 0, 0 };
uint8_t cleanHistoryIndex = 0;

unsigned long filterPauseUntil = 0;


// =====================================================
// EEPROM
// =====================================================
#define EEPROM_INTERVAL_ADDR 0
#define EEPROM_DURATION_ADDR 10

//int cleanIntervalSec = 300;
//int cleanDurationSec  = 60;

// =====================================================
// STATE / TIMERS
// =====================================================
//unsigned long lastCycleChangeMs = 0;
//unsigned long lastStateStartMs  = 0;
//bool cleanActive = false;

// =====================================================
// MQTT
// =====================================================
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

const char* mqttUser = "termosifao";
const char* mqttPass = "Kusku2026";
const int mqttPort = 1883;

static unsigned long lastMQTTPublish = 0;
const unsigned long MQTT_PUBLISH_INTERVAL = 10000;  // Tempo em milisegundos

static unsigned long lastMQTTAttempt = 0;
// =====================================================
// MQTT CALLBACK
// =====================================================
void mqttCallback(char* topic, byte* payload, unsigned int length) {

  char buf[32];
  if (length >= sizeof(buf)) length = sizeof(buf) - 1;

  memcpy(buf, payload, length);
  buf[length] = 0;

  int v = atoi(buf);

  /*
    if(String(topic) == "filtro/newCleanInterval"){
        if(v >= 10 && v <= 3600){
            cleanIntervalSec = v;
            EEPROM.put(EEPROM_INTERVAL_ADDR, cleanIntervalSec);
            EEPROM.commit();
        }
    }*/
}

// =====================================================
// MQTT PUBLISH
// =====================================================
void publishMQTT() {
  if (!mqttClient.connected())
    return;

  char buf[32];

  // uptime
  sprintf(buf, "%lu", millis() / 1000);
  mqttClient.publish("filtro/uptime_sec", buf, true);

  // heap livre
  sprintf(buf, "%u", ESP.getFreeHeap());
  mqttClient.publish("filtro/free_heap", buf, true);

  // water temperature

  if (temperatureValid)
   {
    dtostrf(waterTempC, 1, 2, buf);

    mqttClient.publish(
        "filtro/waterTempC",
        buf,
        true
    );
  }

  mqttClient.publish(
    "filtro/waterTempValid",
    temperatureValid ? "1" : "0",
    true
  );

  // wifi rssi
  sprintf(buf, "%d", getWiFiRSSI());
  mqttClient.publish("filtro/wifi_rssi", buf, true);

  // estado
  switch (state) {
    case STATE_NORMAL:
      mqttClient.publish("filtro/state", "NORMAL", true);
      break;

    case STATE_QUARTER_ROTATION:
      mqttClient.publish("filtro/state", "ROTATING", true);
      break;

    case STATE_CLEAN:
      mqttClient.publish("filtro/state", "CLEANING", true);
      break;

    case STATE_PAUSED:
      mqttClient.publish("filtro/state", "PAUSED", true);
      break;
  }

  unsigned long lastCleanIntervalSec =
    lastCleanDurationMs / 1000;


 if (pressureHistory[pressureHistoryIndex] > 0)
  {
   sprintf(buf, "%d", pressureHistory[pressureHistoryIndex]);

    mqttClient.publish(
    "filtro/water_pressure",
    buf,
    true);
  }

  sprintf(buf, "%lu", lastCleanIntervalSec);

  mqttClient.publish(
    "filtro/last_clean_interval_sec",
    buf,
    true);

  mqttClient.publish(
    "filtro/levelSensor",
    rawLevel ? "1" : "0",
    true);


  // quarters
  sprintf(buf, "%u", quarterRotations);
  mqttClient.publish("filtro/quarters", buf, true);

  // sensor nivel
  mqttClient.publish(
    "filtro/level_high",
    digitalRead(LEVEL_SENSOR_PIN) == LOW ? "1" : "0",
    true);
}

// =====================================================
// RELAYS
// =====================================================
void updateRelays() {
  switch (state) {

    // =================================================
    // Em pausa
    // =================================================

    case STATE_PAUSED:

    digitalWrite(relays[RELAY_PUMP], LOW);   // bomba OFF
    digitalWrite(relays[RELAY_MOTOR], HIGH);  // motor OFF
    digitalWrite(relays[RELAY_CLEAN], HIGH);  // spray OFF

    break;

    // =================================================
    // NORMAL
    // =================================================
    case STATE_NORMAL:

      // bomba ON
      digitalWrite(relays[RELAY_PUMP], LOW);

      // motor OFF
      digitalWrite(relays[RELAY_MOTOR], HIGH);

      // spray OFF
      digitalWrite(relays[RELAY_CLEAN], HIGH);

      break;


    // =================================================
    // ROTACAO 1/4
    // =================================================
    case STATE_QUARTER_ROTATION:


      // bomba ON
      digitalWrite(relays[RELAY_PUMP], LOW);

      // motor ON
      digitalWrite(relays[RELAY_MOTOR], LOW);

      // spray OFF
      digitalWrite(relays[RELAY_CLEAN], HIGH);

      break;

    // =================================================
    // LIMPEZA TOTAL
    // =================================================
    case STATE_CLEAN:

      // bomba OFF
      digitalWrite(relays[RELAY_PUMP], LOW);

      // motor ON
      digitalWrite(relays[RELAY_MOTOR], LOW);

      // spray ON
      digitalWrite(relays[RELAY_CLEAN], LOW);

      break;
  }
}

// =====================================================
// SETUP
// =====================================================
void setup() {


  pinMode(LEVEL_SENSOR_PIN, INPUT_PULLUP);

  Serial.begin(115200);

  log("Starting up FiltroLago firmware version %f", FIRMWARE_VERSION);
  setupScheduledPause();

  EEPROM.begin(512);

  /*
    EEPROM.get(EEPROM_INTERVAL_ADDR, cleanIntervalSec);
    EEPROM.get(EEPROM_DURATION_ADDR, cleanDurationSec);

    if(cleanIntervalSec < 10 || cleanIntervalSec > 3600) cleanIntervalSec = 300;
    if(cleanDurationSec < 1 || cleanDurationSec > 600) cleanDurationSec = 60;
*/
  lastCleanTriggerMs = millis();

  for (int i = 0; i < 4; i++) {
    pinMode(relays[i], OUTPUT);
    digitalWrite(relays[i], HIGH);
  }

  setupWiFi();

  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setCallback(mqttCallback);

  setupWebServer();

  setupTemperatureSensors();

  //lastCycleChangeMs = millis();
  //lastStateStartMs = millis();
}

// =====================================================
// LOOP
// =====================================================
void loop() {

  unsigned long now = millis();

  loopLcd();

  loopWiFi();
  loopNtp();

  const bool wasScheduledPauseActive = scheduledPauseActive;
  scheduledPauseActive = isWithinScheduledPause();

  if (scheduledPauseActive != wasScheduledPauseActive) {
    log(scheduledPauseActive
          ? "Scheduled pause started"
          : "Scheduled pause ended");
  }

  if (scheduledPauseActive && state != STATE_PAUSED) {
    state = STATE_PAUSED;
    stateStartMs = now;
  }

  // MQTT
  if (isWiFiConnected()) {

    if (!mqttClient.connected()) {
      if (now - lastMQTTAttempt > 5000) {
        lastMQTTAttempt = now;
        if (mqttClient.connect("filtroESP", mqttUser, mqttPass)) {

          mqttClient.subscribe("filtro/newCleanInterval");
          mqttClient.subscribe("filtro/newCleanDuration");

          mqttClient.publish("filtro/status", "online", true);
        }
      }
    }

    mqttClient.loop();
    loopWebServer();
  }

  // ================================================
  // Leitura da pressão
  // ================================================

   if (millis() - lastPressureRead > PREASSURE_MEASUREMENT_CYCLE)  // Tempo necessario para limpar tudo
     {
        lastPressureRead = millis();

        pressureHistoryIndex++;
        if (pressureHistoryIndex >= PREASSURE_HISTORY_LIMIT)
          pressureHistoryIndex = 0;

        pressureHistory[pressureHistoryIndex] = readPressureAverage();

        log("Pressao Agua: %d", pressureHistory[pressureHistoryIndex]);
    }

  // =================================================
  // LOGICA LIMPEZA
  // =================================================

  rawLevel = digitalRead(LEVEL_SENSOR_PIN) == LOW;


  static unsigned long levelStart = 0;
  static bool levelHigh = false;

  if (rawLevel) {
    if (levelStart == 0)
      levelStart = millis();

    if (millis() - levelStart > 3000)
      levelHigh = true;
  } else {
    levelStart = 0;
    levelHigh = false;
  }

  bool levelTriggered = levelHigh && !previousLevelHigh;

  previousLevelHigh = levelHigh;

  //levelTriggered = rawLevel;




  levelTriggered = rawLevel;

  if (millis() < ignoreSensorUntil) {
    levelTriggered = false;
  }

/*
  if (now - debugTime > 1000) {
    log("GPIO17 = %d,%d,%l",
        rawLevel ? 1 : 0,
        levelTriggered ? 1 : 0,
        (long)(millis() - ignoreSensorUntil));
    debugTime = now;
  } */

  switch (state) {
    case STATE_NORMAL:


      if (levelTriggered) {

        if (quarterRotations >= 3) {
          quarterRotations = 0;
          state = STATE_CLEAN;
          stateStartMs = now;
          lastCleanDurationMs = now - lastCleanTriggerMs;
          lastCleanTriggerMs = now;

          cleanHistory[cleanHistoryIndex] = lastCleanDurationMs;
          cleanHistoryIndex++;

          if (cleanHistoryIndex >= 3)
            cleanHistoryIndex = 0;

          if (pressureMeasurementsLow() )
          {
            state = STATE_PAUSED;
            log("Filter Paused due to low water pressure Low");
          } else {
            log("New state STATE_CLEAN");
          }
        } else {
          state = STATE_QUARTER_ROTATION;
          quarterRotations++;
          stateStartMs = now;
          log("New state STATE_QUARTER_ROTATION");
        }
      }

      break;
    case STATE_PAUSED:

    if (!scheduledPauseActive && !pressureMeasurementsLow()) {

      state = STATE_CLEAN;
      stateStartMs = now;
      log("Pause ended, next cleaning...");
    }

    break;

    case STATE_QUARTER_ROTATION:

      if (millis() - stateStartMs > QUARTER_ROTATION_TIME)  // -> tempo para rodar 1/4 de volta
      {
        state = STATE_NORMAL;
        stateStartMs = millis();
        ignoreSensorUntil = millis() + SENSOR_IGNORE_TIME;
        log("New state STATE_NORMAL");
      }

      break;

    case STATE_CLEAN:

      // segurança
      if (millis() - stateStartMs > FULL_CLEAN_TIME)  // Tempo necessario para limpar tudo
      {
        state = STATE_NORMAL;
        stateStartMs = millis();
        log("New state STATE_NORMAL");
      }

      break;
  }

  // =====================================================
  // RELAYS
  // =====================================================

  updateRelays();

  // =====================================================
  // Temperatura
  // =====================================================

  loopTemperatureSensors();

  // ================= MQTT PUBLISH 1 MIN =================

  if (millis() - lastMQTTPublish >= MQTT_PUBLISH_INTERVAL) {
    lastMQTTPublish = millis();
    publishMQTT();
  }
}

// =====================================================
// Verefica se as ultimas lavagens foram demasiado rápidas
// =====================================================

bool pressureMeasurementsLow() {

  for (int i = 0; i < PREASSURE_HISTORY_LIMIT; i++) {
    if (pressureHistory[i] < 0)
      return false;

    if (pressureHistory[i] > WATER_PREASSURE_LIMIT)
      return false;
  }

  return true;
}

// =====================================================
// Verefica se as ultimas lavagens foram demasiado rápidas
// =====================================================

bool lastThreeCleansTooFast() {

  for (int i = 0; i < CLEAN_HISTORY_LIMIT; i++) {
    if (cleanHistory[i] == 0)
      return false;

    if (cleanHistory[i] >= FAST_CLEAN_LIMIT)
      return false;
  }

  return true;
}

int readPressureAverage()
{
    const int samples = 100;
    long total = 0;

    for (int i = 0; i < samples; i++)
    {
        total += analogRead(PREASSURE_INPUT);
        delay(10);
    }

    return total / samples;
}
