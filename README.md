# ESP32 Deep Sleep: Sleep Modes, Wake Sources and Battery Life

![ESP32](https://img.shields.io/badge/ESP32-Arduino%20core%203.x-0066CC?logo=espressif&logoColor=white)
![Chapter](https://img.shields.io/badge/IoTBhai%20Bootcamp-Chapter%2015-1E8E4E)
![Experiments](https://img.shields.io/badge/experiments-8-E07B00)
![License](https://img.shields.io/badge/license-MIT-13233A)

Arduino code for **Chapter 15: Power Management & Deep Sleep** of the **IoTBhai Full-Stack IoT Engineer Bootcamp**.

Every project in Chapters 11 to 14 ran on a USB cable. A real sensor node lives on a rooftop, in a field or inside a water tank, with **one battery**. This chapter teaches the ESP32 to do its job in a few seconds and then sleep, so a battery lasts **months instead of a day and a half**.

**One idea, one experiment.** Every idea on the slides has a small sketch you can run right after it. Each one is standalone: one folder, one sketch, minimal hardware. **Six of the eight need only the ESP32 and a jumper wire.**

| Video | Part | # | Experiment | Hardware | Code |
|---|---|---|---|---|---|
| 15.1 | **Sleep modes & reboot** | 1 | Light sleep vs deep sleep: pause or reboot? | ESP32 only | [`Ch15_1_Light_vs_Deep`](Part-1-Sleep-Modes/Ch15_1_Light_vs_Deep) |
| | | 2 | Timer wake: what survives in RTC memory | ESP32 only | [`Ch15_2_Timer_Wake`](Part-1-Sleep-Modes/Ch15_2_Timer_Wake) |
| 15.2 | **Wake sources** | 3 | Button wake (ext0) with a timer backup | ESP32 + jumper wire | [`Ch15_3_Button_Wake`](Part-2-Wake-Sources/Ch15_3_Button_Wake) |
| | | 4 | Touch wake: a bare wire becomes a button | ESP32 + jumper wire | [`Ch15_4_Touch_Wake`](Part-2-Wake-Sources/Ch15_4_Touch_Wake) |
| 15.3 | **The battery node** | 5 | Wake → Read → Show → Sleep | DHT22 + 1.54" e-Paper | [`Ch15_5_Wake_Read_Sleep`](Part-3-Battery-Node-DHT22-ePaper/Ch15_5_Wake_Read_Sleep) |
| 15.4 | **Measure & gotchas** | 6 | Your board's real current in each state | USB power meter or multimeter | [`Ch15_6_Measure`](Part-4-Measure-and-Gotchas/Ch15_6_Measure) |
| | | 7 | Gotcha: `Serial.flush()` before sleep | ESP32 only | [`Ch15_7_Serial_Flush`](Part-4-Measure-and-Gotchas/Ch15_7_Serial_Flush) |
| | | 8 | Gotcha: outputs let go, `gpio_hold_en()` | ESP32 (on-board LED) | [`Ch15_8_GPIO_Hold`](Part-4-Measure-and-Gotchas/Ch15_8_GPIO_Hold) |

---

## The idea in one picture

```
Always on (Ch 11 code)   ████████████████████████████████████████  ~60 mA, nonstop
Wake · Read · Sleep      ▌_______________________________________  3 s at ~60 mA, then 897 s at ~10 µA
                         0                 15 min
```

A sensor node is awake **0.3%** of the time. The other 99.7% decides your battery life.

| Same 2000 mAh battery | Runtime |
|---|---|
| `loop()` running nonstop (~60 mA) | **~1.4 days** |
| Deep sleep, dev board (~6 mA asleep), wake every 15 min | **~2 weeks** |
| Deep sleep, bare module (~10 µA asleep), wake every 15 min | **~13 months** |

### ESP32 power modes (chip only, datasheet typical values)

| Mode | Current | What stays on | On wake |
|---|---|---|---|
| Active (radio on) | 95–240 mA | Everything | — |
| Modem sleep (radio off) | 20–68 mA | CPU, RAM | — |
| Light sleep | ~0.8 mA | RAM (paused), RTC | Continues on the next line |
| **Deep sleep** | **~10 µA** | RTC timer + 8 KB RTC memory | **Full reboot → `setup()`** |
| Hibernation | ~5 µA | RTC timer only | Full reboot, RTC memory lost |

---

## Software (all experiments)

1. **Arduino IDE 2.x** with the **ESP32 board package**, core **3.x** (Boards Manager → *esp32* by Espressif).
2. Board: **ESP32 Dev Module**.
3. Serial Monitor: **115200 baud**.
4. Libraries: only Experiment 5 needs any (listed in its section). The rest use the ESP32 core alone.

> **Can't upload because the board is asleep?** Hold **BOOT**, press **EN**, start the upload, release BOOT. This applies to every sketch here.

### What you need (whole chapter)

| Part | Used in | Buy |
|---|---|---|
| ESP32 DevKit (classic ESP32-WROOM-32) | All | [AliExpress](https://s.click.aliexpress.com/e/_c2IAMVUX) · [Amazon](https://amzn.to/493Wv5A) |
| Jumper wires | 3, 4 | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |
| DHT22 module | 5 (from Chapter 11) | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |
| Waveshare 1.54" e-Paper V2 | 5 (from Chapter 13) | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |
| USB power meter **or** multimeter | 6 | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |

---

# Part 15.1: Sleep Modes, and Why Deep Sleep Is a Reboot

## Experiment 1: Light Sleep vs Deep Sleep

Both modes save power, but they behave completely differently. **Light sleep is a pause:** RAM is kept and the code continues on the line after `esp_light_sleep_start()`. **Deep sleep is a reboot:** main RAM is switched off and the chip starts again from `setup()`.

**Hardware:** just the ESP32. No wiring.

#### [`Ch15_1_Light_vs_Deep`](Part-1-Sleep-Modes/Ch15_1_Light_vs_Deep/Ch15_1_Light_vs_Deep.ino): one counter, two kinds of sleep

```cpp
int counter = 0;                     // main RAM
RTC_DATA_ATTR int deepWakes = 0;     // RTC memory

// in loop():
esp_sleep_enable_timer_wakeup(3 * 1000000ULL);
esp_light_sleep_start();             // pauses HERE, then continues on the next line
...
esp_deep_sleep_start();              // never returns: wake = reboot -> setup()
```

The sketch light-sleeps three times (3 s each), then deep-sleeps once (5 s). Expected Serial Monitor output:

```
=== setup() · counter=0 (main RAM) · deepWakes=0 (RTC memory) ===
[light 1/3] counter=1 · light sleep 3 s...
            ...woke on the NEXT line · counter still 1
[light 2/3] counter=2 · light sleep 3 s...
            ...woke on the NEXT line · counter still 2
[light 3/3] counter=3 · light sleep 3 s...
            ...woke on the NEXT line · counter still 3
[deep] counter=4 · deep sleep 5 s. Watch counter after the reboot.
rst:0x5 (DEEPSLEEP_RESET) ...
=== setup() · counter=0 (main RAM) · deepWakes=1 (RTC memory) ===
```

After light sleep the counter is still there. After deep sleep it is back to 0, and only `deepWakes` (in RTC memory) remembers.

| Problem | Likely cause | Fix |
|---|---|---|
| Serial text garbled after light sleep | Text still sending when the chip paused | Keep the `Serial.flush()` before each sleep |
| `deepWakes` stays 0 | Board was reset (EN or USB) instead of woken by the timer | Let it run on its own; a reset is not a sleep wake |

## Experiment 2: Timer Wake, and What Survives

In deep sleep only the RTC (the chip's alarm clock) and its 8 KB of RTC memory stay powered. When the timer fires, `setup()` runs again and `loop()` never runs at all. A variable marked `RTC_DATA_ATTR` survives; a normal one doesn't.

**Hardware:** just the ESP32. No wiring.

#### [`Ch15_2_Timer_Wake`](Part-1-Sleep-Modes/Ch15_2_Timer_Wake/Ch15_2_Timer_Wake.ino): sleep 10 s, count the boots

```cpp
RTC_DATA_ATTR int bootCount = 0;   // lives in RTC memory
int normalCount = 0;               // lives in main RAM

void setup() {
  Serial.begin(115200);
  bootCount++;
  normalCount++;
  Serial.printf("bootCount=%d  normalCount=%d\n", bootCount, normalCount);
  Serial.flush();
  esp_sleep_enable_timer_wakeup(10 * 1000000ULL);   // microseconds
  esp_deep_sleep_start();
}

void loop() { }   // never runs
```

Expected Serial Monitor output (a new block every ~10 s):

```
rst:0x5 (DEEPSLEEP_RESET),boot:0x13 (SPI_FAST_FLASH_BOOT)
...
bootCount=3  normalCount=1
Awake for 12 ms. Sleeping 10 s...
```

`DEEPSLEEP_RESET` is the ROM telling you this was a restart. `bootCount` keeps climbing; `normalCount` is always 1.

| Problem | Likely cause | Fix |
|---|---|---|
| `bootCount` always 1 | Variable not marked `RTC_DATA_ATTR` | Add `RTC_DATA_ATTR` in front of it |
| `bootCount` resets to 1 after pressing EN or unplugging | Expected | RTC memory survives deep sleep, not a reset or power-off |
| Garbage characters at boot | ROM log at a different speed on some boards | Normal. The sketch's own lines print cleanly at 115200 |

### Key ideas (Part 15.1)

- **Light sleep = pause** (~0.8 mA, RAM kept). **Deep sleep = reboot** (~10 µA, only RTC memory kept).
- **Put the whole job in `setup()`** for a deep sleep node; `loop()` never runs.
- **`RTC_DATA_ATTR`** keeps a variable across deep sleep (8 KB available), but not across a reset or power-off.
- **The timer unit is microseconds.** Use `ULL` so 15 minutes (900 000 000 µs) doesn't overflow an `int`.

---

# Part 15.2: Wake Sources

A timer is not the only alarm clock. A button, a door switch or a touch pad can wake the chip too. After each wake, ask `esp_sleep_get_wakeup_cause()` **why** it woke:

| `esp_sleep_get_wakeup_cause()` | Meaning |
|---|---|
| `ESP_SLEEP_WAKEUP_TIMER` | The RTC timer |
| `ESP_SLEEP_WAKEUP_EXT0` | One RTC GPIO (a button) |
| `ESP_SLEEP_WAKEUP_TOUCHPAD` | A touch pad |
| `ESP_SLEEP_WAKEUP_UNDEFINED` | Not a sleep wake: power-on, EN reset or a fresh upload |

## Experiment 3: Button Wake (ext0) with a Timer Backup

#### Wiring

| From | To |
|---|---|
| Button leg 1 (or a jumper wire end) | GPIO33 |
| Button leg 2 (or the other wire end) | GND |

No resistor: the sketch turns on the RTC pull-up for GPIO33 and keeps it on during sleep.

> **Only RTC GPIOs can wake the ESP32** (classic ESP32): 0, 2, 4, 12–15, 25–27, 32–39.
> GPIO34–39 have no internal pull-ups, so GPIO33 is the easy choice. A button on any other pin simply does nothing.

#### [`Ch15_3_Button_Wake`](Part-2-Wake-Sources/Ch15_3_Button_Wake/Ch15_3_Button_Wake.ino): two wake sources, one reason printed

```cpp
esp_sleep_enable_ext0_wakeup(GPIO_NUM_33, 0);              // 0 = wake on LOW
rtc_gpio_pullup_en(GPIO_NUM_33);                           // keep the pin HIGH while asleep
esp_sleep_enable_timer_wakeup(30 * 1000000ULL);            // backup: report anyway every 30 s
```

Expected Serial Monitor output:

```
Boot #1 · wake: power-on / reset (not a sleep wake)   · button wakes: 0  timer wakes: 0
Sleeping. Press the button, or wait 30 s.

Boot #2 · wake: BUTTON (EXT0)   · button wakes: 1  timer wakes: 0
Release the button...
Sleeping. Press the button, or wait 30 s.

Boot #3 · wake: TIMER   · button wakes: 1  timer wakes: 1
Sleeping. Press the button, or wait 30 s.
```

| Problem | Likely cause | Fix |
|---|---|---|
| Button does nothing | Button on a non-RTC pin | Use GPIO33 (or another RTC GPIO from the list above) |
| Wakes again and again by itself | Pin floating while asleep | Keep `rtc_gpio_pullup_en()`, or add an external 10 kΩ pull-up to 3V3 |
| Wakes again right after sleeping | Button still held: ext0 is **level**-triggered | The sketch waits for release; keep `waitForRelease()` |
| Always says `TIMER` | Button wired to 3V3 instead of GND | Wire it to GND; the sketch wakes on LOW |
| `rtc_io.h: No such file` | Old ESP32 core | Update the ESP32 board package to 3.x |

## Experiment 4: Touch Wake, a Bare Wire Becomes a Button

The classic ESP32 has capacitive touch channels. Your finger adds capacitance, so the `touchRead()` value **drops** when touched (e.g. ~70 untouched → ~15 touched). No button, no resistor: one jumper wire is the button.

#### Wiring

One jumper wire in **GPIO15** (touch channel **T3**), the other end free. Touch the free end, or tape it to a coin or a square of foil for a bigger pad. **Don't touch it while the board powers on:** that's when it calibrates.

#### [`Ch15_4_Touch_Wake`](Part-2-Wake-Sources/Ch15_4_Touch_Wake/Ch15_4_Touch_Wake.ino): calibrate once, wake on touch

- On the first power-on it measures the pad untouched and sets the threshold at **60%** of that value, kept in RTC memory.
- Sleeps until the reading falls below the threshold, with a 30 s timer backup.
- Waits for your finger to leave before sleeping again (touch wake is a level, like the button).

```cpp
touchSleepWakeUpEnable(T3, threshold);          // wake when the reading drops below threshold
esp_sleep_enable_timer_wakeup(30 * 1000000ULL); // backup
```

Expected Serial Monitor output:

```
Calibrated: untouched=72  threshold=43 (saved in RTC memory)
Boot #1 · wake: power-on / reset   · reading now 71
Sleeping. Touch the wire, or wait 30 s.

Boot #2 · wake: TOUCHPAD (T3)   · reading now 14
Release the wire...
Sleeping. Touch the wire, or wait 30 s.
```

Your numbers will differ: they depend on the wire length and the board.

| Problem | Likely cause | Fix |
|---|---|---|
| Wakes immediately, again and again | Threshold too close to the untouched value (long wire, noisy USB) | Lower `THRESHOLD_RATIO` (e.g. 0.5), or use a shorter wire |
| Touching does nothing | Threshold too low, or you touched it while it calibrated | Press EN without touching the wire to recalibrate |
| Wrong channel | Wire not on GPIO15 | T3 = GPIO15 on the classic ESP32 |
| `touchSleepWakeUpEnable` not declared | ESP32-C3 / C6 / H2 (no touch) or an old core | Use a classic ESP32 or S2/S3, core 3.x |

### Key ideas (Part 15.2)

- **Wake sources stack.** Enable a button *and* a timer; whichever comes first wins.
- **Always ask why.** `esp_sleep_get_wakeup_cause()` lets one sketch react differently to each wake.
- **RTC GPIOs only** for waking from deep sleep (callback: the Chapter 8 pin map).
- **Level-triggered.** Wait for the button or finger to be released before sleeping again.
- The **ULP coprocessor** is another wake source; it belongs to the Advanced Bootcamp.

---

# Part 15.3: The Battery Node

## Experiment 5: Wake → Read → Show → Sleep (DHT22 + e-Paper)

The pattern every battery sensor node uses. It brings back the DHT22 from **Chapter 11** and the e-Paper from **Chapter 13**. An e-Paper keeps its image with **no power at all**, so the last reading stays on screen the whole time the ESP32 sleeps.

```
1 WAKE   bootCount++, why did I wake?
2 READ   DHT22 power ON (GPIO) → wait 1.2 s → read → power OFF
3 SHOW   draw on the e-Paper → hibernate() the panel
4 SLEEP  Serial.flush() → deep sleep 15 min → back to 1
```

#### Wiring

**DHT22** (powered from a GPIO so the sketch can switch it off):

| DHT22 pin | ESP32 pin |
|---|---|
| VCC | GPIO26 |
| DATA | GPIO27 |
| GND | GND |

**1.54" e-Paper V2** (same pins as Chapter 13):

| e-Paper pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DIN | GPIO23 (MOSI) |
| CLK | GPIO18 (SCK) |
| CS | GPIO5 |
| DC | GPIO17 |
| RST | GPIO16 |
| BUSY | GPIO4 |

> **Why not GPIO15 for the DHT22, like Chapter 11?** GPIO15 is a strapping pin. With the sensor switched off, it gets pulled LOW at boot and the ESP32 hides its boot messages. GPIO27 avoids that.
>
> **Why power the sensor from a pin?** Anything left powered keeps draining while the ESP32 sleeps. A DHT22 draws ~1.5 mA while measuring, well within a GPIO's budget. (An MQ-2 heater at ~150 mA would need a transistor switch instead.)

#### Libraries

Install from the Library Manager:

| Library | Author |
|---|---|
| DHT sensor library | Adafruit (also installs *Adafruit Unified Sensor*) |
| GxEPD2 | Jean-Marc Zingg (also installs *Adafruit GFX Library*) |

#### [`Ch15_5_Wake_Read_Sleep`](Part-3-Battery-Node-DHT22-ePaper/Ch15_5_Wake_Read_Sleep/Ch15_5_Wake_Read_Sleep.ino): a real battery node

- Retries a failed DHT22 read once, and keeps the **last good reading** in RTC memory to show if both fail.
- Full e-Paper refresh after every wake, then `display.hibernate()`.
- Prints how long it was awake, so you can feed the number into the battery calculation.

Expected Serial Monitor output (every 15 min):

```
Boot #4 · wake: TIMER
DHT22: 27.4 C  62 %
e-Paper updated
Awake for 3480 ms. Sleeping 15 min...
```

The e-Paper shows the temperature, humidity, boot number and "Next update in 15 min".

> **Testing tip:** set `SLEEP_MINUTES = 1` while you test, then put it back to 15.

| Problem | Likely cause | Fix |
|---|---|---|
| `DHT22 read failed` every time | Sensor not powered long enough, or VCC still on 3V3 | VCC to GPIO26; keep the 1.2 s wait after power-up |
| Readings are `nan` only on the first read | DHT22 still settling | The sketch retries after 2.1 s; leave it in |
| e-Paper stays blank | Wrong panel driver or SPI pins | This sketch is for the 200×200 **V2** panel (`GxEPD2_154_D67`); check CS 5 / DC 17 / RST 16 / BUSY 4 |
| e-Paper shows faint ghost images | Partial updates without a full refresh | The sketch does a full refresh every wake; don't change it to partial |
| No boot messages, sketch still runs | DHT22 data on GPIO15 (strapping pin) | Move DATA to GPIO27 |
| Battery drains faster than calculated | A sensor or the board stays powered while asleep | Switch sensors off before sleep; measure the board itself (Experiment 6) |

### Key ideas (Part 15.3)

- **Do the job, then sleep.** Everything happens in `setup()`. Awake time is the cost; keep it short.
- **Switch off what you don't need.** Power sensors from a GPIO (small loads) or a transistor (large ones).
- **e-Paper is the perfect sleep display.** It holds the image at 0 mA; `hibernate()` turns the panel's controller off.
- **Keep state in RTC memory:** boot count, last good reading.
- In **Phase 2**, a Wi-Fi upload slots in at step 3, and the same pattern sends the reading to the cloud.

---

# Part 15.4: Measure, and Four Gotchas

## Experiment 6: Measure Your Board's Real Current

The datasheet says 10 µA in deep sleep. **That's the chip alone.** A dev board also carries a voltage regulator, a power LED and a USB-UART chip, and none of them sleep:

| On a typical DevKit | Deep sleep current |
|---|---|
| ESP32 chip | ~0.01 mA |
| AMS1117 regulator (quiescent current) | ~5 mA |
| Power LED | ~1 mA |
| USB-UART chip (board-dependent) | ~0.2 mA |
| **Board total** | **~6 mA**, hundreds of times the datasheet number |

That isn't your code failing. Battery products use a bare module with a low-quiescent regulator. So measure **your** board and use **your** numbers.

#### How to measure

**A) USB power meter (easiest):** charger or PC → USB meter → ESP32. It reads the whole board at 5 V. With the meter between the PC and the board, the Serial Monitor still works.

**B) Multimeter in series:** supply **+** → meter (**mA** range, red lead in the mA socket) → ESP32 **5V/VIN**; supply **−** → **GND**. Unplug USB while measuring. Start on the mA range; switch to µA only for a bare module.

#### [`Ch15_6_Measure`](Part-4-Measure-and-Gotchas/Ch15_6_Measure/Ch15_6_Measure.ino): three states, 10 s each

| State | What's on | Read the meter |
|---|---|---|
| 1 AWAKE | CPU running, radio off | During the countdown |
| 2 LIGHT SLEEP | CPU paused, RAM kept | While Serial is quiet |
| 3 DEEP SLEEP | RTC only | Before the board reboots |

Expected Serial Monitor output:

```
==== Cycle 1 · 1 AWAKE for 10 s ====
Read the meter now: CPU running, radio off.
  awake · 9 s left
  ...
==== Cycle 1 · 2 LIGHT SLEEP for 10 s ====
Read the meter now. Serial goes quiet until it resumes.
  ...resumed from light sleep on the next line. RAM kept.

==== Cycle 1 · 3 DEEP SLEEP for 10 s ====
Read the meter now. The board reboots after 10 s.
```

Write your numbers down:

| State | Your reading |
|---|---|
| Awake | ____ mA |
| Light sleep | ____ mA |
| Deep sleep | ____ mA |

#### Calculate your battery life

```
I_avg   = (I_awake × t_awake + I_sleep × t_sleep) / (t_awake + t_sleep)
Runtime = Capacity / I_avg
```

Example: 2000 mAh, awake 3 s at 60 mA, asleep 15 min:

| Sleep current | I_avg | Runtime |
|---|---|---|
| 6 mA (dev board) | ~6.2 mA | ~13.5 days |
| 0.01 mA (bare module) | ~0.21 mA | ~13 months |

When sleep current dominates, waking less often barely helps: cut the sleep current. When awake time dominates, wake less often or finish faster. Treat the result as an upper bound; batteries lose capacity to self-discharge, temperature and the regulator.

| Problem | Likely cause | Fix |
|---|---|---|
| Meter reads 0 | Meter lead in the wrong socket, or the fuse is blown | Red lead in **mA**; check the meter's fuse |
| Board resets when the meter switches range | Range change breaks the circuit for a moment | Pick the range before powering up |
| Deep sleep shows several mA | Normal for a dev board | See the table above. Only a bare module reaches µA |
| USB meter shows 0.00 A in deep sleep | Its resolution is too coarse (often 10 mA) | Use a multimeter on the mA range |
| No Serial output during measurement | USB unplugged for the multimeter method | Expected. Watch the board's timing: 10 s per state |

## Experiment 7: Gotcha, `Serial.flush()` Before Sleep

`Serial.print()` only puts text in a buffer and returns at once; the UART sends it in the background. Deep sleep switches the UART off while it is still sending, so the last line gets cut off.

**Hardware:** just the ESP32. No wiring.

#### [`Ch15_7_Serial_Flush`](Part-4-Measure-and-Gotchas/Ch15_7_Serial_Flush/Ch15_7_Serial_Flush.ino): same line, with and without flush

Every wake prints a long last line ending in `END`, then sleeps 4 s. Odd boots skip `Serial.flush()`, even boots call it.

```cpp
Serial.println("...END");
if (useFlush) Serial.flush();     // wait until every byte has left the UART
esp_deep_sleep_start();
```

Expected Serial Monitor output:

```
Boot #1 · flush OFF
LAST LINE: 0123456789 ABCDEFGHIJ abcdefghij 0123456789 ABC        <- cut off
Boot #2 · flush ON
LAST LINE: 0123456789 ABCDEFGHIJ abcdefghij ... abcdefghij END    <- complete
```

Where the OFF line is cut depends on your board and core version; it never reaches `END`.

## Experiment 8: Gotcha, Outputs Let Go While Asleep (`gpio_hold_en()`)

In deep sleep a GPIO stops driving its output. An LED goes dark, and a Chapter 14 relay drops out (click, OFF) every time the node sleeps. Either design so OFF is the safe state, or **hold** the pin.

#### Wiring

Most DOIT-style DevKits have a blue LED on **GPIO2**: nothing to wire. No on-board LED (e.g. DevKitC)? LED + 220 Ω resistor from GPIO2 to GND.

#### [`Ch15_8_GPIO_Hold`](Part-4-Measure-and-Gotchas/Ch15_8_GPIO_Hold/Ch15_8_GPIO_Hold.ino): LED dark vs LED held

Turns the LED on, then deep-sleeps 5 s. Odd boots sleep without a hold, even boots with `gpio_hold_en()`.

```cpp
gpio_hold_dis(GPIO_NUM_2);        // release last sleep's hold first, or the pin can't change
digitalWrite(2, HIGH);
if (useHold) gpio_hold_en(GPIO_NUM_2);   // freeze the pin through deep sleep
esp_deep_sleep_start();
```

Expected Serial Monitor output:

```
Boot #1 · LED ON · sleeping 5 s WITHOUT hold -> watch it go dark
Boot #2 · LED ON · sleeping 5 s WITH gpio_hold_en() -> it stays lit
```

| Problem | Likely cause | Fix |
|---|---|---|
| LED stays lit even without hold | LED on a pin with a pull-up, or the board's LED is wired to 3V3 | Use an external LED on GPIO2 |
| Hold does nothing | Pin is not an RTC GPIO | On the classic ESP32, only RTC GPIOs (0, 2, 4, 12–15, 25–27, 32–33) hold through deep sleep |
| LED stuck after the demo | Hold still on | Call `gpio_hold_dis()` before driving the pin again |

> A held output keeps drawing current while asleep. Hold only what must stay put.

### Key ideas (Part 15.4)

- **Datasheet numbers are for the chip,** not your board. Always measure, in series.
- **Sleep current × sleep time** usually decides battery life, because a node sleeps 99.7% of the time.
- **`Serial.flush()`** before every `esp_deep_sleep_start()`.
- **Outputs let go while asleep.** Design a safe default, or `gpio_hold_en()` the pin.

---

## Chapter 15 summary

| # | Experiment | New API | Lesson |
|---|---|---|---|
| 1 | Light vs deep | `esp_light_sleep_start()` | Light sleep pauses, deep sleep reboots |
| 2 | Timer wake | `esp_sleep_enable_timer_wakeup()` · `RTC_DATA_ATTR` | Only RTC memory survives |
| 3 | Button wake | `esp_sleep_enable_ext0_wakeup()` | Always ask why you woke |
| 4 | Touch wake | `touchSleepWakeUpEnable()` | A bare wire is a button |
| 5 | Battery node | `display.hibernate()` | Switch off what you don't need |
| 6 | Measure | — | Use your board's numbers |
| 7 | Flush | `Serial.flush()` | Finish sending before sleeping |
| 8 | GPIO hold | `gpio_hold_en()` | Outputs let go unless held |

### Four gotchas to remember

1. **Only RTC GPIOs can wake the chip:** 0, 2, 4, 12–15, 25–27, 32–39.
2. **`Serial.flush()`** before every `esp_deep_sleep_start()` (Experiment 7).
3. **Outputs let go while asleep.** Design a safe default, or hold the pin (Experiment 8).
4. **Powered sensors keep draining.** Switch them off before sleeping (Experiment 5).

Next: **Chapter 16, FreeRTOS & Task Management.** Every peripheral so far ran alone; next, they run together.

---

## About

Made for the **IoTBhai Full-Stack IoT Engineer Bootcamp**, Phase 1.
Experiments 2, 3, 5 and 6 tested on an ESP32 DevKit with ESP32 Arduino core 3.x, a DHT22 module and a Waveshare 1.54" e-Paper V2.

- 🌐 Website: [iotbhai.io](https://iotbhai.io/)
- ▶️ YouTube: [@IoTBhai](https://www.youtube.com/@IoTBhai) · [Bootcamp playlist](https://www.youtube.com/playlist?list=PL2NeaKs4fcMzFLZ_7MP8Pd75mSjpxnyXi)
- 💻 More chapters: [github.com/ittipu](https://github.com/ittipu)

Some "Buy" links in this README are affiliate links. Buying through them supports the channel at no extra cost to you.
More recommended parts: [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai)

## License

[MIT](LICENSE). Use it, change it and share it in your own projects.
