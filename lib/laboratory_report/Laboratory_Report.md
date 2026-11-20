# Laboratory Report: ESP32-Based Smart Fan Relay-Control System

**Course:** BCA152 – Microcontrollers
**Activity:** Laboratory Activity No. 3
**Student Name:** Emmery Kelsey V. Mendoza, Shyane Novelle Canayan, Miche Louie Acompañado
**Repository:** voice-controlled-smart-fan
**Platform:** ESP32-WROOM / ESP32 Dev Module
**Framework:** ESP-IDF
**RTOS:** FreeRTOS
**AI Tool Used:** ChatGPT (CGPT) – OpenAI
**Website:** https://github.com/WhimsyMushroom/voice-controlled-smart-fan

---
## 1. Problem and Requirements

### 1.1 Problem Statement

The project involves the development of an ESP32-based smart fan relay-control system using the ESP-IDF framework and native FreeRTOS APIs.

The system is designed to represent four fan operating states: OFF, LOW, MEDIUM, and HIGH. Three relay outputs are used to represent the three non-zero operating levels, while push buttons allow the user to select the desired state.

The firmware separates hardware-independent fan-control logic from hardware-specific GPIO operations. It also uses FreeRTOS tasks to organize input monitoring and fan-state control.

The project includes native automated testing to verify relay-selection logic and reject unsupported fan-speed values. GitHub Actions is used to automate the native tests and ESP32 firmware build.

### 1.2 Functional Requirements

| ID | Requirement | Implementation |
| :--- | :--- | :--- |
| FR-01 | Fan OFF selection | Button input requests the OFF state |
| FR-02 | LOW fan selection | Button input requests LOW (33%) |
| FR-03 | MEDIUM fan selection | Button input requests MEDIUM (66%) |
| FR-04 | HIGH fan selection | Button input requests HIGH (100%) |
| FR-05 | Relay output control | Three GPIO outputs represent the operating levels |
| FR-06 | Input debouncing | A configured 50 ms debounce interval is used |
| FR-07 | FreeRTOS operation | Input monitoring and control are organized using FreeRTOS tasks |
| FR-08 | Speed validation | Unsupported fan-speed values are rejected |
| FR-09 | Relay mapping | Each supported non-zero state selects its assigned relay output |
| FR-10 | Automated testing | Native tests verify the hardware-independent fan logic |
| FR-11 | ESP32 firmware build | GitHub Actions compiles the firmware for the ESP32 target |

### 1.3 Project Scope

The current verified implementation focuses on relay-control logic, FreeRTOS application structure, native software testing, and ESP32 firmware compilation.

The fan motor has not been connected or physically tested in the recorded verification. Therefore, LOW, MEDIUM, and HIGH represent logical operating levels and are not measured motor speeds.

Voice control, AWS connectivity, and remote operation should only be considered completed when they have been separately integrated and demonstrated.

---

## 2. System Architecture and Design

### 2.1 Hardware Architecture

The system uses an ESP32 Dev Module as its main microcontroller. Push buttons provide input, while three relay-control outputs represent the selected fan state.

**Hardware components:**

- ESP32-WROOM / ESP32 Dev Module
- Two 2-channel relay modules, using three relay channels
- Four push buttons
- Connecting wires
- Fan motor/load (intended application, not connected during the recorded software tests)

### 2.2 Pin Configuration

| Component | ESP32 Pin | Function |
| :--- | :--- | :--- |
| OFF Button | GPIO 19 | Selects OFF |
| LOW Button | GPIO 18 | Selects LOW (33%) |
| MEDIUM Button | GPIO 5 | Selects MEDIUM (66%) |
| HIGH Button | GPIO 17 | Selects HIGH (100%) |
| Output Enable (OE) | GPIO 27 | Output enable |
| Relay Output 1 | GPIO 32 | LOW selection |
| Relay Output 2 | GPIO 33 | MEDIUM selection |
| Relay Output 3 | GPIO 25 | HIGH selection |

The configured relay logic is active-HIGH:

- `RELAY_ON_LEVEL = 1`
- `RELAY_OFF_LEVEL = 0`

The actual relay module's electrical specifications and input requirements must be checked before physical connection.

### 2.3 Software Architecture

The project separates fan decision logic from hardware-specific operations.

