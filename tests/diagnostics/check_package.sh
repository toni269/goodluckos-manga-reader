#!/bin/sh
set -eu

root=${1:?package directory required}
app="$root/ports/device-diagnostics"
launcher="$root/.local/share/applications/device-diagnostics.puppy"
test -f "$app/device-diagnostics"
test -s "$app/LICENSE"
test -s "$app/NOTICE.md"
LC_ALL=C readelf -h "$app/device-diagnostics" | grep -Eq 'Class:.*ELF32'
LC_ALL=C readelf -h "$app/device-diagnostics" | grep -Eq 'Machine:.*ARM$'
LC_ALL=C readelf -A "$app/device-diagnostics" | grep -q 'Tag_CPU_arch: v7'
LC_ALL=C readelf -A "$app/device-diagnostics" | grep -q 'Tag_ABI_VFP_args: VFP registers'
test "$(od -An -tx1 -N8 "$app/icon.png" | tr -d ' \n')" = 89504e470d0a1a0a
grep -Fxq '[ENTRY]' "$launcher"
grep -Fxq 'COMMAND=/home/player/ports/device-diagnostics/device-diagnostics' "$launcher"
grep -Fxq 'ICON=/home/player/ports/device-diagnostics/icon.png' "$launcher"
