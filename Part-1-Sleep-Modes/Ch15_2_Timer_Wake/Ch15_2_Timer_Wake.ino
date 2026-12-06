/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 2 — Timer wake: deep sleep is a reboot   (video 15.1 · deck slide 6)

  What it does
  - Wakes, counts the boot, prints two counters, sleeps 10 s, repeats.
  - bootCount   lives in RTC memory (RTC_DATA_ATTR) -> survives deep sleep.
  - normalCount lives in main RAM                   -> lost every sleep, always 1.
  - loop() never runs: the chip goes to sleep before setup() ends.

  Hardware: just the ESP32. No wiring.

  Serial Monitor: 115200 baud. Expected output (one block every ~10 s):
    rst:0x5 (DEEPSLEEP_RESET),boot:0x13 (SPI_FAST_FLASH_BOOT)   <- ROM: it's a restart
    ...
    bootCount=3  normalCount=1
    Awake for 12 ms. Sleeping 10 s...

  Try this
  - Press EN (reset) or unplug USB: bootCount starts over at 1.
    RTC memory only survives deep sleep, not a power-off.
  - Remove Serial.flush(): the last line gets cut off (gotcha 2).

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const uint64_t SLEEP_SECONDS = 10;

RTC_DATA_ATTR int bootCount = 0;   // lives in RTC memory
int normalCount = 0;               // lives in main RAM

void setup() {
  Serial.begin(115200);

  bootCount++;
  normalCount++;
  Serial.printf("bootCount=%d  normalCount=%d\n", bootCount, normalCount);

  Serial.printf("Awake for %lu ms. Sleeping %llu s...\n", millis(), SLEEP_SECONDS);
  Serial.flush();                                   // wait until the text has left the UART

  esp_sleep_enable_timer_wakeup(SLEEP_SECONDS * 1000000ULL);   // unit: microseconds
  esp_deep_sleep_start();                           // never returns
}

void loop() {
  // Never runs: every wake starts again at the top of setup().
}
