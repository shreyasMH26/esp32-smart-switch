/*
 * ESP32 Smart Light Switch
 * ---------------------------------------------------------------------------
 * Hardware:
 *   - ESP32 Dev Module
 *   - SG90 / MG90S Servo on GPIO 13
 *   - 0.96" I2C SSD1306 OLED (128x64) on SDA=21, SCL=22 (0x3C or 0x3D)
 *
 * Features:
 *   - Non-blocking millis()-driven servo actuation with auto-neutral + detach
 *   - Instant zero-reload AJAX dark dashboard stored in Flash (PROGMEM)
 *   - RESTful JSON endpoints (/api/status, /api/switch) + shortcut URLs
 *   - Live OLED status card with Wi-Fi signal strength bars & mDNS URL
 *   - Automatic non-blocking Wi-Fi reconnect monitor
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"
#include "web_ui.h"

// ---------------------------------------------------------------------------
//  Hardware & Server Instances
// ---------------------------------------------------------------------------
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN);
Servo switchServo;
WebServer server(80);

// ---------------------------------------------------------------------------
//  Runtime State
// ---------------------------------------------------------------------------
enum ServoPhase {
  SERVO_IDLE,
  SERVO_PRESSING,
  SERVO_RETURNING
};

bool oledAvailable = false;
String switchState = "READY";
unsigned long switchCount = 0;

ServoPhase servoPhase = SERVO_IDLE;
unsigned long servoPhaseStartMs = 0;

unsigned long lastWifiCheckMs = 0;
bool wifiWasConnected = false;

// ---------------------------------------------------------------------------
//  Forward Declarations
// ---------------------------------------------------------------------------
void initOLED();
void drawBootSplash(const char* subtitle);
void drawWifiBars(int x, int y, long rssi, bool connected);
void updateOLED();
void attachServoIfNeeded();
void triggerSwitch(bool turnOn);
void updateServo();
void connectWiFi();
void maintainWiFi();
void setupMDNS();
String jsonEscape(const String& input);
String buildStatusJson();
void sendJsonStatus(int httpCode = 200);
void handleRoot();
void handleApiStatus();
void handleApiSwitch();
void handleShortcut(const String& action);
void handleNotFound();

// ---------------------------------------------------------------------------
//  OLED Display Helpers
// ---------------------------------------------------------------------------
void initOLED() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR_PRIMARY)) {
    oledAvailable = true;
    Serial.println("[OLED] Initialized at 0x3C");
  } else if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR_FALLBACK)) {
    oledAvailable = true;
    Serial.println("[OLED] Initialized at 0x3D");
  } else {
    oledAvailable = false;
    Serial.println("[OLED] Not detected (check SDA=21, SCL=22, VCC=3V3)");
  }
}

void drawBootSplash(const char* subtitle) {
  if (!oledAvailable) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.drawRoundRect(0, 0, OLED_WIDTH, OLED_HEIGHT, 6, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(10, 14);
  display.println(DEVICE_NAME);

  display.drawLine(8, 28, OLED_WIDTH - 9, 28, SSD1306_WHITE);

  display.setCursor(10, 38);
  display.println(subtitle);
  display.display();
}

void drawWifiBars(int x, int y, long rssi, bool connected) {
  if (!connected) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x + 2, y);
    display.print("X");
    return;
  }

  int bars = 1;
  if (rssi >= -55) bars = 4;
  else if (rssi >= -67) bars = 3;
  else if (rssi >= -78) bars = 2;

  for (int i = 0; i < 4; i++) {
    int barHeight = 3 + i * 2;
    int barX = x + i * 4;
    int barY = y + (9 - barHeight);
    if (i < bars) {
      display.fillRect(barX, barY, 3, barHeight, SSD1306_WHITE);
    } else {
      display.drawRect(barX, barY, 3, barHeight, SSD1306_WHITE);
    }
  }
}

void updateOLED() {
  if (!oledAvailable) return;

  const bool connected = (WiFi.status() == WL_CONNECTED);
  const long rssi = connected ? WiFi.RSSI() : -100;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Header row: device name + live Wi-Fi bars
  display.setTextSize(1);
  display.setCursor(0, 2);
  String headerName = String(DEVICE_NAME);
  if (headerName.length() > 17) headerName = headerName.substring(0, 17);
  display.print(headerName);
  drawWifiBars(OLED_WIDTH - 17, 1, rssi, connected);
  display.drawLine(0, 13, OLED_WIDTH - 1, 13, SSD1306_WHITE);

  // Center high-contrast state card
  const int cardX = 6;
  const int cardY = 18;
  const int cardW = OLED_WIDTH - 12;
  const int cardH = 28;

  String label = (servoPhase != SERVO_IDLE) ? "MOVING" : switchState;
  if (switchState == "ON" && servoPhase == SERVO_IDLE) {
    display.fillRoundRect(cardX, cardY, cardW, cardH, 6, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  } else {
    display.drawRoundRect(cardX, cardY, cardW, cardH, 6, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
  }

  display.setTextSize(2);
  int textWidth = static_cast<int>(label.length()) * 12;
  int textX = cardX + (cardW - textWidth) / 2;
  int textY = cardY + 7;
  display.setCursor(textX < 8 ? 8 : textX, textY);
  display.print(label);

  // Footer row: IP address + cycle counter
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 54);
  if (connected) {
    display.print(WiFi.localIP());
    if (switchCount > 0) {
      String cycles = "#" + String(switchCount);
      int cyclesX = OLED_WIDTH - static_cast<int>(cycles.length()) * 6;
      if (cyclesX > 94) {
        display.setCursor(cyclesX, 54);
        display.print(cycles);
      }
    }
  } else {
    display.print("Reconnecting...");
  }

  display.display();
}

// ---------------------------------------------------------------------------
//  Non-Blocking Servo Actuation
// ---------------------------------------------------------------------------
void attachServoIfNeeded() {
  if (!switchServo.attached()) {
    switchServo.setPeriodHertz(50);
    switchServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  }
}

void triggerSwitch(bool turnOn) {
  switchState = turnOn ? "ON" : "OFF";
  switchCount++;

  Serial.printf("[SWITCH] Command -> %s (cycle #%lu)\n", switchState.c_str(), switchCount);

  attachServoIfNeeded();
  switchServo.write(turnOn ? SERVO_ON_ANGLE : SERVO_OFF_ANGLE);

  servoPhase = SERVO_PRESSING;
  servoPhaseStartMs = millis();

  updateOLED();
}

void updateServo() {
  if (servoPhase == SERVO_IDLE) return;

  const unsigned long elapsed = millis() - servoPhaseStartMs;

  if (servoPhase == SERVO_PRESSING && elapsed >= SERVO_PRESS_MS) {
    switchServo.write(SERVO_NEUTRAL_ANGLE);
    servoPhase = SERVO_RETURNING;
    servoPhaseStartMs = millis();
  } else if (servoPhase == SERVO_RETURNING && elapsed >= SERVO_SETTLE_MS) {
    // Detach when resting at neutral so the servo stays silent & jitter-free
    if (switchServo.attached()) {
      switchServo.detach();
    }
    servoPhase = SERVO_IDLE;
    updateOLED();
  }
}

// ---------------------------------------------------------------------------
//  Wi-Fi & mDNS
// ---------------------------------------------------------------------------
void setupMDNS() {
  if (MDNS.begin(MDNS_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[mDNS] Available at http://%s.local\n", MDNS_HOSTNAME);
  } else {
    Serial.println("[mDNS] Failed to start responder");
  }
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("[WiFi] Connecting");
  drawBootSplash("Connecting Wi-Fi...");

  const unsigned long startMs = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < WIFI_CONNECT_TIMEOUT_MS) {
    delay(350);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    wifiWasConnected = true;
    Serial.print("[WiFi] Connected! IP: http://");
    Serial.println(WiFi.localIP());
    setupMDNS();
  } else {
    wifiWasConnected = false;
    Serial.println("[WiFi] Initial connection timed out; will retry in background.");
  }

  updateOLED();
}

void maintainWiFi() {
  const unsigned long now = millis();
  if (now - lastWifiCheckMs < WIFI_RECONNECT_INTERVAL_MS) return;
  lastWifiCheckMs = now;

  const bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected && !wifiWasConnected) {
    wifiWasConnected = true;
    Serial.print("[WiFi] Reconnected! IP: http://");
    Serial.println(WiFi.localIP());
    setupMDNS();
    updateOLED();
  } else if (!connected) {
    if (wifiWasConnected) {
      wifiWasConnected = false;
      Serial.println("[WiFi] Disconnected; attempting reconnect...");
      updateOLED();
    }
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

// ---------------------------------------------------------------------------
//  HTTP Server & REST JSON API
// ---------------------------------------------------------------------------
String jsonEscape(const String& input) {
  String out;
  out.reserve(input.length());
  for (size_t i = 0; i < input.length(); i++) {
    char c = input.charAt(i);
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out;
}

String buildStatusJson() {
  const bool connected = (WiFi.status() == WL_CONNECTED);
  const long rssi = connected ? WiFi.RSSI() : 0;
  const String ip = connected ? WiFi.localIP().toString() : "0.0.0.0";

  String json = "{";
  json += "\"device\":\"" + jsonEscape(String(DEVICE_NAME)) + "\",";
  json += "\"state\":\"" + switchState + "\",";
  json += "\"isOn\":" + String(switchState == "ON" ? "true" : "false") + ",";
  json += "\"busy\":" + String(servoPhase != SERVO_IDLE ? "true" : "false") + ",";
  json += "\"ip\":\"" + ip + "\",";
  json += "\"hostname\":\"" + jsonEscape(String(MDNS_HOSTNAME)) + ".local\",";
  json += "\"rssi\":" + String(rssi) + ",";
  json += "\"uptimeSec\":" + String(millis() / 1000UL) + ",";
  json += "\"toggles\":" + String(switchCount);
  json += "}";
  return json;
}

void sendJsonStatus(int httpCode) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(httpCode, "application/json", buildStatusJson());
}

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleApiStatus() {
  sendJsonStatus(200);
}

void handleApiSwitch() {
  if (!server.hasArg("state")) {
    server.send(400, "application/json", "{\"error\":\"Missing 'state' parameter (on|off|toggle)\"}");
    return;
  }

  String target = server.arg("state");
  target.toLowerCase();

  if (target == "on") {
    triggerSwitch(true);
  } else if (target == "off") {
    triggerSwitch(false);
  } else if (target == "toggle") {
    triggerSwitch(switchState != "ON");
  } else {
    server.send(400, "application/json", "{\"error\":\"Invalid state; use on, off, or toggle\"}");
    return;
  }

  sendJsonStatus(200);
}

void handleShortcut(const String& action) {
  if (action == "on") {
    triggerSwitch(true);
  } else if (action == "off") {
    triggerSwitch(false);
  } else {
    triggerSwitch(switchState != "ON");
  }

  if (server.hasArg("json") ||
      (server.hasHeader("Accept") && server.header("Accept").indexOf("application/json") >= 0)) {
    sendJsonStatus(200);
    return;
  }

  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "Redirecting...");
}

void handleNotFound() {
  server.send(404, "application/json", "{\"error\":\"Not found\"}");
}

// ---------------------------------------------------------------------------
//  Setup & Loop
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  delay(400);
  Serial.println("\n=== Booting ESP32 Smart Switch ===");

  // Allocate PWM timer & center servo to neutral at boot, then detach
  ESP32PWM::allocateTimer(0);
  attachServoIfNeeded();
  switchServo.write(SERVO_NEUTRAL_ANGLE);
  delay(SERVO_SETTLE_MS);
  switchServo.detach();

  initOLED();
  connectWiFi();

  // Collect Accept header so shortcut endpoints can detect JSON API clients
  const char* headerKeys[] = { "Accept" };
  server.collectHeaders(headerKeys, 1);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleApiStatus);
  server.on("/api/switch", HTTP_ANY, handleApiSwitch);
  server.on("/on", HTTP_ANY, []() { handleShortcut("on"); });
  server.on("/off", HTTP_ANY, []() { handleShortcut("off"); });
  server.on("/toggle", HTTP_ANY, []() { handleShortcut("toggle"); });
  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("[HTTP] Server started on port 80");
}

void loop() {
  server.handleClient();
  updateServo();
  maintainWiFi();
}
