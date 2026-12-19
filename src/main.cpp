#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Xiaozhi.h>
#include "config.h"
#include "Button.h"
#include "App.h"
#include "apps/BuddyApp.h"
#include "apps/ClockApp.h"
#include "apps/StopwatchApp.h"
#include "apps/DinoApp.h"
#include "apps/MotionApp.h"
#include "apps/AssistantApp.h"
#include "apps/MenuApp.h"

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Button button;
AppManager appManager;
Mpu6500 mpu;

// ---- app registry: to add an app, create it in src/apps/ and add one line here ----
BuddyApp     buddyApp;
ClockApp     clockApp;
StopwatchApp stopwatchApp;
DinoApp      dinoApp;
MotionApp    motionApp;
AssistantApp assistantApp;

const AppEntry ENTRIES[] = {
  {"Buddy",     &buddyApp,     iconBuddy},
  {"Time",      &clockApp,     iconClock},
  {"Stopwatch", &stopwatchApp, iconStopwatch},
  {"Dino",      &dinoApp,      iconDino},
  {"Motion",    &motionApp,    iconMotion},
  {"Assistant", &assistantApp, iconAssistant},   // Xiaozhi voice assistant
};
MenuApp menuApp(ENTRIES, sizeof(ENTRIES) / sizeof(ENTRIES[0]));

unsigned long lastFrame = 0;

void setup() {
  Serial.begin(115200);
  button.begin();
  Wire.begin(SDA_PIN, SCL_PIN);
  display.setBusClock(400000);   // fast I2C = smoother animation
  display.begin();
  mpu.begin();                             // finds the MPU6500, starts its FIFO
  appManager.begin(&menuApp, &buddyApp);   // (menu, first app)

  setenv("TZ", TZ_POSIX, 1);               // local time zone for the Time app (also used once Xiaozhi sets the clock)
  tzset();

  // Xiaozhi voice assistant: INMP441 mic + I2S speaker, pins in include/boards/<board>/pins.h.
  // It starts in its own task and keeps running in the background; the Assistant app only shows it.
  // Wi-Fi credentials are not in the source: Xiaozhi reconnects with the credentials saved on the device.
  Xiaozhi.begin();
}

void loop() {
  unsigned long now = millis();

  Btn e = button.poll(appManager.current()->wantsRawPress());
  if (e != B_NONE) appManager.handle(e);

  mpu.update(now);                         // read new motion samples
  MotionEvent me; float arg;
  while (mpu.nextEvent(me, arg)) appManager.current()->onMotion(me, arg);

  appManager.current()->update(now);

  if (now - lastFrame >= FRAME_MS) {        // ~30 fps
    lastFrame = now;
    display.clearBuffer();
    appManager.current()->draw(display, now);
    display.sendBuffer();
  }

  delay(1);                                // let the idle task run (power, watchdog)
}
