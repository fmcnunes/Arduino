#include <WiFi.h>

#define USE_DEV_NETWORK 0

static unsigned long lastAttempt = 0;

#if USE_DEV_NETWORK
const char* ssid = "Quintinha_Dos_Lirios_Sala";
const char* password = "!fsnunes2020!";
IPAddress localIP(192, 168, 0, 33);
IPAddress gateway(192, 168, 0, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns(192, 168, 0, 1);
const char* mqttServer = "192.168.0.7";
#else
const char* ssid = "QuintinhaDosLirios";
const char* password = "Lirios!2025#";
IPAddress localIP(192, 168, 1, 33);
IPAddress gateway(192, 168, 1, 254);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns(192, 168, 1, 254);
const char* mqttServer = "quintinhadoslirios.ddns.net";
#endif

void setupWiFi() {
  WiFi.config(localIP, dns, gateway, subnet);
  WiFi.begin(ssid, password);
}

void loopWiFi() {
  if (isWiFiConnected())
    return;

  if (millis() - lastAttempt < 10000)
    return;

  lastAttempt = millis();
  log("[WiFi] reconnect...");

  WiFi.disconnect(true);
  delay(200);
  WiFi.begin(ssid, password);
}

bool isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

int getWiFiRSSI() {
  return WiFi.RSSI();
}

String getWiFiSSID() {
  return WiFi.SSID();
}

String getWiFiIP() {
  return WiFi.localIP().toString();
}

void printWiFiStatus() {
  const wl_status_t status = WiFi.status();

  switch (status) {
    case WL_IDLE_STATUS:
      log("[WiFi] estado: IDLE");
      break;
    case WL_NO_SSID_AVAIL:
      log("[WiFi] estado: SSID nao encontrado");
      break;
    case WL_SCAN_COMPLETED:
      log("[WiFi] estado: SCAN COMPLETO");
      break;
    case WL_CONNECTED: {
      log("[WiFi] estado: CONECTADO");
      const IPAddress ip = WiFi.localIP();
      log("[WiFi] IP: %d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
      log("[WiFi] RSSI: %d", WiFi.RSSI());
      break;
    }
    case WL_CONNECT_FAILED:
      log("[WiFi] estado: FALHA DE LIGACAO");
      break;
    case WL_CONNECTION_LOST:
      log("[WiFi] estado: LIGACAO PERDIDA");
      break;
    case WL_DISCONNECTED:
      log("[WiFi] estado: DESCONECTADO");
      break;
    default:
      log("[WiFi] estado: DESCONHECIDO");
      break;
  }
}
