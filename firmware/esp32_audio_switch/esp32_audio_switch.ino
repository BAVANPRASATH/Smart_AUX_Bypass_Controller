/*
 * Smart AUX Bypass Controller - ESP32 firmware (v0.1, untested concept code)
 *
 * Controls a DPDT signal relay (via transistor/MOSFET driver) that connects
 * or disconnects the source-side plug from the AUX OUT jack.
 *   Output ON  = DETECT mode (audio routed to AUX OUT)
 *   Output OFF = BYPASS mode (audio path open)
 *
 * Control sources: push button, BLE (GATT write), optional IR remote.
 * Safe default: device boots in OFF (bypass) state.
 *
 * Board: any ESP32 dev board, Arduino-ESP32 core 2.x or 3.x.
 * Optional IR: uncomment ENABLE_IR and install "IRremote" (v4+).
 */
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// #define ENABLE_IR
#ifdef ENABLE_IR
  #include <IRremote.hpp>
  #define IR_PIN        14
  #define IR_CMD_TOGGLE 0x45   // change to your remote's POWER/MUTE code
#endif

// ---- Pin map -------------------------------------------------------------
#define RELAY_PIN   26   // -> driver for relay coil (HIGH = ON / detect)
#define BUTTON_PIN  27   // momentary to GND, internal pull-up
#define LED_PIN      2   // status LED (on-board on most dev boards)

// ---- Behaviour -----------------------------------------------------------
#define RESTORE_LAST_STATE  false   // false = always boot in BYPASS (safe)
#define DEBOUNCE_MS         40

// ---- BLE -----------------------------------------------------------------
#define SERVICE_UUID  "6e5a0001-5a1b-4c0e-9a4e-000000000001"
#define CHAR_UUID     "6e5a0002-5a1b-4c0e-9a4e-000000000001"
// Write 0x00 = OFF, 0x01 = ON, 0x02 = TOGGLE.  Read/Notify = current state.

Preferences prefs;
BLECharacteristic *stateChar = nullptr;
volatile int8_t pendingCmd = -1;     // set from BLE task, applied in loop()
bool outputOn = false;

void applyOutput(bool on) {
  outputOn = on;
  digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  digitalWrite(LED_PIN,   on ? HIGH : LOW);
  if (RESTORE_LAST_STATE) prefs.putBool("on", on);
  if (stateChar) {
    uint8_t v = on ? 1 : 0;
    stateChar->setValue(&v, 1);
    stateChar->notify();
  }
  Serial.printf("[switch] output %s\n", on ? "ON (detect)" : "OFF (bypass)");
}

class CtrlCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) override {
    auto v = c->getValue();
    if (v.length() == 0) return;
    pendingCmd = (int8_t)v[0];
  }
};

class ServerCallbacks : public BLEServerCallbacks {
  void onDisconnect(BLEServer *s) override { s->startAdvertising(); }
};

void setupBle() {
  BLEDevice::init("SmartAUX");
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());
  BLEService *svc = server->createService(SERVICE_UUID);
  stateChar = svc->createCharacteristic(
      CHAR_UUID,
      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_NOTIFY);
  stateChar->addDescriptor(new BLE2902());
  stateChar->setCallbacks(new CtrlCallbacks());
  uint8_t v = outputOn ? 1 : 0;
  stateChar->setValue(&v, 1);
  svc->start();
  BLEDevice::getAdvertising()->addServiceUUID(SERVICE_UUID);
  BLEDevice::startAdvertising();
}

void handleButton() {
  static bool lastRaw = HIGH, stable = HIGH;
  static uint32_t lastChange = 0;
  bool raw = digitalRead(BUTTON_PIN);
  if (raw != lastRaw) { lastRaw = raw; lastChange = millis(); }
  if ((millis() - lastChange) > DEBOUNCE_MS && raw != stable) {
    stable = raw;
    if (stable == LOW) applyOutput(!outputOn);   // toggle on press
  }
}

void handleBleCommand() {
  int8_t cmd = pendingCmd;
  if (cmd < 0) return;
  pendingCmd = -1;
  if (cmd == 0)      applyOutput(false);
  else if (cmd == 1) applyOutput(true);
  else if (cmd == 2) applyOutput(!outputOn);
}

#ifdef ENABLE_IR
void handleIr() {
  if (IrReceiver.decode()) {
    if (!(IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) &&
        IrReceiver.decodedIRData.command == IR_CMD_TOGGLE) {
      applyOutput(!outputOn);
    }
    IrReceiver.resume();
  }
}
#endif

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(RELAY_PIN, LOW);               // safe state before anything else

  prefs.begin("smartaux", false);
  bool initial = RESTORE_LAST_STATE ? prefs.getBool("on", false) : false;

  setupBle();
#ifdef ENABLE_IR
  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
#endif
  applyOutput(initial);
}

void loop() {
  handleButton();
  handleBleCommand();
#ifdef ENABLE_IR
  handleIr();
#endif
  delay(2);
}