```text
voice-controlled-smart-fan/
|
|-- src/
|   `-- main.c
|
|-- lib/
|   |-- hw/
|   |   |-- app_hw.c
|   |   |-- app_hw.h
|   |   |-- fan_logic.c
|   |   `-- fan_logic.h
|   |
|   |-- wifi/
|   |   |-- app_wifi.c
|   |   `-- app_wifi.h
|   |
|   `-- aws/
|       |-- app_aws.c
|       `-- app_aws.h
|
|-- test/
|   `-- native/
|
|-- tests/
|
|-- .github/
|   `-- workflows/
|
|-- platformio.ini
`-- README.md
```

The `fan_logic` module contains hardware-independent functions for validating fan-speed values and selecting the appropriate relay mask.

The `app_hw` module handles GPIO configuration and hardware-related operations.

The application entry point initializes and organizes the firmware components.

### 2.4 Fan Operating States

The system represents four operating states using three relay outputs.

| Fan State | Logical Value | Relay Mask | Selected Output |
| :--- | :---: | :---: | :--- |
| OFF | 0% | `0x00` | All relays OFF |
| LOW | 33% | `0x01` | Relay Output 1 |
| MEDIUM | 66% | `0x02` | Relay Output 2 |
| HIGH | 100% | `0x04` | Relay Output 3 |

Each non-zero operating state selects its corresponding relay output. The OFF state disables all relay outputs.

Unsupported values are rejected by the fan-speed validation logic.

### 2.5 System Architecture Diagram

```mermaid
flowchart TD
    A[Push Button Inputs] --> B[FreeRTOS Input Monitoring]
    B --> C[Fan State Request]
    C --> D[Fan Speed Validation]
    D --> E[Relay Mask Selection]
    E --> F[Hardware GPIO Interface]
    F --> G[Relay Output 1]
    F --> H[Relay Output 2]
    F --> I[Relay Output 3]
```

**Figure 1. Smart Fan System Architecture**

---

## 3. FreeRTOS Architecture

### 3.1 Task Design

The firmware uses FreeRTOS to organize the input-monitoring and fan-control operations.

The application separates the work of detecting button input from processing the requested fan state.

| Task / Component | Responsibility |
| :--- | :--- |
| Input Monitoring Task | Monitors button inputs and handles debouncing |
| Fan Control Task | Processes requested fan states and applies the selected relay state |
| Fan Logic Module | Validates supported values and determines relay selection |
| Hardware Module | Applies the relay state through the configured GPIO pins |

The input-monitoring task checks the four button inputs. When a valid selection is detected, the requested state is passed to the control logic.

The control logic validates the requested value and determines which relay output should be selected.

### 3.2 Button Debouncing

A debounce interval of 50 milliseconds is configured to reduce unintended repeated input detection caused by mechanical button transitions.

This helps ensure that a single button press is processed as one selection rather than several rapid input changes.

### 3.3 Inter-Task Communication

The application uses FreeRTOS task communication to pass input requests to the fan-control logic.

This separates button monitoring from relay-state processing and helps organize the application into distinct responsibilities.

The exact task priorities and communication configuration should be taken from the final submitted source code rather than assumed.

### 3.4 FreeRTOS Task States

FreeRTOS tasks can transition between the following states:

- **Running:** The task is currently executing.
- **Ready:** The task can execute but is waiting for processor time.
- **Blocked:** The task is waiting for an event, queue operation, or delay.
- **Suspended:** The task has been explicitly suspended.
- **Deleted:** The task has been removed from normal execution.

The application uses FreeRTOS task scheduling to manage input monitoring and fan-control operations.

---

## 4. Implementation

### 4.1 Fan Logic Implementation

The fan logic is separated from the physical hardware interface.

The `appfan_speed_is_valid()` function checks whether a requested fan speed is supported.

The supported values are:

- 0
- 33
- 66
- 100

The `appfan_relay_mask()` function determines which relay output corresponds to the selected operating state.

| Input | Expected Relay Mask |
| :--- | :--- |
| 0 | `0x00` |
| 33 | `0x01` |
| 66 | `0x02` |
| 100 | `0x04` |
| Unsupported value | Rejected / no relay selection |

This separation allows the fan-control decisions to be tested independently of the ESP32 hardware.

### 4.2 Hardware Interface

The hardware module is responsible for configuring and controlling the ESP32 GPIO pins.

The three relay outputs correspond to the LOW, MEDIUM, and HIGH operating states.

The hardware interface applies the selected relay state based on the output of the fan logic module.

