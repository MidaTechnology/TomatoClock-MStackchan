#include <M5Unified.h>
#include <M5StackChan.h>
#include "AppController.h"

AppController app;

void setup() {
  Serial.begin(115200);
  M5StackChan.begin();
  M5.Display.setRotation(1);
  randomSeed(esp_random());
  app.begin();
}

void loop() {
  M5StackChan.update();
  app.update(millis());
  delay(1);
}
