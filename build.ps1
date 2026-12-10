$ErrorActionPreference = "Stop"

if (-not (Get-Command cargo -ErrorAction SilentlyContinue)) {
    throw "Rust is missing. Install rustup from https://rustup.rs and reopen PowerShell."
}

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "CMake is missing. Install CMake and add it to PATH."
}

$configureArgs = @("-S", ".", "-B", "build", "-DCMAKE_BUILD_TYPE=Release")
if ($env:Qt6_DIR) {
    $configureArgs += "-DQt6_DIR=$env:Qt6_DIR"
} elseif ($env:CMAKE_PREFIX_PATH) {
    $configureArgs += "-DCMAKE_PREFIX_PATH=$env:CMAKE_PREFIX_PATH"
} else {
    throw "Set Qt6_DIR or CMAKE_PREFIX_PATH to your Qt 6 MSVC kit, for example C:\Qt\6.8.3\msvc2022_64."
}

cmake @configureArgs
cmake --build build --config Release --parallel
Write-Host ""
Write-Host "Build complete: build\bin\SpaceLens.exe"
