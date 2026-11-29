---
description: "Implementation tasks for the local manga reader"
---

# Tasks: Local Manga Reader

**Input** [Specification](spec.md), [plan](plan.md), [research](research.md), [data model](data-model.md), [contracts](contracts/), and [quickstart](quickstart.md).

**Tests** Write and run each story's acceptance tests before implementing the corresponding behavior. Record the expected failure and passing rerun under the constitution.

## Format

Each task has an ID and exact repository-relative paths. [P] identifies tasks that can run together once their prerequisites are met. [US1], [US2], and [US3] identify user stories.

## Phase 1 — Setup

- [X] T001 Verify the diagnostics baseline with the commands in `README.md` and `Makefile`. Record build, coverage, lint, and format results before changing the sample.
- [X] T002 [P] Add native dependency discovery for SDL2_image, libzip, Expat, Jansson, and libcrypto in `Makefile`, and install matching host packages in `.github/workflows/build.yml`. Keep existing test, coverage, and lint entry points working.
- [X] T003 [P] Identify the supported goodluckOS release and matching ARMv7 armhf SDK or sysroot. Verify the loader, libc, SDL2, and SDL2_ttf baseline and document versions and build inputs in `README.md` for use by `Dockerfile`.

## Phase 2 — Foundational

- [X] T004 Add reusable fixture generation and temporary HOME/XDG setup in `tests/manga/fixtures.c` and `tests/manga/fixtures.h`. Provide synthetic pages with distinguishable content, mixed codecs, tall art, small dialogue, a spread, and optional ComicInfo and broken entries.
- [X] T005 Wire `tests/manga/test_*.c` and the fixture support into `Makefile` for `make test`, coverage, lint, and formatting. Retain diagnostics checks until the replacement target and checks are ready.

## Phase 3 — User Story 1: Read a local chapter (P1, MVP)

**Goal** Launch from Puppy and read a chapter offline with the GA36 controller or Linux keyboard.

**Independent test** Open a mixed JPEG, PNG and WebP CBZ, toggle between both views, scroll to the bottom of a tall page, reverse the full-page turn direction, and return to the library.

### Tests

- [X] T006 [P] [US1] Write archive and library-input contract tests for recursive discovery, natural page order, decoding all three codecs, bounded entry reads, and unreadable content in `tests/manga/test_archive.c`.
- [X] T007 [P] [US1] Write controller and keyboard acceptance tests for viewport geometry, overlapping scroll, top reset, direction, page counter, and back navigation in `tests/manga/test_reader.c`.
- [X] T008 [P] [US1] Write package contract checks for ARM hard-float, interpreter, symbols and runtime closure, expected paths, launcher command, icon, and distributed notices in `tests/manga/check_package.sh`.
- [X] T009 [US1] Run the new tests through `Makefile` and `tests/manga/check_package.sh` and record the expected missing-behavior failures before implementing US1.

### Implementation

- [X] T010 [P] [US1] Implement bounded read-only libzip indexing, natural entry order, and JPEG/PNG/WebP signature and size checks and decoding in `src/manga/archive.c` and `src/manga/archive.h`. Implement `Page.archive entry index`, `Page.path`, `Page.supported image format`, and `Page.one-based position` per [data-model.md](data-model.md).
- [X] T011 [P] [US1] Create the reader's Puppy icon in `assets/manga-reader.png` and write the matching launcher entry in `manga-reader.puppy` according to the package contract.
- [X] T012 [US1] Implement recursive regular-CBZ discovery, empty states and a simple openable catalog in `src/manga/library.c` and `src/manga/library.h`. Implement `Chapter.library-relative file location` and `Chapter.ordered page list` per [data-model.md](data-model.md).
- [X] T013 [US1] Implement logical input and reader state in `src/manga/reader.c` and `src/manga/reader.h`, including controller/keyboard parity, right-to-left default, changeable direction, shoulder buttons, transient counter, and back navigation.
- [X] T014 [US1] Render the library, matching startup splash, error states, and full-page and fit-to-width views in `src/manga/view.c` and `src/manga/view.h`. Preserve aspect ratio, overlap vertical steps, clamp the final step, and reset scroll on page changes.
- [X] T015 [US1] Integrate startup, input, background page loading and next-page prefetch with stale-result handling and main-thread texture operations in `src/main.c`. Keep memory bounded and allow the reader to return to the library on failure.
- [X] T016 [US1] Switch the default executable and package from diagnostics to manga reader in `Makefile`, `Dockerfile`, `.github/workflows/build.yml`, `manga-reader.puppy`, and `README.md`. Package the ABI-compatible private dependency closure and update `NOTICE.md` while retaining existing license and attribution. Migrate sample files and check wiring together.
- [X] T017 [US1] Rerun `tests/manga/test_archive.c`, `tests/manga/test_reader.c`, and `tests/manga/check_package.sh` through the Make and Buildx entry points. Verify icon, splash, mixed codecs, and both views on the GA36 using `specs/002-local-manga-reader/quickstart.md`.

