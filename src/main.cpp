// MAS-2: sleep current test. The device sleeps with the battery latch held, wakes on a timer,
// and shows the wake count and battery voltage.
#include <Arduino.h>
#include <BatteryMonitor.h>
#include <BoardConfig.h>
#include <EInkDisplay.h>
#include <FreeInkUIDisplayTarget.h>
#include <PowerManager.h>
#include <XteinkDetect.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

namespace {
// A few short sleeps prove that the timer wakes the chip. Then sleep long, so sleep dominates.
constexpr uint32_t SHORT_SLEEPS = 3;
constexpr uint32_t SHORT_SLEEP_S = 60;
constexpr uint32_t LONG_SLEEP_S = 3600;
// After a reset, stay awake this long so that the device can be flashed over USB.
constexpr uint32_t FLASH_WINDOW_MS = 30000;

// Kept through deep sleep, cleared by a reset or power loss.
RTC_DATA_ATTR uint32_t timerWakes = 0;
RTC_DATA_ATTR uint32_t asleepSeconds = 0;
RTC_DATA_ATTR uint16_t firstWakeMillivolts = 0;

uint32_t sleepSeconds() { return timerWakes < SHORT_SLEEPS ? SHORT_SLEEP_S : LONG_SLEEP_S; }

void holdHigh(const int8_t pin) {
  const auto gpio = static_cast<gpio_num_t>(pin);
  pinMode(pin, OUTPUT);
  digitalWrite(pin, HIGH);
  gpio_hold_dis(gpio);  // a hold from the last sleep would ignore the write above
  gpio_hold_en(gpio);
}

void draw(const uint16_t millivolts) {
  const auto& pins = BoardConfig::ACTIVE.display;
  static EInkDisplay display(pins.sclk, pins.mosi, pins.cs, pins.dc, pins.rst, pins.busy);
  freeink::applyXteinkDisplayController();  // some X4 batches use a different panel controller
  display.begin();
  display.clearScreen();

  freeink::ui::DisplayTarget target(display.getFrameBuffer(), display.getDisplayWidth(), display.getDisplayHeight(),
                                    display.getDisplayWidthBytes());
  char lines[5][48];
  snprintf(lines[0], sizeof(lines[0]), "Sleep test (MAS-2)");
  snprintf(lines[1], sizeof(lines[1]), "Timer wakes: %lu", static_cast<unsigned long>(timerWakes));
  snprintf(lines[2], sizeof(lines[2]), "Hours asleep: %.1f", asleepSeconds / 3600.0);
  snprintf(lines[3], sizeof(lines[3]), "Battery: %u mV", millivolts);
  snprintf(lines[4], sizeof(lines[4]), "At first wake: %u mV", firstWakeMillivolts);
  int16_t y = 200;
  for (const auto& line : lines) {
    target.text(freeink::ui::Rect{24, y, 432, 40}, line, freeink::ui::TextStyle{});
    y += 60;
  }

  display.displayBuffer(EInkDisplay::FULL_REFRESH, true);
  display.deepSleep();
}

[[noreturn]] void sleepNow() {
  freeink::PowerManager::powerDownRailsForSleep();  // holds the panel reset line
  holdHigh(BoardConfig::ACTIVE.power.latch0);       // GPIO13: keeps the battery connected
  holdHigh(BoardConfig::ACTIVE.sd.cs);              // keeps an inserted SD card deselected

  freeink::PowerManager::waitForPowerButtonRelease();
  freeink::PowerManager::armPowerButtonWakeup();
  esp_sleep_enable_timer_wakeup(sleepSeconds() * 1000000ULL);
  freeink::PowerManager::deepSleep();  // isolates the other pins
}
}  // namespace

void setup() {
  BoardConfig::holdPowerRails();  // assert the battery latch first
  Serial.begin(115200);

  const auto cause = esp_sleep_get_wakeup_cause();
  const uint16_t millivolts = BatteryMonitor().readMillivolts();  // before the panel loads the cell
  if (cause == ESP_SLEEP_WAKEUP_TIMER) {
    asleepSeconds += sleepSeconds();  // the sleep that just ended
    if (++timerWakes == 1) firstWakeMillivolts = millivolts;
  }

  Serial.printf("cause=%d wakes=%lu mV=%u\n", cause, static_cast<unsigned long>(timerWakes), millivolts);
  draw(millivolts);

  if (cause == ESP_SLEEP_WAKEUP_UNDEFINED) delay(FLASH_WINDOW_MS);
  sleepNow();
}

void loop() {}
