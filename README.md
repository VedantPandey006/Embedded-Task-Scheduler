# Embedded Task Scheduler

An ESP32-based embedded task scheduling system developed using PlatformIO and C++. The project implements four scheduling algorithms and demonstrates how sensor-generated events can be converted into tasks and executed according to scheduling policies.

## Key Features

- Four scheduling algorithms: FCFS, Priority, Round Robin, and Adaptive.
- Batch and Live execution modes.
- Sensor-driven task generation using DHT22, HC-SR04, and LDR.
- Manual task and emergency triggering through Serial Monitor.
- LCD-based system status and task information.
- LED and buzzer outputs for event indication.

## System Architecture

All sensor inputs are processed by the Sensor Data Acquisition and Event Detection module. Detected events generate task requests, which are registered with the scheduler.

```mermaid
flowchart TD
    A[Sensor Inputs: DHT22, HC-SR04, LDR]
    B[Sensor Data Acquisition and Event Detection]
    C[Task Request and Event Registration]
    D[Task Scheduler]
    E[Task Execution]
    F[LCD Display]
    G[LED]
    H[Buzzer]
    I[Serial Monitor / User Commands]

    A --> B
    B --> C
    I --> C
    C --> D
    D --> E
    E --> F
    E --> G
    E --> H
```

## Scheduling Algorithms

| Algorithm | Description |
|---|---|
| FCFS | Executes tasks in arrival order. |
| Priority | Executes higher-priority tasks first. |
| Round Robin | Allocates a fixed time quantum to tasks. |
| Adaptive | Uses adaptive scheduling logic to select tasks. |

Lower numerical priority values represent higher priority. Emergency tasks are assigned priority **0**.

## Operating Modes

- **Batch Mode:** Executes a predefined workload to demonstrate and compare scheduling algorithms.
- **Live Mode:** Generates tasks based on real-time sensor events and user commands.

## Hardware Components

| Component | ESP32 Pin |
|---|---|
| DHT22 | GPIO 4 |
| HC-SR04 TRIG | GPIO 19 |
| HC-SR04 ECHO | GPIO 18 |
| LDR Digital Output | GPIO 34 |
| LED | GPIO 25 |
| Buzzer | GPIO 26 |
| LCD SDA | GPIO 21 |
| LCD SCL | GPIO 22 |

**Note:** HC-SR04 Echo operates at 5V. Use a voltage divider or logic-level shifter before connecting it to the ESP32 GPIO.

## Sensor-Triggered Tasks

| Event | Task Generated |
|---|---|
| DHT22 reading | Temperature and humidity task |
| Darkness detected | Lighting task |
| Object detected nearby | Ultrasonic detection task |
| Distance ≤ 5 cm | Emergency alert task |
| Temperature ≥ 50°C | Environmental emergency task |

Sensor events generate task requests; the scheduler determines when those tasks execute.

## Serial Monitor Commands

| Command | Function |
|---|---|
| `1` | FCFS |
| `2` | Priority |
| `3` | Round Robin |
| `4` | Adaptive |
| `5` | Stop |
| `D` | Manual DHT22 task |
| `E` | Manual emergency task |
| `M` | Display menu |

## Installation and Execution

1. Install [PlatformIO](https://platformio.org/) and the required ESP32 platform.
2. Clone this repository:

   ```bash
   git clone https://github.com/VedantPandey006/Embedded-Task-Scheduler.git
   ```

3. Open the project in VS Code with PlatformIO.
4. Connect the ESP32 and verify the hardware connections.
5. Build the project:

   ```bash
   pio run
   ```

6. Upload the firmware:

   ```bash
   pio run --target upload
   ```

7. Open the Serial Monitor:

   ```bash
   pio device monitor
   ```

## Project Structure

```text
Embedded-Task-Scheduler/
├── include/
├── lib/
├── src/
├── test/
├── platformio.ini
└── .gitignore
```

## Future Improvements

- Add execution-time and response-time analysis.
- Introduce additional scheduling algorithms.
- Improve task monitoring and performance visualization.
- Extend support for more sensors and peripherals.

## Contributors

- **Vedant Pandey** — [GitHub](https://github.com/VedantPandey006)
- **Akash** — [GitHub](https://github.com/akashnath2305-cpu)