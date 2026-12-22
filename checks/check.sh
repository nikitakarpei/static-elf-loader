#!/bin/bash
# check.sh <check> [amd64 | arm64]    without a processor: both, one after the other
#
# general    CBMC's own checks
# promise    every statement of the promise
# faults     every fault in the C code must be caught
# tests      starts real files on Android's kernel in QEMU
set -euo pipefail
ulimit -Su 3000
checks=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
repository=$checks/..
loader=$repository/loader
cbmc=$repository/.tools/cbmc/usr/bin/cbmc
zig=$repository/.tools/zig/zig
kernels=$repository/.tools/kernels
export ZIG_GLOBAL_CACHE_DIR=$repository/build/zig-cache ZIG_LOCAL_CACHE_DIR=$repository/build/zig-cache

# Everything that differs between the processors is in this function.
choose_processor() {
	processor=$1
	work=$repository/build/checks/$processor
	case $processor in
	amd64)
		zig_target=x86_64-linux-musl
		cbmc_processor="--arch x86_64 -D EXPECTED_PROCESSOR=EM_X86_64"
		computer="qemu-system-x86_64 -M q35"
		kernel=$kernels/amd64
		kernel_log=earlyprintk=serial,keep
		;;
	arm64)
		zig_target=aarch64-linux-musl
		cbmc_processor="--arch arm64 -D __aarch64__ -D EXPECTED_PROCESSOR=EM_AARCH64"
		computer="qemu-system-aarch64 -M virt"
		kernel=$kernels/arm64
		kernel_log=console=ttyAMA0
		;;
	*)
		explain_usage
		;;
	esac
	export work cbmc cbmc_processor
	mkdir -p "$work"
}

explain_usage() {
	sed -n '2,7p' "$0"
	exit 64
}

check_general() {
	copy_loader general 16
	chosen=$(statements_of general | grep -v assertion | sed 's/^/--property /')
	run_cbmc general --unwind 17 $chosen | grep -E 'FAILURE|VERIFICATION'
}

check_promise() {
	copy_loader promise 6
	statements_of promise | grep assertion | grep -v unwind | xargs -P5 -I{} bash -c '
		result=$(timeout 1800 bash -c "run_cbmc promise --unwind 7 --unwinding-assertions --no-standard-checks \
			--property {}" | grep VERIFICATION || echo "NO ANSWER")
		echo "{}: $result"' | tee "$work/promise.log"
	[ -s "$work/promise.log" ] && ! grep -qv SUCCESSFUL "$work/promise.log"
}

check_faults() {
	for fault in "$checks"/faults/*.patch; do
		basename "$fault" .patch
	done | grep -v '^leaves_an_.*_register$' > "$work/faults.list"
	while read -r fault; do
		copy_faulty_loader "$fault" 3
	done < "$work/faults.list"
	xargs -P5 -I{} bash -c '
		status=0
		timeout 600 bash -c "run_cbmc {} --unwind 5 --unwinding-assertions --no-standard-checks \
			--stop-on-fail" > "$work/{}.log" 2>&1 || status=$?
		if [ "$status" -eq 10 ]; then echo "caught: {}"; else echo "MISSED ($status): {}"; fi' \
		< "$work/faults.list" | tee "$work/faults.log"
	[ -s "$work/faults.log" ] && ! grep -q MISSED "$work/faults.log"
}

check_tests() {
	files=$work/tests
	rm -rf "$files"
	mkdir -p "$files"
	cp "$checks/tests/files/$processor"/*.elf "$files/"
	build "$files/loader" "$loader/main.c"
	copy_loader fills_registers 16
	fill_registers_in fills_registers
	build "$files/fills_registers.loader" "$work/fills_registers/main.c"
	for kind in register vector_register; do
		fault=leaves_an_${processor}_$kind
		copy_faulty_loader "$fault" 16
		fill_registers_in "$fault"
		build "$files/leaves_a_$kind.loader" "$work/$fault/main.c"
	done
	build "$files/clean_registers" -nostdlib "$checks/tests/clean_registers.c"
	build "$files/init" "$checks/tests/start_files.c"
	start_computer_with "$files" > "$work/tests.log" 2>&1 || true
	grep -aoE '(ok|FAILED): /.*' "$work/tests.log" || true
	if ! grep -aq 'all tests passed' "$work/tests.log"; then
		echo "FAILED: see $work/tests.log"
		return 1
	fi
}

copy_loader() { # name, segment limit
	rm -rf "$work/$1"
	mkdir -p "$work/$1"
	cp "$loader"/*.h "$loader/main.c" "$checks"/promise/*.[ch] "$work/$1/"
	set_limit SEGMENT_LIMIT "$2" "$work/$1/program.h"
	set_limit MOST_SEGMENTS "$2" "$work/$1/loader_run.h"
}

copy_faulty_loader() { # fault, segment limit
	copy_loader "$1" "$2"
	patch -s -d "$work/$1" -p0 < "$checks/faults/$1.patch"
}

# The loader itself uses few registers. Full ones show that it clears them all.
fill_registers_in() { # name
	patch -s -d "$work/$1" -p0 < "$checks/tests/fill_registers.patch"
}

set_limit() { # name, value, file
	sed -i "s/define $1 16/define $1 $2/" "$3"
	grep -q "define $1 $2\$" "$3"
}

statements_of() { # name
	run_cbmc "$1" --show-properties 2>/dev/null | sed -n 's/^Property \(.*\):$/\1/p'
}

# main.c is not listed: real_loader.c includes it.
run_cbmc() { # name, options
	name=$1
	shift
	"$cbmc" "$work/$name"/{promise,chosen_by_cbmc,watched_byte,loader_run,real_loader}.c \
		$cbmc_processor --slice-formula --sat-solver cadical "$@"
}
export -f run_cbmc

build() { # output, options and source
	output=$1
	shift
	"$zig" cc -target "$zig_target" -std=gnu23 -static -no-pie -O2 -Wall -Wextra -Werror \
		-Wl,--image-base="$(address_of "$output")" -o "$output" "$@"
}

address_of() { # output
	case $1 in
	*loader) echo 0x10000000 ;;
	*) echo 0x400000 ;;
	esac
}

start_computer_with() { # folder with its files; it starts the one called init
	python3 -I "$checks/tests/initramfs.py" "$work/files.cpio" "$1"
	timeout 300 $computer -cpu max -m 1024 -nic none -nographic -no-reboot \
		-kernel "$kernel" -initrd "$work/files.cpio" \
		-append "$kernel_log printk.devkmsg=on panic=-1" < /dev/null
}

check=${1:-}
case $check in
general | promise | faults | tests) ;;
*) explain_usage ;;
esac
for name in ${2:-amd64 arm64}; do
	choose_processor "$name"
	echo "$check on $processor:"
	"check_$check"
done
