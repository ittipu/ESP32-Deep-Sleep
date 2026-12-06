/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 1 — Light sleep vs deep sleep   (video 15.1 · deck slide 5)

  What it does
  - Keeps a counter in normal RAM.
  - Light sleep 3 times (3 s each): the code continues on the NEXT line, the counter is kept.
  - Then one deep sleep (5 s): the chip reboots, setup() runs again, the counter is back to 0.
  - deepWakes lives in RTC memory, so it survives the deep sleep and counts them.

  Hardware: just the ESP32. No wiring.

  Serial Monitor: 115200 baud. Expected output:
    === setup() · counter=0 (main RAM) · deepWakes=0 (RTC memory) ===
    [light 1/3] counter=1 · light sleep 3 s...
                ...woke on the NEXT line · counter still 1
    [light 2/3] counter=2 · light sleep 3 s...
    ...
    [deep] counter=4 · deep sleep 5 s. Watch counter after the reboot.
    rst:0x5 (DEEPSLEEP_RESET) ...
    === setup() · counter=0 (main RAM) · deepWakes=1 (RTC memory) ===

  The lesson
    Light sleep = pause.  ~0.8 mA (chip), RAM kept, resumes in place.
    Deep sleep  = reboot. ~10 µA (chip), only RTC memory kept, starts from setup().

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const uint64_t LIGHT_SECONDS = 3;
const uint64_t DEEP_SECONDS  = 5;

RTC_DATA_ATTR int deepWakes = 0;   // RTC memory: survives deep sleep
int counter = 0;                   // main RAM: survives light sleep only

void setup() {
  Serial.begin(115200);
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) deepWakes++;
  Serial.printf("\n=== setup() · counter=%d (main RAM) · deepWakes=%d (RTC memory) ===\n",
                counter, deepWakes);
}

void loop() {
  counter++;

  if (counter <= 3) {
    Serial.printf("[light %d/3] counter=%d · light sleep %llu s...\n", counter, counter, LIGHT_SECONDS);
    Serial.flush();
    esp_sleep_enable_timer_wakeup(LIGHT_SECONDS * 1000000ULL);
    esp_light_sleep_start();                 // pauses HERE...
    Serial.printf("            ...woke on the NEXT line · counter still %d\n", counter);
  } else {
    Serial.printf("[deep] counter=%d · deep sleep %llu s. Watch counter after the reboot.\n",
                  counter, DEEP_SECONDS);
    Serial.flush();
    esp_sleep_enable_timer_wakeup(DEEP_SECONDS * 1000000ULL);
    esp_deep_sleep_start();                  // never returns: wake = reboot -> setup()
  }
}
