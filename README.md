# A Collection of University Activities

- `src/inventory`
  - A simple inventory system that utilizes file-saving capabilities and structured collection for efficient data access at runtime. Provides a menu for interaction while hiding technical interactions within.

## To Run

For Unix users, install `just` from your package manager and make sure you have `cmake` and a C++ compiler to your system like `gcc` or `llvm`. Then just run `just build-run llvm-dbg` or `just build-run gcc-dbg`. You can find out more in `just list-presets` and in `just default`.

**WARNING**: I'm using Linux for creating my project so expect my code to not work in Windows.

For Windows users, use `cmake` with C++ compiler like `gcc` or `llvm` then run `cmake --presets=mingw-dbg`. To check for more possible build options, do `cmake --list-presets`.
