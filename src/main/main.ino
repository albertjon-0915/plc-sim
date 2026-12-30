/*
 * PLC Sim ESP32 Bridge — firmware v3.5
 * PLC SIM · https://plc-sim.dev
 * Source: https://github.com/albertjon-0915/plc-sim
 *
 * WiFi-only mode (no USB/serial). Turn an ESP32 into real I/O for
 * PLC Sim browser ladder logic simulator.
 *
 * FEATURES
 *   - WiFiManager captive portal  – configure/change WiFi on any phone or laptop
 *   - Static IP  OR  DHCP        – pick your preference
 *   - Serial monitor (115200 baud) prints the board's IP after connecting, and every
 *     input that changes, to check the wiring of the buttons
 *
 * BOARD
 *   ESP32 (classic DevKit, WROOM-32)  8 inputs / 8 outputs
 *   ESP32-C3 (SuperMini, DevKitM-1)   4 inputs / 7 outputs
 *   ESP32-S3 (DevKitC-1)              8 inputs / 8 outputs
 *
 * WIRING
 *   Button between the input pin and 3.3 V (the pin marked 3V3 or 3.3). 3.3 V = 1.
 *   Only 3.3 V: 5 V or 24 V on a pin destroys the chip. To use buttons to GND instead,
 *   set INPUT_ON_3V3 to 0. On the C3 the BOOT button on the
 *   board switches I0.0 too, for a test without wires.
 *
 * WIFI CONFIGURATION
 *   1. Power on the ESP32 without wired connection.
 *   2. Look for AP "PLC-SIM-Setup" on your phone/laptop Wi-Fi.
 *   3. Connect → opens captive portal (auto-redirect to setup page).
 *   4. Enter SSID & password → Save → board reboots into PLC mode.
 *   To change WiFi later: with PLC Sim disconnected, hold the BOOT button for 5 s
 *   while the board is running. It erases the saved WiFi and restarts.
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
                              // If the router uses another range than STATIC_GW, the board
                              // keeps its DHCP address: read it in the Serial Monitor.

// --- Inputs ----------------------------------------------------------------
#define INPUT_ON_3V3      1   // 1 = button to 3.3 V turns the input on, 0 = button to GND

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

// --- WiFi reset: how long to hold the BOOT button --------------------------
const unsigned long RESET_HOLD_MS = 5000;

// ===========================================================================

#define FW_VERSION "3.5"

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <WiFiManager.h>

// Debug text goes over the USB cable. On the C3, "Serial" is not that cable when Tools →
// "USB CDC On Boot" is off: it is a port on GPIO 20 and 21, the pins of I0.2 and I0.3.
#if defined(CONFIG_IDF_TARGET_ESP32C3) && !ARDUINO_USB_CDC_ON_BOOT
  HWCDC DebugPort;
#else
  #define DebugPort Serial
#endif

// ---------------------------------------------------------------------------
// Pin maps — safe for each ESP32 variant
// Every board exposes 8 addresses; unused pins are marked -1 in IN_PINS.
// BOOT_BUTTON must never be one of the OUT_PINS: an output that is off reads LOW,
// which looks like a held button.
const int NUM_IO = 8;
// ===========================================================================

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  const char* BOARD_NAME = "ESP32-C3";
  // Not GPIO 2 or 9 as an input: resistors on the board hold them at 3.3 V.
  const int IN_PINS[NUM_IO]   = { 7, 10, 20, 21, -1, -1, -1, -1 };
  const int OUT_PINS[NUM_IO]  = { 0, 1, 3, 4, 5, 6, -1, 2 };   // no pin left for Q0.6
  const int ONBOARD_LED    = 8;
  const int ONBOARD_LED_ON = LOW;
  const int BOOT_BUTTON    = 9;     // GPIO 0 is Q0.0 on this chip
  const int BOOT_INPUT     = 0;     // BOOT switches I0.0 too

#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  const char* BOARD_NAME = "ESP32-S3";
  const int IN_PINS[NUM_IO]   = { 4, 5, 6, 7, 15, 16, 17, 18 };
  const int OUT_PINS[NUM_IO]  = { 8, 9, 10, 11, 12, 13, 14, 21 };
  const int ONBOARD_LED    = -1;
  const int ONBOARD_LED_ON = HIGH;
  const int BOOT_BUTTON    = 0;
  const int BOOT_INPUT     = -1;

#else
  // Classic ESP32 DevKit (WROOM-32)
  const char* BOARD_NAME = "ESP32";
  const int IN_PINS[NUM_IO]   = { 13, 14, 27, 26, 25, 33, 32, 4 };
  const int OUT_PINS[NUM_IO]  = { 23, 22, 21, 19, 18, 17, 16, 15 };
  const int ONBOARD_LED    = 2;
  const int ONBOARD_LED_ON = HIGH;
  const int BOOT_BUTTON    = 0;
  const int BOOT_INPUT     = -1;
#endif

const char* IN_ADDR[NUM_IO] = { "I0.0", "I0.1", "I0.2", "I0.3", "I0.4", "I0.5", "I0.6", "I0.7" };

// ===========================================================================
// Globals
// ===========================================================================

WebSocketsServer ws(WS_PORT);
int wsClient     = -1;           // the page that drives the outputs, -1 = none
unsigned long clientSeen = 0;    // when that page connected or last sent something

unsigned long lastRx     = 0;
unsigned long lastReport = 0;
unsigned long lastIpPrint = 0;
unsigned long bootHeldSince = 0;   // 0 = not held

const unsigned long LINK_TIMEOUT_MS = 1500;
const unsigned long INPUT_REPORT_MS = 50;
const unsigned long IP_PRINT_MS     = 10000;

// ===========================================================================
// Helpers
// ===========================================================================

bool inputOn(int i) {
  if (IN_PINS[i] < 0) return false;
  if (i == BOOT_INPUT && digitalRead(BOOT_BUTTON) == LOW) return true;   // BOOT switches to GND, on the board
  return digitalRead(IN_PINS[i]) == (INPUT_ON_3V3 ? HIGH : LOW);
}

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
         ",\"outputs\":" + String(NUM_IO) + ",\"inputOn\":\"" + (INPUT_ON_3V3 ? "3V3" : "GND") + "\"}";
}

String inputsJson() {
  String s = "{\"inputs\":{";
  for (int i = 0; i < NUM_IO; i++) {
    if (i) s += ",";
    s += "\"" + String(IN_ADDR[i]) + "\":";
    s += inputOn(i) ? "1" : "0";
  }
  return s + "}}";
}

// WebSocketsServer::sendTXT takes a non-const String&, so pass by value.
void sendWsText(String msg) {
  if (wsClient >= 0) ws.sendTXT(wsClient, msg);
}

// Print each input that changed, to check the wiring without PLC Sim.
void printInputChanges() {
  static int last[NUM_IO] = { 0 };
  for (int i = 0; i < NUM_IO; i++) {
    if (IN_PINS[i] < 0) continue;
    int on = inputOn(i);
    if (on == last[i]) continue;
    last[i] = on;
    DebugPort.printf("%s (GPIO %d) = %d\n", IN_ADDR[i], IN_PINS[i], on);
  }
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
  if (type == WStype_CONNECTED) {
    wsClient = num;
    clientSeen = millis();
    sendWsText(helloJson());
  } else if (type == WStype_DISCONNECTED) {
    if (num == (uint8_t)wsClient) { wsClient = -1; allOutputsOff(); }
  } else if (type == WStype_TEXT) {
    // One page drives the outputs, never two at once: the newest one. When it is gone or
    // silent, the board goes back to a page that is still connected and sending.
    if (wsClient < 0 || millis() - clientSeen > LINK_TIMEOUT_MS) wsClient = num;
    if (num != (uint8_t)wsClient) return;
    clientSeen = millis();
    String msg;
    msg.reserve(length);
    for (size_t i = 0; i < length; i++) msg += (char)payload[i];
    handleMessage(msg);
  }
}

// ===========================================================================
// WiFi
// ===========================================================================

// The small antenna and regulator of C3 boards fail at full transmit power.
// Set again on every start, because the setup portal restarts the radio.
void limitTxPower(arduino_event_id_t event, arduino_event_info_t info) {
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  if (event == ARDUINO_EVENT_WIFI_STA_START || event == ARDUINO_EVENT_WIFI_AP_START)
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
}

// Use STATIC_IP only if the router works in that range; anywhere else nobody
// could reach the board.
void applyStaticIp() {
#if USE_STATIC_IP
  uint32_t mask = (uint32_t)STATIC_SUBNET;
  if (((uint32_t)WiFi.gatewayIP() & mask) == ((uint32_t)STATIC_GW & mask)) {
    WiFi.config(STATIC_IP, STATIC_GW, STATIC_SUBNET, STATIC_DNS);
  } else {
    DebugPort.println("Router uses another address range: keeping the DHCP address.");
  }
#endif
}

void printAddress() {
  DebugPort.print("Ready. Enter this IP in PLC Sim: ");
  DebugPort.println(WiFi.localIP());
}

// Hold BOOT for RESET_HOLD_MS to erase the saved WiFi. Ignored while PLC Sim is
// connected, because on the C3 this button also switches I0.0.
void checkWifiReset(unsigned long now) {
  if (wsClient >= 0 || digitalRead(BOOT_BUTTON) != LOW) { bootHeldSince = 0; return; }
  if (bootHeldSince == 0) bootHeldSince = now;
  if (now - bootHeldSince < RESET_HOLD_MS) return;
  DebugPort.println("BOOT held: erasing the saved WiFi and restarting.");
  WiFiManager wm(DebugPort);
  wm.resetSettings();
  delay(500);
  ESP.restart();
}

// ===========================================================================
// Setup
// ===========================================================================

void setup() {
  DebugPort.begin(115200);   // debug output only; no serial PLC data bridge

  pinMode(BOOT_BUTTON, INPUT_PULLUP);
  for (int i = 0; i < NUM_IO; i++) {
    // The weak resistor inside the chip holds a pin without a pressed button at "off".
    if (IN_PINS[i]  >= 0) pinMode(IN_PINS[i],  INPUT_ON_3V3 ? INPUT_PULLDOWN : INPUT_PULLUP);
    if (OUT_PINS[i] >= 0) pinMode(OUT_PINS[i], OUTPUT);
  }
  if (ONBOARD_LED >= 0) pinMode(ONBOARD_LED, OUTPUT);
  allOutputsOff();
  delay(200);

  DebugPort.println();
  DebugPort.print("PLC Sim firmware "); DebugPort.print(FW_VERSION);
  DebugPort.print(" on "); DebugPort.println(BOARD_NAME);

  // ---- Connect to the saved network, or open the setup portal --------------
  WiFi.onEvent(limitTxPower);
  WiFiManager wm(DebugPort);
  wm.setConnectTimeout(20);             // try the saved network for 20 s
  wm.setConfigPortalTimeout(WM_TIMEOUT_S);
  wm.setAPClientCheck(true);            // no timeout while a phone is in the portal
  wm.setMinimumSignalQuality(30);       // filter weak networks
  wm.setBreakAfterConfig(true);         // leave the portal after saving
  wm.setDebugOutput(true);              // debug messages go to Serial

  if (!wm.autoConnect("PLC-SIM-Setup")) {
    DebugPort.println("Not connected. Restarting to try again.");
    delay(1000);
    ESP.restart();
  }

  applyStaticIp();
  printAddress();

  // ---- Start WebSocket server ----------------------------------------------
  ws.begin();
  ws.onEvent(onWsEvent);

  lastRx = lastReport = lastIpPrint = millis();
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
    sendWsText(inputsJson());
    printInputChanges();
  }

  // Safety timeout — cut outputs if browser goes silent
  if (now - lastRx > LINK_TIMEOUT_MS) allOutputsOff();

  // Repeat the address until PLC Sim connects, for a Serial Monitor opened late
  if (wsClient < 0 && now - lastIpPrint >= IP_PRINT_MS) {
    lastIpPrint = now;
    printAddress();
  }

  checkWifiReset(now);

  // Small yield to keep RTOS happy
  delay(1);
}
