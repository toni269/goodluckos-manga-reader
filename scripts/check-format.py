import pathlib
import subprocess
import sys

files = subprocess.check_output(
    ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"]
).split(b"\0")
errors = []
for name in files:
    path = pathlib.Path(name.decode())
    if not name or not path.is_file() or path.parts[0] in {".specify", ".agents"}:
        continue
    data = path.read_bytes()
    if b"\0" in data or path.suffix in {".png", ".jpg", ".jpeg", ".ttf", ".zip", ".cbz"}:
        continue
    if b"\r" in data or (data and not data.endswith(b"\n")):
        errors.append(str(path))
    elif path.suffix != ".md" and any(line.rstrip() != line for line in data.splitlines()):
        errors.append(str(path))
if errors:
    print("Formatting issues:", *errors, sep="\n", file=sys.stderr)
    sys.exit(1)
