---
name: build
description: Build dsda-doom (game + spec suite) with clang into prboom2/.cmake-build/claude/clang, and with GCC into prboom2/.cmake-build/claude/gcc. Use when asked to build, compile, or check that the project still compiles.
---

# Build dsda-doom

Builds the whole project from `prboom2/CMakeLists.txt` into Claude's own trees,
so the user's CLion trees (`prboom2/.cmake-build/debug`, ...) are never touched.

All commands are run from the repository root. They must work on every machine
the project is developed on, so compilers are found by name, never by a fixed
path or version.

## Layout

`prboom2/.cmake-build/claude/` belongs to Claude. Every build gets its own
subdirectory:

| Tree                | Compiler | Purpose                              |
|---------------------|----------|--------------------------------------|
| `claude/clang`      | clang    | main build, game + spec suite        |
| `claude/gcc`        | GCC      | second compiler, game + spec suite   |
| `claude/gcc-lto`    | GCC      | cross-file declaration check, game   |

Nothing is built directly in `claude/` itself. If
`prboom2/.cmake-build/claude/CMakeCache.txt` exists, it is the old layout: delete
the whole `prboom2/.cmake-build/claude` directory and configure from scratch.

## 1. Clang build

Configure only when `prboom2/.cmake-build/claude/clang/CMakeCache.txt` is
missing - CMake re-configures by itself when a `CMakeLists.txt` changes:

```bash
cmake -S prboom2 -B prboom2/.cmake-build/claude/clang -G Ninja \
    -DCMAKE_C_COMPILER=clang \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DBUILD_SPEC=ON
```

`BUILD_SPEC=ON` pulls in `spec/` (the GTest demo suite) beside the game.
The unversioned `clang`/`clang++` follow the system's LLVM upgrades.

Then build:

```bash
cmake --build prboom2/.cmake-build/claude/clang --parallel
```

Artifacts land in `prboom2/.cmake-build/claude/clang/`: `dsda-doom`,
`dsda-spec` and `dsda-doom.wad`.

## 2. GCC build (second compiler)

The code must also build with GCC (see `CLAUDE.md`), and GCC catches things clang
does not. Build this tree too after changes to headers, templates, initializers,
casts, CMake files or anything compiler-specific, and before calling a larger
change done.

Some distributions install only versioned GCC drivers (`g++-16`, no `g++`), so
pick the plain name if it exists, else the newest versioned one, and take `gcc`
from the same version. Configure only when
`prboom2/.cmake-build/claude/gcc/CMakeCache.txt` is missing:

```bash
gxx=$(command -v g++ || ls /usr/bin/g++-[0-9]* | sort -V | tail -n1)
cmake -S prboom2 -B prboom2/.cmake-build/claude/gcc -G Ninja \
    -DCMAKE_C_COMPILER="${gxx/g++/gcc}" \
    -DCMAKE_CXX_COMPILER="$gxx" \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DBUILD_SPEC=ON
```

Then build:

```bash
cmake --build prboom2/.cmake-build/claude/gcc --parallel
```

Both builds are expected to finish without warnings; report any GCC warning
the same way as a clang one.

## 3. Cross-file declaration checks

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
more than one file (`-Wodr`, the one-definition rule). Configure it only when
`prboom2/.cmake-build/claude/gcc-lto/CMakeCache.txt` is missing, picking GCC
the same way as above, and build the game only:

```bash
gxx=$(command -v g++ || ls /usr/bin/g++-[0-9]* | sort -V | tail -n1)
cmake -S prboom2 -B prboom2/.cmake-build/claude/gcc-lto -G Ninja \
    -DCMAKE_C_COMPILER="${gxx/g++/gcc}" \
    -DCMAKE_CXX_COMPILER="$gxx" \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON
```

```bash
cmake --build prboom2/.cmake-build/claude/gcc-lto --parallel --target dsda-doom
```

It is expected to finish without warnings; any warning is a real mismatch
between files, so report it. It checks only the `#if` branches this
configuration compiles.

## Notes

- CMake keeps the compiler a tree was first configured with. If a tree's
  `CMakeCache.txt` names a different compiler than the lookup above would pick
  (`grep -E '^CMAKE_(C|CXX)_COMPILER:' <tree>/CMakeCache.txt`), for example after
  a compiler upgrade or when the tree came from an older layout, delete that tree
  and configure it again.
- The build output is long. Pipe it to a log in your scratchpad directory (or
  `$CLAUDE_JOB_DIR/tmp` when that is set, or else
  `prboom2/.cmake-build/claude/work/`, which git ignores) and read the tail when
  it fails: `... > <log dir>/build.log 2>&1; tail -n 80 <log dir>/build.log`.
  Never write logs anywhere git tracks. `claude/work/` is also the place for
  saved objects and other temporary files; it is not a build tree.
- To see every diagnostic instead of the first twenty, add
  `-DCMAKE_CXX_FLAGS=-ferror-limit=0` when configuring the clang tree
  (`-fmax-errors=0` for GCC).
- To build one target only, append `--target dsda-doom` (or `dsda-spec`).
- Any tree under `prboom2/.cmake-build/claude/` may be deleted and configured
  again without asking; say that you did it. Never touch the user's trees
  beside it.
- Report what the compiler actually said. Do not summarise a failed build as
  "mostly working".
