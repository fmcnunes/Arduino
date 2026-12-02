#include <time.h>

namespace {
const char* NTP_SERVER_1 = "pool.ntp.org";
const char* NTP_SERVER_2 = "time.google.com";
const char* TIME_ZONE = "WET0WEST,M3.5.0/1,M10.5.0/2";

bool ntpConfigured = false;
bool ntpSyncReported = false;
bool ntpStatusLogStarted = false;
unsigned long lastNtpStatusLog = 0;
const unsigned long NTP_STATUS_LOG_INTERVAL = 30000;
}

void setupNtp() {
  if (!isWiFiConnected() || ntpConfigured)
    return;

  configTzTime(TIME_ZONE, NTP_SERVER_1, NTP_SERVER_2);
  ntpConfigured = true;
  log("[NTP] Sincronizacao iniciada.");
}

void loopNtp() {
  if (!isWiFiConnected()) {
    ntpConfigured = false;
    return;
  }

  setupNtp();

  if (ntpSyncReported)
    return;

  const unsigned long now = millis();
  if (ntpStatusLogStarted &&
      now - lastNtpStatusLog < NTP_STATUS_LOG_INTERVAL)
    return;

  lastNtpStatusLog = now;
  ntpStatusLogStarted = true;

  struct tm timeInfo;
  if (getLocalTime(&timeInfo, 0)) {
    ntpSyncReported = true;
    char formattedTime[20];
    snprintf(
      formattedTime,
      sizeof(formattedTime),
      "%04d-%02d-%02d %02d:%02d:%02d",
      timeInfo.tm_year + 1900,
      timeInfo.tm_mon + 1,
      timeInfo.tm_mday,
      timeInfo.tm_hour,
      timeInfo.tm_min,
      timeInfo.tm_sec
    );
    log("[NTP] Hora sincronizada: %s", formattedTime);
  } else {
    log("[NTP] A aguardar sincronizacao.");
  }
}

bool getNtpTime(struct tm& timeInfo) {
  if (!ntpSyncReported)
    return false;

  return getLocalTime(&timeInfo, 0);
}

bool isNtpTimeSynced() {
  return ntpSyncReported;
}
