# Voice-Controlled Smart Fan – ESP32 Relay Control System

## 1. Project Overview

The Voice-Controlled Smart Fan project is an ESP32-based relay-control system designed to demonstrate how different operating levels can be selected and represented through relay outputs.

The ESP32 serves as the main controller. It receives input commands and activates the corresponding relay output according to the selected operating level.

**Important:** This project currently uses relay outputs to verify the control logic. An actual fan motor is not connected or operated by the system. LOW, MEDIUM, and HIGH represent relay-control states rather than measured fan speeds.

## 2. Project Objectives

The project aims to:

- Use an ESP32 as the main controller.
- Demonstrate control of three relay outputs.
- Provide four selectable operating states: OFF, LOW, MEDIUM, and HIGH.
- Activate the correct relay for each selected state.
- Ensure that only the intended relay is activated at a time.
- Reject unsupported operating values.
- Verify the relay-selection logic through native software testing.

## 3. Hardware Configuration

| Component | ESP32 GPIO |
|---|---:|
| OFF Button | GPIO 19 |
| LOW Button (33%) | GPIO 18 |
| MEDIUM Button (66%) | GPIO 5 |
| HIGH Button (100%) | GPIO 17 |
| Output Enable (OE) | GPIO 27 |
| Relay 1 | GPIO 32 |
| Relay 2 | GPIO 33 |
| Relay 3 | GPIO 25 |

### Relay Configuration

The project uses three relay channels from two 2-channel relay modules.

The relay outputs use active-HIGH logic:

- HIGH (1): Relay activated.
- LOW (0): Relay deactivated.

## 4. Operating States and Relay Mapping

| Operating State | Assigned Level | Relay 1 | Relay 2 | Relay 3 |
|---|---:|---|---|---|
| OFF | 0% | OFF | OFF | OFF |
| LOW | 33% | ON | OFF | OFF |
| MEDIUM | 66% | OFF | ON | OFF |
| HIGH | 100% | OFF | OFF | ON |

Only one relay should be activated at a time. Selecting OFF deactivates all three relay outputs.

The percentages are assigned control levels used to demonstrate the relay-selection logic. They are not actual measurements of motor speed.

## 5. System Operation

The system follows this general process:

1. The ESP32 initializes the GPIO pins used for the buttons, output enable, and relay channels.
2. The controller receives an operating-state selection.
3. The selected value is checked against the supported settings.
4. The ESP32 activates the relay assigned to that setting.
5. The other relay outputs remain deactivated.
6. The current operating state can be checked through the hardware-control functions.

Unsupported values are rejected. For example, a 50% command is invalid because it is not one of the four supported settings. The previous valid state is maintained.

## 6. Software Structure

| File | Purpose |
|---|---|
| `src/main.c` | Main application entry point |
| `lib/hw/app_hw.c` | GPIO initialization and relay-control implementation |
| `lib/hw/app_hw.h` | Hardware pin definitions and function declarations |
| `lib/wifi/app_wifi.c` | Wi-Fi module implementation |
| `lib/wifi/app_wifi.h` | Wi-Fi function declarations |
| `lib/aws/app_aws.c` | AWS module implementation |
| `lib/aws/app_aws.h` | AWS function declarations |

The project uses a modular structure to separate hardware, Wi-Fi, and AWS-related functions.

The presence of Wi-Fi and AWS modules in the project structure does not, by itself, establish that remote or voice control is fully operational.

## 7. Native Hardware Logic Testing

The project includes native C tests that verify the relay-control logic without requiring a physical ESP32 board or connected relay modules.

The tests use mock GPIO and FreeRTOS functions to simulate hardware behavior.

### Test Coverage

| No. | Test Case | Expected Result |
|---:|---|---|
| 1 | Fan OFF (0%) | State is 0%; all relay outputs are OFF. |
| 2 | Fan LOW (33%) | State is 33%; only Relay 1 is ON. |
| 3 | Fan MEDIUM (66%) | State is 66%; only Relay 2 is ON. |
| 4 | Fan HIGH (100%) | State is 100%; only Relay 3 is ON. |
| 5 | Invalid Speed (50%) | The invalid value is rejected, and the previous valid state is maintained. |

### Test Statistics

The native test program automatically calculates and displays:

- Total number of test cases
- Number of passed tests
- Number of failed tests
- Overall pass rate

**Pass Rate = (Passed Tests / Total Tests) × 100**

There are currently five defined test cases.

### Test Results

Record the actual results after running the native test program or checking the latest successful GitHub Actions workflow.

| Metric | Result |
|---|---:|
| Total Tests | 5 |
| Passed Tests | To be recorded |
| Failed Tests | To be recorded |
| Pass Rate | To be recorded |

## 8. Automated Testing with GitHub Actions

The project includes a GitHub Actions workflow located at:

`.github/workflows/native-tests.yml`

The workflow automatically:

1. Checks out the repository.
2. Compiles the native C test program using GCC.
3. Runs the compiled test executable.
4. Reports whether the test execution succeeds or fails.

The workflow runs when changes are pushed to the repository or when a pull request is created.

To view the results:

1. Open the project repository on GitHub.
2. Select the Actions tab.
3. Open the latest Native Fan Tests workflow.
4. Check the compilation and test execution results.

## 9. Testing Limitations

The native tests verify the software's operating-state handling and relay-selection logic using simulated GPIO outputs.

They do not independently verify:

- Physical relay-module operation
- Actual fan motor operation or performance
- Electrical wiring and connections
- Voice-command recognition
- Wi-Fi connectivity
- AWS connectivity or remote-control functionality

These require separate physical hardware or integration testing.

## 10. Expected Project Outcome

The expected outcome is an ESP32-based relay-control system that represents four operating levels through three relay outputs.

The system demonstrates the correct selection of relay outputs, ensures that unsupported values are rejected, and provides native software tests and automated test execution for verifying the control logic.

The project currently focuses on **ESP32 relay-control verification**, not the operation or performance of an actual fan motor.
