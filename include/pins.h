// pins.h — GPIO pin map for Edu-Car.
// Every pin used in the project must be declared here only.
// To change a pin, edit this file only, never the logic code.

#pragma once
// Prevents double inclusion: if multiple .cpp files #include "pins.h",
// the compiler only reads this file once, avoiding "redefinition" errors.

// constexpr = a constant known at compile time.
// Unlike a regular variable: uses no RAM, can't be reassigned (compile error if you try).
// Unlike #define: has a real type (int), so the compiler can catch type errors.

// Board A ("T-rex để bàn", second ESP32 board, final car pin layout from B4 onward).
// The learning board from B1-B3 (GPIO23/18/19 for LED/button/buzzer) is retired —
// its pin map is kept in git history (see commits up to B3), not here.

constexpr int PIN_LED_STATUS  = 2;   // Onboard LED (GPIO 2) — status LED. NOTE: on the B1-B3 learning board this pin was hardware-faulty; this is a DIFFERENT physical board, re-verify it works before relying on it.

constexpr int RC522_SS_PIN    = 5;   // RC522 SDA/SS (chip select)
constexpr int RC522_RST_PIN   = 21;  // RC522 RST. NOTE: GPIO4 was the planned pin, but is
// hardware-faulty on this physical board (confirmed via logic analyzer: digitalWrite(4, HIGH)
// with the pin fully disconnected from any wiring still reads LOW). Moved to GPIO21 — verified
// working standalone (real UID reads, 10/10 through ~3-4mm cardboard).
// RC522 SCK/MOSI/MISO use the ESP32's default VSPI pins (18/23/19) — no explicit
// pinMode needed, the SPI library drives them automatically via SPI.begin().

// microSD uses a SEPARATE hardware SPI bus (HSPI) instead of sharing VSPI with RC522.
// The plan's own contingency note: sharing one bus caused RC522 to fail (0x0, stuck in
// power-down) as soon as the SD module was wired in, even with its CS held HIGH — likely
// signal interference from the SD module's level-shifter, a known issue with cheap clones.
constexpr int SD_SCK_PIN      = 33;
constexpr int SD_MISO_PIN     = 34;  // input-only pin — fine, MISO is always an ESP32 input
constexpr int SD_MOSI_PIN     = 32;
constexpr int SD_CS_PIN       = 15;

constexpr int I2S_BCLK_PIN    = 16;  // MAX98357A BCLK
constexpr int I2S_LRC_PIN     = 17;  // MAX98357A LRC
constexpr int I2S_DIN_PIN     = 14;  // MAX98357A DIN. Cấp 5V vào VIN, không phải 3.3V.