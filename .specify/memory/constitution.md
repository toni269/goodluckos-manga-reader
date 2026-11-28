# goodluckOS App Template Constitution

## Core Principles

### I. Reusable App Template

The repository MUST provide a minimal starting point for building goodluckOS apps. Changes to the
base MUST support a common app development need or demonstrate a documented platform integration.
The README MUST explain how to customize, rename, build, and install an app derived from the template.

### II. goodluckOS Compatibility

The template MUST support goodluckOS on ARMv7. The sample MUST render at 640 × 480 and support the
documented actions with both keyboard and the GA36-MB controller. Changes that introduce runtime
dependencies MUST identify how those dependencies will be available on the target device.

### III. Build and Launcher Consistency

The Makefile, Dockerfile, GitHub Actions workflow, `.puppy` launcher, and installation instructions
MUST agree on the executable name and its location wherever each is referenced. The launcher command
MUST resolve to the installed executable. Any change to these names or paths MUST update all affected
references together so a new app can be built and opened from the goodluckOS menu.

Every app MUST ship with an icon that represents its purpose or identity. The icon MUST be
included in the app package and displayed alongside the app entry in the goodluckOS menu.
Installation verification MUST confirm that the intended icon appears.

Every app MUST show a startup splash screen that identifies the app and matches its Puppy launcher
icon's visual identity. The splash screen MUST use a simple layout with a legible app name at
640 × 480. It MUST transition automatically to the main screen as soon as the app is ready.
Launch verification MUST confirm that the splash screen appears and clears without user input.

### IV. Test First and Verify the Workflow

For each feature, developers MUST write tests for its acceptance criteria before implementing it.
They MUST run those tests and confirm they fail because the behavior is missing. After implementation,
the new tests and all applicable existing tests MUST pass before the feature is merged.

Changes to the sample MUST be checked through the documented Linux build and run commands. Changes
to the target build or launcher MUST be checked against the ARMv7 build and the documented install
and launch steps. For input or display changes, verification MUST cover the affected controls or
screen behavior. If a check cannot be run, the review MUST record which check remains unverified
and why.

### V. Preserve Licensing and Attribution

The template MUST retain GNU AGPL v3.0-or-later licensing and Mediabox attribution in `LICENSE`
and `NOTICE.md`. Reuse instructions MUST tell developers to retain those files. Changes to bundled
or runtime components MUST update `NOTICE.md` when they change the component or license information.

### VI. Mandatory Linting and Formatting

The repository MUST version shared formatting rules that cover every project file type. Each text
file save MUST trigger formatting using those rules. Use a format-aware formatter where available
and shared editor rules for other text files. The configuration MUST explicitly identify binary
files and preserve their bytes. The repository MUST define lint rules for file types with an
applicable linter. CI MUST check lint and formatting with the shared configuration and both checks
MUST pass before merge.

### VII. File Organization

Source files MUST be grouped by feature or responsibility, with code shared by multiple features
in clearly named modules. Tests MUST be easy to locate by the feature or module they cover.
New files MUST follow the documented directory layout. Changes to that layout MUST update the
repository documentation and any affected build or packaging paths in the same change.

### VIII. Readable Code and Comments

Code MUST use descriptive names and straightforward control flow so a maintainer can follow
what it does. Where difficult logic is necessary, developers MUST place concise comments beside
it that explain the reasoning, relevant constraints, or assumptions. Changes to that logic MUST
update any affected comments in the same change.

## Platform Constraints

The base uses C11, SDL2, and SDL2_ttf. The native development entry point is `make`. The target build
produces an ARMv7 hard-float executable using Docker Buildx. The GitHub Actions workflow packages
the executable and its matching `.puppy` launcher together in one downloadable artifact. The
documented goodluckOS install places the executable under
`/home/player/ports/` and the `.puppy` launcher under `/home/player/.local/share/applications/`.

### GA36 Development Reference

For new goodluckOS apps on the GA36, a straightforward starting point is C or C++ with SDL2,
compiled for 32-bit ARM Linux (armhf). The supplied development notes cite Puppy and Mediabox
as examples of that approach and Kennel as an example using C++20 and SDL3.

