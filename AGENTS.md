# Agent notes

Goal: a clock on the Xteink X4 that uses as little battery as possible, corrects drift with NTP,
and refreshes the screen as rarely as possible. No book reading.

## Build

`pio run` must pass before a change is done. SDK docs: `freeink-sdk/README.md`, `freeink-sdk/docs/`.
Do not edit files inside `freeink-sdk/`.

## Hardware constraints

- ESP32-C3, SSD1677 800x480. Select with `-DFREEINK_DEVICE_X4=1`.
- No external RTC (the X3 has one, the X4 does not). Time across deep sleep comes from the internal
  RC oscillator, which drifts.
- GPIO13 gates the battery MOSFET. Low during sleep means power off, so the timer cannot wake the chip.
  It must stay held high through deep sleep. CrossPoint drives it low, so do not copy that part of its
  sleep path.
- Deep-sleep current with the latch held is reported at 3-4 mA, not the chip's few microamps
  (https://github.com/usetrmnl/trmnl-firmware/issues/313). On 650 mAh that is about 7-8 days.
  A lower figure (about 400 uA) is only an estimate, from parking pins before sleep
  (https://github.com/eulestadt/x4-calendar-firmware). Measure before claiming battery life.
