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
#include "apps/SettingsApp.h"
#include "face/Custom.h"
#include "net/WifiManager.h"
#include "net/TimeSync.h"
#include "net/OtaUpdate.h"
#include "ui/WifiBanner.h"
#include "apps/MenuApp.h"

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Button button;
AppManager appManager;
WifiManager wifiManager;
TimeSync    timeSync;
OtaUpdate   otaUpdate;
Mpu6500 mpu;

// ---- app registry: to add an app, create it in src/apps/ and add one line here ----
BuddyApp     buddyApp;
ClockApp     clockApp;
StopwatchApp stopwatchApp;
DinoApp      dinoApp;
MotionApp    motionApp;
AssistantApp assistantApp;
SettingsApp  settingsApp;

const AppEntry ENTRIES[] = {
  {"Buddy",     &buddyApp,     iconBuddy},
  {"Time",      &clockApp,     iconClock},
  {"Stopwatch", &stopwatchApp, iconStopwatch},
  {"Dino",      &dinoApp,      iconDino},
  {"Motion",    &motionApp,    iconMotion},
  {"Assistant", &assistantApp, iconAssistant},   // Xiaozhi voice assistant
  {"Settings",  &settingsApp,  iconSettings},    // Wi-Fi, Xiaozhi code, device info
};
MenuApp menuApp(ENTRIES, sizeof(ENTRIES) / sizeof(ENTRIES[0]));

unsigned long lastFrame = 0;

// shown while a firmware update arrives over Wi-Fi (called from inside ArduinoOTA, the normal drawing is paused then)
static void drawOtaProgress(unsigned pct) {
  if (pct > 100) pct = 100;
  display.clearBuffer();
  display.setFont(u8g2_font_6x13B_tr);
  display.drawStr(14, 24, "Updating firmware");
  display.drawFrame(14, 34, 100, 10);
  display.drawBox(14, 34, pct, 10);
  char b[8];
  snprintf(b, sizeof(b), "%u%%", pct);
  display.setFont(u8g2_font_6x10_tr);
  display.drawStr((128 - display.getStrWidth(b)) / 2, 58, b);
  display.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  button.begin();
  Wire.begin(SDA_PIN, SCL_PIN);
  display.setBusClock(400000);   // fast I2C = smoother animation
  display.begin();
  mpu.begin();                             // finds the MPU6500, starts its FIFO
  appManager.begin(&menuApp, &buddyApp);   // (menu, first app)

  timeSync.begin();                        // time zone for the clock (the time itself comes from NTP, see net/TimeSync.h)

  // Xiaozhi voice assistant: INMP441 mic + I2S speaker, pins in include/hardware/<board>/pins.h.
  // It starts in its own task and keeps running in the background; the Assistant app only shows it.
  // Wi-Fi credentials are not in the source: Xiaozhi reconnects with the credentials saved on the device.
  registerCustomAssets();                  // your emotions / faces (include/face/Custom.h)
  setActiveFace(FACE_STYLE);               // the face the apps draw
  otaUpdate.drawProgress = drawOtaProgress;
  otaUpdate.begin();                       // update over Wi-Fi (starts once Wi-Fi is up)
  wifiManager.begin();                     // saved network, or the setup network + page
  Xiaozhi.useExternalWifi();               // the Wi-Fi manager owns the connection
  Xiaozhi.begin();
}

void loop() {
  unsigned long now = millis();

  Btn e = button.poll(appManager.current()->wantsRawPress());
  if (e != B_NONE) appManager.handle(e);

  wifiManager.loop(now);                   // reconnects, serves the setup page (never blocks)
  timeSync.loop(wifiManager.connected());  // starts NTP once Wi-Fi is up
  otaUpdate.loop(wifiManager.connected()); // answers firmware updates sent from the PC

  mpu.update(now);                         // read new motion samples
  MotionEvent me; float arg;
  while (mpu.nextEvent(me, arg)) appManager.current()->onMotion(me, arg);

  appManager.current()->update(now);

  if (now - lastFrame >= FRAME_MS) {        // ~30 fps
    lastFrame = now;
    display.clearBuffer();
    appManager.current()->draw(display, now);
    drawWifiBanner(display, now);            // IP address / setup hints over any app, for a few seconds
    display.sendBuffer();
  }

  delay(1);                                // let the idle task run (power, watchdog)
}
