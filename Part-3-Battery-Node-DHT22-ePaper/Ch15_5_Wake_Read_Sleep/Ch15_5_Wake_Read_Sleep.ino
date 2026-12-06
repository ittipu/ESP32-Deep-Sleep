/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 15 · Experiment 5 — Wake → Read → Show → Sleep   (video 15.3 · deck slide 8)

  The pattern every battery sensor node uses:
    1 WAKE   count the boot, ask why we woke
    2 READ   power the DHT22 from a GPIO, wait for it to settle, read it   (callback: Ch 11)
    3 SHOW   draw the reading on the 1.54" e-Paper, then hibernate it      (callback: Ch 13)
             An e-Paper keeps its image with 0 mA, so the reading stays visible while we sleep.
    4 SLEEP  switch the sensor off, deep sleep for SLEEP_MINUTES, repeat

  Wiring
    DHT22 (module with pull-up on board)
      VCC  -> GPIO 26   (the sensor is powered by a pin, so we can switch it off)
      DATA -> GPIO 27
      GND  -> GND
      Why not GPIO 15 like Ch 11? GPIO 15 is a strapping pin. With the sensor unpowered
      it is pulled LOW at boot, which hides the ROM boot messages we want to see.
    Waveshare 1.54" e-Paper V2 (SPI, same as the Ch 13 practical)
      VCC -> 3V3   GND -> GND
      DIN -> GPIO 23 (MOSI)   CLK -> GPIO 18 (SCK)
      CS  -> GPIO 5    DC -> GPIO 17    RST -> GPIO 16    BUSY -> GPIO 4

  Libraries (Library Manager)
    "DHT sensor library" by Adafruit (+ "Adafruit Unified Sensor")
    "GxEPD2" by Jean-Marc Zingg (+ "Adafruit GFX Library")

  Why delay() is OK here
    The Ch 10 rule (no delay) is about keeping loop() responsive. This sketch does one job
    in setup() and then sleeps; there is nothing else to respond to. Waiting on the sensor
    simply adds to the awake time, which the Serial output reports.

  Serial Monitor: 115200 baud. Expected output every wake:
    Boot #4 · wake: TIMER
    DHT22: 27.4 C  62 %
    e-Paper updated
    Awake for 3480 ms. Sleeping 15 min...

  Tip: set SLEEP_MINUTES to 1 while testing, then back to 15.
  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include <DHT.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

const uint64_t SLEEP_MINUTES = 15;

const int DHT_PWR  = 26;
const int DHT_DATA = 27;
DHT dht(DHT_DATA, DHT22);

// e-Paper pins: CS=5, DC=17, RST=16, BUSY=4 (same as Ch 13)
GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(GxEPD2_154_D67(5, 17, 16, 4));

// Survive deep sleep (RTC memory)
RTC_DATA_ATTR int   bootCount = 0;
RTC_DATA_ATTR float lastTemp  = NAN;   // last good reading, shown if a read fails
RTC_DATA_ATTR float lastHum   = NAN;

// ---------- 1 · WAKE ----------
void printWake() {
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  Serial.printf("Boot #%d · wake: %s\n", bootCount,
                cause == ESP_SLEEP_WAKEUP_TIMER ? "TIMER" : "power-on / reset");
}

// ---------- 2 · READ ----------
bool readDHT(float &t, float &h) {
  pinMode(DHT_PWR, OUTPUT);
  digitalWrite(DHT_PWR, HIGH);      // sensor ON (~1.5 mA, fine for a GPIO: Ch 8 budget)
  dht.begin();
  delay(1200);                      // DHT22 needs ~1 s after power-up (datasheet)

  for (int attempt = 1; attempt <= 2; attempt++) {
    t = dht.readTemperature();
    h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) return true;
    Serial.println("DHT22 read failed, retrying...");
    delay(2100);                    // minimum 2 s between DHT22 reads
  }
  return false;
}

void sensorOff() {
  digitalWrite(DHT_PWR, LOW);       // sensor OFF before sleep (gotcha 4)
  pinMode(DHT_DATA, INPUT);         // drop the pull-up so the data line can't feed the sensor
}

// ---------- 3 · SHOW ----------
void drawScreen(bool ok, float t, float h) {
  display.init(115200, true, 2, false);   // full init after every wake: the panel was hibernated
  display.setRotation(1);
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);

    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(8, 22);
    display.print("ROOFTOP NODE");
    display.drawLine(8, 30, 192, 30, GxEPD_BLACK);

    if (isnan(t)) {
      display.setFont(&FreeSansBold18pt7b);
      display.setCursor(8, 92);
      display.print("No data");
    } else {
      display.setFont(&FreeSansBold24pt7b);
      display.setCursor(8, 88);
      display.print(t, 1);
      int x = display.getCursorX();
      display.drawCircle(x + 7, 58, 5, GxEPD_BLACK);   // degree sign (GFX fonts have no °)
      display.drawCircle(x + 7, 58, 4, GxEPD_BLACK);
      display.setCursor(x + 15, 88);
      display.print("C");

      display.setFont(&FreeSansBold18pt7b);
      display.setCursor(8, 136);
      display.print(h, 0);
      display.print("% RH");
    }

    display.setFont(&FreeSans9pt7b);
    display.setCursor(8, 172);
    display.print("Boot #");
    display.print(bootCount);
    if (!ok) display.print("  (old reading)");
    display.setCursor(8, 193);
    display.print("Next update in ");
    display.print((int)SLEEP_MINUTES);
    display.print(" min");
  } while (display.nextPage());

  display.hibernate();              // panel off: image stays, current ~0
  Serial.println("e-Paper updated");
}

// ---------- 4 · SLEEP ----------
void goToSleep() {
  Serial.printf("Awake for %lu ms. Sleeping %llu min...\n\n", millis(), SLEEP_MINUTES);
  Serial.flush();
  esp_sleep_enable_timer_wakeup(SLEEP_MINUTES * 60ULL * 1000000ULL);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  bootCount++;
  printWake();

  float t, h;
  bool ok = readDHT(t, h);
  sensorOff();                      // off as soon as we have the numbers

  if (ok) {
    lastTemp = t; lastHum = h;
    Serial.printf("DHT22: %.1f C  %.0f %%\n", t, h);
  } else {
    Serial.println("DHT22: no reading, showing the last good one");
  }

  drawScreen(ok, lastTemp, lastHum);
  goToSleep();
}

void loop() {
  // Never runs.
}
