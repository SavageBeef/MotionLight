# Low-Power Asynchronous Motion Light Controller

An elegant, interrupt-driven firmware architecture engineered for ultra-low-power deployment. Designed natively for the Arduino Uno/Nano architecture, and physically unified to scale directly to the ESP32 platform, this repository contains a non-blocking state machine that controls transistor load based on sensor motion and ambient daylight gating. This lighting system is ideal for indoor stairways, hallways, and other low-light residential applications.

---

## 🚀 Key Features

* **Asynchronous State Machine:** Employs non-blocking `millis()` timing loops instead of blocking `delay()` calls, allowing the system to handle dynamic real-time retriggers effortlessly.
* **Hardware Interrupt Wake:** Maps motion tracking across native AVR hardware interrupt line (`INT0`) to shock the CPU core back to life the exact millisecond motion occurs.
* **Streamlined Unified Architecture:** Utilizes an optimized empty Interrupt Service Routine (ISR) as a pure hardware wake-up portal. This design unifies the edge-detection logic so the same code pattern ports flawlessly across both AVR (paused-line) and ESP32 (cold-reboot) architectures.
* **Daylight Gating:** Samples an Analog-to-Digital Converter (ADC) pipeline connected to an LDR circuit, preventing unnecessary load deployment during daytime hours.
* **Anti-Lockup Sleep Guard:** Features a smart validation engine that performs fresh, live reads on physical pins at the absolute last line of execution. This prevents the system from entering an infinite sleep lock on a stale `RISING` edge snapshot.

---

## 🛠️ Schematic Diagram

### 💡 DC Light Source
![Schematic Diagram](doc/Schematic_schem.png)

### 💡 AC Light Source
![Schematic Diagram 2](doc/Schematic_schem2.png)

### 📋 Components List

| Component Reference | Description |
| :--- | :--- |
| **Arduino Uno R3** (Microcontroller) | ElEGOO UNO R3 |
| **HC-SR501** (Sensor) | HC-SR501 Passive Infrared Sensor |
| **LED1** (Diode) | Feliz Navidad 100 Lineal Led 360 Multicolor|
| **D1** (Diode) | Diode Rectifier |
| **Q1** (Transistor) | PN 2222A NPN Transistor |
| **R1** (Resistor) | Photoresistor |
| **R2** (Resistor) | 10K Ohm Resistor |
| **R3** (Resistor) | 1K Ohm Resistor |
| **R4** (Resistor) | 10K Ohm Resistor |
| **U1** (Relay) | Songle SRD-05VDC-SL-C Relay |
| **V1** (Voltage) | 9V Power Adapter |
| **V2** (Voltage) | AC Power |
| **C1 & C2** (Capacitor) | 100uF 50V Electrolytic Capacitor |
| **C3** (Capacitor) | 104pF Ceramic Capacitor |

## 🎄 Merry Christmas 100-LED 360-degree Multicolor String Lights (LED1)

The 100-LED Lights controller default mode is "Combination" (Mode 1). Because these inexpensive 8-function string light controllers lack a non-volatile memory chip, every time the relay cuts the AC power, the tiny microcontroller inside the lights' inline button box loses power completely. When your relay turns the power back on, the controller resets to **Mode 1 (Combination)**, which cycles through all the flashing and fading patterns automatically. For this project, **Mode 8 (Steady On)** is more suitable for the task. As you will see below, This board is a direct high-voltage AC-to-DC rectifier controller (with no isolation transformer) that uses an `MB10F` bridge rectifier and an `806B` controller chip to switch two alternating LED channels (1 and 2) against a shared positive rail (0). This means the entire board sits at full rectified mains voltage (~110V–120V DC).

### LED Controller Board (`MC220 XYQ`) — Pad & Trace Map

#### Top-Right to Bottom-Right Pad Layout

```text
  [1st Pad - Top Right]   ───► AC Line 1    ──► MB10F (~) Pin
  [2nd Pad Down]          ───► AC Line 2    ──► MB10F (~) Pin

  [3rd Pad Down: '0']     ───► Channel 1 (-) ──► 806B Top-Right Pin (Switched Negative)
  [4th Pad Down: '1']     ───► Channel 2 (-) ──► 806B Middle-Right Pin (Switched Negative)
  [5th Pad - Bottom: '2'] ───► Common (+)    ──► MB10F (+) Leg (Always-On Positive)
```

### Internal IC Reference (`MB10F` & `806B` SOT23-6)

```text
       MB10F (Bridge Rectifier)               806B (LED Controller IC - SOT23-6)
      ┌────────────────────────┐            ┌────────────────────────────────────┐
  (~) ┤ Top-Left   │ Top-Right ├ (~)   (-)  ┤      Top-Left   │  Top-Right       ├ Ch 1 ('0')
  (+) ┤ Bottom-Left│ Bot-Right ├ (-)   (?)  ┤     Middle-Left │  Middle-Right    ├ Ch 2 ('1')
      └────────────────────────┘       (?)  ┤     Bottom-Left │  Bottom-Right    ├ (?)
                                            └────────────────────────────────────┘
```

