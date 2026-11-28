# Diagnostics UI Contract

The 640 × 480 logical splash shows **GA36 Device Diagnostics** with a legible title and
a mark matching the supplied Puppy icon. Display it before starting collection, then present
the first category automatically when ready. Exit remains available during collection.

| Action | GA36-MB | Desktop |
| --- | --- | --- |
| Previous or next category | D-pad or either analog stick Left or Right | Left or Right |
| Scroll visible category | D-pad or either analog stick Up or Down | Up or Down |
| Save current snapshot as TXT | X | F2 |
| Exit | B | Escape or window close |

Start in Device and system. Order the remaining categories as Processor and memory, Display,
Storage, Power and temperature, and Peripherals. Clamp at the first and last category and
reset scroll to the top when changing category. Clamp scrolling to the rendered content.
Keep the active category and controls visible while scrolling. Wrap labels and values to fit
the content width, including paths with no break opportunities. Scroll through wrapped lines
so every character is reachable even when one value exceeds the viewport height.

Show units next to values as applicable. Show **Unavailable** for a failed reading and
**None detected** only for successful empty discovery. Show numeric zero with its normal units.
The view continues to accept navigation and exit when individual data sources fail.

Saving writes a new UTF-8 `diagnostics-*.txt` file in the user's HOME directory.
A standard GA36 installation writes to `/home/player`. The report contains the same
six categories and values as the view. Display the filename on success and an error
when saving fails.
