---
name: build
description: Build dsda-doom (game + spec suite) with clang into prboom2/.cmake-build/claude, and with GCC into prboom2/.cmake-build/claude/gcc. Use when asked to build, compile, or check that the project still compiles.
---

# Build dsda-doom

Builds the whole project from `prboom2/CMakeLists.txt` into its own tree, so the
user's CLion trees (`prboom2/.cmake-build/debug`, ...) are never touched.

All commands are run from the repository root.

## 1. Configure (only when the tree is missing)

Skip this if `prboom2/.cmake-build/claude/CMakeCache.txt` already exists - CMake
re-configures by itself when a `CMakeLists.txt` changes.

```bash
cmake -S prboom2 -B prboom2/.cmake-build/claude -G Ninja \
    -DCMAKE_C_COMPILER=/bin/clang \
    -DCMAKE_CXX_COMPILER=/bin/clang++ \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DBUILD_SPEC=ON
```

`BUILD_SPEC=ON` pulls in `spec/` (the GTest demo suite) beside the game.

The unversioned `clang`/`clang++` follow the system's LLVM upgrades (23.1.5 as of 2026-12); check `/bin/clang++ --version` if a build behaves unexpectedly.

## 2. Build

```bash
cmake --build prboom2/.cmake-build/claude --parallel
```

Artifacts land in `prboom2/.cmake-build/claude/`: `dsda-doom`, `dsda-spec` and
`dsda-doom.wad`.

## 3. GCC build (second compiler)

The code must also build with GCC (see `CLAUDE.md`), and GCC catches things clang
does not. Build this tree too after changes to headers, templates, initializers,
casts, CMake files or anything compiler-specific, and before calling a larger
change done. Configure it once, the same way, if
`prboom2/.cmake-build/claude/gcc/CMakeCache.txt` is missing:

```bash
cmake -S prboom2 -B prboom2/.cmake-build/claude/gcc -G Ninja \
    -DCMAKE_C_COMPILER=/usr/bin/gcc \
    -DCMAKE_CXX_COMPILER=/usr/bin/g++ \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DBUILD_SPEC=ON

cmake --build prboom2/.cmake-build/claude/gcc --parallel
```

Both builds are expected to finish without warnings; report any GCC warning
the same way as a clang one.

## 4. Cross-file declaration checks

The missing-declaration warnings only look at the file that defines a global.
Two checks cover what they miss; run them after changes to declarations,
headers or types, and before calling a larger change done.

**`extern` in `.cpp` files.** A variable's declaration belongs in a header
that its definition sees, so the compiler compares the two. This prints every
other `extern` and must print nothing (the menu pages in `m_menu.cpp` refer to
each other before their definitions, so they are skipped):

```bash
grep -rnE '^\s*extern\b' --include='*.cpp' prboom2/src | grep -v 'extern "C"' | grep -v 'm_menu.cpp:[0-9]*:extern setup_menu_t'
```

It sees variables only: a function prototype in a `.cpp` has no `extern`.
The linker (C++ linkage) and the LTO build below (C linkage) catch those.

**GCC LTO build.** At link time GCC compares every declaration with its
definition across all files (`-Wlto-type-mismatch`) and every type defined in
more than one file (`-Wodr`, the one-definition rule). Configure it once, if
`prboom2/.cmake-build/claude/gcc-lto/CMakeCache.txt` is missing, and build the
game only:

```bash
cmake -S prboom2 -B prboom2/.cmake-build/claude/gcc-lto -G Ninja \
    -DCMAKE_C_COMPILER=/usr/bin/gcc \
    -DCMAKE_CXX_COMPILER=/usr/bin/g++ \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON

cmake --build prboom2/.cmake-build/claude/gcc-lto --parallel --target dsda-doom
```

Every warning it prints is a real mismatch between files. The ones still open
are listed in `TODO.md`; report any other. It checks only the `#if` branches
this configuration compiles.

## Notes

- The build output is long. Pipe it to a log and read the tail when it fails:
  `... > "$CLAUDE_JOB_DIR/tmp/build.log" 2>&1; tail -n 80 "$CLAUDE_JOB_DIR/tmp/build.log"`
- To see every diagnostic instead of the first twenty, add
  `-DCMAKE_CXX_FLAGS=-ferror-limit=0` when configuring.
- To build one target only, append `--target dsda-doom` (or `dsda-spec`).
- A stale tree is thrown away by deleting `prboom2/.cmake-build/claude` and
  configuring again; that also deletes the GCC trees inside it (`claude/gcc`,
  `claude/gcc-lto`).
  Tell the user before doing that.
- Report what clang actually said. Do not summarise a failed build as "mostly
  working".
