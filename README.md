# KeyNode

ESP32-C3 Super Mini keychain with a 0.96" OLED that wakes on motion and can be found over Bluetooth.

## Wiring

| Module pin | ESP32-C3 |
|---|---|
| OLED VCC, LIS3DH VCC | 3V3 |
| OLED GND, LIS3DH GND, buzzer - | GND |
| OLED SDA, LIS3DH SDA | GPIO6 |
| OLED SCL, LIS3DH SCL | GPIO7 |
| LIS3DH INT1 | GPIO3 |
| Passive buzzer + | GPIO10 |

It runs with only the OLED attached: the screen stays on and the BOOT button stands in for motion.

## Flash

1. Open the Actions tab, pick the latest "Build firmware" run and download `keynode-supermini`.
2. Unzip it.
3. In Chrome or Edge, open https://espressif.github.io/esptool-js/, connect the board and flash `keynode-supermini.bin` at address `0x0`.

If the board is not detected (it may be asleep), hold BOOT while plugging in USB.

## Find it

1. Install nRF Connect on your phone.
2. Scan and connect to `KeyNode`. When it is asleep it only appears every few seconds.
3. In the unknown service, write text `1` to the characteristic to beep, `0` to stop.

The OLED shows signal strength while connected. There is no pairing or password, so anyone nearby can connect and make it beep.
This is not Apple Find My or Google Find Hub: it works only within Bluetooth range.

## Settings

Sensitivity and timings are in `src/config.h`.
