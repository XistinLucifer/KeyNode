#pragma once
// Wiring (ESP32-C3 Super Mini)
constexpr int PIN_SDA    = 6;   // OLED + LIS3DH
constexpr int PIN_SCL    = 7;   // OLED + LIS3DH
constexpr int PIN_INT    = 3;   // LIS3DH INT1 (GPIO0-5 can wake from deep sleep)
constexpr int PIN_BUZZER = 10;  // passive buzzer
constexpr int PIN_BUTTON = 9;   // on-board BOOT button: test motion / stop beeping

// Behaviour
constexpr uint8_t  MOTION_THRESHOLD = 10;     // 16 mg per step; lower = more sensitive
constexpr uint32_t AWAKE_MS         = 8000;   // screen stays on this long after motion
constexpr uint32_t SLEEP_SECONDS    = 6;      // time between Bluetooth windows when still
constexpr uint32_t BEACON_MS        = 1500;   // length of each window
constexpr uint32_t BEEP_MAX_MS      = 30000;  // beeping stops by itself
