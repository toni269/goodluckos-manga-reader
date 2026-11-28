# goodluckOS App Template

A starting point for developing goodluckOS apps for the GA36 handheld. The sample uses C11,
SDL2, and SDL2_ttf, with a 640 × 480 interface, GA36-MB controller mapping, and a Puppy menu
launcher. The device build targets 32-bit ARMv7 Linux (armhf).

The sample opens a splash and displays six categories of device diagnostics collected at startup.
Use the D-pad, either analog stick or the arrow keys to navigate. Press B or Esc to exit.
Press **X** on GA36 or **F2** on desktop to save the displayed snapshot as a timestamped
`diagnostics-*.txt` file in HOME. On the GA36, find it under **GA36MB → HOME** over USB.
See the [feature specification](specs/001-device-diagnostics/spec.md).

## Build and run on Linux

Install the dependencies on Debian or Ubuntu, then run these commands from the repository root:

```sh
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-ttf-dev fonts-dejavu-core
make
./build/device-diagnostics
```

The sample looks for Inter in the goodluckOS font paths and DejaVu Sans in the standard Debian
font path. To try another font, run `APP_FONT=/path/to/font.ttf ./build/device-diagnostics`.

## Build and install on the GA36

Run **build-device-diagnostics** in GitHub Actions and download the
`device-diagnostics-armhf` artifact. To build and verify the same payload locally:

```sh
docker buildx build --platform linux/arm/v7 --target out --output type=local,dest=dist .
make check-package PACKAGE_DIR=dist
```

Buildx needs ARMv7 execution support. GitHub Actions configures QEMU. Extract the artifact
into the console's HOME tree, including the hidden `.local` directory. On the console,
run `chmod +x /home/player/ports/device-diagnostics/device-diagnostics` if needed.

Reopen Puppy and select **GA36 Device Diagnostics** under **System**. Its splash transitions
automatically to the readings. Browse with the D-pad or either analog stick and press B to return to Puppy. The app
uses SDL2, SDL2_ttf and a font from the device's existing font paths. Follow the
[quickstart](specs/001-device-diagnostics/quickstart.md) to verify the package and device behavior.

## Create an app from the template

1. Start with a copy of the repository and choose an app name and executable name.
2. Use [src/main.c](src/main.c) as the starting point. It initializes SDL, loads the font and
   controller, and runs the input and drawing loop. Keep new code grouped by feature or
   responsibility as the app grows.
3. If you rename the executable, update [Makefile](Makefile), [Dockerfile](Dockerfile),
   the [build workflow](.github/workflows/build.yml), and the installation instructions.
   Rename the `.puppy` file and update its `NAME`, `CATEGORY`, `DESCRIPTION`, and
   `COMMAND`. Set `COMMAND` to the full installed executable path.
4. Ship a representative Puppy icon and a startup splash screen with the same visual identity.
   Verify on the GA36 that the menu shows the icon and the splash screen gives way to the app.
5. Keep [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md). The template derives from Mediabox and
   retains its GNU AGPL v3.0-or-later license.

## Contribute and test changes

Follow the [project constitution](.specify/memory/constitution.md) for test-first development,
format-on-save, linting, branch validation, and cohesive commits. Write documentation in English.

Use a branch and open a merge request explaining what changed, why, and how you verified it.
For device tests, record the device model, goodluckOS version, build or commit, and the result.
For bugs, include reproduction steps, expected behavior, and actual behavior. For build failures,
include the relevant Actions log excerpt.

Enable EditorConfig format-on-save in your editor and configure clang-format 19 for C with the
repository's shared style. Install `clang-format-19` or set `CLANG_FORMAT` to its path. Run `make lint` and `make format-check` locally before submitting changes.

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
