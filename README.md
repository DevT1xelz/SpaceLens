# SpaceLens

**A fast, visual disk-usage explorer for developers and gamers.**

SpaceLens combines a parallel Rust filesystem scanner with a native C++ / Qt desktop interface. It turns a directory tree into a readable space map and surfaces large files, development caches, game shader caches and duplicate content.

[Русская версия](README.ru.md)

## What it does

- Scans a selected directory using a parallel Rust walker.
- Builds a treemap from the largest first-level folders.
- Lists the largest files and lets you open their containing folders.
- Detects common storage hotspots: `node_modules`, Maven, Gradle and Cargo caches, npm / pnpm / Yarn caches, visible Docker storage folders and game shader caches.
- Runs an optional duplicate pass. Files of at least 4 MiB are grouped by size first and then compared with BLAKE3.
- Shows scan progress and reports entries that could not be read.
- Works locally. No telemetry, account, cloud upload or automatic deletion.

## Stack

| Layer | Technology |
| --- | --- |
| Filesystem engine | Rust, `ignore`, Rayon, BLAKE3, Serde |
| Desktop interface | C++17, Qt Widgets |
| Build system | CMake + Cargo |

## Requirements

- Rust stable (1.80 or newer)
- CMake 3.21 or newer
- C++17 compiler
- Qt 6.5 or newer, Widgets module

On Windows, use the MSVC 2022 x64 Qt kit and Visual Studio 2022 C++ build tools. On macOS, use Xcode Command Line Tools. On Linux, install your distribution's Qt 6 development package and a C++ toolchain.

## Build on Windows

1. Install [Rust](https://rustup.rs/).
2. Install [CMake](https://cmake.org/download/) and Visual Studio 2022 with **Desktop development with C++**.
3. Install Qt 6 using the [Qt Online Installer](https://www.qt.io/download-qt-installer-oss). Select a Qt 6.x **MSVC 2022 64-bit** kit and the Qt Widgets component.
4. Open **x64 Native Tools Command Prompt for VS 2022** or a PowerShell where CMake, Cargo and the MSVC toolchain are available.
5. Clone the repository and configure the Qt path:

```powershell
git clone https://github.com/YOUR_USERNAME/SpaceLens.git
cd SpaceLens
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.8.3\msvc2022_64"
.uild.ps1
```

Replace the example Qt path with the version and location installed on your machine. The executable and Rust engine are placed side by side in `build\bin\`.

You can also run CMake directly:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="$env:CMAKE_PREFIX_PATH" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

To prepare a folder that can run on another Windows PC, run `windeployqt` from the same Qt kit:

```powershell
windeployqt build\bin\SpaceLens.exe
```

Keep `space-engine.exe` next to `SpaceLens.exe` after deployment.

## Build on Linux

Install Rust, CMake, a C++ compiler and Qt 6 Widgets development files. For Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev libgl1-mesa-dev
```

Then build:

```bash
git clone https://github.com/YOUR_USERNAME/SpaceLens.git
cd SpaceLens
./build.sh
```

The executable and engine are placed in `build/bin/`.

## Build on macOS

Install Xcode Command Line Tools, Rust, CMake and Qt 6. With Homebrew:

```bash
xcode-select --install
brew install rustup-init cmake qt
rustup-init
```

Then configure and build:

```bash
git clone https://github.com/YOUR_USERNAME/SpaceLens.git
cd SpaceLens
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The executable and engine are placed in `build/bin/`.

## Using the app

1. Choose a folder or drive.
2. Select **Scan folder** for a filesystem overview.
3. Select a smart filter to inspect the largest examples found in that category.
4. Use **Scan + duplicates** to compare candidate files by content hash.
5. Double-click a file row to open its containing folder.

The duplicate pass is intentionally separate: hashing reads the full contents of candidate files and can take noticeably longer on large or slow disks.

## Detection notes and limitations

SpaceLens identifies cache locations by path names. Detection is heuristic: custom cache locations can be missed, and similarly named folders can be classified as a cache.

Docker detection covers visible storage directories and files inside the scanned path. It does not query the Docker daemon, enumerate remote contexts or inspect a Docker Desktop virtual disk internally. To analyze a Docker data directory, that directory must be accessible to the current user and selected as the scan root.

The reported size is the sum of logical file lengths, not the exact number of filesystem allocation units in use. Hard links can therefore be counted more than once. Symbolic links are not followed. Hidden and Git-ignored files are included. Permission errors and files that disappear during a scan are skipped and counted where possible.

The first-level treemap is a high-level overview, not a full interactive directory drill-down yet. The largest-file and smart-filter lists are bounded to keep memory use predictable on very large scans.

No scan duration is guaranteed. Results depend on device speed, directory count, file metadata latency, permissions, filesystem type and whether the location is local or network-mounted. Duplicate scanning adds file-content reads.

## Safety

SpaceLens is an analyzer. It does not delete, move, rename or modify scanned files. There is no cleanup action in the current version. Review any file manually before removing it with your operating system.

## GitHub publishing

Create an empty repository named `SpaceLens` on GitHub. Do not add a README, license or `.gitignore` from the GitHub form because this repository already contains them. From the project folder:

```bash
git init
git add .
git commit -m "Initial SpaceLens release"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/SpaceLens.git
git push -u origin main
```

The GitHub Actions workflow builds the project on Windows, Linux and macOS for pushes and pull requests to `main`. It checks compilation; it does not publish signed installers or release binaries.

## Roadmap

See [ROADMAP.md](ROADMAP.md) for planned work.

## License

MIT. See [LICENSE](LICENSE).
