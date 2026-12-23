/*
 * PLC Sim ESP32 Bridge — firmware v3.0
 * PLC SIM · https://plc-sim.dev
 * Source: https://github.com/albertjon-0915/plc-sim
 *
 * WiFi-only mode (no USB/serial). Turn an ESP32 into real I/O for
 * PLC Sim browser ladder logic simulator.
 *
 * FEATURES
 *   - WiFiManager captive portal  – configure/change WiFi on any phone or laptop
 *   - Static IP  OR  DHCP        – pick your preference
 *   - Serial monitor (115200 baud) prints the board's IP after connecting
 *
 * BOARD
 *   ESP32 (classic DevKit, WROOM-32)  8 inputs / 8 outputs
 *   ESP32-C3 (SuperMini, DevKitM-1)   4 inputs / 8 outputs
 *   ESP32-S3 (DevKitC-1)              8 inputs / 8 outputs
 *
 * WIFI CONFIGURATION
 *   1. Power on the ESP32 without wired connection.
 *   2. Look for AP "PLC-SIM-Setup" on your phone/laptop Wi-Fi.
 *   3. Connect → opens captive portal (auto-redirect to setup page).
 *   4. Enter SSID & password → Save → board reboots into PLC mode.
 *   To change WiFi later: hold BUTTON (GPIO 0) for 5 s at boot → resets config.
 *
 * SAFETY
 *   Training use only. Outputs switch OFF if browser stops sending
 *   updates for 1.5 s. Never use this for safety functions or E-stops.
 */

// ===========================================================================
// USER CONFIGURATION — adjust these constants as needed
// ===========================================================================

// --- Network mode ----------------------------------------------------------
#define USE_STATIC_IP     1   // 1 = static IP, 0 = DHCP

// --- Static IP settings (only used when USE_STATIC_IP == 1) ---------------
const IPAddress STATIC_IP    = IPAddress(192, 168, 1, 100);
const IPAddress STATIC_GW    = IPAddress(192, 168, 1, 1);
const IPAddress STATIC_SUBNET = IPAddress(255, 255, 255, 0);
const IPAddress STATIC_DNS   = IPAddress(192, 168, 1, 1);

// --- WebSocket port --------------------------------------------------------
const uint16_t WS_PORT = 81;          // ws://<ip>:81/plc

// --- WiFiManager timeout (seconds) -----------------------------------------
// How long to wait in Access Point mode before switching back to STA.
const unsigned WM_TIMEOUT_S = 120;

// --- Button pin for factory reset (set to -1 to disable) ------------------
const int RESET_BUTTON_PIN = 0;       // GPIO 0 = BOOT button on most boards
const unsigned RESET_HOLD_MS = 5000;  // Hold duration to trigger WiFi reset

// ===========================================================================

#define FW_VERSION "3.0"

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <WiFiManager.h>

// ---------------------------------------------------------------------------
// Pin maps — safe for each ESP32 variant
// Every board exposes 8 addresses; unused pins are marked -1 in IN_PINS.
const int NUM_IO = 8;
// ===========================================================================

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  const char* BOARD_NAME = "ESP32-C3";
  #if ARDUINO_USB_CDC_ON_BOOT
    const int IN_PINS[NUM_IO]  = { 9, 2, 20, 21, -1, -1, -1, -1 };
  #else
    const int IN_PINS[NUM_IO]  = { 9, 2, -1, -1, -1, -1, -1, -1 };
  #endif
  const int OUT_PINS[NUM_IO]  = { 0, 1, 3, 4, 5, 6, 7, 10 };
  const int ONBOARD_LED    = 8;
  const int ONBOARD_LED_ON = LOW;

#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  const char* BOARD_NAME = "ESP32-S3";
  const int IN_PINS[NUM_IO]   = { 4, 5, 6, 7, 15, 16, 17, 18 };
  const int OUT_PINS[NUM_IO]  = { 8, 9, 10, 11, 12, 13, 14, 21 };
  const int ONBOARD_LED    = -1;
  const int ONBOARD_LED_ON = HIGH;

#else
  // Classic ESP32 DevKit (WROOM-32)
  const char* BOARD_NAME = "ESP32";
  const int IN_PINS[NUM_IO]   = { 13, 14, 27, 26, 25, 33, 32, 4 };
  const int OUT_PINS[NUM_IO]  = { 23, 22, 21, 19, 18, 17, 16, 15 };
  const int ONBOARD_LED    = 2;
  const int ONBOARD_LED_ON = HIGH;
#endif

const char* IN_ADDR[NUM_IO] = { "I0.0", "I0.1", "I0.2", "I0.3", "I0.4", "I0.5", "I0.6", "I0.7" };

// ===========================================================================
// Globals
// ===========================================================================

WebSocketsServer ws(WS_PORT);
int wsClient     = -1;

unsigned long lastRx     = 0;
unsigned long lastReport = 0;

const unsigned long LINK_TIMEOUT_MS = 1500;
const unsigned long INPUT_REPORT_MS = 50;

// ===========================================================================
// Helpers
// ===========================================================================

void setOutput(int i, bool on) {
  if (OUT_PINS[i] >= 0) digitalWrite(OUT_PINS[i], on ? HIGH : LOW);
  if (i == 0 && ONBOARD_LED >= 0)
    digitalWrite(ONBOARD_LED, on ? ONBOARD_LED_ON : !ONBOARD_LED_ON);
}

