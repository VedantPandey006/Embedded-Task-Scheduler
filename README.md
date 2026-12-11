# Embedded Task Scheduler using ESP32

A sensor-driven embedded task scheduling system implemented on the ESP32 using C++. The project demonstrates the implementation and comparison of four scheduling algorithms — First Come First Served (FCFS), Priority Scheduling, Round Robin, and Adaptive Scheduling — through both predefined workloads and real-time sensor-triggered task requests.

The system integrates environmental monitoring, event detection, dynamic task registration, scheduling, and hardware control using an ESP32 microcontroller.

---

## Table of Contents

- [Project Overview](#project-overview)
- [Objectives](#objectives)
- [Key Features](#key-features)
- [System Architecture](#system-architecture)
- [Scheduling Algorithms](#scheduling-algorithms)
- [Operating Modes](#operating-modes)
- [Hardware Components](#hardware-components)
- [Pin Configuration](#pin-configuration)
- [Sensor Monitoring and Event Handling](#sensor-monitoring-and-event-handling)
- [Task Management](#task-management)
- [Serial Monitor Commands](#serial-monitor-commands)
- [Software Requirements](#software-requirements)
- [Installation and Execution](#installation-and-execution)
- [Project Structure](#project-structure)
- [Future Improvements](#future-improvements)
- [Contributors](#contributors)

---

## Project Overview

The Embedded Task Scheduler is designed to demonstrate how different CPU scheduling algorithms can be implemented in an embedded environment.

Unlike a conventional scheduling simulation that operates only on predefined tasks, this project incorporates physical sensors to generate task requests based on environmental conditions.

The ESP32 acts as the main controller and performs the following operations:

1. Acquires sensor data from connected hardware.
2. Detects events based on sensor readings and user commands.
3. Generates and registers corresponding task requests.
4. Selects tasks using the chosen scheduling algorithm.
5. Executes scheduled tasks and controls connected peripherals.
6. Updates task states and displays relevant system information.

The project combines fundamental operating-system scheduling concepts with practical embedded systems development.

## Objectives

- Implement multiple CPU scheduling algorithms in an embedded environment.
- Develop queue-based task management using different data structures.
- Integrate real sensors for event-driven task generation.
- Implement dynamic task registration and re-queuing.
- Demonstrate priority-based handling of emergency events.
- Compare scheduling behaviour under different algorithms.
- Integrate hardware outputs for task execution and system monitoring.

## Key Features

- **Four scheduling algorithms:** FCFS, Priority, Round Robin, and Adaptive Scheduling.
- **Dual operating modes:** Batch scheduling and Live scheduling.
- **Sensor-driven task generation:** Tasks are generated in response to actual sensor events.
- **Dynamic task management:** Supports task registration, execution, completion, and re-queuing.
- **Emergency task handling:** Priority-based execution of critical tasks.
- **Multiple data structures:** Queue, Priority Queue, and Circular Queue.
- **Hardware integration:** ESP32, DHT22, Ultrasonic Sensor, LDR, LCD, LED, and Buzzer.
- **Serial interface:** Allows users to select scheduling algorithms and trigger manual tasks.

---

## System Architecture

The system follows a layered architecture in which sensor acquisition, event detection, task registration, scheduling, and task execution are handled as separate stages.

### Architecture Flow

```mermaid
flowchart TD
    subgraph INPUT["Input Layer"]
        DHT["DHT22 Sensor"]
        US["Ultrasonic Sensor"]
        LDR["LDR Sensor"]
        SERIAL["Serial Monitor / User Commands"]
    end

    subgraph ESP["ESP32 - Main Controller"]
        ACQ["Sensor Data Acquisition and Event Detection"]
        REG["Task Request and Event Registration"]

        subgraph SCHED["Task Scheduler"]
            QM["Task Queue Management"]
            FCFS["Queue - FCFS"]
            PQ["Priority Queue"]
            CQ["Circular Queue - Round Robin"]
            ALG["Scheduling Algorithm Selection"]
            A1["FCFS"]
            A2["Priority Scheduling"]
            A3["Round Robin"]
            A4["Adaptive Scheduling"]

            QM --> FCFS
            QM --> PQ
            QM --> CQ
            FCFS --> ALG
            PQ --> ALG
            CQ --> ALG
            ALG --> A1
            ALG --> A2
            ALG --> A3
            ALG --> A4
        end

        EXEC["Task Execution"]

        ACQ --> REG
        REG --> SCHED
        SCHED --> EXEC
    end

    subgraph OUTPUT["Output Layer"]
        LCD["16x2 LCD"]
        LED["LED"]
        BUZZER["Buzzer"]
    end

    DHT --> ACQ
    US --> ACQ
    LDR --> ACQ
    SERIAL --> REG

    EXEC --> LCD
    EXEC --> LED
    EXEC --> BUZZER
```

### Execution Flow

1. The ESP32 initializes the connected peripherals and scheduler.
2. Sensor monitoring and Serial Monitor input handling begin.
3. Sensor readings and user commands are checked for events.
4. When an event is detected, a corresponding task request is generated.
5. The task is registered or re-queued if it is eligible for execution.
6. The selected scheduling algorithm determines which task executes next.
7. The selected task performs its assigned operation.
8. Hardware outputs and LCD information are updated.
9. Task status is updated, and the scheduling cycle continues.

**Important:** Sensor monitoring and task execution are separate operations. Detecting an event generates a task request; it does not necessarily execute the associated hardware action immediately.

---

## Scheduling Algorithms

The project implements four scheduling algorithms.

### 1. First Come First Served (FCFS)

FCFS schedules tasks according to their arrival order.

- Uses a FIFO queue.
- Tasks are processed in the order they become ready.
- Simple and straightforward scheduling mechanism.
- Does not consider task priority.

### 2. Priority Scheduling

Priority Scheduling selects tasks according to their assigned priority.

- Uses a Priority Queue.
- Lower numerical priority values represent higher priority.
- Emergency tasks are assigned priority `0`.
- Supports the handling of critical tasks ahead of ordinary tasks.

### 3. Round Robin (RR)

Round Robin distributes processor time among ready tasks using a time quantum.

- Uses a Circular Queue.
- Tasks receive execution opportunities in rotation.
- Incomplete tasks can return to the ready queue.
- Helps distribute execution time among competing tasks.

### 4. Adaptive Scheduling

Adaptive Scheduling dynamically adjusts task selection based on scheduling conditions.

- Considers task priority and execution progress.
- Supports adaptive preemption.
- Allows more urgent tasks to influence the current execution order.
- Uses task suspension and resumption mechanisms.

---

## Operating Modes

The scheduler supports two operating modes.

### Batch Scheduling

In Batch Mode, predefined workloads are processed using the selected scheduling algorithm.

This mode is useful for observing and comparing how different algorithms handle a known set of tasks.

### Live Scheduling

Live Mode integrates the scheduler with real sensor inputs.

- Sensor events generate task requests dynamically.
- Tasks can be registered or re-queued during execution.
- The selected scheduling algorithm manages the ready tasks.
- Emergency tasks can influence the execution order based on priority.
- Hardware actions occur when their corresponding tasks are executed.

This mode demonstrates the application of scheduling concepts in a sensor-driven embedded environment.

---

## Hardware Components

| Component | Purpose |
|---|---|
| ESP32 | Main microcontroller and scheduler execution |
| DHT22 | Temperature and humidity monitoring |
| Ultrasonic Sensor (HC-SR04) | Distance measurement and obstacle detection |
| LDR Module | Ambient light detection |
| 16x2 LCD with I2C | Displays task information and sensor readings |
| LED | Indicates execution of the darkness-related task |
| Buzzer | Provides an audible emergency alert |

---

## Pin Configuration

The following GPIO configuration is used in the implementation.

| Component | ESP32 Pin |
|---|---|
| DHT22 Data | GPIO 4 |
| Ultrasonic TRIG | GPIO 19 |
| Ultrasonic ECHO | GPIO 18 |
| LDR Digital Output | GPIO 34 |
| LED | GPIO 25 |
| Buzzer | GPIO 26 |
| LCD SDA | GPIO 21 |
| LCD SCL | GPIO 22 |
| LCD I2C Address | 0x27 |

**Hardware note:** The ESP32 GPIO pins are not 5V tolerant. The HC-SR04 Echo output should be connected through an appropriate voltage divider or level shifter before reaching GPIO 18.

---

## Sensor Monitoring and Event Handling

The project uses actual sensor readings to generate task requests.

### 1. DHT22 – Temperature and Humidity

The DHT22 is read when its corresponding scheduled task executes.

- Acquires temperature and humidity readings.
- Updates the cached environmental information displayed on the LCD.
- If the temperature reaches or exceeds 50°C, an environmental emergency task is generated.
- The emergency condition is re-armed when the temperature falls below 48°C.
- Emergency execution activates the buzzer for approximately one second.

### 2. Ultrasonic Sensor – Obstacle Detection

The ultrasonic sensor is periodically monitored to measure distance.

The detected distance determines the type of task request:

| Distance Condition | Generated Event |
|---|---|
| Distance ≤ 5 cm | Emergency Alert Task |
| 5 cm < Distance < 20 cm | Normal Detection Task |
| Distance ≥ 20 cm | No new detection task |

Event latching and re-arming mechanisms help prevent repeated registration of the same continuously detected event.

### 3. LDR – Ambient Light Detection

The LDR module monitors ambient light conditions.

- Detects changes in the surrounding light level.
- Generates a Darkness Task when the configured darkness condition is detected.
- The LED is activated when the Darkness Task executes.
- The LED is switched off when the corresponding light condition task executes.

The digital threshold condition depends on the LDR module's configuration.

### 4. Manual Task Requests

Users can generate task requests through the Serial Monitor.

- A manual DHT22 task can be requested using the `D` command.
- A manual emergency task can be requested using the `E` command.

This provides a way to test task scheduling without depending entirely on sensor-triggered events.

---

## Task Management

The scheduler manages predefined and dynamically generated tasks.

### Predefined Tasks

| Task ID | Task Name |
|---|---|
| 1 | Normal Task |
| 2 | Urgent Task |
| 3 | DHT22 Read Task |

### Event-Driven Tasks

| Task ID | Task Name | Trigger |
|---|---|---|
| 4 | Manual DHT22 Task | Serial command `D` |
| 5 | Darkness Task | LDR event |
| 6 | Ultrasonic Detection Task | Distance between 5 cm and 20 cm |
| 7 | Emergency Alert Task | Ultrasonic distance ≤ 5 cm |
| 8 | Manual Emergency Task | Serial command `E` |
| 9 | Environmental Emergency Task | Temperature ≥ 50°C |

Emergency tasks use priority `0` to indicate their highest scheduling priority.

### Task Lifecycle

Tasks move through different states during their execution.

```text
CREATED
   |
   v
 READY
   |
   v
 RUNNING
   |
   +------> WAITING / SUSPENDED
   |               |
   |               v
   |             READY
   |
   v
COMPLETED
```

The scheduler manages task registration, state transitions, execution progress, and re-queuing.

---

## Serial Monitor Commands

The Serial Monitor provides an interface for selecting scheduling algorithms and generating manual task requests.

| Command | Function |
|---|---|
| `1` | Select FCFS |
| `2` | Select Priority Scheduling |
| `3` | Select Round Robin |
| `4` | Select Adaptive Scheduling |
| `5` | Stop the scheduler |
| `D` | Request a manual DHT22 task |
| `E` | Request a manual emergency task |
| `M` | Display the command menu |

Commands are entered through the Serial Monitor connected to the ESP32.

---

## Software Requirements

- Visual Studio Code
- PlatformIO IDE Extension
- Git
- ESP32 PlatformIO development platform
- Arduino framework for ESP32

The project uses the libraries and board configuration specified in `platformio.ini`.

### Installation and Execution

**1. Clone the repository**

```bash
git clone https://github.com/VedantPandey006/Embedded-Task-Scheduler.git
```

**2. Open the project**

Open the cloned `Embedded-Task-Scheduler` folder in Visual Studio Code.

**3. Install PlatformIO**

Install the PlatformIO IDE extension if it is not already installed.

**4. Connect the ESP32**

Connect the ESP32 to your computer through USB and ensure the correct serial port is selected.

**5. Build the project**

Use the PlatformIO Build command or run:

```bash
pio run
```

**6. Upload the firmware**

Use the PlatformIO Upload command or run:

```bash
pio run --target upload
```

**7. Open the Serial Monitor**

Use the PlatformIO Serial Monitor or run:

```bash
pio device monitor
```

Select a scheduling algorithm and interact with the system using the commands described above.

---

## Project Structure

```text
Embedded-Task-Scheduler/
│
├── include/
│   ├── task.h
│   ├── scheduler.h
│   ├── queue.h
│   ├── circular_queue.h
│   └── priority_queue.h
│
├── src/
│   ├── main.cpp
│   ├── task.cpp
│   ├── scheduler.cpp
│   ├── queue.cpp
│   ├── circular_queue.cpp
│   └── prioriy_queue.cpp
│
├── lib/
│
├── test/
│
├── .gitignore
└── platformio.ini
```

---

## Future Improvements

- Integration with FreeRTOS for comparison with an established real-time operating system.
- Detailed performance analysis of scheduling algorithms.
- Measurement of task response time, waiting time, turnaround time, and execution overhead.
- Improved real-time event handling and non-blocking sensor acquisition.
- Support for additional sensors and event-driven workloads.
- Enhanced task monitoring and visualization.

---

## Contributors

This project was collaboratively developed by:

- **Vedant Pandey** — [GitHub Profile](https://github.com/VedantPandey006)
- **Akash** — [GitHub Profile](https://github.com/akashnath2305-cpu)

---

## Repository

**GitHub:** [Embedded Task Scheduler](https://github.com/VedantPandey006/Embedded-Task-Scheduler)

