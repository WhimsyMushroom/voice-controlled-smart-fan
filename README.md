Voice-Controlled Smart Fan — ESP32 Relay-Control System
Project Overview
The Voice-Controlled Smart Fan project is an ESP32-based fan-control prototype. Its current verified firmware scope is the control of three relay outputs to represent four operating states: OFF, LOW, MEDIUM, and HIGH.

The firmware uses FreeRTOS tasks to separate input monitoring and fan-state control. The relay-selection logic is kept independent of physical hardware so it can be tested natively without connecting the ESP32 or relay modules.
Scope note: The current verified work covers relay-control logic, native software tests, and an ESP32 firmware build. The fan motor itself is not connected or physically tested. LOW, MEDIUM, and HIGH are logical operating labels represented by relay outputs; they are not measured motor speeds. Do not describe voice control, AWS connectivity, or remote operation as completed unless those functions have been separately integrated and demonstrated.

Project Information
Item	Details
Microcontroller	ESP32-WROOM / ESP32 Dev Module
Framework	ESP-IDF
RTOS	FreeRTOS
Language	C
Build environment	PlatformIO
Automated verification	GitHub Actions
Repository	voice-controlled-smart-fan
Main branch	main


Student: [Enter your name]
Course / Section: [Enter course and section]
Institution: [Enter institution]
Instructor: [Enter instructor]
Date: [Enter submission date]
Objectives
- Develop an ESP32-based relay-control application.
- Represent OFF, LOW, MEDIUM, and HIGH using three relay outputs.
- Use FreeRTOS tasks to organize the control application.
- Reject unsupported fan-speed values.
- Separate hardware-independent fan logic from hardware-specific GPIO control.
- Verify the fan logic through native automated tests.
- Verify that the ESP32 firmware compiles through GitHub Actions.
Features and Current Scope
- Four logical fan states: OFF, LOW (33%), MEDIUM (66%), and HIGH (100%).
- Three relay-control outputs.
- FreeRTOS-based application structure.
- Button input handling with debounce.
- Hardware-independent relay-mask decision logic.
- Native unit tests that run without physical hardware.
- GitHub Actions workflows for native tests and ESP32 firmware compilation.
The labels 33%, 66%, and 100% identify the project's selected logical levels. They do not represent measured airflow, RPM, or electrical power.
Hardware Configuration
The target board is an ESP32-WROOM / ESP32 Dev Module. The project configuration uses the PlatformIO esp32dev environment with the ESP-IDF framework.
GPIO Assignment
Function	ESP32 GPIO
OFF button	19
LOW / 33% button	18
MEDIUM / 66% button	5
HIGH / 100% button	17
Output enable (OE)	27
Relay output 1	32
Relay output 2	33
Relay output 3	25


The relay logic configured in the project is active-HIGH (RELAY_ON_LEVEL = 1, RELAY_OFF_LEVEL = 0). Confirm the actual relay board's input requirements and wiring before connecting hardware. This documentation does not replace the relay module's datasheet or safe electrical installation practices.
Operating States and Relay Mapping
The control logic represents four states with three relay outputs.
Selected state	Logical value	Relay mask	Meaning
OFF	0%	0x00	All relay outputs off
LOW	33%	0x01	Relay output 1 selected
MEDIUM	66%	0x02	Relay output 2 selected
HIGH	100%	0x04	Relay output 3 selected


Only the corresponding relay output is selected for each non-zero state. Unsupported values are rejected by the validation logic and must not activate a relay.
Software Architecture
The project separates the hardware interface from the fan decision logic.
```mermaid
flowchart TD
    A[Button inputs] --> B[FreeRTOS input monitoring]
    B --> C[Fan-state control]
    C --> D[Fan logic validation]
    D --> E[Relay mask selection]
    E --> F[Hardware GPIO interface]
    F --> G[Three relay outputs]
```
Main Software Areas
File / module	Responsibility
src/main.c	Application entry point and task setup
lib/hw/app_hw.c / app_hw.h	Hardware GPIO and button/relay interface
lib/hw/fan_logic.c / fan_logic.h	Hardware-independent speed validation and relay-mask logic
lib/wifi/app_wifi.c / app_wifi.h	Wi-Fi module
lib/aws/app_aws.c / app_aws.h	AWS-related module


The Wi-Fi and AWS source files are part of the project structure. Their presence alone does not establish that cloud connectivity or remote control has been successfully tested.
FreeRTOS Operation
The application uses FreeRTOS rather than a single blocking loop. Input monitoring and control work are organized as tasks, with task communication used to pass requested fan states to the control logic.

The button assignments are:
- GPIO 19: OFF
- GPIO 18: LOW (33%)
- GPIO 5: MEDIUM (66%)
- GPIO 17: HIGH (100%)
A debounce interval of 50 ms is configured for button handling.
Add or revise the task names, priorities, queue details, and timing values here if the final source code changes. Do not claim a specific task priority or queue configuration unless it is present in the submitted firmware.

Testing and Verification
The project has two GitHub Actions workflows:
1. Native Fan Tests — compiles and runs the hardware-independent fan logic tests on the native environment.
2. ESP32 Build — compiles the firmware for the esp32dev target using ESP-IDF.
Native Test Results
The latest recorded successful run reported:
Test case	Result
Fan OFF	PASS
Fan LOW (33%)	PASS
Fan MEDIUM (66%)	PASS
Fan HIGH (100%)	PASS
Invalid speed rejected	PASS
Total	5 passed, 0 failed


The native tests verify the decision logic. They do not prove that the physical relay modules, wiring, fan motor, or buttons operate correctly.
ESP32 Build
The ESP32 Build GitHub Actions workflow completed successfully for the recorded main commit. A successful build confirms compilation for the configured target; it is not a physical hardware test.
- Repository Actions page: View GitHub Actions
- Recorded commit: 35a96e26533093ed9e95443656e3d140439280e8
Check the Actions page for the latest run before final submission, as workflow results can change with later commits.
Evidence

### Prototype Photos

**Prototype – Photo 1**

![Smart Fan Prototype 1](docs/evidence/smart-fan-prototype-1.jpg)

**Prototype – Photo 2**

![Smart Fan Prototype 2](docs/evidence/smart-fan-prototype-2.jpg)

### Native Test Results

![Native Tests Passed](docs/evidence/native-tests-passed.png)

### Demonstration Video

[Watch the Smart Fan Demonstration](docs/evidence/smart-fan-demonstration.mp4)

The video is stored in the repository under `docs/evidence/`.
Limitations
- The fan motor is not connected or physically tested in the currently documented scope.
- The four fan levels are represented by relay-selection logic; actual fan RPM and airflow have not been measured.
- Native tests verify software decision logic only.
- A successful GitHub Actions firmware build verifies compilation, not physical operation.
- Voice control, AWS communication, and remote access should be reported as completed only if they are integrated and demonstrated in a separate verified test.
Future Improvements
- Complete and document physical relay testing with the intended hardware.
- Connect and test a compatible fan load using an appropriately designed and safely isolated electrical interface.
- Measure actual fan speed or airflow for each operating level.
- Complete and verify the intended voice-control and cloud communication features.
- Add hardware-in-the-loop tests and record their results.
Repository
Source code and workflow history:
https://github.com/WhimsyMushroom/voice-controlled-smart-fan
AI Tool Used
ChatGPT (CGPT), developed by OpenAI, was used as an AI assistance tool during the development and documentation of this project. It assisted with code explanations, troubleshooting, organizing the project structure, and preparing the README and laboratory report. All implementations and test results were reviewed against the actual project files and GitHub Actions results.
