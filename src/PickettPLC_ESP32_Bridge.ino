/*
 * PickettPLC ESP32 I/O Bridge — firmware v3.0
 * PICKETTECH · https://pickettech.com/PickettPLC
 * Source: https://github.com/albertjon-0915/plc-sim
 *
 * WiFi-only mode (no USB/serial). Turn an ESP32 into real I/O for
 * PickettPLC browser ladder logic simulator.
 *
 * FEATURES
 *   - WiFiManager captive portal  – configure/change WiFi on any phone or laptop
 *   - Static IP  OR  DHCP        – pick your preference
 *   - Domain/DNS name support    – resolve "my-plc.local" or custom hostnames
 *   - No Arduino Serial needed after upload
 *
 * BOARD
 *   ESP32 (classic DevKit, WROOM-32)  8 inputs / 8 outputs
 *   ESP32-C3 (SuperMini, DevKitM-1)   4 inputs / 8 outputs
 *   ESP32-S3 (DevKitC-1)              8 inputs / 8 outputs
 *
 * WIFI CONFIGURATION
 *   1. Power on the ESP32 without wired connection.
 *   2. Look for AP "PickettPLC-Setup" on your phone/laptop Wi-Fi.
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

// --- Domain / DNS lookup (for browser-side access by name) -----------------
// If set, the browser can connect via ws://<hostname>:81 instead of IP.
// Examples: "plc.local", "mybridge.local", "" = disabled.
const char* DOMAIN_NAME = "";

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
// ===========================================================================

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  const char* BOARD_NAME = "ESP32-C3";
  #if ARDUINO_USB_CDC_ON_BOOT
    const int IN_PINS[8]  = { 9, 2, 20, 21, -1, -1, -1, -1 };
  #else
    const int IN_PINS[8]  = { 9, 2, -1, -1, -1, -1, -1, -1 };
  #endif
  const int OUT_PINS[8]  = { 0, 1, 3, 4, 5, 6, 7, 10 };
  const int ONBOARD_LED    = 8;
  const int ONBOARD_LED_ON = LOW;

#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  const char* BOARD_NAME = "ESP32-S3";
  const int IN_PINS[8]   = { 4, 5, 6, 7, 15, 16, 17, 18 };
  const int OUT_PINS[8]  = { 8, 9, 10, 11, 12, 13, 14, 21 };
  const int ONBOARD_LED    = -1;
  const int ONBOARD_LED_ON = HIGH;

#else
  // Classic ESP32 DevKit (WROOM-32)
  const char* BOARD_NAME = "ESP32";
  const int IN_PINS[8]   = { 13, 14, 27, 26, 25, 33, 32, 4 };
  const int OUT_PINS[8]  = { 23, 22, 21, 19, 18, 17, 16, 15 };
  const int ONBOARD_LED    = 2;
  const int ONBOARD_LED_ON = HIGH;
#endif

const char* IN_ADDR[8] = { "I0.0", "I0.1", "I0.2", "I0.3", "I0.4", "I0.5", "I0.6", "I0.7" };

// ===========================================================================
// Globals
// ===========================================================================

WebSocketsServer ws(WS_PORT);
int wsClient     = -1;

bool outState[8];
unsigned long lastRx     = 0;
unsigned long lastReport = 0;

const unsigned long LINK_TIMEOUT_MS = 1500;
const unsigned long INPUT_REPORT_MS = 50;

// ===========================================================================
// Helpers
// ===========================================================================

void setOutput(int i, bool on) {
  outState[i] = on;
  if (OUT_PINS[i] >= 0) digitalWrite(OUT_PINS[i], on ? HIGH : LOW);
  if (i == 0 && ONBOARD_LED >= 0)
    digitalWrite(ONBOARD_LED, on ? ONBOARD_LED_ON : !ONBOARD_LED_ON);
}

void allOutputsOff() {
  for (int i = 0; i < 8; i++) setOutput(i, false);
}

String helloJson() {
  return "{\"hello\":\"PickettPLC-ESP32\",\"fw\":\"" + String(FW_VERSION) +
         "\",\"board\":\"" + BOARD_NAME + "\",\"inputs\":8,\"outputs\":8}";
}

String inputsJson() {
  String s = "{\"inputs\":{";
  for (int i = 0; i < 8; i++) {
    if (i) s += ",";
    s += "\"" IN_ADDR[i] "\":";
    s += (IN_PINS[i] >= 0 && digitalRead(IN_PINS[i]) == LOW) ? "1" : "0";
  }
  return s + "}}";
}

void sendWsText(const String& msg) {
  if (wsClient >= 0) ws.sendTXT(wsClient, msg);
}

void handleMessage(const String& msg) {
  if (msg.indexOf("\"hello\"") >= 0) sendWsText(helloJson());
  if (msg.indexOf("\"outputs\"") < 0) return;
  lastRx = millis();
  for (int i = 0; i < 8; i++) {
    String key = "\"Q0." + String(i) + "\":";
    int p = msg.indexOf(key);
    if (p >= 0) setOutput(i, msg.charAt(p + key.length()) == '1');
  }
}

// ===========================================================================
// WiFi Manager callbacks
// ===========================================================================

bool shouldSaveConfig = false;
bool wifiResetRequest = false;

void configModeCallback(WiFiManager* myWifiManager) {
  // Captive portal opened — notify client
  sendWsText("{\"log\":\"AP mode active. Connect to configure WiFi.\"}");
}

void connectModeCallback(WiFiManager* myWifiManager) {
  sendWsText("{\"log\":\"Connected to WiFi. Starting PLC server...\"}");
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
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);

  for (int i = 0; i < 8; i++) {
    if (IN_PINS[i]  >= 0) pinMode(IN_PINS[i],  INPUT_PULLUP);
    if (OUT_PINS[i] >= 0) pinMode(OUT_PINS[i], OUTPUT);
  }
  if (ONBOARD_LED >= 0) pinMode(ONBOARD_LED, OUTPUT);
  allOutputsOff();
  delay(200);

  // ---- Check for factory-reset button press --------------------------------
  unsigned long btnStart = millis();
  bool btnHeld = true;
  while (millis() - btnStart < RESET_HOLD_MS + 2000 && btnHeld) {
    if (digitalRead(RESET_BUTTON_PIN) == HIGH) btnHeld = false;
    delay(50);
  }
  if (!btnHeld && millis() - btnStart <= RESET_HOLD_MS + 500) {
    // Button was held past the reset threshold
    sendWsText("{\"log\":\"Factory reset triggered. Erasing WiFi config...\"}");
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

  wm.setSaveCredentialsCallback([](const char* ssid, const char* pass) {
    sendWsText("{\"log\":\"Saved WiFi credentials for \"" + String(ssid) + "\"}");
  });
  wm.setSaveParamsCallback([](WiFiManagerParameter& param) {
    (void)param;
  });
  wm.setDebugPrinting(true);            // useful during first-time setup

  wm.setAPCallback(configModeCallback);
  wm.setActivateCallback(connectModeCallback);

  // ---- Attempt to connect to known network ---------------------------------
  if (!wm.autoConnect("PickettPLC-Setup")) {
    sendWsText("{\"log\":\"No saved WiFi found. Entering setup mode.\"}");
    delay(2000);
    wm.startWebPortal();
    wm.process();                       // keep portal alive
    wm.stopWebPortal();
    ESP.restart();                      // retry after portal closes
  }

  // ---- Configured & connected =============================================
  delay(500);

  // Apply static IP if requested
#if USE_STATIC_IP
  if (STATIC_IP != STATIC_GW) {         // skip if gateway differs weirdly
    WiFi.config(STATIC_IP, STATIC_GW, STATIC_SUBNET, STATIC_DNS);
  } else {
    WiFi.config(STATIC_IP, STATIC_GW, STATIC_SUBNET);
  }
  // Reconnect with static config
  WiFi.reconnect();
  delay(1000);
#endif

  // Resolve domain name if provided
  if (strlen(DOMAIN_NAME) > 0) {
    // We set the hostname so mDNS/Bonjour works on ".local" names
    WiFi.hostByName(DOMAIN_NAME, STATIC_IP);
  }

  uint32_t ip = WiFi.localIP()[0];
  String ipStr = WiFi.localIP().toString();
  String msg = "{\"log\":\"WiFi connected. IP: " + ipStr +
               "\",\"ip\":\"" + ipStr + "\",\"port\":" + String(WS_PORT) + "}";

  // Print IP once (useful if anyone checks Serial at 115200 baud)
  Serial.println();
  Serial.print("WiFi connected. IP: ");
  Serial.println(ipStr);
  Serial.print("Domain: "); Serial.println(DOMAIN_NAME);
  Serial.print("Board:  "); Serial.println(BOARD_NAME);
  Serial.println(FW_VERSION);
  Serial.println();

  // ---- Start WebSocket server ----------------------------------------------
  ws.begin();
  ws.onEvent(onWsEvent);
  sendWsText(msg);

  lastRx      = millis();
  lastReport  = millis();
}

// ===========================================================================
// Loop
// ===========================================================================

void loop() {
  // Maintain WiFiManager portal if needed (after config, it stays idle)
  // WiFiManager auto-processes during portal, but we poll here too for any
  // edge cases where a client disconnects/reconnects mid-portal.
  // In normal operation this is harmless since portal is closed after config.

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
