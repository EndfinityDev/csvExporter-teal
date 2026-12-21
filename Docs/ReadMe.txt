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

Dataset file format:
The dataset JSON file defines which data columns appear in the export. Each entry maps a Lua data key to a display header and data type. Supported fields per entry:
- Translation (required): The visible column header text;
- DataType (required): One of: float, string, integer, boolean, datetime, exporter_version, car_name;
- Precision (optional): Decimal places for float values. -1 or omitted = default 6 decimals. 0 = integer display;
- DoNotTranslate (optional): If true, the Translation string is used as-is without lookup;
- unit (optional): Metric unit label appended to the header;
- unit_imperial (optional): Imperial unit label appended to the header.