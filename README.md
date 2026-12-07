
# 1972 Bank Vault EOL Alarm Bypass Simulator (ESP32 + Blynk IoT)

An educational hardware security and electronics project recreating the analog End-of-Line (EOL) alarm bypass technique from the infamous **1972 United California Bank burglary** (*"The Perfect Heist"*), modernized with an **ESP32** and **Blynk IoT** real-time mobile push notifications.

![Breadboard Prototype](esp32_eol_vault_alarm_prototype.jpg)

---

## Historical Background: "The Perfect Heist" (1972)

In March 1972, a crew of safecrackers broke into the United California Bank in Laguna Niguel, California. To avoid triggering the bank's silent alarm connected to the ADT security center, the crew's alarm specialist defeated the supervised **End-of-Line (EOL) resistor loop**:

1. Instead of simply cutting or shorting the sensor wire (which causes an immediate open-circuit or short-circuit fault at the control panel), he measured the loop's resting electrical characteristics.
2. He wired a **potentiometer (`R_pot`) in parallel** across the EOL load resistor (`R2`) and carefully tuned its resistance so the total circuit impedance stayed within the control panel's acceptable tolerance window.
3. Once the parallel potentiometer took over the load, the original sensor line (`R2`) could be disconnected without triggering an alarm.

---

## Circuit Architecture & Physics

This prototype simulates the supervised alarm loop safely at **3.3 V** using an ESP32:

* **Series Voltage Divider (`R1` and `R2`):** `R1` (`10 kΩ`) and the EOL load resistor `R2` (`10 kΩ`) are connected **in series** between `3V3` and `GND`.
* **ADC Measurement Node (`GPIO 35`):** Connected at the midpoint between `R1` and `R2`. In the normal armed state, the voltage is divided equally to **1.65 V**, corresponding to a 12-bit ADC reading of approximately **`2048`** (`0–4095` scale).
* **Parallel Bypass Potentiometer (`R_pot`):** A `10 kΩ` potentiometer connected **in parallel across `R2`** (between `GPIO 35` and `GND`) to simulate an attacker bridging the sensor load:

$$R_{\text{parallel}} = \frac{R_2 \cdot R_{\text{pot}}}{R_2 + R_{\text{pot}}}$$

### Loop States & ESP32 ADC Thresholds

| Loop Condition | Physical State | Voltage at `GPIO 35` | 12-Bit ADC Value | System Response |
| :--- | :--- | :--- | :--- | :--- |
| **Normal (Armed)** | `R1` & `R2` in series (`R_pot` disconnected) | `~1.65 V` | `~2048` (`1800–2300`) | Armed / Standby |
| **Open Circuit (Cut)** | `R2` disconnected without bypass | `3.30 V` | `4095` | **INTRUSION ALARM** |
| **Short Circuit** | `GPIO 35` shorted to `GND` (`R_pot` at `0 Ω`) | `0.00 V` | `0` | **INTRUSION ALARM** |
| **Low Parallel Load** | `R_pot` (`10 kΩ`) connected across `R2` (`10 kΩ`) | `~1.10 V` | `~1220–1365` | **INTRUSION ALARM** |

> **Engineering Takeaway:** Connecting a `10 kΩ` potentiometer in parallel across a `10 kΩ` EOL resistor drops the equivalent lower resistance to `5 kΩ` (`~1.10 V`), immediately triggering a sensitive alarm. To bridge the loop undetected, an attacker must start with a significantly higher parallel resistance (e.g., `50 kΩ–100 kΩ`) and dial it down smoothly as `R2` is removed.

---

## Hardware & Wiring

### Components Required
* **ESP32 Development Board** (using `ADC1` pin `GPIO 35`, which remains active alongside Wi-Fi)
* **2 × `10 kΩ` Resistors** (`R1` series resistor, `R2` EOL load resistor)
* **1 × `10 kΩ` Potentiometer** (`R_pot` parallel bypass)
* Breadboard & jumper wires

### Pinout Connections

