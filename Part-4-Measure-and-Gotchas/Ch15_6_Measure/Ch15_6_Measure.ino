/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 6 — Measure your board's real current   (video 15.4 · deck slides 9-10)

  What it does
  - Holds each power state for 10 s so you can read a meter, and prints which one it's in:
      1 AWAKE        CPU running, radio off (every Phase 1 sketch so far)
      2 LIGHT SLEEP  CPU paused, RAM kept, code continues after the sleep line
      3 DEEP SLEEP   only the RTC on; waking is a reboot, so the cycle starts again
  - Write down the three numbers, then feed them to the battery calculator
    (deck: slide 10, constants SLEEP[] and I_AWAKE in script.js).

  How to measure (pick one)
    A) USB power meter: charger -> meter -> ESP32 USB. Easiest; reads the whole board at 5 V.
       If the meter sits between the PC and the board, the Serial Monitor still works.
    B) Multimeter in series: supply + -> meter (mA range, red lead in the mA socket)
       -> ESP32 5V/VIN pin, supply - -> GND. Unplug USB while measuring.
       Start on the mA range. Switch to µA only for a bare module (a dev board is milliamps).

  What to expect on a DevKit (honest numbers)
    Awake ~40-60 mA, light sleep a few mA, deep sleep still several mA:
    the regulator, power LED and USB-UART chip never sleep (deck slide 9).
    The ESP32 chip itself is at ~10 µA; the board around it is not.

  Hardware: ESP32 + a USB power meter or a multimeter. No other wiring.
  Serial Monitor: 115200 baud.
  Board: ESP32 Dev Module · Arduino core 3.x
*/

const unsigned long HOLD_MS = 10000;          // how long each state lasts
const uint64_t      HOLD_US = HOLD_MS * 1000ULL;

RTC_DATA_ATTR int cycle = 0;                   // survives deep sleep: counts full cycles

enum State { AWAKE, LIGHT_SLEEP, DEEP_SLEEP };
State state = AWAKE;
unsigned long stateStart = 0;
unsigned long lastPrint  = 0;

void announce(const char *name, const char *hint) {
  Serial.println();
  Serial.printf("==== Cycle %d · %s for %lu s ====\n", cycle, name, HOLD_MS / 1000);
  Serial.println(hint);
}

void setup() {
  Serial.begin(115200);
  cycle++;
  announce("1 AWAKE", "Read the meter now: CPU running, radio off.");
  stateStart = millis();
}

void loop() {
  unsigned long now = millis();

  switch (state) {
    case AWAKE:
      // Non-blocking countdown (Ch 10 pattern) while the CPU stays busy in loop().
      if (now - lastPrint >= 1000) {
        lastPrint = now;
        Serial.printf("  awake · %lu s left\n", (HOLD_MS - (now - stateStart)) / 1000);
      }
      if (now - stateStart >= HOLD_MS) state = LIGHT_SLEEP;
      break;

    case LIGHT_SLEEP:
      announce("2 LIGHT SLEEP", "Read the meter now. Serial goes quiet until it resumes.");
      Serial.flush();
      esp_sleep_enable_timer_wakeup(HOLD_US);
      esp_light_sleep_start();                  // pauses here...
      Serial.println("  ...resumed from light sleep on the next line. RAM kept.");
      state = DEEP_SLEEP;
      break;

    case DEEP_SLEEP:
      announce("3 DEEP SLEEP", "Read the meter now. The board reboots after 10 s.");
      Serial.flush();
      esp_sleep_enable_timer_wakeup(HOLD_US);
      esp_deep_sleep_start();                   // never returns: wake = reboot -> setup()
      break;
  }
}
