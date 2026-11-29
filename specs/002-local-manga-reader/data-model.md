# Data Model: Local Manga Reader

| Entity | Fields and constraints |
| --- | --- |
| Series | Exact, trimmed ComicInfo series name as the grouping key. One persisted view and reading direction per series. Standalone chapters use their chapter key for preferences. |
| Chapter | SHA-256 digest of the CBZ bytes, library-relative file location, optional series, title, chapter number and volume, an ordered page list and a cover candidate. Byte-identical copies share progress and may share one library entry. |
| Page | Archive entry index and path, supported image format, and one-based position in natural filename order. Cover metadata uses a zero-based image reference into that ordered list. |
| Reading progress | Chapter digest, one-based page, optional normalized vertical position in the range 0–1, completion flag and last-read sequence. An absent record means unread. |
| Progress document | Schema version, latest reading sequence, chapter records keyed by digest and view/direction preferences keyed by series or standalone chapter. Stored under the app's XDG data directory. |

Keep chapter number as text for presentation. Sort parseable numbers numerically, including decimal
numbers, then sort remaining labels naturally. Break ties deterministically by volume, title and
library-relative path. Next Chapter follows the same order within a series.

Normalize vertical position against the scrollable height. Clamp it to the actual viewport on
resume. Start at the top when entering a different page. If a saved page exceeds the current
page count, use the last page and reset its vertical position.

A successfully displayed page moves an unread chapter to in progress. Advancing past the last
page moves it to finished. Opening a finished chapter again preserves its finished status.
Continue Reading selects the most recent available unfinished chapter. Missing archives retain
their records, so copying an identical file back restores its progress.
