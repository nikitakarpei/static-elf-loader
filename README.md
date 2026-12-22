# static-elf-loader

A small C program that runs a static Linux program from standard input, without `exec`.
It is for systems that refuse to execute downloaded files, such as Android.
It supports amd64 and arm64.

```sh
./tools/install.sh
./build.sh arm64
build/loader-arm64 < program
```

## Releases

[Releases](https://github.com/nikitakarpei/static-elf-loader/releases) contain a loader for each
processor, and an Android archive with both. Each file has a signed attestation of the commit and
the workflow that built it:

```sh
gh attestation verify static-elf-loader-linux-arm64 --repo nikitakarpei/static-elf-loader \
  --signer-workflow nikitakarpei/static-elf-loader/.github/workflows/release.yml \
  --source-ref refs/tags/<version>
```

## Promise

- A program is placed in memory exactly as its file describes, and gets the loader's arguments
  and environment.
- Otherwise, no part of the program runs, and the exit status gives the reason.

The full promise, with the programs it covers, is in [`promise.c`](checks/promise/promise.c).

## Not included

- **Trust:** the loader does not check who made a program.
- **Isolation:** the program has all the rights and open files of the loader's process.
- **Dynamic programs:** the loader refuses every program that names a dynamic linker.

## Checks

[CBMC](https://www.cprover.org/cbmc/) looks for inputs that break the promise.
Tests run real programs on Android's kernel in QEMU.

```sh
checks/check.sh general
checks/check.sh promise
checks/check.sh faults
checks/check.sh tests
```

## Known limits

Differences from a program that Linux starts itself:

- Standard input must be a file, not a pipe.
- The loader stays in memory, and its values stay in most registers.
- The heap starts after the loader, not after the program.
- The program's own file name, as Linux reports it, is the loader's.
- Linux may clear one word of the loader's memory when the first thread ends, even if the
  program has put its own data there.
- On arm64, branch protection (BTI) is off.

Limits of the checks:

- The promise is checked for programs of up to 6 segments. The loader accepts 16.
- CBMC does not see the jump into the program, or whether every promised program starts. Only the
  tests cover these, with a few programs.
- CBMC relies on a model of Linux, which can have errors of its own.
- No automated test runs on a phone.

## License

Apache 2.0. Built loaders contain parts of [musl](https://musl.libc.org), which has the MIT license.
