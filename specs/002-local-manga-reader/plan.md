# Implementation Plan: Local Manga Reader

**Branch** `002-local-manga-reader`
**Date** 2026-11-28
**Spec** [Local Manga Reader](spec.md)

## Summary

Turn the diagnostics sample into a goodluckOS manga reader with a local CBZ library, full-page
and fit-to-width views, and one-button resume. Reuse the template's SDL startup, input,
rendering and packaging patterns. Index archives without extracting them to disk, decode pages
on demand, and persist progress independently of the library.

## Technical Context

- **Language and platform** — C11 and POSIX on desktop Linux and goodluckOS ARMv7 hard-float,
  with SDL2 and SDL2_ttf for a 640 × 480 interface.
- **Dependencies** — libzip, SDL2_image with JPEG, PNG and WebP, Expat, Jansson and OpenSSL
  libcrypto. See [research](research.md) for runtime provisioning and verification.
- **Storage** — `HOME/manga/` for input and an XDG data directory for versioned `progress.json`.
- **Testing** — Existing Make targets, generated fixture archives and temporary home directories,
  deterministic input and viewport checks, ARM package inspection and physical GA36 validation.
- **Performance** — Open the first chapter within 30 seconds in a 20-chapter library and display
  at least 19 of 20 consecutive page turns within one second on the GA36. Bound memory use and
  measure both targets on the device.
- **Scope** — One offline reader, local files, controller and keyboard parity. The visual design
  prioritizes the page, with a brief counter and covers in the library.

## Constitution Check

| Gate | Before research | After design |
| --- | --- | --- |
| Feature branch from develop | Pass. The branch was created from `origin/develop`. | Pass. Planning stayed on that branch. |
| Reusable template and attribution | Pass. Reuse the sample's platform patterns and preserve customization guidance. | Pass. The design retains AGPL and Mediabox attribution and requires notices for redistributed dependencies. |
| Platform and launcher | Pass. Target ARMv7 hard-float and support both input methods. | Pass at design level. The package contract covers the icon, splash, launcher paths, firmware ABI and codec checks. Device results are pending. |
| Test first and release verification | Pass. Acceptance tests precede implementation. | Pass at design level. The quickstart covers Linux and GA36. CI retains tests, coverage, lint, format and package verification. |
| Organization and readability | Pass. Use feature modules and colocated tests by feature. | Pass. Preserve shared editor rules, hook behavior and suite entry points. Update the README for layout, build and installation changes. |

## Project Structure

### Documentation (this feature)

- [Specification](spec.md)
- [Research](research.md)
- [Data model](data-model.md)
- [Library, controls and packaging contracts](contracts/)
- [Validation quickstart](quickstart.md)

### Source Code (repository root)

```text
src/
├── main.c
└── manga/
    ├── archive.c / archive.h
    ├── library.c / library.h
    ├── progress.c / progress.h
    ├── reader.c / reader.h
    └── view.c / view.h
tests/
└── manga/
    ├── test_*.c
    └── check_package.sh
assets/
└── manga-reader.png
manga-reader.puppy
```

Keep application startup and the event loop in `src/main.c`. Replace the diagnostics sample with
the reader and migrate the default build, test wiring and release packaging together. Update
`Makefile`, `Dockerfile`, `.github/workflows/build.yml`, launcher, README and NOTICE in the same
implementation slice when their references change. Keep `make`, `make coverage`, `make lint`,
`make format-check` and `make check-package` as entry points.

## Implementation Sequencing

1. Define fixture-driven archive, metadata, input and viewport acceptance checks before
   replacing the sample. Confirm the new checks fail for missing behavior.
2. Deliver the launch-to-reading flow on Linux and in the ARMv7 package. Verify mixed image
   formats, both viewport modes and package startup on hardware.
3. Add progress, resume and chapter completion with restart, rename and scroll-position tests.
4. Complete series browsing, cover fallbacks and reading-state presentation. Run the full
   workflow and physical-device usability and timing checks.
