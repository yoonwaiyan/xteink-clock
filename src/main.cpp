#include <Arduino.h>
#include <BoardConfig.h>

void setup() {
  // GPIO13 keeps the battery connected. Assert it first.
  BoardConfig::holdPowerRails();
  Serial.begin(115200);
}

void loop() { delay(1000); }
