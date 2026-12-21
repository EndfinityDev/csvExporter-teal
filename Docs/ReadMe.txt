The .dll files are installed into:
"[YOUR STEAM LOCATION]\Steam\steamapps\common\Automation\UE427\AutomationGame\Content\ExportPlugins".
If you wish to uninstall the exporter - delete the csvExporter_teal .dll files from this folder.

Exported files are saved to:
"C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\Exports".

Example user files (AutomationGame folder in manual installation archive) are extracted to:
"C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\UserFiles".
See these files to learn how to customize CSVExporter.

To run the exporter, open the car export screen in Automation and select CSVExporter Teal in the dropdown in the top right corner of the screen.
Adjust the export settings to your needs and press the export button. 
You may press the "Open Folder" button at the end of the export process to quickly open the output location.

Exporter parameters:
- Car Name: The name of the car displayed in its row in the output file;
- File Name: The name of the output file the data will be exported to. You can use the same name across multiple cars to export them into one file;
- CSV Delimiter: The character(s) used to separate columns of data in the CSV file;
- Output Format: The output file format: csv, json, or xml. Defaults to csv;
- Lua File: The name of the Lua code file in the CSVExporter Teal user data folder. A .lua extension is added automatically if one is not provided. The default file is used if left blank. Multiple files names can be provided separated by commas, they will be loaded in the provided order. "*" can be used to inject the default file into the order;
- Dataset File: The name of the dataset JSON file in the CSVExporter Teal user data folder. A .json extension is added automatically if one is not provided. The default file is used if left blank. Multiple files names can be provided separated by commas, they will be loaded in the provided order. "*" can be used to inject the default file into the order;
- Translations File: The name of the translations JSON file in the CSVExporter Teal user data folder. A .json extension is added automatically if one is not provided. The default file is used if left blank. Multiple files names can be provided separated by commas, they will be loaded in the provided order. "*" can be used to inject the default file into the order;
- Locale: The system locale to use for data and text formatting. Can be used along with a custom delimiter to export decimal point numbers with commas as delimiters. Examples: en-US, en-GB, ru-RU;
- Require Same Header: If checked, when writing to an existing file with a mismatched header the exporter will throw an error. Otherwise it will write rows even if they don't match the header;
- Auto-Open Export Folder: If checked, automatically opens Windows Explorer at the export folder after a successful export;
Additional export parameters can be added with custom user files. These custom parameters can also fetch their values from the internet if configured to do so. See example user files to learn how to set them up.

Translation file format:
Translation files map internal Automation enum names to human-readable strings. The file is a flat JSON object where each key is an internal name and each value is its display text. Example:
{"Aspiration_Turbo_Name": "Turbocharged", "Chassis_Monocoque_Name": "Monocoque"}
Keys that are not found in any loaded translation file are passed through as-is. Multiple translation files can be specified (comma-separated) and are merged. A custom translation file can override specific entries from the default file by listing it first with "*": *, my_overrides

Custom export parameters:
Custom parameters add extra input fields to the export UI. They are defined as JSON files (.json or .jsonc) in the .ExportParams folder inside the user data directory:
"C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\UserFiles\.ExportParams\"
Each file must contain either a JSON array of parameter definitions or a JSON object whose values are arrays of parameter definitions. Supported fields per entry:
- type (required): "string" (or "str") for text inputs, "bool" (or "boolean") for checkboxes;
- luaName (required): The variable name exposed to Lua scripts under ExportParameters.StringParameters or ExportParameters.BoolParameters. Must be a valid Lua identifier;
- label (optional): Display label shown in the export UI. Defaults to luaName if omitted;
- tooltip (optional): Tooltip text shown on hover;
- defaultValue (optional): Initial value. For strings, a text value. For booleans, true or false;
- save (optional): If true, the user's input is saved after export and restored when the export screen is reopened. Defaults to false;
- web (optional): Web request configuration (x64 builds only). See example files for details.
Values are available in Lua as ExportParameters.StringParameters.luaName and ExportParameters.BoolParameters.luaName.

Preview image settings:
The exporter can generate a preview screenshot of each car during export. The camera position, field of view, and image resolution are configurable via a JSON settings file that is automatically created on first use at:
"C:\Users\[USER]\AppData\Local\AutomationGame\CSVExporter Teal\.PreviewSettings.json"
Available settings (edit between exports; changes take effect immediately):
- Width (default 500): Preview image width in pixels;
- Height (default 281): Preview image height in pixels;
- FOV (default 17.0): Camera field of view in degrees;
- CameraDistanceMultiplier (default 3.5): Distance from the car, multiplied by car length;
- CameraHeightMultiplier (default 0.5): Camera height above the car, multiplied by car length;
If the file is deleted or becomes invalid, defaults are restored automatically.

Dataset file format:
The dataset JSON file defines which data columns appear in the export. Each entry maps a Lua data key to a display header and data type. Supported fields per entry:
- Translation (required): The visible column header text;
- DataType (required): One of: float, string, integer, boolean, datetime, exporter_version, car_name;
- Precision (optional): Decimal places for float values. -1 or omitted = default 6 decimals. 0 = integer display;
- DoNotTranslate (optional): If true, the Translation string is used as-is without lookup;
- unit (optional): Informational metric unit label, not used by the exporter;
- unit_imperial (optional): Informational imperial unit label, not used by the exporter.