## Phase 4 — User Story 2: Resume and finish a chapter (P2)

**Goal** Resume in one action at the saved reading position and open the next chapter after finishing.

**Independent test** Read part of a fixture chapter, exit and rename or move its unchanged CBZ, then relaunch and verify the same page and scroll position. Visit the final page, exit and resume, then advance to finish and open the next chapter.

### Tests

- [X] T018 [P] [US2] Write storage contract tests for XDG/HOME resolution, JSON validation, atomic replacement, write errors, unknown versions, and recovery of invalid data in `tests/manga/test_progress.c`.
- [X] T019 [P] [US2] Write restart acceptance tests for recency, missing chapters, identical moves and copies, scroll and view restoration, saved-page bounds, completion, and next-chapter behavior in `tests/manga/test_resume.c`.
- [X] T020 [US2] Run both suites through `Makefile` and record expected missing-behavior failures before implementing US2.

### Implementation

- [X] T021 [P] [US2] Implement progress loading and single-writer atomic saving with recovery and error reporting in `src/manga/progress.c` and `src/manga/progress.h`. Implement `Progress document.schema version`, `Progress document.latest reading sequence`, `Progress document.chapter records`, `Progress document.view/direction preferences`, `Reading progress.chapter digest`, `Reading progress.one-based page`, `Reading progress.optional normalized vertical position`, `Reading progress.completion flag`, and `Reading progress.last-read sequence` per [data-model.md](data-model.md).
- [X] T022 [P] [US2] Implement streamed SHA-256 calculation and changed-during-read detection in `src/manga/archive.c` and `src/manga/archive.h`. Implement `Chapter.SHA-256 digest of the CBZ bytes` per [data-model.md](data-model.md).
- [X] T023 [US2] Implement the metadata and catalog primitives needed for resume and Next Chapter in `src/manga/library.c` and `src/manga/library.h`. Parse bounded root ComicInfo without external entities or DTDs. Implement `Series.exact trimmed ComicInfo series name`, `Chapter.optional series`, `Chapter.title`, `Chapter.chapter number`, `Chapter.volume`, `Chapter.cover candidate`, and `Page.zero-based cover reference` per [data-model.md](data-model.md). Use the model's ordering to select the next available chapter.
- [X] T024 [US2] Integrate background identity matching, resume selection and progress transitions in `src/main.c` and `src/manga/reader.c`. Implement `Series.persisted view` and `Series.reading direction`, standalone preferences, and `Reading progress.lifecycle` per [data-model.md](data-model.md). Save after successful display, coalesce scroll saves, flush on orderly exit, and preserve completed status on reread.
- [X] T025 [US2] Show the focused Continue Reading card with cover, chapter and page count, and display Next Chapter or return on completion in `src/manga/view.c` and `src/main.c`. Surface save errors while keeping current progress available in memory.
- [X] T026 [US2] Rerun `tests/manga/test_progress.c` and `tests/manga/test_resume.c` and exercise clean restarts and move/rename scenarios using `specs/002-local-manga-reader/quickstart.md`.

## Phase 5 — User Story 3: Browse a library by series (P3)

**Goal** Find chapters by series, number, cover, and reading status.

**Independent test** Browse chapters 2, 2.5 and 10 and a CBZ with no ComicInfo. Check numeric order, cover fallback, and badges using seeded progress.

### Tests

- [X] T027 [P] [US3] Write library-input contract tests for annotated covers, unusable metadata, cover fallback, standalone entries, and deterministic mixed-number ordering in `tests/manga/test_library.c`.
- [X] T028 [P] [US3] Write acceptance tests for series navigation, chapter title and cover display, and unread, in-progress, and finished badges in `tests/manga/test_library_ui.c`.
- [X] T029 [US3] Run both suites through `Makefile` and record expected failures for missing US3 behavior.

