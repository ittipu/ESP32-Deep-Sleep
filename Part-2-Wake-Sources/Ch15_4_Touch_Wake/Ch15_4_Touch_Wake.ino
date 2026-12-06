/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 4 — Touch wake: a bare wire becomes a wake button   (video 15.2 · deck slide 7)

  What it does
  - On the first power-on it measures the touch pad untouched and sets a wake threshold.
    The threshold is kept in RTC memory, so later wakes reuse it.
  - Sleeps until you touch the wire on GPIO 15 (touch channel T3), with a 30 s timer backup.
  - Prints why it woke (TOUCHPAD or TIMER) and the live touch reading.

  Wiring (no button, no resistor)
    One jumper wire in GPIO 15, the other end free. Touch the free end, or tape it
    to a coin or a square of foil for a bigger "button".
    Don't touch the wire while the board powers on: that's when it calibrates.

  How touch works on the classic ESP32
    touchRead() measures the pad's capacitance. Your finger adds capacitance,
    so the reading DROPS when touched (e.g. ~70 untouched -> ~15 touched).
    The chip wakes when the reading falls below the threshold.

  Serial Monitor: 115200 baud. Expected output:
    Calibrated: untouched=72  threshold=43 (saved in RTC memory)
    Boot #2 · wake: TOUCHPAD (T3)   · reading now 14
    Release the wire...
    Sleeping. Touch the wire, or wait 30 s.

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const uint8_t  TOUCH_PIN      = T3;     // T3 = GPIO 15
const float    THRESHOLD_RATIO = 0.6;   // wake below 60% of the untouched reading
const uint64_t BACKUP_SECONDS  = 30;

RTC_DATA_ATTR int      bootCount = 0;
RTC_DATA_ATTR uint16_t threshold = 0;   // 0 = not calibrated yet

uint16_t averageTouch() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) { sum += touchRead(TOUCH_PIN); delay(5); }
  return sum / 16;
}

void setup() {
  Serial.begin(115200);
  bootCount++;

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

  // Calibrate once, on a real power-on (never right after a touch wake: a finger is still there).
  if (threshold == 0 || cause == ESP_SLEEP_WAKEUP_UNDEFINED) {
    uint16_t untouched = averageTouch();
    threshold = untouched * THRESHOLD_RATIO;
    Serial.printf("Calibrated: untouched=%u  threshold=%u (saved in RTC memory)\n", untouched, threshold);
  }

  Serial.printf("Boot #%d · wake: ", bootCount);
  switch (cause) {
    case ESP_SLEEP_WAKEUP_TOUCHPAD:
      Serial.printf("TOUCHPAD (T%d)", (int)esp_sleep_get_touchpad_wakeup_status());
      break;
    case ESP_SLEEP_WAKEUP_TIMER:     Serial.print("TIMER");              break;
    case ESP_SLEEP_WAKEUP_UNDEFINED: Serial.print("power-on / reset");   break;
    default:                         Serial.printf("other (%d)", (int)cause); break;
  }
  Serial.printf("   · reading now %u\n", touchRead(TOUCH_PIN));

  // Like the button, touch wake is a level: wait for the finger to leave first.
  if (touchRead(TOUCH_PIN) < threshold) {
    Serial.println("Release the wire...");
    while (touchRead(TOUCH_PIN) < threshold) delay(20);
  }

  touchSleepWakeUpEnable(TOUCH_PIN, threshold);
  esp_sleep_enable_timer_wakeup(BACKUP_SECONDS * 1000000ULL);

  Serial.printf("Sleeping. Touch the wire, or wait %llu s.\n\n", BACKUP_SECONDS);
  Serial.flush();
  esp_deep_sleep_start();
}

void loop() {
  // Never runs.
}
