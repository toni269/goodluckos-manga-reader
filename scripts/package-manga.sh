#!/bin/sh
set -eu

binary=$1
payload=$2
app="$payload/ports/manga-reader"
mkdir -p "$app/lib"
install -m755 "$binary" "$app/manga-reader"
install -m644 assets/manga-reader.png "$app/icon.png"
install -Dm644 manga-reader.puppy "$payload/.local/share/applications/manga-reader.puppy"
install -m644 LICENSE NOTICE.md "$app/"
: > "$app/dependency-notices.txt"

# Use firmware SDL, libc, libm and the ELF loader. Ship the reader-specific libraries and
# their non-platform dependencies under their SONAMEs, so the HOME filesystem needs no symlinks.
library_dir="/usr/lib/$(cc -print-multiarch)"
queue='libSDL2_image-2.0.so.0 libzip.so.4 libexpat.so.1 libjansson.so.4 libcrypto.so.3'
while :; do
    set -- $queue
    [ "$#" -gt 0 ] || break
    soname=$1
    shift
    queue="$*"
    case "$soname" in
        libc.so.6|libm.so.6|libpthread.so.0|libdl.so.2|librt.so.1|ld-linux-armhf.so.3|libSDL2-2.0.so.0|libSDL2_ttf-2.0.so.0) continue ;;
    esac
    [ ! -e "$app/lib/$soname" ] || continue
    source=$(readlink -f "$library_dir/$soname")
    [ -f "$source" ]
    install -m644 "$source" "$app/lib/$soname"
    dependencies=$(readelf -d "$source" | sed -n 's/.*Shared library: \[\(.*\)\]/\1/p')
    queue="$queue $dependencies"
    if ! owner=$(dpkg-query -S "$source" 2>/dev/null); then
        owner=$(dpkg-query -S "${source#/usr}")
    fi
    package=$(printf '%s\n' "$owner" | sed -n '1s/: .*//p')
    name=${package%%:*}
    printf '\n=== %s (%s) ===\n' "$name" "$soname" >> "$app/dependency-notices.txt"
    cat "/usr/share/doc/$name/copyright" >> "$app/dependency-notices.txt"
done