### 4.3 Input Processing

The four buttons correspond to the four logical fan states.

| Button | Requested State |
| :--- | :--- |
| GPIO 19 | OFF |
| GPIO 18 | LOW |
| GPIO 5 | MEDIUM |
| GPIO 17 | HIGH |

The input-monitoring logic detects the selected button and processes the requested state through the FreeRTOS application.

---

## 5. Verification and Testing

### 5.1 Native Unit Testing

The project uses native automated tests to verify the fan-control decision logic without requiring a physical ESP32 board or relay modules.

The recorded test output confirms that all five test cases passed successfully.

**Native Test Results:**

| No. | Test Case | Expected Output | Status |
| :---: | :--- | :--- | :---: |
| 1 | Fan OFF | Relay mask `0x00` | **PASS** |
| 2 | Fan LOW (33%) | Relay mask `0x01` | **PASS** |
| 3 | Fan MEDIUM (66%) | Relay mask `0x02` | **PASS** |
| 4 | Fan HIGH (100%) | Relay mask `0x04` | **PASS** |
| 5 | Invalid speed rejected | Unsupported value rejected | **PASS** |

**Test Summary:**

- Total tests: 5
- Passed: 5
- Failed: 0
- Pass rate: 100%

The native tests verify the fan decision logic and relay-mask selection. They do not verify physical relay switching or fan-motor operation.

### 5.2 ESP32 Firmware Build

The project uses GitHub Actions to automate the ESP32 firmware compilation.

Two workflows are used:

1. **Native Fan Tests** â€” executes the hardware-independent fan logic tests.
2. **ESP32 Build** â€” compiles the firmware for the ESP32 Dev Module using ESP-IDF.

The recorded successful build was associated with commit:

`35a96e26533093ed9e95443656e3d140439280e8`

GitHub Actions repository:

https://github.com/WhimsyMushroom/voice-controlled-smart-fan/actions

A successful firmware build confirms that the source code compiles for the configured ESP32 target. It does not establish that the firmware has been flashed or physically tested.

### 5.3 Hardware Evidence

The following photographs document the project prototype and the automated software test results.

**Photo 1 — Complete Hardware Setup**

![Smart Fan Prototype - Photo 1](../../docs/evidence/smart-fan-prototype-1.jpg)

*Figure 2. Smart fan prototype, first view.*

**Photo 2 — Second Hardware View**

![Smart Fan Prototype - Photo 2](../../docs/evidence/smart-fan-prototype-2.jpg)

*Figure 3. Smart fan prototype, second view.*

**Photo 3 — Native Test Results**

![Native Tests Passed](../../docs/evidence/native-tests-passed.png)

*Figure 4. Native fan logic test results.*

### 5.4 Laboratory Demonstration Video

**Video Link:**

[Watch the Smart Fan Demonstration](../../docs/evidence/smart-fan-demonstration.mp4)

The demonstration video is included in the project repository under `docs/evidence/`.

The video should be understood within the documented project scope. Software test results demonstrate the fan decision logic, and do not independently verify physical relay or fan-motor operation.

## 6. Engineering Discussion

### 6.1 Hardware-Independent Logic

One important design decision was separating the fan-control logic from the hardware-specific GPIO operations.

This allows the relay-selection logic to be tested without connecting the actual ESP32 or relay modules.

It also makes the software easier to maintain because changes to the control rules do not necessarily require changes to the hardware interface.

### 6.2 Relay Mapping

The project uses three relay outputs to represent the three non-zero operating levels.

Each supported operating level has an assigned relay mask. The OFF state uses a zero mask, ensuring that no relay output is selected.

This arrangement provides a clear and predictable mapping between the requested fan state and the relay-control logic.

### 6.3 Automated Testing

Native testing allows the project to verify its decision logic without relying on physical hardware.

The five passing tests demonstrate that all supported operating states produce their expected relay masks and that an unsupported value is rejected.

GitHub Actions also automates the test execution and ESP32 firmware build, making the verification process repeatable after repository updates.

### 6.4 Limitations

- The fan motor was not connected or physically tested during the recorded verification.
- The 33%, 66%, and 100% values are logical operating labels, not measured fan speeds.
- Native tests verify software logic rather than actual relay-module behavior.
- A successful ESP32 build does not prove successful physical operation.
- Voice control, AWS communication, and remote access are not claimed as verified by the recorded tests.