void allOutputsOff() {
  for (int i = 0; i < NUM_IO; i++) setOutput(i, false);
}

String helloJson() {
  return "{\"hello\":\"PLC-SIM-ESP32\",\"fw\":\"" + String(FW_VERSION) +
         "\",\"board\":\"" + BOARD_NAME + "\",\"inputs\":" + String(NUM_IO) +
         ",\"outputs\":" + String(NUM_IO) + "}";
}

String inputsJson() {
  String s = "{\"inputs\":{";
  for (int i = 0; i < NUM_IO; i++) {
    if (i) s += ",";
    s += "\"" + String(IN_ADDR[i]) + "\":";
    s += (IN_PINS[i] >= 0 && digitalRead(IN_PINS[i]) == LOW) ? "1" : "0";
  }
  return s + "}}";
}

// WebSocketsServer::sendTXT takes a non-const String&, so pass by value.
void sendWsText(String msg) {
  if (wsClient >= 0) ws.sendTXT(wsClient, msg);
}

void handleMessage(const String& msg) {
  if (msg.indexOf("\"hello\"") >= 0) sendWsText(helloJson());
  if (msg.indexOf("\"outputs\"") < 0) return;
  lastRx = millis();
  for (int i = 0; i < NUM_IO; i++) {
    String key = "\"Q0." + String(i) + "\":";
    int p = msg.indexOf(key);
    if (p >= 0) setOutput(i, msg.charAt(p + key.length()) == '1');
  }
}

// ===========================================================================
// WebSocket event handler
// ===========================================================================

void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  (void)num;
  if (type == WStype_CONNECTED) {
    wsClient = num;
    sendWsText(helloJson());
  } else if (type == WStype_DISCONNECTED) {
    if (num == (uint8_t)wsClient) { wsClient = -1; allOutputsOff(); }
  } else if (type == WStype_TEXT) {
    String msg;
    msg.reserve(length);
    for (size_t i = 0; i < length; i++) msg += (char)payload[i];
    handleMessage(msg);
  }
}

// ===========================================================================
// Setup
// ===========================================================================

void setup() {
  Serial.begin(115200);   // debug output only; no serial PLC data bridge
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);

  for (int i = 0; i < NUM_IO; i++) {
    if (IN_PINS[i]  >= 0) pinMode(IN_PINS[i],  INPUT_PULLUP);
    if (OUT_PINS[i] >= 0) pinMode(OUT_PINS[i], OUTPUT);
  }
  if (ONBOARD_LED >= 0) pinMode(ONBOARD_LED, OUTPUT);
  allOutputsOff();
  delay(200);

  // ---- Factory reset: hold BOOT (LOW with INPUT_PULLUP) for 5 s ------------
  unsigned long heldFor = 0;
  while (heldFor < RESET_HOLD_MS && digitalRead(RESET_BUTTON_PIN) == LOW) {
    delay(50);
    heldFor += 50;
  }
  if (heldFor >= RESET_HOLD_MS) {
    Serial.println("Factory reset: erasing saved WiFi settings");
    WiFiManager wm;
    wm.resetSettings();
    ESP.restart();
  }

  // ---- Configure WiFiManager -----------------------------------------------
  WiFiManager wm;
  wm.setConnectTimeout(10);             // try each saved network for 10 s
  wm.setConfigPortalTimeout(WM_TIMEOUT_S);
  wm.setMinimumSignalQuality(30);       // filter weak networks
  wm.setBreakAfterConfig(true);         // stop AP after saving so it won't loop
  wm.setClass("inline");                // cleaner captive portal HTML

  wm.setDebugOutput(true);              // debug messages go to Serial

  // ---- Attempt to connect to known network ---------------------------------
  if (!wm.autoConnect("PLC-SIM-Setup")) {
    Serial.println("No saved WiFi found. Keeping the setup portal open.");
    delay(2000);
    wm.startWebPortal();
    wm.process();                       // keep portal alive
    wm.stopWebPortal();
    ESP.restart();                      // retry after portal closes
  }

  // ---- Configured & connected =============================================
  delay(500);

  // Apply the static IP if requested (otherwise keep WiFiManager's DHCP lease)
#if USE_STATIC_IP
  WiFi.config(STATIC_IP, STATIC_GW, STATIC_SUBNET, STATIC_DNS);
  WiFi.reconnect();
  delay(1000);
#endif

  String ipStr = WiFi.localIP().toString();
  Serial.println();
  Serial.print("WiFi connected. IP: "); Serial.println(ipStr);
  Serial.print("Board:  "); Serial.println(BOARD_NAME);
  Serial.print("Firmware: "); Serial.println(FW_VERSION);
  Serial.println();

  // ---- Start WebSocket server ----------------------------------------------
  ws.begin();
  ws.onEvent(onWsEvent);

  lastRx      = millis();
  lastReport  = millis();
}

// ===========================================================================
// Loop
// ===========================================================================

void loop() {
  // Required by WebSocketsServer: accepts clients and fires onWsEvent.
  ws.loop();

  unsigned long now = millis();

  // Report inputs at fixed interval
  if (now - lastReport >= INPUT_REPORT_MS) {
    lastReport = now;
    String j = inputsJson();
    sendWsText(j);
  }

  // Safety timeout — cut outputs if browser goes silent
  if (now - lastRx > LINK_TIMEOUT_MS && wsClient >= 0) {
    allOutputsOff();
  }

  // Small yield to keep RTOS happy
  delay(1);
}
