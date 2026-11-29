# Feature Specification: Local Manga Reader

**Feature Branch**: `002-local-manga-reader`
**Created**: 2026-11-28
**Status**: Draft
**Input**: A local manga reader for goodluckOS with cover art, chapter metadata, comfortable
handheld controls, and automatic reading progress.

## Clarifications

### Session 2026-11-28

- Q: What happens to progress when a CBZ is moved or renamed within the library? → A: Preserve the saved page and completion status when the file contents are identical.
- Q: Where does the reader resume in fit-to-width view? → A: Restore the saved vertical position on the last page.

- Q: Which page image formats must the first release support inside a CBZ? → A: JPEG (JPG), PNG, and WebP.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read a local chapter (Priority: P1)

As a reader, I want to copy a chapter to my GA36 by USB, open it from Puppy, and read it with the
controller, including pages with small lettering.

**Why this priority**: Reading a complete chapter comfortably is the core experience.

**Independent Test**: Copy a CBZ with small dialogue and a double-page spread, open it from Puppy,
and read it through to the end. Repeat the reader actions with a keyboard on desktop Linux.

**Acceptance Scenarios**:

1. **Given** an installed reader and a valid CBZ in `HOME/manga/`, **when** I open the reader from
   Puppy, **then** the menu entry shows the app icon and a matching splash transitions automatically
   to the library. I can select the chapter with the D-pad and open it with A.
2. **Given** a portrait page with small dialogue, **when** I press A in the reader, **then** the
   image fits the screen width and I can use Up and Down to reveal consecutive, overlapping parts
   of the page. Pressing A again shows the entire page.
3. **Given** a chapter open in either view, **when** I press L1 or R1, **then** I move back or forward
   one page respectively. The page counter appears briefly. B returns me to the library.
4. **Given** a series using the manga reading direction, **when** I press Left in either reading
   view, **then** I advance, keep my current view and start at the top of the new page. Right
   goes to the preceding page. Changing the series direction reverses these actions.
5. **Given** a CBZ containing JPEG, PNG, and WebP pages, **when** I read the chapter, **then** each
   page displays in its expected order. The supplied test chapter uses a large, high-contrast
   page number and format label on every page, legible in full-page view at 640 × 480.
6. **Given** a page in full-page view, **when** I press Down, **then** it fits the screen width
   and shows the top of the page. Pressing Down again scrolls one overlapping step with a
   short, smooth animation. Pressing Up or Down again while moving continues from the
   visible position without jumping. At the top and bottom, an extra press toward the edge
   keeps the current page and its position. A horizontal page turn still works while the
   animation is running.
7. **Given** I open a chapter in a new app session, **when** the first page appears, **then**
   the controls legend is visible. Pressing Y hides it and pressing Y again restores it.
8. **Given** a page with readable neighbors, **when** I move to the next page and then back,
   **then** each turn crossfades briefly without a blank frame. If a neighboring page is still
   loading, the current page stays visible until the new page is ready.

### User Story 2 - Resume and finish a chapter (Priority: P2)

As a returning reader, I want to pick up where I left off and go straight to the next chapter
when I finish.

**Why this priority**: Resuming quickly makes the app suitable for short reading sessions.

**Independent Test**: Read part of the first of two chapters, quit, relaunch, resume, and finish it.

**Acceptance Scenarios**:

1. **Given** I stopped on page 8 of 22, **when** I relaunch the app, **then** the highlighted
   Continue Reading entry shows the cover, series, chapter and page 8 of 22. Pressing A opens
   page 8 in the view last selected for that series. If I stopped midway down the page in
   fit-to-width view and resume in that view, the same part of the page is visible.
2. **Given** I reached the last page and then left the reader, **when** I return, **then** the
   chapter is still in progress and opens on that last page.
3. **Given** I am on the last page, **when** I advance again, **then** the chapter is marked
   finished. If the series has a later chapter in the library, I can choose Next Chapter and
   open it at its saved page or, if unread, its first page. On the completion screen, the
   forward direction on the D-pad opens that chapter. The backward direction or B returns
   to the last page in the same view and preserves finished status. Changing the series
   direction reverses the horizontal actions on this screen.