* **Unverified `806B` Pins (`?`):** One pin connects to the `205`/`154` resistor dropper network to provide low-voltage chip power (`VDD`), while the remaining two pins are typically an unused mode-select/button input and an unconnected (`NC`) pin.

#### "Steady On" Bypass Modification
To bypass the `806B` controller IC and force all 100 LEDs into permanent **Steady On** mode when AC power is applied:

* **Jumper Connection:** `MB10F (-)` (or `806B` Top-Left Pin) ──► `3rd Pad ('0')` ──► `4th Pad ('1')`
* **Leave Untouched:** `Bottom Pad ('2')` (Common Positive `+`)

| Before | After |
| :---: | :---: |
| <img alt="Photo_Led_Controller_circuit" src="doc/Led_controller_circuit.jpg" /> |<img alt="Photo_Led_Controller_circuit_modified" src="doc/Led_controller_circuit_modified.jpg" /> |

---

## 🛠️ Hardware Mapping

| Arduino Pin | Peripheral Component | Configuration | Notes |
| :--- | :--- | :--- | :--- |
| **Pin 2** | PIR Sensor | `INPUT` | Maps to Hardware Interrupt `INT0` |
| **Pin 9** | Transistor Gate / Driver | `OUTPUT` | Drives load (e.g., LED arrays, relays) |
| **Pin 13** | Built-in Status LED | `OUTPUT` | Blinks on motion detection |
| **Pin A0** | LDR (Light Dependent Resistor) | `INPUT (Analog)` | Tracks ambient light levels against threshold |

---

## 🧠 System Architecture & Flow

```
       +-----------------------+
       |   Deep Sleep State    | <------------------------------------+
       |  (CPU Halts, Timers   |                                      |
       |  Off, Drawing <0.5µA) |                                      |
       +-----------------------+                                      |
                   |                                                  |
         [Motion Trips HW Pin]                                        |
                   v                                                  |
       +-----------------------+                                      |
       |  Empty ISR Wake-Up    |                                      |
       | (Processor Re-Clocks) |                                      |
       +-----------------------+                                      |
                   |                                                  |
                   v                                                  |
       +-----------------------+                                      |
       |   Edge-Detection &    |                                      |
       |     LDR Gating        |                                      |
       +-----------------------+                                      |
          |                 |                                         |
    [Daytime]            [Nighttime]                                  |
          |                 v                                         |
          |       +-------------------+                               |
          |       | Turn On Load &    |                               |
          |       | Start 30s Timer   |                               |
          |       +-------------------+                               |
          |                 |                                         |
          |         [Timer Counting]                                  |
          |        (Retriggers Allowed)                               |
          |                 v                                         |
          |       +-------------------+                               |
          |       | Timer Expires &   |                               |
          |       | Turn Off Load     |                               |
          |       +-------------------+                               |
          |                 |                                         |
          +-------->--------+                                         |
                            |                                         |
                            v                                         |
              +----------------------------+                          |
              |  Smart Sleep Decision      |                          |
              |  - Is timer finished?      |                          |
              |  - Are physical pins LOW?  |                          |
              +----------------------------+                          |
                            |                                         |
                      [Yes, Secure]                                   |
                            +-----------------------------------------+
```

---

## ⚠️ Bench Testing & Floating Pins

When compiling and flashing this code onto a bare development board **without** the physical PIR sensors wired up, the input pins (2 and 3) will be left in a high-impedance "floating" state. 

In this configuration, the un-terminated pins act as microscopic antennas—picking up ambient electrostatic fields and electromagnetic interference from nearby electronics. This will cause the hardware interrupts to trigger continuously, logging ghost events to the Serial Monitor and preventing the chip from sleeping.

* **To fix this during testing:** Use jumper wires to bridge **Pin 2** and **Pin 3** directly to a **GND** pin. This ties the voltage reference securely to 0V, mimicking a quiet room and allowing you to safely observe the sleep transitions.

---

## 🔧 Deployment Settings

For optimal power profiling on standalone deployments, swap your primary development board for an **Arduino Pro Mini (3.3V)** or a bare **ATmega328P IC** circuit. Removing peripheral board burdens (like integrated USB-to-Serial chips and always-on power LEDs) allows the deep sleep command (`SLEEP_MODE_PWR_DOWN`) to successfully plummet your current consumption into the microamp range—extending standard 18650 battery runtime from days to months.

---

## 🚧 Future Development / To-Do List

- [ ] **Migrate to an ESP32 Platform:** Port the core architecture to an ESP32 SoC to leverage its advanced deep sleep capabilities and achieve even lower overall power consumption.
- [ ] **Implement an Intelligent Battery Management System (BMS):** Design an automated power-path switching circuit to integrate a robust UPS backup battery (such as a Forza 12V 7.0AH or Forza FUB-1245 12V 4.5AH battery) to seamlessly maintain system operation when primary utility power is lost.
