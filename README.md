# CubeSat Guardian: Autonomous Satellite Health & Safe-Mode System

An embedded onboard health-monitoring, fault-detection, and autonomous recovery system engineered for Low Earth Orbit (LEO) nanosatellites using the **DFRobot FireBeetle 2 ESP32-E**. Developed, simulated, and validated in **Velxio** for the **Velxio × DFRobot Hackathon**.

> **Live Velxio Simulation:** https://velxio.dev/project/5ca42796-bcdd-49d8-a869-55a03cd04cf2 


---

## Table of Contents
1. [Problem Statement & Mission Context](#1-problem-statement--mission-context)
2. [System Architecture & Control Loop](#2-system-architecture--control-loop)
3. [Hardware Wiring & Pinout Matrix](#3-hardware-wiring--pinout-matrix)
4. [Telemetry Scaling & Fault Thresholds](#4-telemetry-scaling--fault-thresholds)
5. [5-State Finite State Machine (FSM)](#5-5-state-finite-state-machine-fsm)
6. [Simulation Verification & Mode Screenshots](#6-simulation-verification--mode-screenshots)
7. [Firmware Repository Structure](#7-firmware-repository-structure)
8. [Bill of Materials (~$43 USD)](#8-bill-of-materials-43-usd)
9. [How to Run & Test in Velxio](#9-how-to-run--test-in-velxio)
10. [Physical Hardware Bench Considerations](#10-physical-hardware-bench-considerations)
11. [AI Disclosure](#11-ai-disclosure)

---

## 1. Problem Statement & Mission Context

Low Earth Orbit (LEO) CubeSats typically complete an orbit every ~90 minutes, cycling rapidly between direct solar illumination and Earth's shadow (eclipse) while spending most of each orbit outside ground-station line-of-sight. During communication blackouts, an unhandled battery brownout, overcharge condition, or thermal excursion can damage lithium-ion cells or flight electronics before ground operators can intervene.

**CubeSat Guardian** acts as an autonomous onboard Fault Detection, Isolation, and Recovery (FDIR) controller:
* **Distinguishes Orbital Eclipse from Hardware Faults:** Uses ambient solar irradiance sensing to recognize normal orbital shadow (`ECLIPSE`) without falsely triggering safe-mode shutdowns.
* **Protects Power & Thermal Margins (`SAFE` Mode):** Latches power or thermal anomalies, sheds non-essential payload power (`GPIO 25`), and alerts operators via visual and audible indicators.
* **Mitigates Relay/Load Chattering (`RECOVERY` Mode):** Enforces a stricter hysteresis recovery window and a continuous **5-second stability timer** before re-energizing payloads.

---

## 2. System Architecture & Control Loop

The firmware executes on a non-blocking `millis()` scheduler (`500 ms` control period) without blocking `delay()` calls inside the main state loop, ensuring responsive fault detection and smooth display updates:

1. **Telemetry Acquisition (`sensor_module.h`):** Samples 12-bit ADC1 channels (`GPIO 34`, `GPIO 35`, `GPIO 36`) and reads digital temperature from the DHT22 (`GPIO 4`).
2. **Fault & Hysteresis Evaluation (`fault_module.h`):** Compares live telemetry against primary fault limits (`SAFE` entry) and tighter recovery limits (`RECOVERY` qualification).
3. **State Transition & Timer Logic (`state_machine.h`):** Evaluates state transitions across `INIT`, `NORMAL`, `ECLIPSE`, `SAFE`, and `RECOVERY`, maintaining fault latches and the `5000 ms` stability countdown.
4. **Actuation & Telemetry Reporting (`output_module.h`):** Updates payload power gating (`GPIO 25`), drives status LEDs and the `1 Hz` piezo alarm (`GPIO 26`), refreshes the `128×64` I2C OLED dashboard, and streams structured telemetry over `115200`-baud UART.

---

## 3. Hardware Wiring & Pinout Matrix

All analog sensors are mapped to **ESP32 ADC1** pins (`GPIO 34–36`) so analog readings remain conflict-free if Wi-Fi or ESP-NOW telemetry is enabled in future revisions.

| Subsystem / Component | Signal / Interface | FireBeetle 2 ESP32-E Pin | Direction | Functional Role |
| :--- | :--- | :---: | :---: | :--- |
| **Battery Bus Sensor** | Analog (`0–3.3 V`) | `GPIO 35` (ADC1_CH7) | Input | Simulates 1S LiPo battery bus voltage (`0.00–4.30 V`) |
| **Solar Array Sensor** | Analog (`0–3.3 V`) | `GPIO 34` (ADC1_CH6) | Input | Simulates photovoltaic array output (`0.00–5.00 V`) |
| **Ambient Light Sensor** | Analog (`0–3.3 V`) | `GPIO 36` (ADC1_CH0) | Input | Distinguishes orbital sunlight vs. Earth shadow (`ECLIPSE`) |
| **Internal Temp Sensor** | Single-Wire Digital | `GPIO 4` | Input | Monitors internal CubeSat chassis temperature (`°C`) |
| **Payload Load Switch** | Digital Logic | `GPIO 25` | Output | Controls non-essential payload power (`HIGH` = ON, `LOW` = SHED) |
| **Nominal Status LED** | Digital (`220 Ω` series) | `GPIO 13` | Output | Indicates healthy nominal / eclipse operation (Green LED) |
| **Safe-Mode Alarm LED** | Digital (`220 Ω` series) | `GPIO 12` | Output | Flashes during active `SAFE` fault condition (Red LED) |
| **Payload Active LED** | Digital (`220 Ω` series) | `GPIO 14` | Output | Mirrors active payload power state (`LOAD: ON` Blue LED) |
| **Fault Piezo Buzzer** | Digital Pulsed (`1 Hz`) | `GPIO 26` | Output | Emits audible `1 Hz` fault alert in `SAFE` mode |
| **OLED Telemetry Display** | I2C (`0x3C`) | `GPIO 21` (SDA) / `GPIO 22` (SCL) | I2C Bus | Displays state, bus voltages, temp, load status, and fault codes |

---

## 4. Telemetry Scaling & Fault Thresholds

To prevent rapid oscillation around boundary values, CubeSat Guardian separates **Fault Entry Thresholds** from stricter **Recovery Exit Thresholds**:

| Parameter | Nominal Operating Range | Fault Entry Threshold (`SAFE`) | Hysteresis Recovery Band (`RECOVERY`) | Fault Code Latched |
| :--- | :---: | :---: | :---: | :---: |
| **Battery Bus Voltage** | `3.30 V – 4.10 V` | `< 3.30 V` (Undervoltage) | `3.50 V – 4.05 V` | `BAT_UV` |
| **Battery Bus Voltage** | `3.30 V – 4.10 V` | `> 4.10 V` (Overvoltage) | `3.50 V – 4.05 V` | `BAT_OV` |
| **Chassis Temperature** | `0.0 °C – 50.0 °C` | `< 0.0 °C` (Undertemp) | `2.0 °C – 45.0 °C` | `TEMP_LOW` |
| **Chassis Temperature** | `0.0 °C – 50.0 °C` | `> 50.0 °C` (Overtemp) | `2.0 °C – 45.0 °C` | `TEMP_HIGH` |
| **Sensor Validity** | Valid numeric reading | `NaN` / out-of-range read | Valid readings restored | `SENSOR_ERR` |
| **Orbital Ambient Light** | Above eclipse ADC cutoff | Below cutoff $\rightarrow$ enters `ECLIPSE` | Above cutoff $\rightarrow$ returns `NORMAL` | *None (Normal orbital event)* |

---

## 5. 5-State Finite State Machine (FSM)

| State | Entry Condition | Payload Bus (`GPIO 25`) | Visual / Audible Indication | Exit / Transition Rule |
| :--- | :--- | :---: | :--- | :--- |
| **`INIT`** | Power-on reset / boot | `OFF` (`SHED`) | OLED boot banner; all LEDs initialized | Automatically transitions to `NORMAL` or `SAFE` after first valid sensor pass. |
| **`NORMAL`** | Battery & Temp nominal + Sunlight detected | `ON` | Green LED ON, Blue Load LED ON, Buzzer OFF | $\rightarrow$ `ECLIPSE` if light drops below cutoff; $\rightarrow$ `SAFE` on any fault. |
| **`ECLIPSE`** | Battery & Temp nominal + Ambient light low | `ON` | Green LED ON, Blue Load LED ON, OLED shows `ECLIPSE` | $\rightarrow$ `NORMAL` when sunlight returns; $\rightarrow$ `SAFE` on any fault. |
| **`SAFE`** | Any voltage, thermal, or sensor fault detected | `OFF` (`SHED`) | Red LED flashing, Blue Load LED OFF, Buzzer `1 Hz` | $\rightarrow$ `RECOVERY` only when all readings enter the stricter hysteresis band. |
| **`RECOVERY`** | Telemetry inside hysteresis band (`3.50–4.05 V`, `2–45 °C`) | `OFF` (`SHED`) | OLED shows 5-second stability countdown (`5.0 s` $\rightarrow$ `0.0 s`) | $\rightarrow$ `NORMAL` after 5.0 s continuous stability; resets to `SAFE` if any excursion occurs. |

---

## 6. Simulation Verification & Mode Screenshots

Each operational state was verified in Velxio by sweeping the battery, solar, ambient light, and temperature inputs across nominal, orbital-shadow, fault, and recovery boundaries:

| Nominal Sunlight (`NORMAL`) | Orbital Shadow (`ECLIPSE`) |
| :---: | :---: |
| ![Normal Mode](Normal_mode.png) | ![Eclipse Mode](Eclipse_mode.png) |
| **Fault & Load Shedding (`SAFE`)** | **Timed Hysteresis Hold (`RECOVERY`)** |
| ![Safe Mode](Safe_mode.png) | ![Recovery Mode](Recovery_mode.png) |

---
## 7. Firmware Repository Structure

```text
CubeSat-Guardian/
├── CubeSat_Guardian.ino   # Main setup() and non-blocking 500 ms loop() scheduler
├── config.h               # Hardware pin definitions, ADC scaling, fault & hysteresis thresholds
├── sensor_module.h        # Analog ADC acquisition and DHT22 temperature sampling
├── fault_module.h         # Fault detection logic and hysteresis band boundary checks
├── state_machine.h        # 5-state FSM transitions, fault latching, and 5-second recovery timer
├── output_module.h        # SSD1306 OLED UI rendering, LED/buzzer control, and UART telemetry
├── Normal_mode.png        # Velxio simulation capture: NORMAL mode
├── Eclipse_mode.png       # Velxio simulation capture: ECLIPSE mode
├── Safe_mode.png          # Velxio simulation capture: SAFE mode with load shedding
├── Recovery_mode.png      # Velxio simulation capture: RECOVERY 5-second stability countdown
└── README.md              # System architecture, wiring, BOM, and verification documentation
```





## 8. Bill of Materials (~$43 USD)

All components follow the Velxio × DFRobot Hackathon hardware catalog and remain well below the $100 USD budget limit:

| Component | Qty | Interface / Pin | Purpose |
| :--- | :---: | :---: | :--- |
| **DFRobot FireBeetle 2 ESP32-E** | 1 | Main MCU | Dual-core ESP32 flight controller running FDIR state machine |
| **DFRobot Gravity: Analog Rotation Sensor V2** | 2 | `GPIO 35`, `GPIO 34` | Simulates battery bus voltage (`0–4.3 V`) and solar array voltage (`0–5.0 V`) |
| **DFRobot Gravity: Analog Ambient Light Sensor V2.1** | 1 | `GPIO 36` | Detects orbital day vs. eclipse illumination levels |
| **DHT22 Digital Temperature & Humidity Sensor** | 1 | `GPIO 4` | Monitors internal spacecraft chassis temperature |
| **SSD1306 128×64 I2C OLED Display** | 1 | `GPIO 21`, `GPIO 22` | Real-time onboard telemetry, FSM state, fault code, and timer display |
| **Status LEDs (Green, Red, Blue) + Current-Limiting Resistors** | 3 | `GPIO 13`, `12`, `14` | State indication (`NORMAL/ECLIPSE`, `SAFE` fault, `PAYLOAD` power status) |
| **Piezo Buzzer** | 1 | `GPIO 26` | Audible `1 Hz` fault alarm during `SAFE` mode |
| **Estimated Total BOM Cost** | — | — | **Approx. $43 USD** |

---

## 9. How to Run & Test in Velxio

1. **Open the Simulation:** Launch the public Velxio simulation link at the top of this README (or import the exported `.vlx` / `diagram.json` and source files into [Velxio](https://velxio.dev)).
2. **Verify `NORMAL` Mode:** Click **Run**. Set Battery (`GPIO 35`) to `~3.85 V`, Temperature (`GPIO 4`) to `~24 °C`, and Ambient Light (`GPIO 36`) high. Confirm `STATE: NORMAL`, `LOAD: ON`, and Green/Blue LEDs active.
3. **Verify `ECLIPSE` Mode:** Lower the Ambient Light slider below the eclipse threshold while keeping battery and temperature nominal. Confirm `STATE: ECLIPSE` appears on the OLED while `LOAD: ON` remains undisturbed.
4. **Trigger `SAFE` Mode:** Drop Battery voltage below `3.30 V` (or raise Temperature above `50 °C`). Confirm transition to `STATE: SAFE`, `LOAD: SHED` (Blue LED OFF), Red LED flashing, and `1 Hz` buzzer alert.
5. **Verify `RECOVERY` Hysteresis:** Raise Battery voltage into `3.50–4.05 V` (and keep Temperature within `2–45 °C`). Confirm the OLED enters `STATE: RECOVERY` and counts down 5 continuous seconds before restoring `STATE: NORMAL` and `LOAD: ON`.

---

## 10. Physical Hardware Bench Considerations

When deploying this firmware from Velxio onto physical FireBeetle 2 ESP32-E hardware:

* **ADC Calibration & Dividers:** Use `analogReadMilliVolts()` with multi-sample averaging and `100 nF` decoupling capacitors to mitigate ESP32 SAR ADC non-linearity, and add resistor voltage dividers so a real `4.2 V` 1S LiPo or `5–6 V` solar panel stays within the `3.3 V` GPIO input limit.
* **High-Current Payload Switching:** Replace the `GPIO 25` indicator LED with a logic-level N-channel MOSFET (e.g., AO3400) or dedicated load switch to safely disconnect real payload rails.
* **DHT22 Pull-Up & Debouncing:** Include a `4.7 kΩ` pull-up resistor on `GPIO 4` (built into DFRobot Gravity modules) and require 2–3 consecutive failed reads before latching `SENSOR_ERR`.
* **Active vs. Passive Buzzer:** Use an active `3.3 V` DC buzzer on `GPIO 26` (or `tone()` / LEDC PWM at `2–3 kHz`) so the `1 Hz` fault gate produces a clear audible tone rather than faint clicks.

---

## 11. AI Disclosure

In accordance with the Velxio × DFRobot Hackathon guidelines, **Google Gemini** was used during development to assist with:

* Generating and modularizing the embedded C++ firmware (`CubeSat_Guardian.ino` and supporting `.h` modules) based on system requirements.
* Structuring the hysteresis threshold tables, edge-case fault handling, and technical documentation.
* Generating and modularizing the embedded C++ firmware (`CubeSat_Guardian.ino` and supporting `.h` modules) based on system requirements.
* Structuring the hysteresis threshold tables, edge-case fault handling, and technical documentation.
