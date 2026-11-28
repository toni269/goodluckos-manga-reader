# Feature Specification: GA36 Device Diagnostics

**Feature Branch**: Pending

**Created**: 2026-11-28

**Status**: Draft

**Input**: “We are going to build a testing image, the image will show all the info of the device.”

## Clarifications

### Session 2026-11-28

- Q: What should the GA36 testing image contain? → A: An installable diagnostics app package with the ARMv7 executable, Puppy launcher, and icon.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Inspect device information (Priority: P1)

As a GA36 tester, I want to open a diagnostics app from the goodluckOS menu and inspect the device's
hardware and system information on screen so I can verify what the device reports.

**Why this priority**: Viewing the device information is the purpose of the test build.

**Independent Test**: Install the test build on a GA36, launch it from the menu, and navigate through
each diagnostic category using the controller. Compare displayed values with known device values.

**Acceptance Scenarios**

1. **Given** the test build is installed, **when** the tester opens the menu, **then** the app
   appears with a representative icon. Selecting it shows the startup splash screen, then opens
   the diagnostics view automatically when the app is ready.
2. **Given** the device exposes diagnostic readings, **when** the tester browses the view,
   **then** each required field shows its reported value with a label and units where applicable.
3. **Given** more rows exist than fit on screen, **when** the tester navigates with the controller,
   **then** they can reach and read every row and exit to the menu without a keyboard.

### User Story 2 - Continue when readings are unavailable (Priority: P2)

As a tester, I want unavailable readings identified clearly so I can distinguish missing device
information from a valid zero reading and continue examining the device.

**Why this priority**: A device may expose only some of the requested readings.

**Independent Test**: Open the view with selected readings missing, unreadable, or invalid and verify
that other readings remain accessible.

**Acceptance Scenarios**

1. **Given** a temperature reading is unavailable and another field reports zero, **when** the view
   opens, **then** it labels the temperature as unavailable and displays zero for the valid field.
2. **Given** a storage device or controller is absent, **when** the tester opens its category,
   **then** the view distinguishes an empty list from an unavailable reading and remains navigable.

### Edge Cases

- Long device names and mount paths remain readable in full within the 640 × 480 interface.
- Storage and peripheral lists may contain zero, one, or many entries.
- A failed reading leaves the other categories and the exit action usable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** The GA36 test build MUST supply a single downloadable package containing the app,
  matching goodluckOS launcher, and representative icon. The installed launcher MUST open the app
  from the goodluckOS menu and display the supplied icon. The package MUST include any assets
  needed for the startup splash screen.
- **FR-002** The app MUST show the following device information where reported.

  | Category | Required fields |
  | --- | --- |
  | Device and system | Device model, goodluckOS version, system kernel version, processor architecture, and uptime |
  | Processor and memory | Processor model, core count, total memory, and available memory |
  | Display | Screen resolution |
  | Storage | Detected storage devices and mounted locations, with total and available space for each mounted filesystem |
  | Power and temperature | Battery level, charging state, and available temperature readings |
  | Peripherals | Detected controllers and other connected peripherals reported by the device |

- **FR-003** The app MUST label unavailable, unreadable, or invalid readings as unavailable. It
  MUST distinguish valid zero values and successful empty device lists from unavailable readings.
- **FR-004** The 640 × 480 diagnostics view MUST make every field and its full value reachable
  using the GA36 controller and MUST provide a controller action to exit to the menu.
- **FR-005** The app MUST support keyboard navigation and exit for desktop testing.
- **FR-006** Diagnostics MUST work offline and MUST leave device settings and existing user files
  unchanged. A new report is written only when explicitly requested.
- **FR-007** At launch, the app MUST show a splash screen with a legible app name at 640 × 480
  and a visual identity that matches the Puppy icon. It MUST switch to the diagnostics view as
  soon as the app is ready, without user input.

- **FR-008** The app MUST let the tester explicitly save the displayed snapshot as a plain-text
  report with all six categories, full values, units and availability states. The app MUST show
  the saved filename or an error. Each save MUST preserve existing reports.

### Key Entities *(include if feature involves data)*

- **Diagnostic reading** — A labeled device or system value with a category, availability status,
  and units where applicable.
- **Detected device** — An entry in a storage or peripheral list with a reported name and
  any applicable mount and capacity information.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** On the GA36, the tester can launch the installed app from the menu and reach the first
  diagnostics screen within 10 seconds of selecting it.
- **SC-002** The tester can reach all six categories and exit using only the controller, with every
  required field showing a reported value, a successful empty list, or an unavailable status.
- **SC-003** In acceptance tests with known inputs, every displayed reading matches its expected value
  and units. Every missing, unreadable, or invalid reading shows its unavailable status.
- **SC-004** In an on-device smoke test, the intended icon appears beside the app entry and the
  tester sees the splash screen transition automatically to the diagnostics view, can inspect
  device information, and can return to the menu.

## Assumptions

- The tester installs the app package on an existing goodluckOS installation.
- The six categories define the initial scope of “all the info of the device.” Access is limited to
  diagnostic information available to the app during normal use.
- Readings describe the device at launch. Live monitoring and in-app history are outside this scope.
- The maintainer will perform the on-device smoke test. Acceptance tests are written and confirmed
  to fail for missing behavior before feature implementation begins.
