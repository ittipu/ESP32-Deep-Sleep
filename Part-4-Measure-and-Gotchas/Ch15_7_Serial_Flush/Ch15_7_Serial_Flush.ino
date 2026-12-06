/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 7 — Gotcha: Serial.flush() before sleep   (video 15.4 · deck slide 11)

  What it does
  - Every wake prints a long last line, then goes to deep sleep for 4 s.
  - It alternates: odd boots sleep WITHOUT Serial.flush(), even boots WITH it.
  - Without flush the line is cut off: Serial.print() only puts text in a buffer and
    returns at once; the UART sends it in the background. Deep sleep switches the UART
    off while it is still sending.

  Hardware: just the ESP32. No wiring.

  Serial Monitor: 115200 baud. Expected output:
    Boot #1 · flush OFF
    LAST LINE: 0123456789 ABCDEFGHIJ abcdefghij 0123456789 ABC        <- cut off
    Boot #2 · flush ON
    LAST LINE: 0123456789 ABCDEFGHIJ abcdefghij ... abcdefghij END    <- complete
  (Where the OFF line gets cut depends on your board and core version; it never reaches END.)

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const uint64_t SLEEP_SECONDS = 4;

RTC_DATA_ATTR int bootCount = 0;

void setup() {
  Serial.begin(115200);
  bootCount++;
  bool useFlush = (bootCount % 2 == 0);       // odd: OFF, even: ON

  Serial.printf("\nBoot #%d · flush %s\n", bootCount, useFlush ? "ON" : "OFF");
  Serial.print("LAST LINE: ");
  for (int i = 0; i < 4; i++) Serial.print("0123456789 ABCDEFGHIJ abcdefghij ");
  Serial.println("END");

  if (useFlush) Serial.flush();               // wait until every byte has left the UART

  esp_sleep_enable_timer_wakeup(SLEEP_SECONDS * 1000000ULL);
  esp_deep_sleep_start();
}

void loop() {
  // Never runs.
}