4. **Given** a chapter with saved progress, **when** I move or rename its unchanged CBZ within
   the library and reopen the app, **then** the chapter retains its saved page and reading status.

### User Story 3 - Browse a library by series (Priority: P3)

As a reader with several chapters, I want to find the right one using series names, chapter
numbers, covers and reading status.

**Why this priority**: A readable library makes USB imports easy to browse as the collection grows.

**Independent Test**: Open a library containing chapters numbered 2, 2.5 and 10 with metadata,
alongside a CBZ with images only.

**Acceptance Scenarios**:

1. **Given** chapters with ComicInfo metadata, **when** I browse their series, **then** the chapters
   appear in numeric order with their titles, covers and unread, in-progress or finished labels.
2. **Given** a CBZ without usable metadata, **when** I browse the library, **then** its filename
   identifies it and its first readable page serves as the cover.
3. **Given** a cover is shown beside the library, **when** I move focus between chapter rows
   and Continue Reading, **then** the cover stays in its own area and never overlaps or clips
   the focus highlight, titles, or reading status.
4. **Given** the library is in English, **when** I press Start, **then** the interface switches
   to Spanish and stays in Spanish after relaunch. Pressing Start again restores English.

### Edge Cases

- An empty library tells the reader where to copy CBZ files. The app can still be exited.
- An unreadable archive or a page that cannot be displayed shows an error and allows the reader to
  return to the library. Other chapters can still be opened.
- Missing or invalid cover metadata falls back to the first readable page. If the chapter has no
  readable page, it cannot be opened.
- An unavailable chapter is skipped when choosing a Continue Reading entry. If the saved page is
  outside the current page range, resume on the last available page.
- When no later chapter is available, finishing the chapter offers a return to the last page.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** The app MUST open from Puppy on the GA36 with an identifiable icon and a matching
  startup splash that clears automatically. The reader MUST support the GA36 controller at
  640 × 480 and equivalent keyboard actions on desktop Linux.
- **FR-002** The app MUST discover local CBZ files in `HOME/manga/` and its subfolders when opened
  and display each chapter's JPEG (JPG), PNG, and WebP pages in natural filename order.
- **FR-003** The app MUST use available `ComicInfo.xml` series, chapter number, title, volume and
  cover metadata. It MUST group chapters by series, sort numeric chapter numbers including
  fractional numbers, and use the filename and first readable image where titles or covers are
  missing. Chapters without a series appear as standalone entries.
- **FR-004** The reader MUST offer full-page and fit-to-width views, switched with A. Fit-to-width
  MUST let the user reach the entire image using overlapping vertical steps when the image extends
  below the screen. Down in full-page view MUST enter fit-to-width at the top without scrolling
  past the beginning. The view MUST start at the top when entering a different page.
- **FR-005** The reader MUST let L1 and R1 go back and forward in either view, support directional
  page turns with Left and Right in both reading views, and return to the library with B from a
  page. Reading direction MUST be changeable per series and default to right-to-left. The
  page counter MUST clear automatically after a page turn. The controls legend MUST start
  visible in each app session, reflect the current view, and toggle with Y or F1 on desktop.
  Hiding it MUST leave the reading area available for the page.
- **FR-006** The app MUST automatically record the last successfully displayed page and completion
  status for each chapter, save the vertical position when scrolling in fit-to-width view,
  persist the last selected view and reading direction per series, and
  restore the saved state after closing and reopening the app. When resuming a chapter saved in
  fit-to-width view in that same view, the app MUST restore the saved vertical position. The
  saved reading progress MUST follow a byte-identical CBZ moved or renamed within the library.
  Identical copies share the same chapter progress.
- **FR-007** The app MUST show a focused Continue Reading entry above the library when an unfinished
  chapter with saved progress is available. It MUST show the most recently read eligible chapter,
  with cover, series when known, chapter and page count, and resume it with one press of A.
