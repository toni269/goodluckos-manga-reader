# Quickstart — GA36 Device Diagnostics

Run these checks after the corresponding build and test entry points are implemented.
On Debian or Ubuntu, install `build-essential`, `pkg-config`, `libsdl2-dev`,
`libsdl2-ttf-dev`, `fonts-dejavu-core`, and the lint and formatting tools documented in README.
For the package check, use Docker Buildx with ARMv7 execution support and `binutils`.

## Host acceptance and desktop smoke test

From the repository root:

```sh
make test
make coverage
make lint
make format-check
make
./build/device-diagnostics
```

Before implementing behavior, run the relevant acceptance checks and record their expected
failures. After implementation, require the tests to pass and report coverage. Exercise fixtures
with known values and units, valid zero, missing/unreadable/invalid sources, successful empty
lists, mixed availability, multiple devices and mounts, and long UTF-8 values. Simulate a slow
probe and confirm readiness within the startup budget and exit during collection. Check that
the probe inputs receive no writes. The launch fixture or capture must show splash presentation
before diagnostics presentation.

On desktop, use the arrow keys to visit all six categories and read the end of a long wrapped
value. Use Escape to exit. Compare the display field with the host's current display mode and
the remaining reported values with their respective sources. See [UI behavior](contracts/diagnostics-ui.md)
and the [data model](data-model.md) for expected states.

## Build and check the ARMv7 package

```sh
docker buildx build --platform linux/arm/v7 --target out --output type=local,dest=dist .
make check-package PACKAGE_DIR=dist
readelf -h -A dist/ports/device-diagnostics/device-diagnostics
```

Expect ELF32, ARM and the hard-float calling convention. Run the package check on the extracted
Actions artifact too. Confirm the launcher, icon, executable and notices match the
[package contract](contracts/package.md).

## GA36 smoke test

1. Extract the verified payload into an existing goodluckOS installation's HOME tree, including
   `.local`. On the device, ensure the executable is runnable with
   `chmod +x /home/player/ports/device-diagnostics/device-diagnostics`.
2. Reopen Puppy and find **GA36 Device Diagnostics** under **System**. Confirm its icon appears.
   With networking unavailable, select it and time the launch. Expect the branded splash and then
   the first diagnostics screen within 10 seconds of selection, without pressing a button.
3. With only the GA36 controller, reach every category, scroll to the full values and press B to
   return to Puppy. Compare reported values with read-only device sources where available.
   Verify the runtime firmware version against the installed image. Check that missing or
   unreadable data is labeled unavailable and distinguishable from a successful empty list.
4. Record the device model, firmware build, artifact revision, launch time, input and icon
   results, and any readings or checks that could not be verified. Confirm app execution leaves
   device settings and user files unchanged.

## TXT report

Press F2 on desktop or X on the GA36 after the readings appear. Check the filename shown
on the screen and open the report from HOME. Compare its six categories and units with
the view and save again to verify that the earlier report is preserved.
