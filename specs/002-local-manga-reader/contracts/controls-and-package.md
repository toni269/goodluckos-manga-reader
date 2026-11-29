# Controls and Package Contract

| Action | GA36 controller | Desktop keyboard |
| --- | --- | --- |
| Move focus or scroll in fit-to-width | D-pad | Arrow keys |
| Fit to width from the top in full-page view | Down | Down |
| Open selected item or toggle reading view | A | Enter |
| Previous or next page in either view | L1 / R1 | Page Up / Page Down |
| Turn pages in either view | Left / Right | Left / Right |
| Open reading settings for direction | X | Tab |
| Show or hide the reading legend | Y | F1 |
| Switch interface language in the library | Start | F2 |
| Return or exit from library | B | Esc |

Left advances by default in both views. Changing the series direction swaps the horizontal
actions. L1 always goes back and R1 always advances. Fit-to-width steps overlap and the last step
reaches the bottom. Changing pages shows a transient page count. Opening the library after relaunch
focuses Continue Reading when eligible. Advancing past the final page offers Next Chapter or a
return to the last page. B returns to the last page while preserving the finished status.
The reading legend starts visible and Y hides it for an unobstructed page. The library can
switch between English and Spanish and retains the selected language across launches.

The ARMv7 armhf payload installs a launcher at
`.local/share/applications/manga-reader.puppy` and the app under `ports/manga-reader/`. The
launcher's command resolves to the installed entry point and its icon resolves to a bundled image.
The startup splash shares the icon's visual identity and transitions when the initial view is ready.
The payload includes private runtime libraries needed beyond the supported firmware baseline and
their required notices. Installation verification starts the app through Puppy and opens a mixed
JPEG, PNG and WebP chapter with the physical controller.
