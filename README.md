# ESP32 Signal-Level Transmission Lab

![Conceptual low-voltage educational lab architecture](assets/architecture.svg)

**Embedded C++ · low-voltage resistive teaching model · model validation · local display/interface**

[Firmware](06_Transmission_Lab_V2_0/06_Transmission_Lab_V2_0.ino) · [Model test](validation/model_test.cpp) · [Configuration](06_Transmission_Lab_V2_0/LabConfig.h)

> **Scope and limitation:** This is an isolated, low-voltage educational resistor-network model. It is not a utility-grid controller, an installation or protective-relay system, and must never be connected to mains, a real power network, or external power equipment. A historical hardware trial repeatedly showed `CAL_REQUIRED`; that physical calibration outcome remains unresolved. The successful calculations below are synthetic software tests, not evidence of real equipment performance.

## 01 / Learning objective

Explore how embedded measurement, an explicit state model, calibration gating and a local user interface work together in a controlled teaching model. The source represents a resistive abstraction rather than actual transmission infrastructure. It does not connect to or control any real power-grid service.

## 02 / Architecture

```mermaid
flowchart LR
    A["ESP32 bench scan"] --> B["Isolated resistor model"]
    B --> C["Measurement matrix"]
    C --> D{"Calibration accepted?"}
    D -->|No| E["CAL_REQUIRED"]
    D -->|Yes| F["Educational state classifier"]
    F --> G["LCD / local dashboard"]
    E --> G
    classDef flow fill:#244655,stroke:#00BFA6,color:#F4F6F8
    classDef caution fill:#443C29,stroke:#F1BC66,color:#F4F6F8
    class A,B,C,F,G flow
    class D,E caution
```

Teal denotes conceptual signal/model flow; amber denotes calibration gating and unresolved physical validation.

## 03 / Repository structure

| File | Role |
| --- | --- |
| [06_Transmission_Lab_V2_0.ino](06_Transmission_Lab_V2_0/06_Transmission_Lab_V2_0.ino) | Firmware state flow, calibration and local interface |
| [LabConfig.h](06_Transmission_Lab_V2_0/LabConfig.h) | Educational configuration and demonstration AP placeholders |
| [LabHardware.h](06_Transmission_Lab_V2_0/LabHardware.h) | Signal-level bench acquisition abstraction |
| [FaultModel.h](06_Transmission_Lab_V2_0/FaultModel.h) | Mathematical resistor-network teaching model |
| [LabDisplay.h](06_Transmission_Lab_V2_0/LabDisplay.h) | Local character display adapter |
| [Dashboard.h](06_Transmission_Lab_V2_0/Dashboard.h) | Device-local interface source |
| [validation/model_test.cpp](validation/model_test.cpp) | Standalone synthetic C++ model test |

No live hardware dashboard is hosted in this repository. The device-local interface belongs to the isolated firmware.

## 04 / Build and verification

Select ESP32 Dev Module (`esp32:esp32:esp32`) in the Arduino IDE with Arduino-ESP32 core 3.3.8 and a compatible LiquidCrystal I2C library. Compile the sketch without connecting external equipment. The C++ validation file is intended to exercise the standalone mathematical model only.

| Check | Result |
| --- | --- |
| ESP32 firmware compilation | **Passed** |
| Flash use | 1,001,788 bytes (76%) |
| Static RAM use | 49,440 bytes (15%) |
| Standalone C++17 model validation | **Passed**, synthetic baseline and model cases, including ambiguity/rejection checks |
| Physical calibration and measurement | **Unresolved** — historical CAL_REQUIRED |
| Actual grid connection or testing | None; explicitly outside scope |

The Arduino build and C++ model tests are separate from actual sensor calibration. No physical device was flashed, connected or tested for this release.

## 05 / Responsible scope

The repository is limited to a teaching model and code with placeholder AP configuration. No real-grid data, private logs, external control services or client/student files are included. Original project files remain unchanged. Neither simulated nor compiled results establish electrical safety, certified performance or readiness for actual infrastructure.
