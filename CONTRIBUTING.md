# Contributing

## Development setup

Install Rust stable, CMake 3.21+, a C++17 compiler and Qt 6.5+ with Widgets. Follow the platform build steps in [README.md](README.md) or [README.ru.md](README.ru.md).

## Before opening a pull request

Run the Rust test suite:

```bash
cargo test --manifest-path engine/Cargo.toml
```

Format Rust sources:

```bash
cargo fmt --manifest-path engine/Cargo.toml
```

Build the desktop application:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

For Windows and macOS, pass the Qt installation prefix through `CMAKE_PREFIX_PATH` as described in the README.

## Scope and safety

- Keep scanning read-only. Do not add automatic deletion, moving or rewriting of scanned files.
- Do not follow symbolic links by default.
- Keep large-scan memory bounded. Avoid retaining every file record when an aggregate or bounded top list is sufficient.
- Treat cache detection as a heuristic and make the detected path visible to the user.
- Keep the Rust engine independent from Qt and communicate through the line-delimited JSON output.
- Add tests for changes to path classification, aggregation and duplicate grouping.
