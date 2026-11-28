# Implementation Plan — GA36 Device Diagnostics

**Feature** `001-device-diagnostics` | **Date** 2026-11-28 | **Spec** [spec.md](spec.md)

Plan generated on Git branch `main`. Use a feature branch and merge request for implementation.

## Summary

Build an installable GA36 Device Diagnostics sample that opens from Puppy, shows a matching
startup splash and presents six categories of read-only device readings collected at launch.
Keep the template reusable and distribute the armhf executable, launcher and icon together.

## Technical Context

| Topic | Plan |
| --- | --- |
| Language | C11 |
| Runtime | Existing SDL2, SDL2_ttf and system font lookup. SDL and Linux interfaces for probes |
| Storage | In-memory snapshot for the app session |
| Testing | Fixture-based host acceptance tests, SDL input and layout tests, package checks, and GA36 smoke test |
| Target | 32-bit ARMv7 hard-float goodluckOS with 640 × 480 logical rendering. Debian or Ubuntu for desktop validation |
| Performance | First diagnostics screen within 10 seconds of selection in Puppy. Present splash before collection and reserve time for first draw by bounding collection |
| Constraints | Offline, ordinary app permissions, read-only device probes, keyboard and GA36-MB controller support |
| Scope | Six diagnostic categories and one downloadable package |

## Constitution Check

| Principle | Before research | After design |
| --- | --- | --- |
| I. Reusable App Template | Pass | Use small probe and presentation modules as a documented SDL/Linux integration. Update README customization, build and installation instructions |
| II. Compatibility | Pass | Retain the armhf toolchain, SDL libraries and controller mapping. Verify both input modes and 640 × 480 on target |
| III. Build and Launcher | Pass | Align Makefile, Docker output, Actions, launcher and README with one payload. Check icon and automatic splash transition on GA36 |
| IV. Test First | Pass | Require acceptance tests to fail for missing behavior before implementation. Run those tests and applicable existing checks afterward |
| V. Licensing | Pass | Keep the AGPL and Mediabox attribution. Use original artwork and review NOTICE for component and license changes |
| VI. Lint and Formatting | Pass for design | Current checkout lacks the complete validation workflow. Deliver versioned shared format-on-save/binary rules and applicable lint checks as implementation prerequisites, with matching local and CI commands |
| VII. Organization | Pass | Keep probes, UI and tests discoverable by responsibility. Update documentation and affected build paths |
| VIII. Readability | Pass | Use descriptive names and document source-specific parsing, fallback and unit rules near the code |
| Development and branch workflow | Pass for design | Version and document hooks for post-commit and successful pulls, including up-to-date pulls. Run tests with coverage and lint independently. Configure required merge checks for test/coverage, lint, formatting and armhf package verification against the current target, and verify branch protection before merge |

## Implementation Sequence

1. Establish test, lint, formatting and package-check entry points. Write the acceptance cases
   before their production behavior and record the expected failures.
2. Implement injectable, read-only probes and the snapshot with explicit availability states.
3. Integrate the splash, wrapped category view, scroll and exit actions with the existing SDL
   lifecycle. Bound startup collection so optional reads cannot hold the first view indefinitely.
4. Stage and check the single armhf payload in Buildx and Actions. Update README and preserve
   attribution. Run host checks and record the maintainer's on-device results before merge.

## Project Structure

```text
specs/001-device-diagnostics/
├── plan.md
├── research.md
├── data-model.md
├── contracts/
│   ├── diagnostics-ui.md
│   └── package.md
└── quickstart.md
```

```text
src/
├── main.c                  # SDL lifecycle and splash-to-view transition
└── diagnostics/           # Snapshot, Linux probes and view/input
tests/
└── diagnostics/           # Fixtures, host acceptance checks and package verification
assets/
└── device-diagnostics.png
device-diagnostics.puppy
Makefile
Dockerfile
.github/workflows/build.yml
README.md
```

## Traceability

| Requirement | Design and verification |
| --- | --- |
| FR-001, FR-007, SC-001, SC-004 | Package and UI contracts, package check and timed GA36 smoke test |
| FR-002, FR-003, SC-003 | Data model, probe sources and fixture tests |
| FR-004, FR-005, SC-002 | UI contract, desktop navigation checks and GA36 controller test |
| FR-006 | Read-only probe design, offline smoke test and fixture write checks |
