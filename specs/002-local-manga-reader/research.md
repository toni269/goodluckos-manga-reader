# Research: Local Manga Reader

## Archive access and chapter identity

- **Decision** — Use libzip in read-only mode. Read indexed entries into bounded memory and
  never extract archive members to disk. Compute SHA-256 over the entire CBZ with OpenSSL EVP,
  streaming the bytes. Use the digest as the chapter key even when copies have different paths.
- **Rationale** — Indexed reads support page turns and cover lookups. A whole-file digest makes the
  byte-identical rename and copy guarantees independent of filenames and metadata. Schedule hashing
  outside the SDL event loop and prioritize matching saved chapters for startup resume. Recheck a
  file's size and modification time around indexing and hashing and discard results if it changes.
- **Alternatives considered** — A pathname key loses progress after a rename. A series-and-number
  key conflates editions. Sequential ZIP readers increase the work needed for arbitrary page jumps.
- **Sources** — [libzip indexed reads](https://libzip.org/documentation/zip_fopen/) and
  [OpenSSL EVP digests](https://docs.openssl.org/3.0/man3/EVP_DigestInit/).

## Images and viewport

- **Decision** — Use SDL2_image with JPEG, PNG and WebP enabled. Verify matching image headers and
  dimensions before full decode. Keep decoded data bounded, prioritize the requested page, and
  prefetch the immediately previous and next pages. Retain the outgoing page through the short
  crossfade, then discard pages outside the adjacent cache.
  Upload textures and render on the SDL thread.
- **Rationale** — Both views need the same page content. Background loading keeps input responsive.
  Bound entry sizes, dimensions and allocation totals across decoding, thumbnails and rendering.
  Size down uploads to the renderer's texture limits while retaining the 640-pixel reading width.
- **Alternatives considered** — Loading a whole chapter into memory scales with page count.
  Separate codec-specific rendering paths duplicate viewport behavior.
- **Source** — [SDL2_image initialization and codec flags](https://wiki.libsdl.org/SDL2_image/IMG_Init).

## Metadata, progress and recovery

- **Decision** — Parse bounded root-level ComicInfo XML with Expat and reject DTDs and external
  entities. Read the agreed fields, then apply fallback rules. Use Jansson for versioned progress
  JSON. Save through a sibling temporary file, flush and sync before rename, and sync the directory
  where supported. Use one writer and serialize updates.
- **Rationale** — The two file formats serve different lifecycles. Atomic replacement protects
  against partial writes. A persisted sequence orders recent reads without requiring a reliable
  clock. Save after successful page changes and completion, coalesce scrolling writes, and flush
  on orderly exit. Surface a save error while keeping unsaved in-memory progress available.
- **Alternatives considered** — Rewriting CBZ metadata would modify imported content. SQLite adds
  a storage layer outside the agreed JSON contract.
- **Sources** — [ComicInfo 2.0](https://anansi-project.github.io/docs/comicinfo/schemas/v2.0),
  [Expat](https://libexpat.github.io/doc/api/latest/), [Jansson](https://jansson.readthedocs.io/en/latest/),
  and the [XDG base directory specification](https://specifications.freedesktop.org/basedir/latest/).

## ARMv7 packaging and input

- **Decision** — Retain the Make and Buildx entry points. Pin the supported firmware release and
  check its loader, libc, SDL2 and SDL2_ttf ABI against the generated package. Use firmware copies
  only where verified. Build reader dependencies and their transitive closure for that ABI, using
  the matching goodluckOS Buildroot SDK where needed. Install non-firmware shared libraries in
  the app's private `lib/` directory and resolve them through a launcher-local search path.
- **Rationale** — A Debian armhf build or a successful QEMU test alone cannot establish firmware
  compatibility. The package check must cover interpreter, ARM hard-float attributes, library
  closure and required symbols. The GA36 smoke test must launch through Puppy and decode all
  three formats. Preserve the repository's controller mapping and validate logical actions on
  both input devices.
- **Alternatives considered** — Relying on those libraries merely because they are installed in
  the build container leaves the exported package incomplete. A firmware-wide library install
  would couple an app update to a system update.
- **Sources** — [goodluckOS build and SDK workflow](https://github.com/CodeZombie/goodluckOS/blob/main/BUILD.md)
  and [firmware configuration](https://github.com/CodeZombie/goodluckOS/blob/main/rootfs/configs/goodluck_defconfig).
