# Validation Quickstart: Local Manga Reader

Run this guide after implementation. Use a desktop Linux checkout and a GA36-MB with the
supported goodluckOS firmware. Install the native dependencies documented in the updated README,
Docker Buildx with ARMv7 execution support, and the repository's configured formatter.

## Desktop

From the repository root, run:

```sh
make all
make test
make coverage
make lint
make format-check
mkdir -p /tmp/ga36-manga-test/manga
env -u XDG_DATA_HOME HOME=/tmp/ga36-manga-test ./build/manga-reader
```

First confirm the empty-library message. Quit, copy the test CBZ files into
`/tmp/ga36-manga-test/manga/`, and rerun the last command. Use fixture chapters numbered 2, 2.5
and 10, an archive without ComicInfo, an unreadable archive, and one chapter containing mixed
JPEG, PNG and WebP pages, small lettering and a double-page spread. Compare displayed titles,
covers and ordering with the fixture inputs.

Using the [control mapping](contracts/controls-and-package.md), open the mixed chapter, toggle
fit-to-width and reach the bottom of a tall page. Stop partway down another page, exit, move or
rename the CBZ within the library, and relaunch. One Enter press should restore the page and its
scroll position. Open the last page, quit and check the in-progress status. Then advance past
that page and confirm the finished status and Next Chapter action.

## GA36

```sh
docker buildx build --platform linux/arm/v7 --target out --output type=local,dest=dist .
make check-package PACKAGE_DIR=dist
```

Copy the exported payload including its hidden directories to the console's HOME partition as
described in the README. Copy the fixtures to `HOME/manga/`. Open the reader through Puppy and
check the launcher icon and matching splash. The splash stays visible for at least 1.2 seconds
and the reader then opens the library automatically once it is ready. Repeat the desktop reading
and resume checks using the controller and open at least one page of each supported codec.
For the mixed-codec check, copy `tests/manga/fixtures/Manga Reader Test.cbz`. It contains
JPEG, WebP, and PNG pages in that order. Use the portrait JPEG to check fit-to-width scrolling.

From a middle page, turn forwards and backwards and check for the short crossfade and
absence of blank frames. Try an uncached turn and verify that the current page remains
visible during loading.

For SC-003, exit on an unfinished chapter, reopen Manga Reader from Puppy, select
Continue Reading, and verify that the chapter and position are restored. Repeat for
ten trials in total. Record the result and the firmware version in the merge request
alongside the SC-005 result below.

Record the launch and page-turn timing criteria (SC-001 and SC-002) as unmeasured and
the five-reader trial (SC-004) as skipped. If text or artwork is hard to read, file an
issue with the chapter, page, reading view, and firmware version so the problem can
be reproduced.


## Verification recorded for the first implementation

- Desktop Linux passed build, tests, coverage execution, lint and formatting. The six test
  executables cover the mixed-codec archive, logical controls, library model and presentation,
  durable progress and resume selection. The diagnostics baseline passed before migration.
- In the running desktop executable, injected keyboard events opened a synthetic series,
  scrolled in fit-to-width view, and saved the position. After a rename and relaunch, one
  Enter press reopened the chapter. Advancing displayed all three page formats, marked the
  chapter finished and opened the next chapter.
- The ARMv7 Buildx export passed the package check. The goodluckOS 0.1.0 A23 panel 1 image
  provided the loader and firmware libraries for emulated ELF resolution. All six test
  executables passed on emulated ARMv7. The mixed-codec archive also passed under QEMU with
  the firmware loader and packaged libraries. The firmware SDL2 build has no dummy video
  driver, so emulation cannot verify the full Puppy and screen workflow.
- T017 passed on the physical GA36. The user confirmed the launcher icon, splash, JPEG, WebP,
  PNG, full-page view, and fit-to-width view. After the icon and splash update, the ARMv7
  Buildx build, Make test suites, and exported package check passed.
- SC-003 passed on the physical GA36. The user confirmed that Continue Reading restored
  the reading position after reopening Manga Reader in all 10 trials.
- The physical GA36 reported goodluckOS 0.0.1 and kernel 7.2.9-dirty in
  `diagnostics-19700401-120914-00.txt`.

## Smooth scrolling

With fit-to-width active on a tall page, press Down once away from either edge. The page
moves by 128 pixels over 300 ms. Press Down and then Up before the move settles.
Check that the image changes direction from its visible position. Repeat at both page edges,
then turn horizontally mid-scroll. Exit during a step and verify that Continue Reading opens
at the last requested position. Record the ten-step result against SC-005.

SC-005 passed on the physical GA36. The user confirmed that the ten-step scroll trial
worked correctly with the 128-pixel step.


## Fine detail on the GA36

Open a high-resolution page with diagonal ink strokes and small lettering. Inspect it
in full-page and fit-to-width views. Check that strokes look smooth during scrolling and
that the page keeps its original proportions when switching views.

## Convergence verification

- The new SDL application suite uses keyboard and controller actions to test library navigation,
  reading badges, the focused Continue Reading card and its cover, and restoring fit-to-width
  position after reopening progress.
- The regression checks for repeated scroll input, skipping a CBZ with no decodable pages, and
  starting in the saved language each failed before their corresponding fix and passed afterward.
- All seven suites, the Linux build, coverage and lint passed in Docker. The coverage run reported
  83.03% of measured lines. Clang-format 19 and the repository text-format check passed.
- Docker Buildx exported a fresh ARMv7 package and `make check-package PACKAGE_DIR=dist` passed.
  The updated executable was installed over MTP and verified byte for byte after remounting.
  The user confirmed that Manga Reader launched on the physical GA36 with goodluckOS 0.0.1.
  The earlier SC-003 and SC-005 trials used the preceding build.