- **FR-008** The library MUST show unread, in-progress and finished states. Advancing past the last
  page MUST mark the chapter finished and offer the next available chapter in that series when
  there is one. From the completion screen, the forward D-pad direction MUST open the next
  available chapter when present. The backward direction or B MUST return to the last page
  and preserve its finished status. Both D-pad actions follow the series reading direction.
  A finished chapter MUST remain available to reopen from the library.
- **FR-009** Reading progress MUST be stored independently of the CBZ files. Copying or reading a
  chapter MUST leave its contents intact. The app MUST show actionable empty-library and
  unreadable-content messages and allow the user to return to the library after an error.
- **FR-010** The interface MUST support English and Spanish. Start in the library MUST toggle
  the language and preserve the user's choice after restart. F2 is the desktop equivalent.
  Library labels, reader controls, statuses and messages MUST use the selected language.
  Imported titles and page images retain their original content.
- **FR-011** The library cover preview MUST occupy a separate area from the focus highlight
  and row content, including when Continue Reading is selected.
- **FR-012** The supplied three-page CBZ test chapter MUST use one page of each supported
  format and show a legible, high-contrast format label and page number at 640 × 480 in
  full-page view.
- **FR-013** While reading, the app MUST preload the immediately previous and next pages
  when available. On a successful page turn, the old page MUST fade out as the new page
  fades in. The current page MUST remain visible while the destination is loading, including
  when preloading has yet to finish. If the destination fails to load, keep the current page
  visible and show an error with a way to return to the library.
- **FR-014** Each vertical step in fit-to-width view MUST slide to the next overlapping
  position, moving up to 128 pixels of the 480-pixel reading area over 300 ms
  and slowing as it settles. Further vertical input during the slide MUST start
  from the position visible at that moment. Scrolling MUST stop at the page edges and MUST
  leave horizontal page turns available during the animation. Resuming the chapter after
  leaving mid-scroll MUST restore the destination of the last accepted step.
- **FR-015** Both reading views MUST use smooth image scaling so thin strokes and dialogue
  outlines look less jagged when a high-resolution page is reduced to the display. The
  renderer MUST preserve page proportions and the imported images.

### Key Entities *(include if feature involves data)*

- **Series** — Named group of chapters with a preferred view and reading direction.
- **Chapter** — A local CBZ with an optional series, number, volume and title, an ordered set of
  pages, and a cover selected from those pages.
- **Reading progress** — A record for a chapter with the last page opened, vertical position in fit-to-width view when
  applicable, completion status and last reading activity. An unread chapter has no saved reading activity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** A reader can open the first page of a USB-imported chapter within 30 seconds of
  selecting the app in Puppy on a GA36 with a test library of 20 valid chapters.
- **SC-002** On the GA36, at least 19 of 20 consecutive page turns show the next page within one
  second on a test chapter of at least 21 pages containing portrait pages and a double-page spread.
  None of these turns shows a blank frame between successfully displayed pages.
- **SC-003** In 10 out of 10 close-and-reopen trials with an available unfinished chapter, one
  press of A from the library resumes the expected chapter and page.
- **SC-004** At least four of five test readers can read a sample with small dialogue and reach
  the bottom of a fit-to-width page without help. At least four of five rate the reading
  controls as comfortable or very comfortable on a five-point scale.
- **SC-005** On the GA36, ten consecutive fit-to-width scroll inputs on a tall page show
  intermediate positions before settling, including when direction changes during a step.
  At either vertical edge, an additional press toward that edge keeps the same page.

## Assumptions

- The first release is offline and single-reader. Online catalogs, Komga server sync, extra zoom
  levels and screen rotation are outside this release.
- Readers typically copy one CBZ per chapter over USB. ComicInfo metadata is optional.
- At launch the library reflects the files currently present. Progress persistence is required
  across restarts, including after an unchanged archive is moved or renamed within the library.
- The agreed storage convention is an app-managed `progress.json` under
  `$XDG_DATA_HOME/manga-reader/`, defaulting to `/home/player/.local/share/manga-reader/` on the
  GA36. Its chapter progress follows the Komga concepts of page and completed status.
- Performance and usability thresholds are initial targets for validation on a physical GA36.
