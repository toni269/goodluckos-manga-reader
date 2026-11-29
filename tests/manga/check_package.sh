#!/bin/sh
set -eu

root=${1:?package directory required}
app="$root/ports/manga-reader"
launcher="$root/.local/share/applications/manga-reader.puppy"
test -f "$app/manga-reader"
test -s "$app/LICENSE"
test -s "$app/NOTICE.md"
LC_ALL=C readelf -h "$app/manga-reader" | grep -Eq 'Class:.*ELF32'
LC_ALL=C readelf -h "$app/manga-reader" | grep -Eq 'Machine:.*ARM$'
LC_ALL=C readelf -A "$app/manga-reader" | grep -q 'Tag_CPU_arch: v7'
LC_ALL=C readelf -A "$app/manga-reader" | grep -q 'Tag_ABI_VFP_args: VFP registers'
test "$(od -An -tx1 -N8 "$app/icon.png" | tr -d ' \n')" = 89504e470d0a1a0a
grep -Fxq '[ENTRY]' "$launcher"
grep -Fxq 'COMMAND=/home/player/ports/manga-reader/manga-reader' "$launcher"
grep -Fxq 'ICON=/home/player/ports/manga-reader/icon.png' "$launcher"
readelf -l "$app/manga-reader" | grep -Fq '/lib/ld-linux-armhf.so.3'
test -s "$app/dependency-notices.txt"
test -d "$app/lib"
readelf -d "$app/manga-reader" | grep -Fq '[$ORIGIN/lib]'

needed() {
    readelf -d "$1" | sed -n 's/.*Shared library: \[\([^]]*\)\]/\1/p'
}

for elf in "$app/manga-reader" "$app/lib/"*.so*; do
    LC_ALL=C readelf -h "$elf" | grep -Eq 'Machine:.*ARM$'
    for dependency in $(needed "$elf"); do
        case "$dependency" in
            libc.so.6|libm.so.6|libpthread.so.0|libdl.so.2|librt.so.1|ld-linux-armhf.so.3|libSDL2-2.0.so.0|libSDL2_ttf-2.0.so.0)
                ;;
            *)
                if [ ! -f "$app/lib/$dependency" ]; then
                    printf '%s requires missing private library %s\n' "$elf" "$dependency" >&2
                    exit 1
                fi
                ;;
        esac
    done
    versions=$(LC_ALL=C readelf -V "$elf" | sed -n 's/.*Name: GLIBC_\([0-9][0-9.]*\) .*/\1/p')
    for version in $versions; do
        if [ "$(printf '%s\n' "$version" 2.44 | sort -V | tail -1)" != 2.44 ]; then
            printf '%s needs glibc %s, newer than the firmware baseline\n' "$elf" "$version" >&2
            exit 1
        fi
    done
done
