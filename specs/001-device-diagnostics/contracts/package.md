# ARMv7 Package Contract

The local Buildx export and the downloadable Actions artifact `device-diagnostics-armhf`
contain the same layout relative to `/home/player`.

| Path | Required content |
| --- | --- |
| `ports/device-diagnostics/device-diagnostics` | Executable 32-bit ARMv7 hard-float ELF |
| `ports/device-diagnostics/icon.png` | Original PNG icon matching the splash |
| `.local/share/applications/device-diagnostics.puppy` | Puppy launcher entry |
| `ports/device-diagnostics/LICENSE` and `ports/device-diagnostics/NOTICE.md` | License and attribution |

The `[ENTRY]` fields are `NAME=GA36 Device Diagnostics`, `CATEGORY=System`, a short description,
`COMMAND=/home/player/ports/device-diagnostics/device-diagnostics`,
`ICON=/home/player/ports/device-diagnostics/icon.png`, and `TERMINAL=0`.
The splash mark is rendered from the executable. Resolve the font through the existing template
lookup. Verify the device provides SDL2, SDL2_ttf, a working dynamic loader and a usable font.

The artifact uploader must include the hidden `.local` subtree explicitly and fail on a
missing payload. Verify the staged and downloaded file trees, the ELF architecture and float
ABI, the PNG and absolute launcher paths, and document restoring the executable bit after
download when required. Test the installed entry through Puppy.
