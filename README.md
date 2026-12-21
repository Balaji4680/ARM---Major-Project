<div align="center">

<img width="3200" height="1080" alt="00_Hero_Banner" src="https://github.com/user-attachments/assets/0ae32cbe-835c-40de-8de2-fbb826887362" />

# Intelligent Engine Monitoring, Accident Detection and Dashboard Alert System

A distributed vehicle-monitoring system: three **LPC2129 (ARM7)** nodes sharing one CAN bus, written in Embedded C.

![MCU](https://img.shields.io/badge/MCU-LPC2129%20ARM7-0a7ea4?style=for-the-badge)
![Bus](https://img.shields.io/badge/CAN%202.0A-125%20kbps-f5a623?style=for-the-badge)
![Language](https://img.shields.io/badge/Embedded%20C-Keil%20%C2%B5Vision-555?style=for-the-badge)
![Nodes](https://img.shields.io/badge/Nodes-3-8a5cf6?style=for-the-badge)

</div>

> Modern vehicles do not wire every sensor to a single computer. Each electronic control unit handles one task and shares its results over a **Controller Area Network (CAN)** bus. CAN-Guard reproduces that architecture on three LPC2129 boards.

## New to CAN? Start here

### What this project does

Three small computers (microcontrollers) are connected by one shared pair of wires called a **CAN bus**. Each computer has one job. Together they behave like the monitoring system of a car: it reads the engine temperature and fuel level, notices a sudden movement or crash, and shows the most important message on a dashboard.

### The three nodes

A **node** is one board on the network. This project has three:

- **Node 1, Engine monitoring.** Measures engine temperature (DS18B20 sensor) and fuel level (fuel gauge read through the ADC). It warns when the engine is hotter than 80 °C or the fuel is below 15 %.
- **Node 2, Accident detection.** Reads an MMA7660 accelerometer every 50 ms. It classifies each reading as clear, movement or accident.
- **Node 3, Dashboard.** Listens to everything on the bus and shows one message on a 20×4 LCD, with 8 LEDs as indicators. It also notices when another node stops talking.

### Key terms in plain words

| Term | What it means here |
|---|---|
| **CAN bus** | Two shared wires (CANH and CANL) that every node connects to, running at 125 kbps. |
| **Frame** | One message on the bus, made of an identifier and up to 8 bytes of data. |
| **Identifier (ID)** | A number that names the message, for example `0x080` for the accident warning. |
| **Arbitration** | The rule for two nodes that speak at the same moment: the lower ID wins and the other waits. |
| **Transceiver (MCP2551)** | The chip that turns a microcontroller's signals into the voltages used on the bus. |
| **Termination resistor** | A 120 Ω resistor at each end of the bus that stops signal reflections. |
| **Status frame** | A short message each node sends every second to say "I am alive". |
| **Timeout** | If a node's status frame is missing for 3 seconds, the dashboard shows that node as offline. |

### How one reading travels

1. **Sense.** A sensor produces a value, such as 85 °C or a tilt reading.
2. **Pack.** The node puts the value into a CAN frame with an ID, for example `0x200` for temperature and fuel.
3. **Send.** The transceiver places the frame on the shared bus, and every other node hears it.
4. **Decide.** If two nodes send together, arbitration lets the lower ID go first, so an accident warning is never held up by routine data.
5. **Show.** Node 3 picks the single most important message, writes it on the LCD and lights the matching LED.

### Why CAN

- **Priority by design:** the lowest identifier wins the bus, so the accident warning `0x080` always goes through ahead of routine engine data.
- **Fault awareness:** because every node sends a status frame, a silent node is shown as offline instead of showing stale readings.
- **Simple wiring:** one shared two-wire bus replaces separate wires from every sensor to the dashboard.

### What you will learn

- Designing a CAN message map and choosing IDs by priority
- Interfacing sensors over 1-Wire, ADC and I²C
- Sending, receiving and decoding CAN frames on an LPC2129
- Detecting a failed node with heartbeats and timeouts
- Structuring Embedded C into separate driver and application files

Developed in Embedded C with Keil µVision to the Vector India project specification, as an automotive embedded-systems training project.

<details>
<summary><b>Contents</b> (click the arrow to expand)</summary>

- [New to CAN? Start here](#new-to-can-start-here)
  - [What this project does](#what-this-project-does)
  - [The three nodes](#the-three-nodes)
  - [Key terms in plain words](#key-terms-in-plain-words)
  - [How one reading travels](#how-one-reading-travels)
  - [Why CAN](#why-can)
  - [What you will learn](#what-you-will-learn)
- [System Block Diagram](#system-block-diagram)
  - [Figure 1 · System architecture](#figure-1--system-architecture)
  - [Figure 2 · Block diagram](#figure-2--block-diagram)
  - [Figure 3 · How it works (5-second animation)](#figure-3--how-it-works-5-second-animation)
  - [Redesigned architecture](#redesigned-architecture)
  - [Traffic on the bus](#traffic-on-the-bus)
- [Features](#features)
- [Hardware Components Required](#hardware-components-required)
- [Pin Connections](#pin-connections)
- [CAN Messages](#can-messages)
  - [Why the accident frame always wins](#why-the-accident-frame-always-wins)
- [Data Flow](#data-flow)
  - [An accident, step by step](#an-accident-step-by-step)
  - [Node 1: engine monitoring](#node-1-engine-monitoring)
  - [Node 2: accident detection](#node-2-accident-detection)
  - [Node 3: dashboard](#node-3-dashboard)
  - [When a node goes quiet](#when-a-node-goes-quiet)
- [Dashboard LEDs](#dashboard-leds)
- [Output Demo](#output-demo)
  - [Demo video](#demo-video)
  - [Output screens](#output-screens)
  - [LED animation](#led-animation)
- [Project Structure](#project-structure)
- [How to Run](#how-to-run)
  - [1. Requirements](#1-requirements)
  - [2. Get the code](#2-get-the-code)
  - [3. Create one Keil project per node](#3-create-one-keil-project-per-node)
  - [4. Flash each board](#4-flash-each-board)
  - [5. Connect the system](#5-connect-the-system)
  - [6. Run and check](#6-run-and-check)
  - [Troubleshooting](#troubleshooting)
- [Test Cases](#test-cases)
- [Limitations](#limitations)
- [Future Scope](#future-scope)
- [Author](#author)

</details>

---

## System Block Diagram

### Figure 1 · System architecture

The architecture diagram from the project specification (section 7).

<div align="center">
<img src="Project_Images/01_System_Architecture.png" alt="Figure 1: system architecture with the dashboard node on top and the engine monitoring and accident detection nodes below, joined by a CAN bus" width="80%">
</div>

> The specification diagram includes a buzzer, which this build does not have yet (see [Future Scope](#future-scope)).

### Figure 2 · Block diagram

Where each node sits in the car and how the CAN bus ties them together.

<div align="center">
<img src="Project_Images/02_Block_Diagram_Car.svg" alt="Figure 2: top view of a car with Node 1 at the engine and fuel tank, Node 3 as the dashboard and Node 2 on the chassis, joined by a CAN bus with 120 ohm terminators" width="100%">
</div>

### Figure 3 · How it works (5-second animation)

<div align="center">
<img src="Project_Images/03_How_It_Works.svg" alt="Figure 3: animation of sensors feeding Node 1 and Node 2, the accident frame 0x080 winning the CAN bus over engine data 0x200, and the Node 3 dashboard showing ACCIDENT ALERT" width="100%">
</div>

1. **Sense:** Node 1 reads temperature and fuel, and Node 2 reads the accelerometer every 50 ms.
2. **Send:** the accident frame `0x080` and an engine frame `0x200` start together. `0x080` has the lower ID, so it wins and `0x200` waits.
3. **Alert:** Node 3 shows `ACCIDENT ALERT` and lights the accident LED on P0.24.

### Redesigned architecture

The same architecture redrawn for this build, with the LPC2129, MCP2551 and peripherals of each node.

<div align="center">
<img src="Project_Images/System_Architecture_Redesigned.png" alt="Each node has an LPC2129, an MCP2551 transceiver and its peripherals, joined by a 125 kbps CAN bus with 120 ohm terminators" width="100%">
</div>

### Traffic on the bus

<div align="center">
<img width="1200" height="650" alt="01_Traffic_on_the_Bus" src="https://github.com/user-attachments/assets/bd37bbe5-24ed-45a0-ae63-c3a3eb09dd2b" />
</div>

An interactive version with a car, an LCD and nine clickable scenarios is in [`demo/index.html`](demo/index.html). Enable GitHub Pages to open it as a live page.

## Features

<div align="center">
<img width="1200" height="520" alt="02_Features" src="https://github.com/user-attachments/assets/3f837dc9-2d47-4c26-ac51-f61d34b27c50" />
</div>

- Engine temperature measurement with a DS18B20 (1-Wire, 10-bit, CRC checked)
- Fuel percentage calculated from a fuel gauge through the on-chip ADC
- Movement and accident detection with an MMA7660 accelerometer (I²C), confirmed over 3 samples
- Warnings and readings on a 20×4 LCD and 8 LEDs
- Node supervision with a 3-second communication timeout
- Priority through CAN arbitration (accident warning has the lowest ID)

## Hardware Components Required
| Component | Qty | Used in |
|---|---|---|
| LPC2129 development board | 3 | All nodes |
| MCP2551 CAN transceiver | 3 | All nodes |
| DS18B20 temperature sensor | 1 | Node 1 |
| Fuel gauge | 1 | Node 1 |
| MMA7660 accelerometer | 1 | Node 2 |
| 20×4 LCD | 1 | Node 3 |
| LEDs | 8 | Node 3 |
| 120 Ω termination resistors | 2 | Both ends of the bus |
| CAN bus wires (CANH and CANL, twisted pair) | 1 pair | Connects all three nodes |
| Connecting (jumper) wires | As required | All nodes |

## Pin Connections

<div align="center">
<img width="1200" height="640" alt="03_Pin_Connections" src="https://github.com/user-attachments/assets/b497d687-d24d-4773-9aff-02a5db43a684" />
</div>

| Node | Signal | LPC2129 pin |
|---|---|---|
| All | CAN1 receive (RD1) | P0.25 (TD1 is a dedicated pin) |
| 1 | DS18B20 DQ (with pull-up, about 4.7 kΩ) | P0.10 |
| 1 | Fuel gauge output | P0.28 (AD0.1) |
| 2 | MMA7660 SCL / SDA | P0.2 / P0.3 |
| 3 | LCD D0-D7 | P0.0-P0.7 |
| 3 | LCD RS / RW / EN | P0.15 / P0.10 / P0.16 |
| 3 | LEDs (active low) | P0.21-P0.24, P1.27-P1.30 |

## CAN Messages
125 kbps, standard 11-bit identifiers. **A lower ID means higher priority.**

| ID | Sender | Meaning | DLC | Data |
|---|---|---|---|---|
| `0x080` | Node 2 | Accident / movement warning | 1 | 0 = clear, 1 = accident, 2 = movement |
| `0x100` | Node 1 | Engine overheat (above 80 °C) | 1 | 0 = clear, 1 = active |
| `0x110` | Node 1 | Low fuel (below 15 %) | 1 | 0 = clear, 1 = active |
| `0x200` | Node 1 | Temperature and fuel | 3 | Bytes 0-1: temperature ×10 (little-endian), byte 2: fuel % |
| `0x700` | Node 1 | Node 1 status | 2 | Status, rolling counter |
| `0x701` | Node 2 | Node 2 status | 2 | Status, rolling counter |

<div align="center">
<img width="1200" height="640" alt="04_Decoding_Frame_0x200" src="https://github.com/user-attachments/assets/b2d271f5-923a-4ff3-8671-2780d84b78e1" />
</div>

### Why the accident frame always wins

When two nodes start sending at the same moment, CAN compares their IDs bit by bit. A `0` beats a `1`, so the lower ID goes through untouched and the other node retries afterwards.

<div align="center">
<img width="1200" height="600" alt="05_Animated_Bit_Level_Arbitration" src="https://github.com/user-attachments/assets/06793659-c394-499f-9e80-573217d9de91" />
</div>

## Data Flow

Each node connects to the bus through its own MCP2551 transceiver.

### An accident, step by step

<div align="center">
<img width="1200" height="660" alt="06_Animated_Accident_Sequence" src="https://github.com/user-attachments/assets/6570b19c-2362-46e4-a244-923dcbea9805" />
</div>

### Node 1: engine monitoring

<div align="center">
<img width="1200" height="580" alt="07_Node1_Flow" src="https://github.com/user-attachments/assets/693dfc08-26c9-4989-a7fc-1a004b1c4c84" />
</div>

If the temperature read fails, Node 1 sends nothing for that cycle.

### Node 2: accident detection

<div align="center">
<img width="1200" height="620" alt="08_Node2_Flow" src="https://github.com/user-attachments/assets/647227c9-10fe-43b6-bbee-4af43c28eb8f" />
</div>

<div align="center">
<img width="1200" height="540" alt="16_Reading_Thresholds" src="https://github.com/user-attachments/assets/38053888-2d7e-4781-95b5-8a2c73ce571a" />
</div>

| Result | Condition (raw counts) |
|---|---|
| Accident | X or Y magnitude 18 or more, adjusted Z magnitude 12 or more, or adjusted Z -14 or less |
| Movement | X or Y magnitude 14 or more |
| Clear | None of the above |

Adjusted Z is the raw Z value + 18, so it reads about 0 when the board is flat.

### Node 3: dashboard

<div align="center">
<img width="1200" height="500" alt="09_Node3_Flow" src="https://github.com/user-attachments/assets/2cdcc3b4-82e4-4f05-aa1d-6393d42c28aa" />
</div>

LCD line 2 shows one message. The conditions are checked from the top and the first match wins:

<div align="center">
<img width="1120" height="620" alt="10_Priority_Ladder" src="https://github.com/user-attachments/assets/5a66d090-fef5-4dc3-ac43-6dcfaacb49c9" />
</div>

### When a node goes quiet

<div align="center">
<img width="1200" height="560" alt="11_Node_Supervision_Timeline" src="https://github.com/user-attachments/assets/52499a80-9eb2-47d3-ac5d-c97f6175d60e" />
</div>

## Dashboard LEDs

<div align="center">
<img width="920" height="540" alt="12_Dashboard_Animated" src="https://github.com/user-attachments/assets/b68bcafa-d25f-48ed-b456-bc610d0897d4" />
</div>

| Pin | Function |
|---|---|
| P0.21 | Valid temperature data |
| P0.22 | Engine overheat |
| P0.23 | Low fuel |
| P0.22 + P0.23 | Engine overheat and low fuel |
| P0.24 | Accident warning |
| P1.27 | Movement warning |
| P1.28 | Valid fuel data |
| P1.29 | Node 1 or Node 2 offline |
| P1.30 | Node 1 and Node 2 offline |

<div align="center">
<img src="Project_Images/LED_Information.png" alt="Panel showing what each dashboard LED means" width="100%">
</div>

## Output Demo

### Demo video

<div align="center">
<a href="demo/CAN_Guard_Demo.mp4">
<img src="Project_Images/Demo_Video_Thumbnail.png" alt="Thumbnail of the demo video showing the car block diagram" width="80%">
</a>
</div>

The 75-second video walks through the car diagram, the architecture, bus traffic, an accident sequence, CAN arbitration, node supervision and all nine dashboard states. It is made from the animated diagrams in `assets/`. Open [`demo/CAN_Guard_Demo.mp4`](demo/CAN_Guard_Demo.mp4) from GitHub to play it.

### Output screens
Node 3 output for every state, drawn as a simulation of the 20×4 LCD with the LED involved.

| | | |
|:-:|:-:|:-:|
| <img src="Project_Images/Normal_Operation.png" width="300" alt="Normal operation"><br>**Normal** | <img src="Project_Images/Low_Fuel.png" width="300" alt="Low fuel"><br>**Low fuel** | <img src="Project_Images/Engine_OverHeat.png" width="300" alt="Engine overheat"><br>**Engine overheat** |
| <img src="Project_Images/Hot_Low_Fuel.png" width="300" alt="Overheat and low fuel"><br>**Overheat + low fuel** | <img src="Project_Images/Movement_Warning.png" width="300" alt="Movement warning"><br>**Movement warning** | <img src="Project_Images/Accident_Warning.png" width="300" alt="Accident alert"><br>**Accident alert** |
| <img src="Project_Images/Node1.png" width="300" alt="Node 1 offline"><br>**Node 1 offline** | <img src="Project_Images/Node2.png" width="300" alt="Node 2 offline"><br>**Node 2 offline** | <img src="Project_Images/Node1_2.png" width="300" alt="Nodes 1 and 2 offline"><br>**Nodes 1 and 2 offline** |

### LED animation
One animation that cycles through every output of the dashboard.

<div align="center">
<img src="Project_Images/LED_Animation.gif" alt="Looping animation of all nine dashboard states with LCD text and LED patterns" width="100%">
</div>

<!--
If an animated SVG does not show on your screen, use the PNG with the same name in assets/png/ (for example 02_Block_Diagram_Car.png and 03_How_It_Works.png).
BENCH PHOTOS: add photos of your real boards to Project_Images/bench/ and show them here.
-->

## Project Structure

```text
Intelligent-Engine-Monitoring-Accident-Detection-Using-Three-Node-CAN-Network/
├── Node1/                  engine monitoring
│   ├── Node1_Tx.c
│   ├── CAN.c  CAN.h  CAN_Defines.h
│   ├── ADC.c  ADC.h  ADC_Defines.h
│   ├── DS18B20.c  DS18B20.h
│   └── delay.c  delay.h  types.h
├── Node2/                  accident detection
│   ├── Node2_Tx.c
│   ├── CAN.c  CAN.h  CAN_Defines.h
│   ├── MMA7660.c  MMA7660.h
│   └── delay.c  delay.h  types.h
├── Node3/                  dashboard
│   ├── Node3_Rx.c
│   ├── CAN.c  CAN.h  CAN_Defines.h
│   ├── LCD.c  LCD.h  LCD_Defines.h
│   └── delay.c  delay.h  types.h
├── Project_Images/         diagrams, output screens, LED panel and GIF
├── assets/                 animated and static SVG diagrams
│   └── png/                static PNG copy of every SVG
└── demo/                   interactive demo (index.html) and CAN_Guard_Demo.mp4
```

| Files | Purpose |
|---|---|
| `Node1_Tx.c` | Engine monitoring application |
| `Node2_Tx.c` | Accident detection application |
| `Node3_Rx.c` | Dashboard application |
| `CAN.c`, `CAN.h`, `CAN_Defines.h` | CAN1 driver and message IDs |
| `ADC.c`, `ADC.h`, `ADC_Defines.h` | ADC driver |
| `DS18B20.c`, `DS18B20.h` | 1-Wire temperature driver |
| `MMA7660.c`, `MMA7660.h` | I²C and accelerometer driver |
| `LCD.c`, `LCD.h`, `LCD_Defines.h` | LCD driver |
| `delay.c`, `delay.h`, `types.h` | Delays and type definitions |

## How to Run

<div align="center">
<img width="1200" height="430" alt="13_Six_Steps_Build_Flash_Run" src="https://github.com/user-attachments/assets/473129d7-8280-489d-9d6c-928f31240a0c" />
</div>

### 1. Requirements
- Keil µVision with ARM7 (LPC21xx) support
- Flash Magic
- A serial (or USB-to-serial) cable for programming
- The hardware listed above

### 2. Get the code
```bash
git clone https://github.com/HariKrishna-1713/Intelligent-Engine-Monitoring-Accident-Detection-Using-Three-Node-CAN-Network.git
cd Intelligent-Engine-Monitoring-Accident-Detection-Using-Three-Node-CAN-Network
```

### 3. Create one Keil project per node
1. Choose **Project > New µVision Project** and select **NXP > LPC2129**.
2. Accept the option to add the `Startup.s` file.
3. Add the files for that node:

| Node | Source files (`.c`) | Header files (`.h`) |
|---|---|---|
| 1 | `Node1_Tx.c`, `CAN.c`, `ADC.c`, `DS18B20.c`, `delay.c` | `CAN.h`, `CAN_Defines.h`, `ADC.h`, `ADC_Defines.h`, `DS18B20.h`, `delay.h`, `types.h` |
| 2 | `Node2_Tx.c`, `CAN.c`, `MMA7660.c`, `delay.c` | `CAN.h`, `CAN_Defines.h`, `MMA7660.h`, `delay.h`, `types.h` |
| 3 | `Node3_Rx.c`, `CAN.c`, `LCD.c`, `delay.c` | `CAN.h`, `CAN_Defines.h`, `LCD.h`, `LCD_Defines.h`, `delay.h`, `types.h` |

Keep the header files in the same folder as the source files. The compiler picks them up through `#include`, so you don't have to add them to the project.

4. In **Options for Target > Target**, set the crystal to **12.0 MHz**.
5. In **Options for Target > Output**, tick **Create HEX File**.
6. In `Startup.s`, check that the PLL gives CCLK = 60 MHz and that PCLK = CCLK/4 (15 MHz). The CAN bit rate depends on this.
7. Press **F7** to build.

### 4. Flash each board
1. Put the board into ISP (programming) mode.
2. In Flash Magic, select **LPC2129**, the correct COM port and a **12 MHz** oscillator.
3. Tick the option to erase the blocks used by the HEX file.
4. Browse to the node's HEX file and click **Start**.
5. Return the board to run mode and reset it.

### 5. Connect the system
1. Wire the sensors, LCD and LEDs as shown in [Pin Connections](#pin-connections).
2. Connect CANH to CANH and CANL to CANL on all three transceivers.
3. Fit a 120 Ω resistor at each end of the bus.

### 6. Run and check
1. Power Node 3 first. The LCD shows `CAN RECEIVER` and `WAITING...`.
2. Power Node 1 and Node 2.
3. The LCD shows temperature and fuel percentage.
4. Try the [test cases](#test-cases) below.

### Troubleshooting
| Symptom | Check |
|---|---|
| A node shows offline | Its power, CANH/CANL wiring, termination and status handling in Node 3 |
| Temperature never updates | DS18B20 pull-up resistor and P0.10 wiring |
| Program stops at CAN transmit | At least one other node must be powered to acknowledge the frame |
| LCD is blank | Contrast potentiometer and LCD pin wiring |
| No frames or garbled data | PCLK or bit timing, missing 120 Ω resistors |

## Test Cases

<div align="center">
<img width="1200" height="760" alt="14_Nine_Test_Cases" src="https://github.com/user-attachments/assets/7056fcf9-914c-4d99-b500-2f3f825622f5" />
</div>

| # | Condition | Expected result |
|---|---|---|
| 1 | Normal temperature and fuel | Temperature and fuel % on LCD |
| 2 | Fuel below 15 % | `LOW FUEL LEVEL`, P0.23 on |
| 3 | Temperature above 80 °C | `ENGINE OVERHEAT`, P0.22 on |
| 4 | Both of the above | `HOT + LOW FUEL`, P0.22 and P0.23 on |
| 5 | Tilt the MMA7660 | `MOVEMENT WARNING`, P1.27 on |
| 6 | Shake or overturn the MMA7660 | `ACCIDENT ALERT`, P0.24 on |
| 7 | Disconnect Node 1 | `NODE 1 OFFLINE`, P1.29 on |
| 8 | Disconnect Node 2 | `NODE 2 OFFLINE`, P1.29 on |
| 9 | Disconnect Nodes 1 and 2 | `NODE 1&2 OFFLINE`, P1.30 on |

## Limitations
- Accident detection is a classroom simulation, not a certified crash sensor.
- Temperature and fuel thresholds are demonstration values.
- The fuel gauge needs calibration (`EMPTY_TANK`, `FULL_TANK`).
- Not intended for safety-critical use.

## Future Scope

<div align="center">
<img width="1200" height="420" alt="15_Four_Node_Layout" src="https://github.com/user-attachments/assets/09d5ad4d-bb71-47ee-84f9-2a36a9131664" />
</div>

- Split the sensors into separate nodes, giving **four nodes**: three sensing nodes and one receiving node.
- Add buzzer alerts with a different pattern for each warning.
- Add a vehicle speed monitoring node.
- Log CAN messages and faults for later diagnosis.
- Show the readings on a graphical dashboard.
- Add a CAN-to-IoT gateway for remote monitoring.
- Improve sensor fault diagnostics and report them on the dashboard.
- Move to automotive-grade sensors, including a proper crash sensor.

## Author
**Balaji Pidikiti**
