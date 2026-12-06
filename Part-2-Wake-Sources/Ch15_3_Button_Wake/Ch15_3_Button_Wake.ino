/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 3 — Button wake (ext0) with a timer backup   (video 15.2 · deck slide 7)

  What it does
  - Sleeps until GPIO 33 goes LOW (button pressed) OR 30 s pass, whichever comes first.
  - On every wake it asks the chip WHY it woke and prints it:
      ESP_SLEEP_WAKEUP_EXT0       -> the button
      ESP_SLEEP_WAKEUP_TIMER      -> the 30 s backup timer
      ESP_SLEEP_WAKEUP_UNDEFINED  -> not a sleep wake (power-on, EN reset, new upload)
  - Counts button wakes and timer wakes separately in RTC memory.

  Wiring (no button? a jumper wire works)
    Push button: one leg -> GPIO 33, other leg -> GND
    Jumper wire: touch GPIO 33 to GND for a moment
    No resistor needed: the sketch enables the RTC pull-up on GPIO 33.

  Why GPIO 33?
    Only RTC GPIOs can wake the chip from deep sleep.
    Classic ESP32: 0, 2, 4, 12-15, 25-27, 32-39 (callback: Ch 8 pin map).
    GPIO 34-39 have no internal pull-ups, so 33 is the easy choice.

  Gotcha shown here: ext0 is LEVEL-triggered. If the button is still held when the
  chip goes back to sleep, it wakes again immediately. So we wait for release first.

  Serial Monitor: 115200 baud. Expected output:
    Boot #2 · wake: BUTTON (EXT0)   · button wakes: 1  timer wakes: 0
    Sleeping. Press the button, or wait 30 s.

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include "driver/rtc_io.h"

const gpio_num_t WAKE_PIN       = GPIO_NUM_33;
const uint64_t   BACKUP_SECONDS = 30;

RTC_DATA_ATTR int bootCount   = 0;
RTC_DATA_ATTR int buttonWakes = 0;
RTC_DATA_ATTR int timerWakes  = 0;

void printWakeReason() {
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

  Serial.printf("Boot #%d · wake: ", bootCount);
  switch (cause) {
    case ESP_SLEEP_WAKEUP_EXT0:
      buttonWakes++;
      Serial.print("BUTTON (EXT0)");
      break;
    case ESP_SLEEP_WAKEUP_TIMER:
      timerWakes++;
      Serial.print("TIMER");
      break;
    case ESP_SLEEP_WAKEUP_UNDEFINED:
      Serial.print("power-on / reset (not a sleep wake)");
      break;
    default:
      Serial.printf("other (%d)", (int)cause);
      break;
  }
  Serial.printf("   · button wakes: %d  timer wakes: %d\n", buttonWakes, timerWakes);
}

void waitForRelease() {
  // After a wake the pin still belongs to the RTC domain: hand it back to normal GPIO to read it.
  rtc_gpio_deinit(WAKE_PIN);
  pinMode(WAKE_PIN, INPUT_PULLUP);

  if (digitalRead(WAKE_PIN) == LOW) {
    Serial.println("Release the button...");
    // One-shot sketch: the chip has nothing else to do, so a short wait is fine here.
    while (digitalRead(WAKE_PIN) == LOW) delay(10);
    delay(50);                                     // let the contact stop bouncing (Ch 8)
  }
}

void setup() {
  Serial.begin(115200);
  bootCount++;

  printWakeReason();
  waitForRelease();

  // Wake source 1: GPIO 33 LOW. Keep the RTC pull-up on during sleep so the pin doesn't float.
  esp_sleep_enable_ext0_wakeup(WAKE_PIN, 0);       // 0 = wake on LOW
  rtc_gpio_pullup_en(WAKE_PIN);
  rtc_gpio_pulldown_dis(WAKE_PIN);

  // Wake source 2: backup timer, so the node still reports if nobody presses the button.
  esp_sleep_enable_timer_wakeup(BACKUP_SECONDS * 1000000ULL);

  Serial.printf("Sleeping. Press the button, or wait %llu s.\n\n", BACKUP_SECONDS);
  Serial.flush();
  esp_deep_sleep_start();
}

void loop() {
  // Never runs.
}
