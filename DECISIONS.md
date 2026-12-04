# Decisions

Technical decisions and the reasoning behind them, so future sessions (or a future employer reading this repo) don't have to rediscover the same debugging.

## RC522 RST moved from GPIO4 to GPIO21 (B4)

The plan's pin table calls for RC522 RST on GPIO4. On this specific physical ESP32 board, GPIO4 is hardware-faulty: isolated testing (`digitalWrite(4, HIGH)` with the pin fully disconnected from any wiring) still reads LOW on a logic analyzer. Moved RST to GPIO21 instead, verified working with real card reads (10/10 through ~3-4mm cardboard).

## microSD moved to a separate SPI bus (B5)

The plan calls for RC522 and the microSD module to share one SPI bus (VSPI: SCK18/MOSI23/MISO19), each with its own CS pin. In practice, as soon as the microSD module was wired onto that shared bus — even with its CS held HIGH (deselected) — RC522 started failing (`Firmware Version: 0x0`, stuck in power-down). This happened even with microSD's own bus pins untouched by software yet, so it wasn't a software CS-timing bug.

Root cause was a combination of two things:
1. Signal interference on the shared bus from the microSD module's onboard level-shifter (known issue with cheap clones) — ruled in by testing RC522 alone (works) vs. with microSD wired in (fails), with no bus-sharing code even running yet.
2. Power-on inrush current from the microSD module causing a brief voltage sag during RC522's own power-up sequence — confirmed indirectly: a steady-state DC voltage measurement at RC522's 3.3V pin read normal (3.27V) even while failing, meaning the issue was a transient too fast for a multimeter to catch, not a sustained brownout.

Fix: microSD now uses a second hardware SPI bus (HSPI) on GPIO33 (SCK), GPIO34 (MISO), GPIO32 (MOSI), keeping CS on GPIO15. RC522 keeps VSPI unchanged. A 220µF capacitor across microSD's VCC/GND (and another across MAX98357A's VIN/GND, for audio noise) absorbs the power-on transient. This matches the plan's own contingency note: "Nếu RC522 đọc lỗi khi đã cắm thẻ nhớ, chuyển module microSD sang bus SPI riêng."

## ESP32-audioI2S library needs a manual patch on this toolchain (B5)

`esphome/ESP32-audioI2S` (tested at both 2.0.7 and 2.3.0, latest available on the PlatformIO registry at the time — `@^3.0.0` does not resolve, there is no 3.x on this registry) fails to compile against the pinned platform's toolchain (`toolchain-xtensa-esp-elf @ 14.2.0+20260121`). The library calls `std::min()`/`std::max()` with mismatched integer types (`uint32_t` vs `size_t`, which are distinct types on this Xtensa toolchain even though both are 32-bit), and this newer GCC's template argument deduction refuses the implicit conversion that older compilers silently allowed.

**This is not fixed by changing `lib_deps` version** — the bug exists in multiple call sites across versions. The actual fix was editing `Audio.cpp` directly after install, adding an explicit `(uint32_t)` cast to the mismatched argument in each failing `min()` call (so far: `processLocalFile()`, around where `availableBytes` is computed against `InBuff.writeSpace()` and friends).

**Known limitation**: this patch lives in `.pio/libdeps/esp32dev/ESP32-audioI2S/src/Audio.cpp`, which PlatformIO regenerates from scratch whenever the library gets (re)installed — a fresh clone, a `pio run -t clean`, or just touching the version string in `platformio.ini` wipes the patch out, and the build fails again with the same `error: no matching function for call to 'min(...)'` until the fix is re-applied by hand. There is no persisted patch file in the repo yet (`.pio/` is build-cache, not meant to be committed). If this bites again: search `Audio.cpp` for bare `min(`/`max(` calls whose two arguments have different integer types, and wrap the mismatched one in `(uint32_t)`.
