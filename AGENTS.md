# AGENTS.md — CSVExporter Teal

Windows-only DLL plugin for **Automation: The Car Company Tycoon Game** that exports car data to CSV/JSON/JSONL/XML. Fork of csvExporter 2 → ExporterSDK (Camshaft Software). The game loads the DLL via the `AuCarExportDLL` C interface.

## Hard Rules (violating these breaks builds or game compatibility)

1. **No C++17.** csvExporter uses toolset v142 without `/std:c++17`. Forbidden: `inline` variables, structured bindings, `std::any/optional/variant/string_view`, `if constexpr`. Use `static const` instead of `inline` vars.
2. **Never modify `Include/`.** Shared with the game's source; changes break compatibility.
3. **PCH rules:** every `.cpp` in `AutomationExportExample/` must have `#include "stdafx.h"` as its absolute first include; no `.h` file may include `stdafx.h`. New `.cpp` files must also be added to `AutomationExportExample.vcxproj`.
4. **Tab indentation** in all C++ files. If an edit diff looks suspicious, check raw bytes — find/replace tools have corrupted tabs before.
5. **No `windows.h` macro names** as identifiers (`ERROR`, `WARNING`, `min`, `max`...). Logger uses `LoggerLevel::Error`, not `ERROR`.
6. **Two build configs must stay green:** `Release|x64` (Terso+) and `Release_AlRilma|x64` (Al-Rilma), selected by the `CSVE_ALRILMA_BUILD` define. Interface difference: Terso+ `AddExhaust` has an extra `endsInOutlet` param.
7. **Never push without explicit user permission.** Work on `main`; remote is `origin` → `https://github.com/EndfinityDev/csvExporter-teal.git`.

## Build

```powershell
K:\VisualStudio\MSBuild\Current\Bin\MSBuild.exe D:\Kitchen\csvExporter-teal\csvExporter.sln /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
# and again with Configuration=Release_AlRilma
```

- Python 3 (`py` on PATH) is needed for packaging; the build skips packaging if absent.
- Building a bare `.vcxproj` requires `/p:SolutionDir=<dir>`; building the `.sln` does not.
- Installer project uses v143 but is kept C++14-consistent with the DLL.

| Artifact | Path |
|---|---|
| DLL | `Builds\Release{,_AlRilma}\csvExporter_teal_x64.dll` |
| Installer EXE | `Builds\Installer\{Release,Release_AlRilma}\Installer_x64.exe` |
| Distribution ZIP + EXE | `Builds\.Distribution\` and `Builds\.Distribution_AlRilma\` |

### Packaging

```powershell
'1' | py BuildPackage.py   # Terso+ distribution
'2' | py BuildPackage.py   # Al-Rilma distribution
```

Installer pre-build step (`BuildInstallerPackage.py`) creates `binaries.zip`/`userfiles.zip` embedded into the EXE. After any DLL change, regenerate all 4 distribution artifacts.

## Architecture

- **`dllmain.cpp`** — exported interface functions (`extern "C"`, version 32); delegates to **`AuExpManager`** (`ExportManager.h/.cpp`), a singleton created in `BeginExport`, destroyed in `FreeAllData`. All export state lives there.
- **Export lifecycle:** game queries name/version/params → `BeginExport` → data fed (`AddLuaFloatData`, `AddLuaStringData`, `AddLuaFiles`, `AddPreviewImage`) → `EndExport` → poll `IsExportInProgress` → `FreeAllData`.
- **Output managers:** `CSVManager`, `JsonManager`, `JsonLinesManager`, `XmlManager` — constructed by `ExportManager::BuildSingleFile()`. All support appending multiple cars; `m_RequireSameCSVHeader` gates header validation (each manager's `CheckSameHeader()` shows a `MessageBoxManager` error on mismatch).
- **`FileUtils.h`** — shared encoding helpers: `ReadTextFile`, `WriteTextFile`, `DetectTextFileEncoding` (see Encoding).
- **User data:** `%LOCALAPPDATA%\AutomationGame\CSVExporter Teal\` — `Exports\`, `UserFiles\` (Lua/datasets/translations, `.ExportParams\` custom params, `Exports\manifest.json` history), `PreviewSettings.json` (auto-created with defaults). Prefs: `%LOCALAPPDATA%\AutomationGame\ExporterPrefs\CSVExporterTeal.prefs` (versioned migration V0→V3); version-check throttle file `CSVExporterTeal.tsc` lives in the same folder.
- **UI strings:** `UiTranslations` loads embedded `Resources/ui_translations.json` (resource 104); languages EN/DE/FR/RU/ZH, fallback chain to English then hardcoded default in `dllmain.cpp`.
- **Logging:** `Logger` singleton, 1 MB rotation ×5 backups. Logs: `CSVExporterTeal.log`, `-PreInit.log`, `-VersionCheck.log` in `%LOCALAPPDATA%\AutomationGame\CSVExporter Teal\Logs\`.
- **Networking:** `HTTPManager` (native WinHTTP/SChannel, 10 MB body cap) used by `VersionChecker`. No bundled TLS library.
- **Vendored deps:** `thirdparty/nlohmann/json`, `thirdparty/richgel999/miniz`. No external fetch.

## Encoding Rules

- **New files:** `WriteUTF8BOM` bool (default **off**, prefs V3). Off → UTF-8 without BOM (csvExporter 2 format). On → UTF-8 with BOM (Excel-safe). Applies to CSV and XML only; JSON/JSONL are always UTF-8 without BOM. UTF-16 LE is **never** written to new files.
- **Appending:** existing file's encoding wins, detected by `DetectTextFileEncoding`: BOM → UTF-8 with BOM; >25% NUL bytes in first 8 KiB → UTF-16 LE (legacy); else → UTF-8.
- **Known limitation (accepted):** UTF-16 LE files that are almost entirely CJK have few NUL bytes and misdetect as UTF-8.

## Key Source Layout

```
AutomationExportExample/   DLL project (csvExporter_teal_x64.dll)
  ExportManager.h/.cpp     core logic, singleton, user dirs, filename templates {car_name}/{date}/{time}/{datetime}
  CSVManager.*  JsonManager.*  JsonLinesManager.*  XmlManager.*   four output formats
  ExportPrefs.h            prefs V0→V3 migration
  FileUtils.h              text file encoding helpers
  Resources/               default Lua/datasets/translations (ui_translations.json embedded via csvExporter.rc)
Installer/                 installer EXE project
Shared/                    StringUtils.h, StringConverter.h, DirectoryManager.h, MessageBoxManager.h (header-only)
Include/                   game API headers — DO NOT MODIFY
```

## Testing

No automated test suite. Manual loop:

1. Build both Release configs.
2. Copy DLL to `[Steam]\steamapps\common\Automation\UE427\AutomationGame\Content\ExportPlugins\`.
3. Export in-game; inspect `%LOCALAPPDATA%\AutomationGame\CSVExporter Teal\` output and logs.
4. Append test: export two cars to the same file; verify both entries and header-mismatch error dialog when "Require Same Header" is on.

For logic-level checks (e.g. `FileUtils.h`), compile a standalone harness with `cl /I AutomationExportExample /I Shared` under `C:\Users\MAN-MADE\AppData\Local\Temp\opencode\`.

## Release

1. Build both configs; run `BuildPackage.py` for 1 and 2.
2. Verify 2 files in each `Builds\.Distribution*\` folder.
3. Attach to a GitHub release. Note: existing tag `v1.4` is immutable — use a new version tag for new releases.