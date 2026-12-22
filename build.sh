#!/bin/bash
# build.sh <amd64 | arm64>    writes build/loader-<processor>
set -euo pipefail
repository=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
loader_address_above_program=0x10000000
export ZIG_GLOBAL_CACHE_DIR=$repository/build/zig-cache ZIG_LOCAL_CACHE_DIR=$repository/build/zig-cache

case ${1:-} in
amd64) target=x86_64-linux-musl ;;
arm64) target=aarch64-linux-musl ;;
*)
	sed -n '2p' "$0"
	exit 64
	;;
esac
mkdir -p "$repository/build"
"$repository/.tools/zig/zig" cc -target "$target" -std=gnu23 -static -no-pie -O2 -s \
	-Wall -Wextra -Werror -Wl,--image-base="$loader_address_above_program" \
	-o "$repository/build/loader-$1" "$repository/loader/main.c"
