/************************************************* *
** Copyright(c) 2021 -- Camshaft Software PTY LTD
** All Rights Reserved
************************************************** */

#pragma once

#include "csvExporter.h"
#include "LuaDataHeader.h"
#include "CSVManager.h"
#include "ExportCustomParamsManager.h"
#include "Logger.h"
#include "ExportManifest.h"

#include "nlohmann/json.hpp"
using json = nlohmann::ordered_json;

enum ExporterStringData : unsigned int
{
	ExporterStringData_FileName = 0,
	ExporterStringData_CSVDelimiter,

	ExporterStringData_LuaFileName,
	ExporterStringData_DataJSONFileName,
	ExporterStringData_TranslationsJSONFileName,

	ExporterStringData_Locale,

	ExporterStringData_OutputFormat,

	ExporterStringData_Count
};

enum ExporterBoolData : unsigned int
{
	ExporterBoolData_RequireSameHeader,

	ExporterBoolData_AutoOpenFolder,

	ExporterBoolData_WriteUTF8BOM,

	ExporterBoolData_Count
};


class AuExpManager
{
public:

	static AuExpManager* GetInstance() { return s_Instance; }
	static void CreateInstance() { if (!s_Instance) s_Instance = new AuExpManager(); }
	static void DestroyInstance() { delete s_Instance; s_Instance = nullptr; }
	static const wchar_t* GetExportDirectory();


	AuExpManager();
	~AuExpManager() {}

	AuCarExpErrorCode Init(const AuCarExpCarData* carData);

	bool IsExportInProcess() { return m_IsExportInProcess; }

	//Getting pixel data is a threaded operation within Automation, which means that we should not assume pixel data within these textures is complete until EndExport() is called
	//So what we do is save the reference and save to file at the end of the export
	void AddImage(const AuCarExpTexture* texture);
	void SaveImages();
	void EndExport();

	const wchar_t* GetCarExportDirectory() const { return m_ExportDirectory.c_str(); }

	void GetTranslation(std::wstring* ret);

	void AddLuaFiles(const AuCarExpArray<AuCarLuaDataFile>& Data);
	void AddLuaStringData(const AuCarExpArray<AuCarExpLuaStringData>& Data);
	void AddLuaFloatData(const AuCarExpArray<AuCarExpLuaFloatData>& Data);
	bool TryGetFloatData(const std::wstring& key, float* retValue);
	bool TryGetFloatDataString(const std::wstring& key, std::wstring* retValue);
	bool TryGetStringData(const std::wstring& key, std::wstring& value);

	const wchar_t* GetCarName() const { return m_CarData->GetCarName(); }

	inline unsigned int GetLuaFileCount() const { return static_cast<unsigned int>(m_LuaFiles.size()); }
	inline unsigned int GetLuaFileLength(const unsigned int fileID) const { return static_cast<unsigned int>(m_LuaFiles[fileID].size()); }
	inline const std::string& GetLuaFile(const unsigned int fileID) const { return m_LuaFiles[fileID]; }

	inline const std::wstring& GetLocale() const { return m_Locale; }

	static const std::wstring APPDATA_EXPORTER_DIR;
	static const std::wstring APPDATA_EXPORTER_PREFS_DIR;
private:

	void ConfigureCustomParamData();
	void BuildParamsLuaFile();

	void ExportInternal();

	void BuildSingleFile();

	bool LoadLuaFiles(const std::wstring& fileNames, const std::wstring& path);
	bool LoadLuaFile(const std::wstring& filename, const std::wstring& path);
	bool LoadLuaResource();
	bool LoadDataFiles(const std::wstring& filename, const std::wstring& path);
	bool LoadDataFile(const std::wstring& filename, const std::wstring& path);
	bool LoadDataResource();
	bool LoadTranslationFiles(const std::wstring& filename, const std::wstring& path);
	bool LoadTranslationFile(const std::wstring& filename, const std::wstring& path);
	bool LoadTranslationResource();

	bool LoadDataJSON(const json& jsonData);
	bool LoadDataEntryFromJSON(const std::string& entryKey, const json& entryValue);
	bool LoadDataEntriesFromJSON(const json& arrayObject);

	bool LoadTranslationJSON(const json& jsonData);

	static AuExpManager* s_Instance;
	static const std::wstring s_IllegalCharacters;

	bool m_IsExportInProcess = false;

	const AuCarExpCarData* m_CarData = nullptr;

	ExportCustomParamsGroup m_ExportCustomParamsGroup;

	std::vector<const AuCarExpTexture*> m_AllImages;

	std::wstring m_ExportDirectory;

	std::unordered_map<std::wstring, float> m_LuaFloatData;
	std::unordered_map<std::wstring, std::wstring> m_LuaStringData;

	std::vector<LuaDataHeader> m_LuaData;
	std::unordered_map<std::wstring, std::wstring> m_Translations;

	std::wstring m_FileName = L"";
	std::wstring m_Delimiter = L"";
	bool m_RequireSameCSVHeader = false;

	std::vector<std::string> m_LuaFiles;

	std::wstring m_Locale = L"";

	const HMODULE m_Module;

	// Error reporting
	std::vector<std::wstring> m_Errors;
	std::vector<std::wstring> m_Warnings;
	void AddError(const std::wstring& msg);
	void AddWarning(const std::wstring& msg);
	void ReportErrors();

	// Output format (CSV, JSON, JSONL, XML)
	std::wstring m_OutputFormat = L"csv";

	// Auto-open folder after export
	bool m_AutoOpenFolder = false;

	// Write CSV/XML output as UTF-8 with BOM. When false (the default), the output
	// is UTF-8 without BOM — the original csvExporter 2 format
	bool m_WriteUTF8BOM = false;

public:
	bool GetRequireSameHeader() const { return m_RequireSameCSVHeader; }
	void SetWriteUTF8BOM(bool value) { m_WriteUTF8BOM = value; }
	bool GetWriteUTF8BOM() const { return m_WriteUTF8BOM; }
};