| Technology | Use |
| --- | --- |
| C or C++ | Implement application logic. C++17 provides `std::filesystem` for browsing directories and inspecting files. |
| SDL2 or SDL3 | Draw the 640 × 480 interface, read the directional pad and buttons, and handle audio as needed. The KMSDRM backend configured by goodluckOS supports rendering directly without a desktop environment. |
| SDL2_ttf and SDL2_image | Render text and load images. The development notes list Puppy as an example using both libraries. |
| Linux `/proc` and `/sys` | Read diagnostic data such as mounts, battery status, temperature, and detected devices. |
| SQLite | Store history, progress, or favorites when the app needs persistence. SQLite can be built into the executable. |
| Buildroot and a cross-compiler | Build from Ubuntu with goodluckOS headers and libraries for the GA36. Docker can provide the build environment. |
| `.puppy` launcher | Register the app name, category, and launch command in the Puppy menu. |

For a diagnostics app or file manager, consider C++17 with SDL2 and SDL2_ttf. A diagnostics app
could read Linux system data and export a text report. A file manager could use `std::filesystem`
to browse directories and copy or move files. Consider SQLite when the diagnostics app needs to
store and compare reports.

Use a keyboard to test the interface on Ubuntu. For testing on the GA36, follow the repository
README to build the armhf executable, install it with its `.puppy` launcher, and open it from the
goodluckOS menu.

## Development Workflow

Feature specifications MUST identify the template capability being changed and how a developer can
verify it. Implementation plans MUST identify affected platform, build, packaging, and licensing
requirements. Feature tasks MUST place testing before implementation. Before merging, reviewers MUST
check the change against the applicable principles, confirm the feature tests failed before
implementation and passed afterward, and record verification results or outstanding checks.
The README MUST document how to enable format-on-save and run the same lint and formatting checks
locally that CI runs. Changes to setup, customization, or install steps MUST update the README
in the same change.

The repository MUST version Git hooks and document how to enable them. After each successful
local commit or pull, the configured Git workflow MUST automatically run the test suite with
coverage enabled and run the repository linters. The checks MUST run after pulls that merge,
rebase, fast-forward, or leave the branch up to date. The workflow MUST report test and lint
results and report coverage or explain why it could not be collected. If one check fails,
the workflow MUST still attempt the others.

Each commit MUST contain one cohesive change that can be reviewed on its own. Group related
tasks and files that serve the same purpose, including associated tests or documentation.
A single task or file may warrant its own commit when it delivers a complete, meaningful change.
Keep unrelated changes in separate commits.

Every commit message MUST have a subject that identifies the specific change and the affected
behavior or area. The commit body MUST explain the reason when the subject leaves the reason unclear.

Every merge request description MUST explain what changed, why it changed, and how it was verified.
It MUST report verification results and identify any checks that could not be run. Where applicable,
it MUST link the relevant issue or specification and describe any compatibility or migration impact.

### Branch Validation

Before starting work on a specification, developers MUST create a dedicated feature branch
from `develop`. Specification, planning, and implementation work MUST proceed on that feature
branch while the specification is in progress. For an active specification started from another
base, developers MUST carry its existing changes to a feature branch created from `develop`
before resuming work.

The repository MUST route changes to its default branch through merge requests. Before merging,
required CI checks MUST pass for the proposed change against the current target branch. CI MUST
run the test suite with coverage reporting, lint checks, and formatting checks. CI MUST build the
ARMv7 executable, package it with the matching `.puppy` launcher, and verify that both files are
present and the launcher's `COMMAND` matches the documented installation path for the executable.
The build and package verification MUST pass as a required merge check. Updates to the source or
target branch MUST trigger fresh
validation before merge. The repository MUST protect the default branch against direct pushes
and merges with missing or failing required checks.

## Governance

This constitution governs changes to the template. Amendments MUST explain the reason for the change,
identify affected principles and workflows, and receive maintainer approval before merging. An
amendment that changes an existing workflow MUST describe how users or maintainers can migrate.
Reviewers MUST check each proposed change against the current constitution.

Use semantic versioning for amendments. Increment MAJOR for incompatible removals or redefinitions,
MINOR for new principles or materially expanded requirements, and PATCH for changes that preserve
the meaning of existing requirements. Preserve the ratification date and update the last amended date
for each amendment. Remove the temporary Sync Impact Report before committing the constitution.

**Version**: 1.12.0 | **Ratified**: 2026-11-28 | **Last Amended**: 2026-11-28
