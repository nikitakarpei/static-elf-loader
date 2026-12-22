#!/bin/bash
# package.sh <folder>    builds the loaders and writes the files of a release into a new folder
set -euo pipefail
repository=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
[ $# -eq 1 ] || { sed -n '2p' "$0"; exit 64; }
mkdir "$1"
release=$(CDPATH= cd -- "$1" && pwd)
android=$(mktemp -d)
trap 'rm -rf "$android"' EXIT

add_loader() { # processor, Android's name for it
	"$repository/build.sh" "$1"
	install -m 755 "$repository/build/loader-$1" "$release/static-elf-loader-linux-$1"
	# Android unpacks a program of an app only if its name looks like a library.
	install -D -m 755 "$repository/build/loader-$1" "$android/jni/$2/libstaticelfloader.so"
}

add_licenses_to() { # folder
	install -m 644 "$repository/LICENSE" "$1/LICENSE"
	install -m 644 "$repository/.tools/zig/lib/libc/musl/COPYRIGHT" "$1/LICENSE-musl"
}

# The same content always gives the same archive: fixed times, fixed order, no compression.
write_android_archive() {
	export TZ=UTC
	find "$android" -exec touch -d 1980-01-01 {} +
	(cd "$android" && find . -type f | LC_ALL=C sort |
		zip -q -X -0 "$release/static-elf-loader-android.zip" -@)
}

add_loader amd64 x86_64
add_loader arm64 arm64-v8a
add_licenses_to "$release"
add_licenses_to "$android"
write_android_archive
(cd "$release" && sha256sum LICENSE* static-elf-loader-* > SHA256SUMS)
