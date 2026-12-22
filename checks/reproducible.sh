#!/bin/bash
# reproducible.sh    builds a release in two different folders, which must give the same files
set -euo pipefail
repository=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

build_in() { # folder
	mkdir -p "$1"
	cp -R "$repository"/{LICENSE,build.sh,loader,tools} "$1/"
	ln -s "$repository/.tools" "$1/.tools"
	"$1/tools/package.sh" "$1/release"
}

build_in "$work/first"
build_in "$work/another/second"
diff -r "$work/first/release" "$work/another/second/release"
cat "$work/first/release/SHA256SUMS"
