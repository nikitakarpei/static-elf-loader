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
  --signer-workflow nikitakarpei/static-elf-loader/.github/workflows/release.yml
```

## Promise

- A program runs exactly as its file describes, with the loader's arguments and environment,
  and with nothing left over from the loader in its registers.
- Otherwise, no part of the program runs, and the exit status gives the reason.

The full promise is in [`promise.c`](checks/promise/promise.c).

## Not included

- **Trust:** the loader does not check who made a program.
- **Isolation:** the program has all the rights and open files of the loader's process.
- **Dynamic programs:** the loader refuses them.

## Checks

[CBMC](https://www.cprover.org/cbmc/) looks for inputs that break the promise.
Tests run real programs on Android's kernel in QEMU.

```sh
checks/check.sh general
checks/check.sh promise
checks/check.sh faults
checks/check.sh tests
```

Known limits:

- The promise is checked for programs of up to 6 segments. The loader accepts 16.
- CBMC does not see the assembly, which only the tests cover.
- CBMC relies on a model of Linux, which can have errors of its own.
- No test has run on a phone.

## License

Apache 2.0. Built loaders contain parts of [musl](https://musl.libc.org), which has the MIT license.
