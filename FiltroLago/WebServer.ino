#include <WebServer.h>

namespace {
WebServer server(80);

void handleRoot() {
  String html;

  html += "<!DOCTYPE html>";
  html += "<html>";
  html += "<head>";

  html += "<meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";

  html += "<title>Filtro Lago</title>";

  html += "<style>";
  html += "body{font-family:Arial;background:#111;color:#eee;padding:20px;}";
  html += "h1{color:#4fc3f7;}";
  html += ".card{background:#1e1e1e;padding:15px;margin-bottom:15px;border-radius:10px;}";
  html += ".ok{color:#4caf50;}";
  html += ".warn{color:#ff9800;}";
  html += ".bad{color:#f44336;}";
  html += "table{width:100%;border-collapse:collapse;}";
  html += "td{padding:6px;border-bottom:1px solid #333;}";
  html += "</style>";

  html += "<meta http-equiv='refresh' content='5'>";

  html += "</head>";
  html += "<body>";

  html += "<h1>Filtro Lago</h1>";

  html += "<div class='card'>";
  html += "<h2>Estado</h2>";

  html += "<table>";
  html += "<tr><td>Estado</td><td>";

  switch (state) {
    case STATE_NORMAL:
      html += "<span class='ok'>NORMAL</span>";
      break;
    case STATE_QUARTER_ROTATION:
      html += "<span class='warn'>ROTATING</span>";
      break;
    case STATE_CLEAN:
      html += "<span class='bad'>CLEANING</span>";
      break;
    case STATE_PAUSED:
      html += "<span class='warn'>PAUSED</span>";
      break;
  }

  html += "</td></tr>";

  html += "<tr><td>Level Sensor</td><td>";
  html += String(rawLevel);
  html += "</td></tr>";

  html += "<tr><td>Quarter Rotations</td><td>";
  html += String(quarterRotations);
  html += "</td></tr>";

  html += "<tr><td>Sensor Nivel</td><td>";
  if (digitalRead(LEVEL_SENSOR_PIN) == LOW)
    html += "<span class='bad'>HIGH</span>";
  else
    html += "<span class='ok'>NORMAL</span>";
  html += "</td></tr>";

  html += "</table>";
  html += "</div>";

  html += "<div class='card'>";
  html += "<h2>Tempos</h2>";

  html += "<table>";
  html += "<tr><td>Ultimo Intervalo</td><td>";
  html += String(lastCleanDurationMs / 1000);
  html += " s</td></tr>";

  html += "<tr><td>Cooldown</td><td>";
  unsigned long cooldownRemaining = 0;
  if (millis() - lastCleanTriggerMs < CLEAN_COOLDOWN_TIME) {
    cooldownRemaining =
      (CLEAN_COOLDOWN_TIME - (millis() - lastCleanTriggerMs)) / 1000;
  }
  html += String(cooldownRemaining);
  html += " s</td></tr>";

  html += "<tr><td>Uptime</td><td>";
  html += String(millis() / 1000);
  html += " s</td></tr>";

  html += "</table>";
  html += "</div>";

  html += "<div class='card'>";
  html += "<h2>WiFi</h2>";

  html += "<table>";
  html += "<tr><td>SSID</td><td>";
  html += getWiFiSSID();
  html += "</td></tr>";

  html += "<tr><td>IP</td><td>";
  html += getWiFiIP();
  html += "</td></tr>";

  html += "<tr><td>RSSI</td><td>";
  html += String(getWiFiRSSI());
  html += " dBm</td></tr>";

  html += "</table>";
  html += "</div>";

  html += "<div class='card'>";
  html += "<h2>ESP32</h2>";

  html += "<table>";
  html += "<tr><td>Free Heap</td><td>";
  html += String(ESP.getFreeHeap());
  html += "</td></tr>";

  html += "<tr><td>CPU Freq</td><td>";
  html += String(ESP.getCpuFreqMHz());
  html += " MHz</td></tr>";

  html += "<tr><td>Flash Size</td><td>";
  html += String(ESP.getFlashChipSize() / 1024 / 1024);
  html += " MB</td></tr>";

  html += "</table>";
  html += "</div>";

  html += "<div class='card'>";
  html += "<h2>Relays</h2>";

  html += "<table>";
  html += "<tr><td>Bomba</td><td>";
  html += digitalRead(relays[RELAY_PUMP]) == LOW ? "ON" : "OFF";
  html += "</td></tr>";

  html += "<tr><td>Motor</td><td>";
  html += digitalRead(relays[RELAY_MOTOR]) == LOW ? "ON" : "OFF";
  html += "</td></tr>";

  html += "<tr><td>Spray</td><td>";
  html += digitalRead(relays[RELAY_CLEAN]) == LOW ? "ON" : "OFF";
  html += "</td></tr>";

  html += "</table>";
  html += "</div>";

  html += "</body>";
  html += "</html>";

  server.send(200, "text/html", html);
}
}

void setupWebServer() {
  server.on("/", handleRoot);
  server.begin();
}

void loopWebServer() {
  server.handleClient();
}
