# Low-Power Dual-PIR Asynchronous Motion Light Controller

An elegant, interrupt-driven firmware architecture engineered for ultra-low-power battery deployment. Designed natively for the Arduino Uno/Nano architecture—and physically unified to scale directly to the ESP32 platform—this repository contains a non-blocking state machine that controls a high-current transistor load based on multi-sensor motion arrays and ambient daylight gating.

---

## 🚀 Key Features

* **Asynchronous State Machine:** Employs non-blocking `millis()` timing loops instead of blocking `delay()` calls, allowing the system to handle dynamic real-time retriggers effortlessly.
* **Dual Hardware Interrupt Wake:** Maps motion tracking across both native AVR hardware interrupt lines (`INT0` and `INT1`) to shock the CPU core back to life the exact millisecond motion occurs.
* **Streamlined Unified Architecture:** Utilizes an optimized empty Interrupt Service Routine (ISR) as a pure hardware wake-up portal. This design unifies the edge-detection logic so the same code pattern ports flawlessly across both AVR (paused-line) and ESP32 (cold-reboot) architectures.
* **Daylight Gating:** Samples an Analog-to-Digital Converter (ADC) pipeline connected to an LDR circuit, preventing unnecessary high-current load deployment during daytime hours.
* **Anti-Lockup Sleep Guard:** Features a smart validation engine that performs fresh, live reads on physical pins at the absolute last line of execution. This prevents the system from entering an infinite sleep lock on a stale `RISING` edge snapshot.

---

## 🛠️ Hardware Mapping

| Arduino Pin | Peripheral Component | Configuration | Notes |
| :--- | :--- | :--- | :--- |
| **Pin 2** | PIR Sensor 1 | `INPUT` | Maps to Hardware Interrupt `INT0` |
| **Pin 3** | PIR Sensor 2 | `INPUT` | Maps to Hardware Interrupt `INT1` |
| **Pin 9** | Transistor Gate / Driver | `OUTPUT` | Drives high-current load (e.g., LED arrays, relays) |
| **Pin 13** | Built-in Status LED | `OUTPUT` | Visual mirroring of the transistor load state |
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
