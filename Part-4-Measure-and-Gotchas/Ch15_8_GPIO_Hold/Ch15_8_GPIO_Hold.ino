/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 8 — Gotcha: outputs let go in deep sleep, gpio_hold_en()   (video 15.4 · deck slide 11)

  What it does
  - Turns the LED ON, then deep sleeps for 5 s. It alternates every boot:
      odd boots  : no hold -> the LED goes DARK while the chip sleeps
      even boots : gpio_hold_en() -> the LED STAYS LIT through the sleep
  - Why it matters: a Ch 14 relay on an output pin would drop out (click OFF) every time
    the node sleeps. Either design so OFF is the safe state, or hold the pin.

  Wiring
    Most DOIT-style DevKits have a blue LED on GPIO 2: nothing to wire.
    No on-board LED (e.g. DevKitC)? LED + 220 Ω resistor from GPIO 2 to GND.
    Use an RTC GPIO (0, 2, 4, 12-15, 25-27, 32-33): on the classic ESP32 only their
    hold lasts through deep sleep. Same list as the wake pins in Experiment 3.

  Serial Monitor: 115200 baud. Expected output:
    Boot #1 · LED ON · sleeping 5 s WITHOUT hold -> watch it go dark
    Boot #2 · LED ON · sleeping 5 s WITH gpio_hold_en() -> it stays lit

  Note: a held LED keeps drawing current while asleep. Hold only what must stay put.
  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include "driver/gpio.h"

const gpio_num_t LED_PIN       = GPIO_NUM_2;
const uint64_t   SLEEP_SECONDS = 5;

RTC_DATA_ATTR int bootCount = 0;

void setup() {
  Serial.begin(115200);
  bootCount++;
  bool useHold = (bootCount % 2 == 0);

  gpio_hold_dis(LED_PIN);          // release last sleep's hold first, or the pin can't change
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);     // LED ON while awake

  if (useHold) {
    gpio_hold_en(LED_PIN);         // freeze the pin at its current level (HIGH).
                                   // GPIO 2 is an RTC GPIO, so the hold lasts through deep sleep.
  }

  Serial.printf("Boot #%d · LED ON · sleeping %llu s %s\n", bootCount, SLEEP_SECONDS,
                useHold ? "WITH gpio_hold_en() -> it stays lit"
                        : "WITHOUT hold -> watch it go dark");
  Serial.flush();

  delay(1500);                     // a moment to see the LED lit before sleeping (demo only)
  esp_sleep_enable_timer_wakeup(SLEEP_SECONDS * 1000000ULL);
  esp_deep_sleep_start();
}

void loop() {
  // Never runs.
}
