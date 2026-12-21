# CSVExporter Teal

An exporter plugin for [Automation: The Car Company Tycoon Game](https://automationgame.com/)
that exports car data to CSV, JSON, or XML files for use in spreadsheets, analysis tools, and other
external workflows.

This is a vibecoded version of [CSVExporter 2](https://github.com/EndfinityDev/csvExporter),
which itself is a heavily reworked edition of the original [Exporter SDK](https://github.com/AutomationStaff/ExporterSDK).

---

## Features

- Export any car's data to CSV, JSON, or XML files
- Combine multiple cars into a single file by reusing the same file name
- Fully customizable via Lua scripts, dataset definitions, and translation files
- Locale-aware formatting (e.g. export decimal numbers with comma separators)
- Custom export parameters that can optionally fetch values from the internet
- Multiple output formats: CSV (with RFC 4180 quoting), JSON, and XML
- Configurable number precision per column in dataset definitions
- New data types: INTEGER, BOOL, DATETIME for better type fidelity
- Auto-open export folder after successful export
- UI localization support (English, German, French, Russian, Chinese)
- Configurable preview image settings (resolution, FOV, camera position)
- Automatic log rotation to prevent excessive disk usage
- Export history tracking with manifest file

---

## Usage

1. Once you have a car you're ready to export, open the car export screen in Automation
   and select **CSVExporter Teal** from the dropdown in the top-right corner of the screen.
2. Fill out the export parameters to your liking (see [Export Parameters](#export-parameters) below)
   and press **Export**.
3. Find the exported data in the AppData folder (see below). Tip: press the **Open Folder**
   button at the end of the export to quickly open the output location.
4. **Tip:** You can export several cars into one file by using the same file name.

---

## Installation

The `.dll` files are installed into:
`[YOUR STEAM LOCATION]\Steam\steamapps\common\Automation\UE427\AutomationGame\Content\ExportPlugins`. **To uninstall**, simply delete the `csvExporter_teal` `.dll` files from that folder.

Exported files are saved to:
`C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\Exports`.


Example user files are extracted to:
`C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\UserFiles`. See these files to learn how to customize CSVExporter.

---

## Export Parameters

| Parameter | Description |
|-----------|-------------|
| **Car Name** | The name of the car displayed in its row in the CSV file. |
| **File Name** | The name of the output file the data is exported to. Reuse the same name across multiple cars to export them into one file. |
| **CSV Delimiter** | The character(s) used to separate columns of data in the CSV file. |
| **Output Format** | The output file format: `csv`, `json`, or `xml`. Defaults to `csv`. |
| **Lua File** | The name of the Lua code file in the user data folder, executed during export. `.lua` extension is added automatically if omitted. Leave blank to use the default. Multiple names can be given, separated by commas, loaded in order. `*` injects the default file into the order. |
| **Dataset File** | The name of the dataset JSON file that pairs Lua data to CSV columns. `.json` extension added automatically. Leave blank for default. Multiple names comma-separated, loaded in order. `*` injects the default. |
| **Translations File** | The name of the translations JSON file used to convert internal Automation strings into readable versions. `.json` extension added automatically. Leave blank for default. Multiple names comma-separated, loaded in order. `*` injects the default. |
| **Locale** | The system locale used for data and text formatting (e.g. `en-US`, `en-GB`, `ru-RU`). Useful for exporting floating-point numbers with a comma decimal separator when paired with a custom delimiter (`;` recommended). |
| **Require Same Header** | If checked, writing to an existing file with a mismatched header throws an error. Otherwise rows are written even if they don't match the header. |
| **Auto-Open Export Folder** | If checked, automatically opens Windows Explorer at the export folder after a successful export. |

Additional export parameters can be added with custom user files. These custom parameters
can also fetch their values from the internet if configured to do so — see the example
user files to learn how to set them up.

### Dataset File Format

The dataset JSON file defines which data columns appear in the export and how they are formatted.
Each entry maps a Lua data key to a display header and data type:

```json
{
    "TopSpeed": {"Translation": "Top Speed (km/h)", "DataType": "float", "unit": "KM/H"},
    "GearCount": {"Translation": "Gear Count", "DataType": "integer"},
    "HasABS": {"Translation": "Has ABS", "DataType": "boolean"},
    "ModelYear": {"Translation": "Model Year", "DataType": "float", "Precision": 0}
}
```

Supported fields per entry:

| Field | Required | Description |
|-------|----------|-------------|
| `Translation` | Yes | The visible column header text. |
| `DataType` | Yes | One of: `float`, `string`, `integer`, `boolean`, `datetime`, `exporter_version`, `car_name`. |
| `Precision` | No | Decimal places for float values. `-1` or omitted = default 6 decimals. `0` = integer display. |
| `DoNotTranslate` | No | If `true`, the Translation string is used as-is without lookup. |
| `unit` | No | Informational metric unit label (not used by the exporter). |
| `unit_imperial` | No | Informational imperial unit label (not used by the exporter). |

### Translation File Format

Translation files map internal Automation enum names to human-readable strings. The file is a
flat JSON object where each key is an internal name and each value is its display text:

```json
{
    "Aspiration_Turbo_Name": "Turbocharged",
    "Chassis_Monocoque_Name": "Monocoque",
    "DriveType_LongRWD_Name": "Longitudinal RWD"
}
```

Keys that are not found in any loaded translation file are passed through as-is. Multiple
translation files can be specified (comma-separated) and are merged — later files do not
overwrite entries from earlier ones. A custom translation file can override specific entries
from the default file by listing it first with `*`:

```
*, my_overrides
```

This loads the default translations first, then applies your overrides on top.

### Custom Export Parameters

Custom parameters add extra input fields to the export UI. They are defined as JSON files in the
`.ExportParams` folder inside the user data directory:

`C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\UserFiles\.ExportParams\`

Both `.json` and `.jsonc` (JSON with comments) files are supported. Each file must contain either
a JSON array of parameter definitions or a JSON object whose values are arrays of parameter
definitions.

Each parameter entry supports these fields:

| Field | Required | Description |
|-------|----------|-------------|
| `type` | Yes | `"string"` (or `"str"`) for text inputs, `"bool"` (or `"boolean"`) for checkboxes. |
| `luaName` | Yes | The variable name exposed to Lua scripts under `ExportParameters.StringParameters` or `ExportParameters.BoolParameters`. Must be a valid Lua identifier. |
| `label` | No | Display label shown in the export UI. Defaults to `luaName` if omitted. |
| `tooltip` | No | Tooltip text shown on hover. |
| `defaultValue` | No | Initial value. For strings, a text value. For booleans, `true` or `false`. |
| `save` | No | If `true`, the user's input is saved after export and restored when the export screen is reopened. Defaults to `false`. |
| `web` | No | Web request configuration (x64 builds only). See below. |

Example — simple string and boolean parameters:

```json
[
  {
    "type": "string",
    "label": "Builder Name",
    "tooltip": "Your name or studio name",
    "luaName": "builder_name",
    "defaultValue": "Anonymous",
    "save": true
  },
  {
    "type": "bool",
    "label": "Convert To Imperial",
    "tooltip": "Convert metric values to US imperial units",
    "luaName": "ConvertToImperial",
    "defaultValue": false,
    "save": true
  }
]
```

The values are available in Lua as `ExportParameters.StringParameters.luaName` and
`ExportParameters.BoolParameters.luaName`.

#### Web-Fetched Parameter Values (x64 only)

A parameter can optionally fetch its value from a web endpoint by adding a `web` block. This is
useful for looking up external data during export. The `web` block supports:

| Field | Required | Description |
|-------|----------|-------------|
| `type` | Yes | `"text"` for raw response body, `"json"` for parsed JSON. Boolean parameters cannot use `"text"`. |
| `url.host` | Yes | Protocol and hostname (e.g. `"https://api.example.com"`). |
| `url.path` | No | URL path. Defaults to `"/"`. |
| `url.params` | No | Array of query parameters. Each element is either `["key", value]` or `{"name": "key", "value": value}`. |
| `schema` | For `json` type | Describes how to extract the value from the JSON response. Can be an object (for dictionary responses) or an array (for array responses). Keys map to expected types: `"string"`, `"int"`, `"float"`, `"bool"`, `"num"`, or `"any"`. |
| `allowedStatuses` | No | HTTP status codes considered successful. Defaults to `[200]`. |
| `textOnFail` | No | If `true`, the raw response body is used as the value even when the status code is not in `allowedStatuses`. |

### Preview Image Settings

The exporter can generate a preview screenshot of each car during export. The camera position,
field of view, and image resolution are configurable via a JSON settings file that is
automatically created on first use at:

`C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\.PreviewSettings.json`

| Setting | Default | Description |
|---------|---------|-------------|
| `Width` | 500 | Preview image width in pixels |
| `Height` | 281 | Preview image height in pixels |
| `FOV` | 17.0 | Camera field of view in degrees |
| `CameraDistanceMultiplier` | 3.5 | Distance from the car (multiplied by car length) |
| `CameraHeightMultiplier` | 0.5 | Camera height above the car (multiplied by car length) |

Edit this file between exports to adjust the preview — changes take effect immediately without
restarting the game. If the file is deleted or becomes invalid, defaults are restored automatically.

---

## Links

- [Download page (Releases)](https://github.com/EndfinityDev/csvExporter-teal/releases)
- [Source code](https://github.com/EndfinityDev/csvExporter-teal/)

---

## Building from Source

### Prerequisites

- Windows 10/11
- [Microsoft Visual Studio 2022](https://visualstudio.microsoft.com/vs/) with the
  **Desktop development with C++** workload
- **Python** (optional) — only needed to package the installer's distribution archives.
  The build looks for the `py` launcher on `PATH` and skips packaging if it isn't found.

All third-party dependencies are vendored in the repository, so there is nothing to
fetch, install, or configure manually:

| Library | Used for |
|---------|----------|
| [nlohmann/json](https://github.com/nlohmann/json) | JSON parsing — dataset and translation files |
| [OpenSSL](https://www.openssl.org/) | HTTPS support for outbound web requests |
| [richgel999/miniz](https://github.com/richgel999/miniz) | ZIP compression/decompression |
| [yhirose/cpp-httplib](https://github.com/yhirose/cpp-httplib) | HTTP client |

Licenses for each of these are included in their respective `thirdparty/` folder.

The projects do not link against anything outside the repository.

### Clone the repository
```
git clone https://github.com/EndfinityDev/csvExporter-teal.git
cd csvExporter-teal
```

### Open the solution

Open `csvExporter.sln` in Visual Studio 2022. The solution contains two projects:

| Project | Description |
|---------|-------------|
| **csvExporter** | The exporter plugin loaded by Automation |
| **Installer** | Setup program that installs the plugin and its accompanying user assets |

### Choose a configuration and platform

**Configurations**

| Configuration | Description |
|---------------|-------------|
| `Debug` | Build with debug information |
| `Release` | Optimized build |
| `Debug_AlRilma` | `Debug` build for Al-Rilma version of Automation |
| `Release_AlRilma` | `Release` build for Al-Rilma version of Automation |

**Platforms**

| Platform | Notes |
|----------|-------|
| `x64` | Full feature set, including HTTPS and remote version checking |
| `x86` | Built without OpenSSL, so certain web features are unavailable, including remote version checking |

### Optional: enable remote version checking

The repository ships `LocalSecrets.props.example`. To enable the web requests used to
check for newer plugin versions:

1. Copy `LocalSecrets.props.example` to `LocalSecrets.props`
2. Fill in the settings it describes

`LocalSecrets.props` is **not** required — if it is absent the projects build normally,
just without version checking.

### Build

Select **Build → Build Solution** (`Ctrl+Shift+B`).

The only custom build step in the solution belongs to the installer project, and it
invokes one of the Python packaging scripts via `py`. If the `py` launcher isn't on your
`PATH` the step is skipped and the packaged archives are not automatically regenerated in the pre-build step of the installer.

### Deploy a build

The plugin `.dll` is picked up automatically by Automation from its export plugins
folder. Copy the built `.dll` into:
`[YOUR STEAM LOCATION]\Steam\steamapps\common\Automation\UE427\AutomationGame\Content\ExportPlugins`.
Start the game and select **CSVExporter Teal** from the dropdown on the car export screen
to confirm it loaded.

---

## License

This project is a derivative of [ExporterSDK](https://github.com/AutomationStaff/ExporterSDK)
by Camshaft Software PTY LTD, licensed under [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/).
The majority of this codebase has been rewritten or replaced.

See [LICENSE](./LICENSE.txt) for the full license text.