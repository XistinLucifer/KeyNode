// KeyNode: motion-reactive keychain with Bluetooth "find me".
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <NimBLEDevice.h>
#include <esp_sleep.h>
#include "config.h"
#include "motion.h"

#define SERVICE_UUID "6b6e0001-5f2a-4c1e-9d3b-2a7e4b9c1000"
#define COMMAND_UUID "6b6e0002-5f2a-4c1e-9d3b-2a7e4b9c1000"

static Adafruit_SSD1306 oled(128, 64, &Wire, -1);
static bool hasOled = false;
static bool hasSensor = false;
static bool screenOn = false;

static volatile bool connected = false;
static volatile bool beeping = false;
static volatile uint16_t connHandle = 0;
static volatile uint32_t beepStart = 0;

static uint32_t awakeUntil = 0;

class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo& info) override {
    connHandle = info.getConnHandle();
    connected = true;
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    connected = false;
    beeping = false;
    NimBLEDevice::startAdvertising();
  }
};

// Write "1" (or byte 0x01) to beep, anything else to stop.
class CommandCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    std::string v = c->getValue();
    beeping = !v.empty() && (v[0] == '1' || v[0] == 1);
    beepStart = millis();
  }
};

static void startBle() {
  NimBLEDevice::init("KeyNode");
  NimBLEServer* server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  NimBLEService* service = server->createService(SERVICE_UUID);
  NimBLECharacteristic* cmd = service->createCharacteristic(
      COMMAND_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  cmd->setCallbacks(new CommandCallbacks());
  service->start();

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(SERVICE_UUID);
  adv->setName("KeyNode");
  adv->enableScanResponse(true);
  adv->setMinInterval(160);  // 100 ms (units of 0.625 ms)
  adv->setMaxInterval(240);  // 150 ms
  adv->start();
}

static void screen(bool on) {
  if (!hasOled || on == screenOn) return;
  oled.ssd1306_command(on ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
  screenOn = on;
}

static void drawEyes(uint32_t now) {
  bool blink = (now % 3000) < 150;
  int look = ((now / 900) % 3) * 8 - 8;  // -8, 0, 8
  for (int x : {40, 88}) {
    if (blink) {
      oled.fillRect(x - 16, 30, 32, 4, SSD1306_WHITE);
    } else {
      oled.fillRoundRect(x - 16, 12, 32, 40, 10, SSD1306_WHITE);
      oled.fillCircle(x + look, 32, 7, SSD1306_BLACK);
    }
  }
}

static void drawConnected() {
  int8_t rssi = -100;
  ble_gap_conn_rssi(connHandle, &rssi);
  int bars = constrain(map(rssi, -95, -45, 0, 5), 0, 5);

  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print(beeping ? "FIND ME!" : "Phone connected");
  for (int i = 0; i < 5; i++) {
    int h = 8 + i * 8;
    if (i < bars) oled.fillRect(14 + i * 22, 56 - h, 16, h, SSD1306_WHITE);
    else          oled.drawRect(14 + i * 22, 56 - h, 16, h, SSD1306_WHITE);
  }
  oled.setCursor(0, 57);
  oled.printf("Signal %d dBm", rssi);
}

static void draw() {
  if (!hasOled || !screenOn) return;
  oled.clearDisplay();
  if (connected) {
    drawConnected();
  } else {
    drawEyes(millis());
    if (!hasSensor) {
      oled.setTextSize(1);
      oled.setCursor(0, 56);
      oled.print("No sensor: use BOOT");
    }
  }
  oled.display();
}

static void updateBuzzer() {
  static bool sounding = false;
  if (beeping && millis() - beepStart > BEEP_MAX_MS) beeping = false;

  uint32_t phase = (millis() - beepStart) % 600;
  bool want = beeping && (phase < 150 || (phase >= 220 && phase < 370));
  if (want == sounding) return;
  if (want) tone(PIN_BUZZER, 2700);
  else      noTone(PIN_BUZZER);
  sounding = want;
}

static void deepSleep() {
  screen(false);
  noTone(PIN_BUZZER);
  motion::triggered();  // clear the latch so INT1 goes low
  NimBLEDevice::deinit(true);
  pinMode(PIN_INT, INPUT_PULLDOWN);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_INT, ESP_GPIO_WAKEUP_GPIO_HIGH);
  esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_SECONDS * 1000000ULL);
  esp_deep_sleep_start();
}

void setup() {
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_INT, INPUT_PULLDOWN);
  Wire.begin(PIN_SDA, PIN_SCL);

  // A timer wake must not re-initialise the sensor or light the screen.
  bool timerWake = cause == ESP_SLEEP_WAKEUP_TIMER;
  hasSensor = motion::begin(MOTION_THRESHOLD);
  hasOled = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C, true, false);
  if (hasOled) {
    screenOn = true;
    oled.setTextColor(SSD1306_WHITE);
    oled.clearDisplay();
    oled.display();
    if (timerWake) screen(false);
  }

  startBle();
  awakeUntil = millis() + (timerWake ? BEACON_MS : AWAKE_MS);
  Serial.printf("KeyNode: sensor=%d oled=%d\n", hasSensor, hasOled);
}

void loop() {
  static uint32_t lastDraw = 0;
  bool button = digitalRead(PIN_BUTTON) == LOW;
  if (button) beeping = false;

  if (motion::triggered() || button) {
    awakeUntil = millis() + AWAKE_MS;
    screen(true);
  }
  if (connected) screen(true);

  updateBuzzer();
  if (millis() - lastDraw >= 100) {
    lastDraw = millis();
    draw();
  }

  bool expired = (int32_t)(millis() - awakeUntil) >= 0;
  if (expired && !connected) {
    // Without a motion sensor, stay on so the board is easy to test and reflash.
    if (hasSensor) deepSleep();
    else screen(true);
  }
  delay(10);
}
