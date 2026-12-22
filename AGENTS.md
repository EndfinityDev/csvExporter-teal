# AGENTS.md — AI Agent Guide for CSVExporter Teal

## Project Overview

CSVExporter Teal is a Windows-only DLL plugin for **Automation: The Car Company Tycoon Game** that exports car data to CSV, JSON, or XML files. It is a fork of [CSVExporter 2](https://github.com/EndfinityDev/csvExporter), which itself derives from Camshaft Software's [ExporterSDK](https://github.com/AutomationStaff/ExporterSDK).

The game loads the DLL at runtime via the `AuCarExportDLL` C interface defined in `Include/AuCarExportDLL.h`. There are two variants of this interface: one for the current game version ("Terso+") and one for the older "Al-Rilma" version, selected at compile time via the `CSVE_ALRILMA_BUILD` preprocessor define.

---

## Repository Layout

```
csvExporter.sln                  # Visual Studio solution (2 projects)
AutomationExportExample/         # Main DLL project (csvExporter_teal_x64.dll / _x86.dll)
  AutomationExportExample.vcxproj
  dllmain.cpp                    # Implements the AuCarExportDLL interface functions
  ExportManager.h/.cpp           # Core export logic (singleton AuExpManager)
  CSVManager.h/.cpp              # CSV file writing (header matching, row output, RFC 4180 quoting)
  JsonManager.h/.cpp             # JSON file export manager (also provides SerializeLuaDataEntry)
  JsonLinesManager.h/.cpp        # JSON Lines (.jsonl) file export manager
  XmlManager.h/.cpp              # XML file export manager
  ExportCustomParams.h           # Custom string/bool param structs + prefs serialization
  ExportCustomParamsManager.h/.cpp  # Loads .ExportParams JSON files from user data dir
  ExportPrefs.h                  # Loads/saves exporter preferences from AppData (versioned migration V0→V1→V2→V3; V3 adds WriteUTF8BOM)
  Logger.h/.cpp                  # File logger with rotation (singleton, 1MB limit, keeps 5 backups)
  UiTranslations.h/.cpp          # UI localization system (embedded JSON, fallback chain)
  ExportManifest.h/.cpp          # Export history tracking (last 100 exports in manifest.json)
  PreviewSettings.h/.cpp         # Configurable preview camera/image settings
  LuaDataHeader.h/.cpp           # Lua header parsing (includes per-column Precision field)
  DataType.h/.cpp                # Data type enums and mapping tables (float, string, integer, boolean, datetime)
  HTTPManager.h/.cpp             # HTTPS requests (x64 only, uses OpenSSL)
  JSONFileManager.h/.cpp         # JSON file loading utilities
  VersionChecker.h/.cpp          # Checks GitHub for newer releases (x64 only)
  BuildDate.h                    # Compile-time date constant used as version number
  Image.h/.cpp                   # Image processing for preview textures
  DDSHeader.h/.cpp               # DDS texture format handling
  FileUtils.h                    # File utility helpers
  Resources/                     # Bundled default Lua/dataset/translation/UI-translation files
  csvExporter.rc                 # Win32 resource script
  stdafx.h/.cpp                  # Precompiled header
Installer/                       # Installer EXE project (Installer_x64.exe / _x86.exe)
  Installer.vcxproj
  Main.cpp                       # Win32 GUI installer (finds game folder, extracts DLLs)
  InstallationManager.h/.cpp     # ZIP extraction from embedded resources
  GameLocationManager.h          # Steam registry-based game folder detection
  RegistryManager.h              # Windows registry helpers
  resource.h / resource.rc       # Embeds binaries.zip and userfiles.zip as resources
Shared/                          # Header-only utilities shared between projects
  StringUtils.h
  StringConverter.h              # UTF-8 <-> UTF-16 conversion via WinAPI
  DirectoryManager.h
  MessageBoxManager.h
Include/                         # Game API headers (DO NOT MODIFY — shared with game)
  AuCarExport.h
  AuCarExportDLL.h               # Terso+ interface (version 32)
  AuCarExport_AlRilma.h
  AuCarExportDLL_AlRilma.h
thirdparty/                      # Vendored dependencies (no external fetch needed)
  nlohmann/json/                 # JSON parsing
  openssl/                      # TLS for HTTPS (x64 libs only)
  richgel999/miniz/             # ZIP compression (used by Installer)
  yhirose/cpp-httplib/          # HTTP client library
Example_UserFiles/               # Example user customization files shipped with distribution
Docs/                            # ReadMe.txt distributed to users
PropertySheets/                  # MSBuild property sheets
  LocalSecrets.props.example     # Template for optional build secrets (not required)
BuildPackage.py                  # Interactive script: packages final distribution files
BuildInstallerPackage.py         # Non-interactive: creates binaries.zip/userfiles.zip for installer
BuildSolution.py                 # Convenience script: builds Release x64 + x86
```

---

## Build System

### Toolchain

- **Visual Studio 2022** with MSBuild
- **csvExporter project**: Platform toolset **v142** (VS 2019), no C++17 (`/std:c++17` is NOT enabled)
- **Installer project**: Platform toolset **v143** (VS 2022)
- **Python** (`py` launcher on PATH): Required for packaging scripts; build skips packaging if absent

### Solution Configurations

| Configuration | Purpose |
|---|---|
| `Release\|x64` | Optimized, full features (HTTPS, version checking) |
| `Release\|x86` | Optimized, no OpenSSL (no HTTPS/version check) |
| `Release_AlRilma\|x64` | Same but for Al-Rilma game version |
| `Release_AlRilma\|x86` | Same but for Al-Rilma game version, 32-bit |
| `Debug\|*` | Debug builds (same platform split) |

### Building from Command Line

MSBuild path (adjust to your VS installation):
```powershell
K:\VisualStudio\MSBuild\Current\Bin\MSBuild.exe csvExporter.sln /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
```

Both `.vcxproj` files contain a `BuildOtherPlatform` target that automatically builds the opposite platform after each build completes. This ensures both x64 and x86 outputs are always fresh. A `_SkipCrossPlatformBuild=true` guard prevents infinite recursion.

**Important**: When invoking MSBuild directly on a `.vcxproj` (not the `.sln`), you must pass `/p:SolutionDir=<path-to-solution-dir>` explicitly, or include/library paths will resolve incorrectly.

### Output Locations

| Artifact | Path |
|---|---|
| DLL (Terso+) | `Builds\Release\csvExporter_teal_{x64,x86}.dll` |
| DLL (Al-Rilma) | `Builds\Release_AlRilma\csvExporter_teal_{x64,x86}.dll` |
| Installer EXEs | `Builds\Installer\{Release,Release_AlRilma}\Installer_{x64,x86}.exe` |
| Distribution (Terso+) | `Builds\.Distribution\csvExporter_teal.zip`, `..._Installer_{x64,x86}.exe` |
| Distribution (Al-Rilma) | `Builds\.Distribution_AlRilma\csvExporter_teal_AlRilma.zip`, `..._Installer_{x64,x86}_AlRilma.exe` |

### Distribution Packaging Flow

1. Build csvExporter for both platforms (automatic via cross-platform target)
2. Build Installer — its pre-build step runs `BuildInstallerPackage.py`, which creates `binaries.zip` (both DLLs) and `userfiles.zip` (example files) in `Builds\.Distribution{appendix}\Installer\`. These get compiled into the Installer EXE as Win32 resources.
3. Run `BuildPackage.py` interactively (select 1 for Terso+, 2 for Al-Rilma) — creates the manual-install ZIP and copies the Installer EXEs into the distribution folder.

To produce all 6 distribution files non-interactively:
```powershell
echo "1" | py BuildPackage.py   # Terso+
echo "2" | py BuildPackage.py   # Al-Rilma
```

---

## Architecture & Key Concepts

### Plugin Interface

The DLL exports functions declared in `Include/AuCarExportDLL.h` using `__declspec(dllexport)` and `extern "C"` linkage. The game calls these in a specific order during export. The interface version (`AUCAREXPORT_DLL_INTERFACE_VERSION = 32`) must match what the game expects.

Two header variants exist:
- `AuCarExportDLL.h` — Terso+ (current game)
- `AuCarExportDLL_AlRilma.h` — Al-Rilma (older game), selected via `CSVE_ALRILMA_BUILD`

Key difference: `AddExhaust` has an extra `endsInOutlet` parameter in Terso+.

### Export Lifecycle

1. Game calls `GetExporterName`, `GetExporterVersion`, `GetRequiredStringDataCount/Data`, `GetRequiredBoolDataCount/Data` to populate the UI
2. User clicks Export → `BeginExport` is called
3. Game feeds data: `AddLuaFloatData`, `AddLuaStringData`, `AddLuaFiles`, `AddPreviewImage`, etc.
4. `EndExport` — finalize and write files
5. `IsExportInProgress` — polled until false (for async operations)
6. `FreeAllData` — cleanup

### Singleton Pattern

`AuExpManager` is a singleton created in `BeginExport` and destroyed in `FreeAllData`. All state lives in this class. Access via `AuExpManager::GetInstance()`.

### User Data Directories

- **AppData root**: `%LOCALAPPDATA%\AutomationGame\CSVExporter Teal\`
- **Exports**: `{AppData}\Exports\`
- **User files**: `{AppData}\UserFiles\` (Lua scripts, datasets, translations)
- **Custom params**: `{AppData}\UserFiles\.ExportParams\` (JSON files defining custom export parameters)
- **Preferences**: `{AppData}\.ExportPrefs\` (saved parameter values)

Constants are defined in `ExportManager.cpp`:
- `AuExpManager::APPDATA_EXPORTER_DIR` = `L"\\CSVExporter Teal\\"`
- `AuExpManager::APPDATA_EXPORTER_PREFS_DIR` = `L".ExportPrefs\\"`

### Custom Parameters System

Users can define custom string/boolean export parameters via JSON files in `.ExportParams\`. These are loaded by `ExportCustomParamsManager::LoadParameterJSONs()` and displayed alongside built-in parameters. Parameter values can optionally be fetched from the web (x64 only). Preferences for these params are saved/loaded via `ExportCustomStringParamPrefs` and `ExportCustomBoolParamPrefs` in `ExportCustomParams.h`.

### Version Checking

`VersionChecker.cpp` queries the GitHub API for the latest release. Only compiled in for x64 (requires OpenSSL). Uses `HTTPManager` for HTTPS requests. Log file: `CSVExporterTeal-VersionCheck.log`.

### Logging

`Logger` is a singleton with automatic log rotation. The main log rotates at 1MB, keeping up to 5 backup files (`.log.1` through `.log.5`). PreInit and VersionCheck logs are excluded from rotation. Multiple log files are used:
- `CSVExporterTeal.log` — main export log (with rotation)
- `CSVExporterTeal-PreInit.log` — pre-initialization logging (UI parameter gathering)
- `CSVExporterTeal-VersionCheck.log` — version check logging

Log levels use `LoggerLevel` enum (`Debug`, `Info`, `Warning`, `Error`) — note these were renamed from `DEBUG`/`INFO`/`WARNING`/`ERROR` to avoid collisions with Windows API macros defined in `windows.h`.

### Output Formats

The exporter supports four output formats selected via the `OutputFormat` string parameter:
- **CSV** — RFC 4180 compliant quoting for values containing commas, quotes, or newlines. Each export overwrites the file (or appends rows if "Require Same Header" is enabled).
- **JSON** — Pretty-printed with 2-space indentation via `JsonManager`. Files are JSON **arrays** of car entries. When exporting to an existing file, new cars are appended as additional array elements rather than overwriting. Each car entry has `car_name`, `exporter_version`, `export_format`, and a `data` array of `{header, lua_name, value, type}` objects.
- **JSONL** (JSON Lines) — One compact car entry per line via `JsonLinesManager`, same entry structure as JSON. Appends add a new line. The data-entry serializer is shared with `JsonManager` via the free function `SerializeLuaDataEntry()`.
- **XML** — Proper XML declaration with `<cars>` root element via `XmlManager`. New files get a full `<?xml ...?><cars>...</cars>` wrapper. Existing files have new `<car>` elements inserted before the closing `</cars>` tag. Each `<car>` element has `name`, `exporter_version`, and `export_format` attributes, with child `<data key="..." type="...">` elements.

**CSV/XML file encoding**: controlled by the `WriteUTF8BOM` boolean parameter (`ExporterBoolData_WriteUTF8BOM`, default on, prefs V3). When enabled, CSV and XML files are written as UTF-8 with BOM; when disabled, they keep the legacy UTF-16 LE encoding. JSON/JSONL are always UTF-8. Appending to an existing file always matches the existing file's encoding (detected via `FileUtils::FileStartsWithUtf8Bom`). The shared helpers live in `FileUtils.h` (`ReadTextFile`, `FileStartsWithUtf8Bom`, `WriteTextFile`).

### Multi-Car Append & Header Validation

All four output formats support appending multiple cars to the same file. The `m_RequireSameCSVHeader` boolean (set from the game's "Require Same Header" checkbox) controls whether header validation is performed when writing to an existing file:

- **CSV**: Already had this behavior — validates that column headers match before appending rows.
- **JSON**: `JsonManager::CheckSameHeader()` reads the existing JSON array, extracts `lua_name` fields from `existingArray[0]["data"]`, and compares against the current export's headers. Shows a `MessageBoxManager` error dialog on mismatch.
- **JSONL**: `JsonLinesManager::CheckSameHeader()` parses the first line as JSON and compares its `data[].lua_name` sequence against the current export's headers. Shows a `MessageBoxManager` error dialog on mismatch.
- **XML**: `XmlManager::CheckSameHeader()` parses `key="..."` attributes from the first `<car>` block's `<data>` elements using line-by-line parsing, and compares against the current export's headers. Shows a `MessageBoxManager` error dialog on mismatch.

`JsonManager`, `JsonLinesManager` and `XmlManager` receive the `requireSameHeader` flag via their constructors:
```cpp
JsonManager(std::wstring filepath, bool prettyPrint, bool requireSameHeader);
JsonLinesManager(std::wstring filepath, bool requireSameHeader);
XmlManager(std::wstring filepath, bool prettyPrint, bool requireSameHeader);
```

The wiring happens in `ExportManager::BuildSingleFile()`:
```cpp
JsonManager jsonManager(..., true, m_RequireSameCSVHeader);
JsonLinesManager jsonLinesManager(..., m_RequireSameCSVHeader);
XmlManager xmlManager(..., true, m_RequireSameCSVHeader);
```

### Filename Templates

The File Name parameter supports placeholder templates, expanded in `AuExpManager::Init()` before illegal-character sanitization: `{car_name}`, `{date}` (YYYY-MM-DD), `{time}` (HH-MM-SS) and `{datetime}` (date + space + time). Expansion uses `StringUtils::ReplaceAll` (Shared/StringUtils.h).

### Export Manifest

`ExportManifest` records each export to `{AppData}\UserFiles\Exports\manifest.json`. Stores the last 100 exports with car name, file path, ISO 8601 timestamp, exporter version, locale, and output format.

### Preview Settings

`PreviewSettings` loads configurable preview image parameters from `{AppData}\.PreviewSettings.json`:
- Width (default 500), Height (default 281), FOV (default 17.0)
- CameraDistanceMultiplier (default 3.5), CameraHeightMultiplier (default 0.5)

Settings are cached on first load but re-read each export for live updates. If the settings file doesn't exist or fails to parse, defaults are automatically written to disk so users can discover and edit the file.

### UI Localization

`UiTranslations` provides localized labels/tooltips for the plugin UI. Translations are loaded from an embedded JSON resource (`IDR_UI_TRANSLATIONS_FILE = 104`). Supports English, German, French, Russian, Chinese with fallback chain: requested language → English → default string.

---

## Known Constraints & Gotchas

### No C++17

The csvExporter project uses toolset v142 without `/std:c++17`. Do NOT use:
- `inline` variables (requires C++17) — use `static const` instead
- Structured bindings
- `std::any`, `std::optional`, `std::variant`, `std::string_view`
- If-constexpr or other C++17 language features

The Installer project uses v143 but should be kept consistent.

### Windows API Macro Collisions

`windows.h` (included via `stdafx.h`) defines macros like `ERROR`, `WARNING`, `min`, `max`, etc. Never use these as enum values, variable names, or identifiers in code that includes `stdafx.h`. For example, the logger enum uses `LoggerLevel::Error` not `LoggerLevel::ERROR`.

### Tab Indentation

All C++ source files use **tabs** for indentation. The `single_find_and_replace` tool has historically corrupted tab-indented files by introducing extra whitespace during replacements. After any edit to a `.cpp` or `.h` file, verify indentation is correct by inspecting raw bytes if the diff looks suspicious.

### Static Globals in Headers

Several headers define `static const` globals (e.g., `LOGGER_PATH` in `Logger.h`, `CSVDataTypeMap` in `DataType.h`, `JSONSchemaResultTypeMap` in `ExportPrefs.h`). These create duplicate copies per translation unit. Without C++17 `inline`, the proper fix would be moving definitions to `.cpp` files with `extern` declarations, but this has not been done. COMDAT folding handles deduplication in practice for these small constants.

### x86 Limitations

The x86 build does NOT define `CPPHTTPLIB_OPENSSL_SUPPORT` and does NOT link against OpenSSL. This means:
- No HTTPS support
- No version checking
- Web-based custom parameter fetching is unavailable

Only the x64 DLL has full functionality.

### Precompiled Headers

The csvExporter project uses precompiled headers (`stdafx.h`). Rules:
- All `.cpp` files must have `#include "stdafx.h"` as their **absolute first** include line
- Header files (`.h`) included by those `.cpp` files must **NOT** re-include `stdafx.h` — this breaks the PCH mechanism
- New `.cpp` files must either use `#include "stdafx.h"` as their first include or be configured to skip PCH in the `.vcxproj`

### Win32 vs x64 Platform Naming

In the `.vcxproj` files, the 32-bit platform is named `Win32` internally, but the solution maps it to `x86`. When passing `/p:Platform=` to MSBuild for the project directly, use `Win32` for 32-bit.

### Pre-existing Indentation Issues in ExportManager.h

`ExportManager.h` has some pre-existing indentation inconsistencies (extra tabs on certain member declarations like `m_FileName`, `m_Delimiter`, and the `m_OutputFormat` comment). These are cosmetic and don't affect compilation, but be aware when editing near those lines.

### Include/AuCarExportDLL.h Must Not Be Modified

These headers are shared with the game's source code. Changing them will break compatibility.

---

## Common Tasks

### Adding a New Source File

1. Add the `.cpp` and `.h` files to `AutomationExportExample/`
2. The `.h` file must NOT include `stdafx.h` — only the `.cpp` file should
3. The `.cpp` file must have `#include "stdafx.h"` as its first include line
4. Add them to `AutomationExportExample.vcxproj` in the appropriate `<ItemGroup>`:
   ```xml
   <ClCompile Include="YourFile.cpp" />
   <ClInclude Include="YourFile.h" />
   ```
5. If the `.cpp` doesn't need PCH, add a `<PrecompiledHeader>` override like `dllmain.cpp` has
6. Rebuild all 4 release configurations to verify

### Modifying the Plugin Interface Behavior

The exported functions live in `dllmain.cpp`. The actual work is delegated to `AuExpManager` (in `ExportManager.h/.cpp`). Most changes will be in `ExportManager.cpp`.

### Testing Changes

There is no automated test suite. To test:
1. Build the DLL
2. Copy it to `[Steam]\steamapps\common\Automation\UE427\AutomationGame\Content\ExportPlugins\`
3. Launch Automation and export a car
4. Check `%LOCALAPPDATA%\AutomationGame\CSVExporter Teal\` for output and logs

To test multi-car append behavior:
1. Export a car to a specific filename with JSON or XML format
2. Export a second car to the same filename
3. Verify the output file contains both cars (JSON array should have 2 elements; XML should have 2 `<car>` blocks inside `<cars>`)
4. Test header mismatch: change the Lua script between exports and verify the error dialog appears when "Require Same Header" is checked

### Creating a Release

1. Build all 4 release configurations (or just `Release|x64` and `Release_AlRilma|x64` — cross-platform targets handle the rest)
2. Run `BuildPackage.py` for both variants
3. Verify 6 files in `Builds\.Distribution\` and `Builds\.Distribution_AlRilma\`
4. Create a GitHub release with the distribution files attached

---

## Git Workflow

- **Main branch**: `main` on `https://github.com/EndfinityDev/csvExporter-teal.git`
- **Remote**: `origin`
- Commit messages should describe what changed and why
- Always verify builds succeed before pushing
