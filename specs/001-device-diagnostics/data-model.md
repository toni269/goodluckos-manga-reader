# Data Model — GA36 Device Diagnostics

## Diagnostic snapshot

One immutable in-memory snapshot per launch. It owns ordered categories, readings and lists.
Startup progresses from splash to collection to published snapshot. At the collection deadline,
publish completed readings and mark unfinished data unavailable, then discard any late results.
Release the snapshot on exit.

## Diagnostic reading

A reading has a stable field key, category, display label, status (`available` or `unavailable`),
typed value when available, and units where applicable. An unavailable reading can retain a
diagnostic reason internally (missing, denied, invalid, failed or timed out).

| Category | Fields and validation |
| --- | --- |
| Device and system | Nonempty reported device model, goodluckOS version, kernel release and machine architecture. Uptime is finite and nonnegative, displayed as elapsed time |
| Processor and memory | Nonempty CPU model, positive online logical core count, and nonnegative total and available memory, displayed in MiB from reported KiB |
| Display | Positive physical width and height in pixels |
| Storage | Block device list and mount list. Each mount has its full decoded path and total and available capacity in bytes, displayed in an explicitly labeled binary unit |
| Power and temperature | Charge level in 0–100%, reported charging state, and labeled finite temperature readings in °C. Each field can fail independently |
| Peripherals | Controllers and other reported peripherals, grouped with independent availability for each source |

Strip source delimiters as appropriate and treat blank required text, malformed numeric tokens and
overflow as unavailable. Preserve numeric zero and valid negative temperatures. Treat missing
`MemAvailable` as unavailable. Do not substitute `MemFree`. Validate filesystem size
multiplication before converting to display units.

## Detected device and mount

Each detected device has a source-scoped identity, kind (block device, controller or other
peripheral) and reported name. A mount stores its mount ID, source, filesystem type, decoded
location and two independent capacity readings. Link mounts to block devices by major/minor
where available. A device may have zero or many mounts, and mounts without an associated block
device retain their rows.

A list has one of four states. Successful discovery with no entries is **None detected**.
Successful discovery with entries shows its rows. Discovery with usable entries and a failed
source shows the rows and identifies the unavailable portion. If discovery cannot establish
whether the list is empty, show **Unavailable**. A per-entry failure preserves the device or
mount and marks the affected field unavailable. Sensor readings retain source identity and label
so duplicate labels do not overwrite one another.

## Snapshot representation

The snapshot owns an ordered array of readings. Category and inventory kind group
the rows for presentation. A field key identifies a reading within its source. Numeric
readings carry a typed value and source units alongside the rendered value shared by the
screen and TXT report. Inventory entries carry a source-scoped identifier. Mount rows
share the mount ID and, when available, the block device resolved from its major/minor
number. Sensor readings use the source attribute path independently of their display label.
