# Building and deploying mkfreeOS

CMake + Ninja pipeline: build → mirror to `src/root/` → incremental deploy to
`disk.img`. Cross-platform (Windows with WSL, Linux, macOS).

## Prerequisites

Tools: **CMake ≥ 3.20**, **Ninja**, cross-compiler
`x86_64-elf-{gcc,g++,ld,objcopy}`, **NASM**, **mtools** (for deploy).

- **Linux / macOS:** install everything natively via your package manager.
- **Windows:** WSL with `sudo apt install mtools` — the `deploy` target calls
  `wsl mcopy ...` internally.

Toolchain paths are resolved by `cmake/toolchain-x86.cmake`. Adjust there if
the cross-compiler is in a non-standard location.

## Configure (once)

From `src/`:

```
cmake --preset x86-debug
```

On **Linux/macOS**, disable the WSL prefix so `mcopy` runs natively:

```
cmake --preset x86-debug -DDEPLOY_WSL_PREFIX=""
```

Available presets: `x86-debug` (debug symbols, no optimization) and
`x86-release` (run `--list-presets` to see all).

## Main commands

From `build/x86-debug/`:

| Command                       | Effect                                                                 |
|-------------------------------|------------------------------------------------------------------------|
| `ninja mkfreeos_all`          | Compile kernel + userland + GUI. Mirror `.elf` and `kernel.bin` to `src/root/`. |
| `ninja deploy`                | Copy `src/root/` → `disk.img` (incremental mcopy per file).           |
| `ninja mkfreeos_all deploy`   | Build + deploy in one step.                                            |
| `ninja <name>_raw`            | Recompile a single `.elf` (e.g. `cat_raw`).                           |
| `ninja -v deploy`             | Show exact `mcopy` commands (debug).                                   |

Portable equivalent from `src/`:

```
cmake --build --preset x86-debug --target mkfreeos_all
cmake --build --preset x86-debug --target deploy
```

## Output layout

After `ninja mkfreeos_all deploy`, `src/root/` is a byte-for-byte mirror of the FAT:

```
src/root/
├── kernel.bin
├── bin/               GUI apps (server, notepad, fileExplorer, terminal_w, term2, scrolltest)
└── system/
    ├── bin/           system binaries (init, console, cat, ls, mv, ...)
    ├── fonts/         *.fnt
    ├── keyboard/layouts/  *.klm
    └── cursors/       *.png
```

`disk.img` ends up with the same content, ready for Bochs/QEMU.

## Troubleshooting

- **`ninja deploy` → "no work to do":** correct, nothing changed. To force a
  full redeploy: `rm -rf build/x86-debug/.deploy-stamps/`.
- **Windows without WSL:** `deploy` will fail; install WSL and run `sudo apt install mtools` inside it.
- **Manual changes to disk:** the deploy step does not detect changes made
  externally to `disk.img`. Stamps only track the local mirror.

Technical notes on the CMake setup (NASM `-f elf`, INCBIN paths, byte-identity vs
Make legacy) are in the git history and comments in `cmake/*.cmake`.