---

## 7. Conclusion

The laboratory project successfully implements the software logic for an ESP32-based smart fan relay-control system using ESP-IDF and FreeRTOS.

The system represents four operating states: OFF, LOW, MEDIUM, and HIGH. Three relay outputs are assigned to the three non-zero operating levels, while unsupported fan-speed values are rejected.

The native automated tests successfully passed all five test cases, confirming the expected relay-mask selection and validation behavior. The ESP32 firmware also compiled successfully through GitHub Actions.

The project demonstrates the importance of modular firmware design, FreeRTOS task organization, hardware-independent testing, and automated build verification.

Physical relay and fan-motor testing remain separate verification activities and should be completed before claiming that the complete hardware system has been demonstrated.

---

## Appendix A: Requirements Traceability Matrix

| Requirement | Implementation | Verification |
| :--- | :--- | :--- |
| FR-01: OFF selection | Button input and fan logic | Native Fan OFF test |
| FR-02: LOW selection | Button input and relay mapping | Native Fan LOW test |
| FR-03: MEDIUM selection | Button input and relay mapping | Native Fan MEDIUM test |
| FR-04: HIGH selection | Button input and relay mapping | Native Fan HIGH test |
| FR-05: Relay control | Hardware GPIO module | Firmware build; physical test not recorded |
| FR-06: Debouncing | 50 ms debounce configuration | Source-code implementation |
| FR-07: FreeRTOS operation | Input and control tasks | Source-code implementation |
| FR-08: Speed validation | `appfan_speed_is_valid()` | Invalid speed test |
| FR-09: Relay mapping | `appfan_relay_mask()` | Four operating-state tests |
| FR-10: Automated testing | Native test environment | Five native tests passed |
| FR-11: ESP32 build | GitHub Actions workflow | ESP32 Build workflow passed |

---

## Appendix B: Technical Defense Responses

**1. Why did you separate the fan logic from the hardware module?**

The separation allows the decision-making logic to be tested independently of the physical ESP32 GPIO hardware. It also makes the software easier to maintain.

**2. What are the four supported fan states?**

OFF (0%), LOW (33%), MEDIUM (66%), and HIGH (100%).

**3. Why are there only three relay outputs?**

The OFF state does not require an active relay output. The other three states each have one assigned relay output.

**4. What does the relay mask represent?**

It represents which relay output should be selected for a requested fan state.

**5. What happens when an unsupported speed value is requested?**

The validation logic rejects unsupported values so they are not treated as valid operating states.

**6. Why use FreeRTOS?**

FreeRTOS organizes the application into separate tasks, allowing input monitoring and fan-state control to be managed independently.

**7. What is button debouncing?**

Button debouncing prevents mechanical button transitions from being interpreted as multiple rapid presses. The project uses a configured 50 ms debounce interval.

**8. What does native testing verify?**

It verifies the hardware-independent fan logic, including supported operating states, relay-mask selection, and rejection of invalid values.

**9. Does a successful firmware build mean the hardware works?**

No. A successful build confirms that the firmware compiles for the target ESP32. Physical hardware operation requires separate testing.

**10. Were the actual fan speeds measured?**

No. The percentages are logical labels assigned to the operating states. Actual RPM or airflow measurements were not recorded.

---

## Appendix C: AI Assistance Disclosure

Throughout the completion of this laboratory activity, **ChatGPT by OpenAI** was used as an AI-assisted learning and development tool.

ChatGPT was consulted as a guide for understanding technical concepts, organizing the project structure, troubleshooting errors, reviewing implementation approaches, explaining ESP-IDF and FreeRTOS concepts, assisting with code explanations, and improving the organization and documentation of the project.

AI assistance included guidance related to FreeRTOS task organization, relay-control logic, GPIO configuration, button debouncing, hardware-independent testing, GitHub Actions, PlatformIO workflow, debugging, and technical documentation.

ChatGPT was used as a **supporting reference and learning aid**, rather than as a replacement for the student's own work and understanding. The implementation, configurations, testing, debugging, and project decisions remain the responsibility of the student. The student is responsible for reviewing and understanding the submitted code, results, interpretations, and conclusions.

**AI Tool Used:** ChatGPT (CGPT) â€” OpenAI
**Website:** https://chatgpt.com/

This disclosure is provided to maintain transparency regarding the use of AI-assisted tools during the development and documentation of this laboratory activity.