### Implementation

- [X] T030 [US3] Complete series grouping and standalone entries, cover validation and fallback, and deterministic chapter ordering in `src/manga/library.c` and `src/manga/library.h`. Apply `Chapter.cover candidate` and `Page.zero-based cover reference` from [data-model.md](data-model.md), sharing ordering with Next Chapter.
- [X] T031 [US3] Render series and chapter navigation with covers and reading badges in `src/manga/view.c` and `src/main.c`. Load thumbnails on demand with bounded memory and preserve access to Continue Reading.
- [X] T032 [US3] Rerun `tests/manga/test_library.c` and `tests/manga/test_library_ui.c` and verify the library fixtures with `specs/002-local-manga-reader/quickstart.md`.

## Phase 6 — Polish and cross-cutting verification

- [X] T033 [P] Reconcile native and GA36 build, installation, controls, and verification instructions in `README.md` and `specs/002-local-manga-reader/quickstart.md` with the delivered workflow.
- [X] T034 [P] Run the full host build, tests, coverage, lint and formatting through `Makefile` and the armhf build and package checks through `Dockerfile` and `.github/workflows/build.yml`. Record any checks that could not run.
- [X] T035 Run and record the physical GA36 reading, resume, and smooth-scrolling checks in `specs/002-local-manga-reader/quickstart.md`. SC-003 passed 10 out of 10 trials and SC-005 passed on goodluckOS 0.0.1. SC-001 and SC-002 were unmeasured and the SC-004 reader trial was skipped. Include these results in the merge request and file an issue for any readability problem observed.

## Dependencies and execution order

**Setup → Foundation → US1 → US2 → US3 → Final verification.**

US2 builds on the reader and basic library from US1. Its metadata primitives support Next Chapter before US3 adds complete series browsing. US3 reads the progress state delivered by US2. Each story has its own acceptance fixtures and checkpoint.

Run the numbered tests for a story before implementation. Run the story checkpoint before handing shared files to the next story. The package task T016 depends on the firmware baseline in T003 and the executable, launcher and icon from US1.

## Parallel execution examples

- **US1** — T006–T008 can be written together. After T009, T010 and T011 edit independent paths.
- **US2** — T018 and T019 can be written together. After T020, T021 and T022 can proceed together.
- **US3** — T027 and T028 can be written together. T031 integrates after T030.
- **Final phase** — T033 and T034 can run together after US3. T035 uses the package verified by T034 and the instructions verified by T033.

## Implementation strategy

Deliver US1 as the first runnable MVP. Validate the Puppy launch and full chapter reading on
hardware. Add US2 for automatic resume and completion, then US3 for series browsing. Keep each
increment independently demonstrable and preserve the earlier acceptance checks.

## Phase 7: Convergence

- [X] T036 CRITICAL: Explicitly classify `.cbz` fixtures as binary in `.editorconfig` and `.gitattributes` and align `scripts/check-format.py` so editor rules and repository checks preserve their bytes per Constitution VI (contradicts).
- [X] T037 CRITICAL: Add app-level tests for keyboard/controller library navigation and focused Continue Reading, including cover layout, reading badges, and a restart with an unfinished fit-to-width chapter. Run the tests through `Makefile` and record the verification in `specs/002-local-manga-reader/quickstart.md` per Constitution IV, T019, T028, US2/AC1 and US3/AC3 (partial).
- [X] T038 Write regression tests for rapid same-direction and reversed scroll input. In `src/main.c` and `src/manga/reader.c`, compute each new target from the visible offset, clamp at both edges, and persist the last accepted destination per FR-014 and US1/AC6 (partial).
- [X] T039 Add a corrupt-only CBZ fixture and verify that Next Chapter skips it while other chapters remain usable. In `src/manga/library.c` and `src/main.c`, determine availability using a decodable page and preserve bounded, responsive indexing and error recovery per FR-008, FR-009 and the unreadable-chapter edge case (partial).
- [X] T040 Add a restart check for the saved language and initialize the localized window title and splash from the saved preference in `src/main.c` per FR-010 and US3/AC4 (partial).
