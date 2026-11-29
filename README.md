# Manga Reader for goodluckOS

Read local CBZ manga on the GA36 or Linux. Copy one CBZ per chapter to `HOME/manga/`.
The reader opens JPEG, PNG and WebP pages and uses ComicInfo metadata to group chapters by
series and choose covers. Continue Reading restores the last page and the scroll position
in fit-to-width view. Progress is saved separately in
`$XDG_DATA_HOME/manga-reader/progress.json` or `~/.local/share/manga-reader/progress.json`.

## Build and run on Linux

```sh
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev \
  libzip-dev libexpat1-dev libjansson-dev libssl-dev fonts-dejavu-core
make
./build/manga-reader
```

Use arrows to navigate, Enter to open or toggle the reading view, Page Up and Page Down to turn
pages, Tab to change direction and Escape to go back. F1 toggles the reading legend and F2
switches the library language between English and Spanish. Set `APP_FONT` to override the system font.

## Manga reader firmware baseline

The reader targets goodluckOS [0.1.0](https://github.com/CodeZombie/goodluckOS/releases/tag/0.1.0).
The A23 panel 1 release image contains the ARMv7 hard-float loader
`/lib/ld-linux-armhf.so.3`, Buildroot glibc 2.44, SDL2 2.32.10, SDL2_ttf 2.24.0, and
SDL2_image 2.8.12. These versions were inspected from the Linux partition of
`goodluck_base_a23_panel1.zip`. The Debian Bookworm ARMv7 build packages its reader
dependencies in the app's private `lib/` directory. The package uses firmware SDL2, SDL2_ttf,
and the system ELF loader and libc. `make check-package` checks the ELF format, private library
closure, glibc symbol versions, launcher paths and packaged notices.
The remaining codec and hardware checks are described in the
[reader quickstart](specs/002-local-manga-reader/quickstart.md).

## Build and install on the GA36

Download the `manga-reader-armhf` artifact from the **build-manga-reader** workflow, or run:

```sh
docker buildx build --platform linux/arm/v7 --target out --output type=local,dest=dist .
make check-package PACKAGE_DIR=dist
```

Copy the payload into the device HOME, including the hidden `.local` tree. If the transfer
does not preserve executable permissions, run
`chmod +x /home/player/ports/manga-reader/manga-reader` on the console. Reopen Puppy and select
**Manga Reader** under **Books**. Use A to open a chapter or toggle the view, the D-pad
to move or scroll, L1/R1 to turn pages, X to change direction and B to go back. Press Y to
show or hide the reading legend, which starts visible. Press Down in full-page view to
fit the page to the screen width from the top. Subsequent presses scroll the page. Left and Right turn pages in either view. From the completion screen, B or the backward direction on the D-pad returns to the last page. The forward direction
opens the next chapter when available. In the library, Start switches the interface between English and Spanish
and saves the language choice.

## Derive another app

Start from `src/main.c` for SDL startup and controller input. Keep feature code and tests in
matching directories under `src/` and `tests/`. When renaming an app, update its Make target,
Docker payload, CI artifact, launcher, icon, and install instructions together. Preserve
`LICENSE` and `NOTICE.md`.

## Contribute and test changes

Follow the [project constitution](.specify/memory/constitution.md) for test-first development,
format-on-save, linting, branch validation, and cohesive commits. Write documentation in English.

Use a branch and open a merge request explaining what changed, why, and how you verified it.
For device tests, record the device model, goodluckOS version, build or commit, and the result.
For bugs, include reproduction steps, expected behavior, and actual behavior. For build failures,
include the relevant Actions log excerpt.

Enable EditorConfig format-on-save in your editor and configure clang-format 19 for C with the
repository's shared style. Install `clang-format-19` or set `CLANG_FORMAT` to its path. Run
`make lint` and `make format-check` locally before submitting changes.

Enable the versioned commit hook and checked pull command:

```sh
git config core.hooksPath .githooks
git config alias.pull-checked '!sh scripts/git-pull-check.sh'
```

Use `git pull-checked` for checked pulls, including when the branch is already up to date.
The post-commit hook and checked pull run coverage and lint independently. CI also runs
formatting and verifies the ARMv7 artifact. In repository settings, require both workflow jobs
and require branches to be up to date before merging to `main` (or use the merge queue).
Record any checks that could not be verified in the merge request.

## Work with Spec Kit

This repository is already initialized with Spec Kit 1.2.1 and the Codex integration. Open the
repository root in your assistant. In Codex, invoke these skills in chat.

| Skill | When to use it |
| --- | --- |
| `$speckit-constitution` | Update project rules. |
| `$speckit-specify` | Describe a feature and its acceptance criteria. |
| `$speckit-clarify` | Resolve questions about the specification before planning. |
| `$speckit-plan` | Prepare the technical plan. |
| `$speckit-tasks` | Create ordered tasks with tests before implementation. |
| `$speckit-analyze` | Check consistency across the specification, plan, and tasks. |
| `$speckit-implement` | Execute the tasks and verify the results. |

Feature specifications and plans live in `specs/`. The constitution, templates, and shared scripts
live in `.specify/`. See the [Spec Kit command guide](https://github.github.com/spec-kit/overview/core.html).

### Switch AI assistants

With [uv](https://docs.astral.sh/uv/) installed, install the Specify CLI version used by this template:

```sh
uv tool install specify-cli --from git+https://github.com/github/spec-kit.git@v1.2.1
```

Install or configure the assistant you want to use. From the repository root, list the available
integrations and switch to the one you want. This example selects Claude Code:

```sh
specify integration list
specify integration switch claude
specify integration status
git status --short
git diff
```

Review the generated or changed files before committing them. Open the repository in the new
assistant and use its Spec Kit command syntax. To switch back, run `specify integration switch codex`.
See the [official integration reference](https://github.github.com/spec-kit/integrations/cli.html).
