#!/bin/bash
# install.sh    downloads the pinned tools into .tools/
#
# QEMU is not downloaded: the tests use qemu-system-x86_64 and qemu-system-aarch64 from the system.
set -euo pipefail
tools=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
installed=$tools/../.tools
zig_version=0.17.0
cbmc_version=6.11.0
android_images=https://dl.google.com/android/repository/sys-img/android

case $(uname -sm) in
"Linux x86_64")
	zig_name=zig-x86_64-linux-$zig_version
	zig_sum=1cbe9df9f27e6b78d14ccbca43b6703a404ef79ef1c463de901d7f088d4e2026
	cbmc_name=ubuntu-24.04-cbmc-$cbmc_version-Linux.deb
	cbmc_sum=b3721aa541038384d7801ea3aeabbcddc3e8845ac8f1cbff637cf8dec7481ac8
	;;
"Linux aarch64")
	zig_name=zig-aarch64-linux-$zig_version
	zig_sum=9e8d11661d4ae3bd57702a3832781e23ad151dde5798e16a5ccd503f65234ff8
	cbmc_name=ubuntu-24.04-arm64-cbmc-$cbmc_version-Linux.deb
	cbmc_sum=9eb8f41a7dcda8eac6338b8367d77831431f767691e4535209925bd85e315ae7
	;;
*)
	echo "the pinned tools exist only for Linux on amd64 and arm64" >&2
	exit 1
	;;
esac

download() { # output, address
	curl -fsSL --retry 5 --retry-all-errors -o "$1" "$2"
}

require_sum() { # file, SHA-256
	echo "$2  $1" | sha256sum --check --quiet
}

install_zig() {
	download "$downloads/zig.tar.xz" "https://ziglang.org/download/$zig_version/$zig_name.tar.xz"
	require_sum "$downloads/zig.tar.xz" "$zig_sum"
	mkdir "$downloads/zig"
	tar -xf "$downloads/zig.tar.xz" -C "$downloads/zig" --strip-components=1
	replace zig
}

install_cbmc() {
	download "$downloads/cbmc.deb" \
		"https://github.com/diffblue/cbmc/releases/download/cbmc-$cbmc_version/$cbmc_name"
	require_sum "$downloads/cbmc.deb" "$cbmc_sum"
	dpkg-deb -x "$downloads/cbmc.deb" "$downloads/cbmc"
	replace cbmc
}

# Google publishes the kernels inside large system images. Only the kernels are downloaded.
install_kernels() {
	mkdir "$downloads/kernels"
	fetch_kernel amd64 x86_64 b1e5cd842220175a4c07be9a2bcf5beb7b336794b00cf9b7b53abf35557b24df
	fetch_kernel arm64 arm64-v8a 4076bd230e0832e23837e62c1fb03daf5eb4fd5aac731818320c26fa1bf8b2e5
	replace kernels
}

fetch_kernel() { # processor, Android's name for it, SHA-256
	python3 -I "$tools/fetch_from_zip.py" "$android_images/$2-34_r04.zip" "$2/kernel-ranchu" \
		"$downloads/kernels/$1"
	require_sum "$downloads/kernels/$1" "$3"
}

replace() { # tool
	rm -rf "${installed:?}/$1"
	mv "$downloads/$1" "$installed/$1"
}

mkdir -p "$installed"
downloads=$(mktemp -d "$installed/downloads.XXXXXX")
trap 'rm -rf "$downloads"' EXIT
install_zig &
zig=$!
install_cbmc &
cbmc=$!
install_kernels &
kernels=$!
wait "$zig"
wait "$cbmc"
wait "$kernels"