| Component / Pin | Connects To | Notes |
| :--- | :--- | :--- |
| **ESP32 `3V3`** | Top leg of `R1` | Safe `3.3 V` reference (protects ADC on open loop) |
| **ESP32 `GPIO 35`** | Midpoint (`R1` / `R2`) + Middle pin of `R_pot` | `ADC1` input pin |
| **ESP32 `GND`** | Bottom leg of `R2` + Outer pin of `R_pot` | Common ground |

---

## Software & Blynk IoT Setup


1. Create a free account at [Blynk.Cloud](https://blynk.cloud) and create a new **ESP32** template.
2. Under **Events & Notifications**, create a Critical Event with Event Code **`value_alarm`** and enable push notifications to the device owner.
3. Install the **`Blynk`** library in the Arduino IDE.
4. Open `vault_alarm_simulator.ino`, insert your `BLYNK_TEMPLATE_ID`, `BLYNK_AUTH_TOKEN`, and 2.4 GHz Wi-Fi credentials, and upload to your ESP32.
![Blynk Event Configuration](blynk_event_setup.png)

![Blynk Mobile Alert Log](blynk_mobile_alert.png)

---

## Firmware & Code Breakdown (`vault_alarm_simulator.ino`)

The firmware is written in C++ using the Arduino framework for ESP32 and relies on the following core libraries and logic:
2. **Non-Blocking `BlynkTimer` Execution:** Instead of using `delay()` or `millis()` inside `loop()`, a `BlynkTimer` interval executes `checkAlarmLoop()` every `50 ms`, keeping `Blynk.run()` completely responsive.
3. **Alert Latching & Auto-Resolve (`logEvent` / `resolveEvent`):**
   * When tampered, `Blynk.logEvent("value_alarm", ...)` sends a single push notification and sets `alarmTriggered = true` to prevent notification flooding.
   * Once the loop resistance returns to the normal armed range (`1850–2200`) for 40 consecutive `50 ms` ticks (2 seconds), `Blynk.resolveEvent("value_alarm")` automatically clears the active alert state in Blynk Cloud and re-arms the system.



### Libraries Used
* **`WiFi.h` & `WiFiClient.h`:** Built-in ESP32 libraries handling the 2.4 GHz wireless network connection.
* **`BlynkSimpleEsp32.h`:** Official Blynk IoT library by Volodymyr Shymanskyy, used to communicate with Blynk Cloud and trigger critical mobile push alerts.

### How the Detection Logic Works
1. **ADC1 Pin Selection (`GPIO 35`):** ESP32's `ADC2` channels cannot be used while Wi-Fi is active. Therefore, `GPIO 35` (`ADC1_CHANNEL_7`) is used to read the voltage divider node reliably at 12-bit resolution (`0–4095`).
2. **Tolerance Window (`1800–2300`):** At rest (`~1.65 V`), the ADC reads approximately `2048`. The firmware monitors `analogRead(35)` every `50 ms`. Any deviation below `1800` (short circuit or uncalibrated parallel bypass) or above `2300` (open circuit / cut sensor wire) immediately triggers an intrusion state.
3. **Alert Latching & Auto-Resolve (`logEvent` / `resolveEvent`):**
   * When tampered, `Blynk.logEvent("value_alarm", ...)` sends a single push notification and sets `alarmTriggered = true` to prevent notification flooding.
   * Once the loop resistance returns to the normal armed range (`1950–2150`) for 2 seconds, `Blynk.resolveEvent("value_alarm")` automatically clears the active alert state in Blynk Cloud and re-arms the system.


## Modern Security Countermeasures

Modern commercial alarm panels prevent analog potentiometer bypasses using:
* **Dual End-of-Line (DEOL) / Triple EOL:** Distinguishing between normal, alarm, and tamper states using multiple resistor thresholds.
* **Dynamic Line Supervision:** Injecting time-varying AC waveforms or pseudo-random voltage pulses rather than static DC.
* **Encrypted Serial Buses (RS-485 / CAN):** Replacing analog resistance loops with cryptographically authenticated sensor communication.
