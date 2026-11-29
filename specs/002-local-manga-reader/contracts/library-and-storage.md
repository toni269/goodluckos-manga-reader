# Library and Storage Contract

- Discover regular `.cbz` files, case-insensitively, under `HOME/manga/` and its subdirectories
  at startup. On the installed GA36, use the player home for the library even if the launcher
  process has a different HOME. Do not follow symlinked directories.
- Read regular JPEG, PNG and WebP entries in natural filename order, with digit runs sorted as
  numbers and a deterministic tie breaker. Ignore non-page entries. Treat unsupported compression,
  encryption, unreadable archives and invalid image data as clear error messages at the relevant
  action, with a route back to the library.
- Read optional `ComicInfo.xml` from the archive root. Use Series, Number, Title, Volume and the
  first valid FrontCover page reference. Missing or invalid metadata falls back to the filename
  and first readable page. A broken cover cannot prevent opening an otherwise readable chapter.
- Store `progress.json` under an absolute `XDG_DATA_HOME/manga-reader/` when set. Otherwise use
  `$HOME/.local/share/manga-reader/`, with `/home/player` as the installed GA36 home.
  Readers do not need to create or edit this file. Keep source archives read-only.
- For unreadable progress data, show a warning and preserve the original for recovery before
  creating a new document. For an unknown schema version, preserve the file and allow reading with
  in-memory progress until the user has a compatible app version.
