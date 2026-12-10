# SpaceLens

**Визуальный анализатор дискового пространства для разработчиков и геймеров.**

SpaceLens объединяет параллельный Rust-сканер файловой системы и нативный интерфейс на C++ / Qt. Приложение строит наглядную карту папок, показывает самые крупные файлы и помогает находить типовые кэши и дубликаты.

[English version](README.md)

## Возможности

- Параллельный обход выбранной папки на Rust.
- Treemap-карта крупнейших папок первого уровня.
- Список самых больших файлов с открытием их расположения.
- Умные фильтры: `node_modules`, отдельные кэши Maven, Gradle и Cargo, npm / pnpm / Yarn, доступные папки хранения Docker и игровые shader cache.
- Отдельный поиск дубликатов: файлы от 4 МиБ сначала группируются по размеру, затем сравниваются по BLAKE3.
- Отображение прогресса и количества файлов, которые не удалось прочитать.
- Полностью локальная работа: без телеметрии, аккаунта, загрузки файлов в облако и автоматического удаления.

## Технологии

| Часть | Технологии |
| --- | --- |
| Сканер | Rust, `ignore`, Rayon, BLAKE3, Serde |
| Интерфейс | C++17, Qt Widgets |
| Сборка | CMake + Cargo |

## Требования

- Rust stable 1.80 или новее
- CMake 3.21 или новее
- Компилятор с поддержкой C++17
- Qt 6.5 или новее, модуль Widgets

Для Windows нужен Qt kit **MSVC 2022 64-bit** и Visual Studio 2022 с компонентом **Desktop development with C++**. Для macOS — Xcode Command Line Tools. Для Linux — Qt 6 Widgets development package и C++ toolchain.

## Сборка на Windows

1. Установи [Rust](https://rustup.rs/).
2. Установи [CMake](https://cmake.org/download/) и Visual Studio 2022 с компонентом **Разработка классических приложений на C++**.
3. Через [Qt Online Installer](https://www.qt.io/download-qt-installer-oss) установи Qt 6 и комплект **MSVC 2022 64-bit** с модулем Qt Widgets.
4. Открой x64 Native Tools Command Prompt for VS 2022 или PowerShell, в котором доступны Cargo, CMake и MSVC.
5. Склонируй репозиторий и укажи путь к Qt:

```powershell
git clone https://github.com/YOUR_USERNAME/SpaceLens.git
cd SpaceLens
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.8.3\msvc2022_64"
.\build.ps1
```

Путь `C:\Qt\6.8.3\msvc2022_64` — пример. Замени его на фактическую версию и расположение Qt. Готовые `SpaceLens.exe` и `space-engine.exe` появятся рядом в `build\bin\`.

Альтернативная ручная сборка:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="$env:CMAKE_PREFIX_PATH" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Чтобы подготовить папку для запуска на другом Windows-ПК, выполни `windeployqt` из папки установленного Qt:

```powershell
windeployqt build\bin\SpaceLens.exe
```

Файл `space-engine.exe` должен остаться рядом с `SpaceLens.exe`.

## Сборка на Linux

Для Ubuntu/Debian установи зависимости:

```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev libgl1-mesa-dev
```

Затем:

```bash
git clone https://github.com/YOUR_USERNAME/SpaceLens.git
cd SpaceLens
./build.sh
```

Результат будет в `build/bin/`.

## Сборка на macOS

Установи Xcode Command Line Tools, Rust, CMake и Qt 6. Через Homebrew:

```bash
xcode-select --install
brew install rustup-init cmake qt
rustup-init
```

Затем:

```bash
git clone https://github.com/YOUR_USERNAME/SpaceLens.git
cd SpaceLens
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Результат будет в `build/bin/`.

## Использование

1. Выбери папку или диск.
2. Нажми **Scan folder** для обычного анализа.
3. Выбери умный фильтр, чтобы увидеть крупнейшие найденные файлы соответствующей категории.
4. Нажми **Scan + duplicates**, чтобы сравнить кандидатов по хешу содержимого.
5. Дважды щёлкни по файлу, чтобы открыть папку, в которой он находится.

Поиск дубликатов запускается отдельно: для проверки хеша нужно прочитать содержимое каждого файла-кандидата. На медленных дисках и больших файлах эта операция может занять заметное время.

## Что важно знать

Категории определяются по именам папок и файлов. Это эвристика: нестандартные пути к кэшам могут не попасть в фильтры, а папки с похожими именами иногда могут быть классифицированы как кэш.

Docker-фильтр находит доступные папки и файлы хранения внутри выбранного пути. Текущая версия не обращается к Docker daemon, не перечисляет удалённые контексты и не разбирает виртуальный диск Docker Desktop изнутри. Данные Docker должны быть доступны текущему пользователю и находиться внутри сканируемого пути.

Размер — сумма логических размеров файлов, а не точное количество занятых блоков файловой системы. Жёсткие ссылки могут учитываться несколько раз. Символические ссылки не обходятся. Скрытые и исключённые Git файлы учитываются. Ошибки доступа и файлы, исчезнувшие во время сканирования, пропускаются и по возможности учитываются в статистике.

Treemap показывает папки первого уровня и пока не поддерживает интерактивный переход внутрь дерева. Списки крупных файлов ограничены по количеству элементов, чтобы не расходовать чрезмерно память на больших дисках.

Время сканирования не гарантируется: оно зависит от скорости накопителя, количества файлов и папок, прав доступа, типа файловой системы и сетевого расположения. Поиск дубликатов дополнительно читает содержимое файлов.

## Безопасность

SpaceLens — анализатор. Он не удаляет, не перемещает, не переименовывает и не изменяет файлы. В текущей версии нет функции очистки. Перед удалением найденного файла проверь его назначение вручную средствами операционной системы.

## Публикация на GitHub

1. На GitHub создай пустой репозиторий `SpaceLens`.
2. Не добавляй через форму GitHub README, License или `.gitignore`: они уже есть в проекте.
3. В терминале из папки проекта выполни:

```bash
git init
git add .
git commit -m "Initial SpaceLens release"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/SpaceLens.git
git push -u origin main
```

GitHub Actions будет собирать проект на Windows, Linux и macOS при push и pull request в `main`. Workflow проверяет сборку, но пока не публикует установщики и готовые бинарные релизы.

## Планы развития

См. [ROADMAP.md](ROADMAP.md).

## Лицензия

MIT. См. [LICENSE](LICENSE).
