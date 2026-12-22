/************************************************* *
** Copyright(c) 2021 -- Camshaft Software PTY LTD
** All Rights Reserved
************************************************** */

#include "stdafx.h"

#include <fstream>
#include <sstream>

#include "StringConverter.h"
#include "FileUtils.h"
#include "StringUtils.h"
#include "MessageBoxManager.h"
#include "JSONFileManager.h"
#include "DirectoryManager.h"
#include "ExportPrefs.h"
#include "ExportCustomParamsManager.h"
#include "ExportManifest.h"
#include "JsonManager.h"
#include "JsonLinesManager.h"
#include "XmlManager.h"
#include "BuildDate.h"

const std::wstring AuExpManager::APPDATA_EXPORTER_DIR = L"\\AutomationGame\\CSVExporter Teal";
const std::wstring AuExpManager::APPDATA_EXPORTER_PREFS_DIR = L"\\AutomationGame\\ExporterPrefs\\";
const std::wstring AuExpManager::s_IllegalCharacters = L"\\/:?\"<>|";

AuExpManager* AuExpManager::s_Instance = nullptr;

AuExpManager::AuExpManager() :
	m_ExportDirectory(L""),
	m_Module(GetModuleHandle(PROJECT_FILENAME))
{
	s_Instance = this;
}

void AuExpManager::AddError(const std::wstring& msg)
{
	m_Errors.push_back(msg);
	Logger::GetLogger()->Log(L"[Error] " + msg);
}

void AuExpManager::AddWarning(const std::wstring& msg)
{
	m_Warnings.push_back(msg);
	Logger::GetLogger()->Log(L"[Warning] " + msg);
}

void AuExpManager::ReportErrors()
{
	if (!m_Errors.empty())
	{
		std::wstring errorMsg = L"Export completed with " + std::to_wstring(m_Errors.size()) + L" error(s):\n\n";
		for (size_t i = 0; i < m_Errors.size(); i++)
		{
			errorMsg += L"  - " + m_Errors[i] + L"\n";
		}
		if (!m_Warnings.empty())
		{
			errorMsg += L"\n" + std::to_wstring(m_Warnings.size()) + L" warning(s):\n\n";
			for (size_t i = 0; i < m_Warnings.size(); i++)
			{
				errorMsg += L"  - " + m_Warnings[i] + L"\n";
			}
		}
		MessageBoxManager::ShowMessageBox(errorMsg, L"Export Warnings");
	}
	else if (!m_Warnings.empty())
	{
		std::wstring warnMsg = L"Export completed with " + std::to_wstring(m_Warnings.size()) + L" warning(s):\n\n";
		for (size_t i = 0; i < m_Warnings.size(); i++)
		{
			warnMsg += L"  - " + m_Warnings[i] + L"\n";
		}
		MessageBoxManager::ShowMessageBox(warnMsg, L"Export Warnings");
	}
}


AuCarExpErrorCode AuExpManager::Init(const AuCarExpCarData* carData)
{
	TCHAR path[MAX_PATH];

	m_LuaFiles.clear();

	m_CarData = carData;

	m_Delimiter = carData->GetStringData(ExporterStringData_CSVDelimiter)->Value;
	m_Locale = carData->GetStringData(ExporterStringData_Locale)->Value;
	m_RequireSameCSVHeader = carData->GetBoolData(ExporterBoolData_RequireSameHeader)->Value;
	m_AutoOpenFolder = carData->GetBoolData(ExporterBoolData_AutoOpenFolder)->Value;
	m_WriteUTF8BOM = carData->GetBoolData(ExporterBoolData_WriteUTF8BOM)->Value;

	// Validate delimiter - warn if empty or contains newlines
	if (m_Delimiter.empty())
	{
		m_Delimiter = L",";
		AddWarning(L"Empty CSV delimiter specified, defaulting to comma");
	}
	else if (m_Delimiter.find(L'\n') != std::wstring::npos || m_Delimiter.find(L'\r') != std::wstring::npos)
	{
		Logger::GetLogger()->Log(L"[ExportManager] Delimiter contains newline characters, resetting to comma");
		m_Delimiter = L",";
		AddWarning(L"Delimiter contained newline characters, reset to comma");
	}

	// Get output format, default to csv
	m_OutputFormat = carData->GetStringData(ExporterStringData_OutputFormat)->Value;
	// Convert to lowercase for case-insensitive comparison
	for (wchar_t& c : m_OutputFormat)
	{
		if (c >= L'A' && c <= L'Z') c += 32;
	}

	//get the user's documents directory:
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		m_ExportDirectory = path;
		m_ExportDirectory += APPDATA_EXPORTER_DIR + L"\\Exports";
	}
	else
	{
		return AuCarExpErrorCode_CouldNotObtainOutputPathFatal;
	}


	m_ExportDirectory += L"\\";

	// Sanitizing Filename
	std::wstring exportFileName = m_CarData->GetStringData(ExporterStringData_FileName)->Value;

	// Expand filename templates: {car_name}, {date}, {time}, {datetime}
	if (exportFileName.find(L'{') != std::wstring::npos)
	{
		time_t rawTime = time(nullptr);
		std::tm tm;
		localtime_s(&tm, &rawTime);
		wchar_t dateBuf[32];
		wcsftime(dateBuf, 32, L"%Y-%m-%d", &tm);
		wchar_t timeBuf[32];
		wcsftime(timeBuf, 32, L"%H-%M-%S", &tm);

		StringUtils::ReplaceAll(exportFileName, L"{car_name}", m_CarData->GetCarName());
		StringUtils::ReplaceAll(exportFileName, L"{datetime}", std::wstring(dateBuf) + L" " + timeBuf);
		StringUtils::ReplaceAll(exportFileName, L"{date}", dateBuf);
		StringUtils::ReplaceAll(exportFileName, L"{time}", timeBuf);
	}

	FileUtils::SanitizeFileNameIllegalCharacters(&exportFileName, s_IllegalCharacters);

	m_FileName = exportFileName;
	m_ExportDirectory += exportFileName;

	if (!DirectoryManager::CheckPathIsDirectory(m_ExportDirectory))
	{
		if (!DirectoryManager::TryCreateDirectoryRecursive(m_ExportDirectory))
		{
			std::wstring error = L"Could not create directory: ";
			error += m_ExportDirectory;

			MessageBox(nullptr, error.c_str(), TEXT("Error creating directory"), MB_OK);

			return AuCarExpErrorCode_CouldNotObtainOutputPathFatal;
		}
	}

	ConfigureCustomParamData();
	BuildParamsLuaFile();

	std::wstring customFilePath = path + APPDATA_EXPORTER_DIR + L"\\UserFiles";
	std::wstring exportParamsPath = customFilePath + L"\\.ExportParams";

	if(!DirectoryManager::CheckPathIsDirectory(customFilePath)) // Loading from resources if UserFiles doesn't exist
	{
		if (DirectoryManager::TryCreateDirectoryIfNotExists(customFilePath))
		{
			if (!DirectoryManager::TryCreateDirectoryIfNotExists(exportParamsPath))
			{
				Logger::GetLogger()->Log(L"Failed to create ExportParams directory: " + exportParamsPath);
			}
		}
		else
		{
			Logger::GetLogger()->Log(L"Failed to create UserFiles directory: " + customFilePath);
		}

		if (!LoadLuaResource())
		{
			AddError(L"Failed to load default Lua file from resources");
			return AuCarExpErrorCode_UnknownError;
		}
		if (!LoadDataResource())
		{
			AddError(L"Failed to load default dataset from resources");
			return AuCarExpErrorCode_UnknownError;
		}
		if (!LoadTranslationResource())
		{
			AddError(L"Failed to load default translations from resources");
			return AuCarExpErrorCode_UnknownError;
		}

		return AuCarExpErrorCode_Success;
	}

	if (!DirectoryManager::TryCreateDirectoryIfNotExists(exportParamsPath))
	{
		Logger::GetLogger()->Log(L"Failed to create ExportParams directory: " + exportParamsPath);
	}

	// Try to load user files (if given)

	std::wstring luaFileName = carData->GetStringData(ExporterStringData_LuaFileName)->Value;
	std::wstring dataFileName =	carData->GetStringData(ExporterStringData_DataJSONFileName)->Value;
	std::wstring translationsFileName = carData->GetStringData(ExporterStringData_TranslationsJSONFileName)->Value;

	bool hasValue = false;
	for (wchar_t ch : luaFileName)
	{
		if (ch != L' ')
		{
			hasValue = true;
			break;
		}
	}
	if (hasValue)
	{
		if (!LoadLuaFiles(luaFileName, customFilePath))
		{
			AddError(L"Failed to load Lua file: " + luaFileName);
			return AuCarExpErrorCode_UnknownError;
		}
	}
	else
	{
		if (!LoadLuaResource())
		{
			AddError(L"Failed to load default Lua file from resources");
			return AuCarExpErrorCode_UnknownError;
		}
	}

	hasValue = false;
	for (wchar_t ch : dataFileName)
	{
		if (ch != L' ')
		{
			hasValue = true;
			break;
		}
	}
	if (hasValue)
	{
		if(!LoadDataFiles(dataFileName, customFilePath))
		{
			AddError(L"Failed to load dataset file: " + dataFileName);
			return AuCarExpErrorCode_UnknownError;
		}
	}
	else
	{
		if (!LoadDataResource())
		{
			AddError(L"Failed to load default dataset from resources");
			return AuCarExpErrorCode_UnknownError;
		}
	}

	hasValue = false;
	for (wchar_t ch : translationsFileName)
	{
		if (ch != L' ')
		{
			hasValue = true;
			break;
		}
	}
	if (hasValue)
	{
		if(!LoadTranslationFiles(translationsFileName, customFilePath))
		{
			AddError(L"Failed to load translation file: " + translationsFileName);
			return AuCarExpErrorCode_UnknownError;
		}
	}
	else
	{
		if (!LoadTranslationResource())
		{
			AddError(L"Failed to load default translations from resources");
			return AuCarExpErrorCode_UnknownError;
		}
	}

	return AuCarExpErrorCode_Success;
}

void AuExpManager::ConfigureCustomParamData()
{
	unsigned int stringParameterCount = m_CarData->GetStringDataCount() - ExporterStringData_Count;
	unsigned int boolParameterCount = m_CarData->GetBoolDataCount() - ExporterBoolData_Count;

	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring exportParamDir = path + APPDATA_EXPORTER_DIR + L"\\UserFiles\\.ExportParams";
		m_ExportCustomParamsGroup = ExportCustomParamsManager::LoadParameterJSONs(exportParamDir, false, false);
	}

	if (stringParameterCount != m_ExportCustomParamsGroup.StringParams.size())
	{
		Logger::GetLogger()->Log(L"[ExportManager] Encountered mismatch between received and stored export string parameter counts");
		return;
	}

	if (boolParameterCount != m_ExportCustomParamsGroup.BoolParams.size())
	{
		Logger::GetLogger()->Log(L"[ExportManager] Encountered mismatch between received and stored export boolean parameter counts");
		return;
	}

	for (unsigned int i = 0; i < stringParameterCount; i++)
	{
		m_ExportCustomParamsGroup.StringParams[i].Value = m_CarData->GetStringData(ExporterStringData_Count + i)->Value;
	}

	for (unsigned int i = 0; i < boolParameterCount; i++)
	{
		m_ExportCustomParamsGroup.BoolParams[i].Value = m_CarData->GetBoolData(ExporterBoolData_Count + i)->Value;
	}
}

void AuExpManager::BuildParamsLuaFile()
{
	unsigned int stringParameterCount = m_CarData->GetStringDataCount() - ExporterStringData_Count;
	unsigned int boolParameterCount = m_CarData->GetBoolDataCount() - ExporterBoolData_Count;

	std::stringstream paramsLuaStream;
	paramsLuaStream << "ExportParameters = {\n";
	paramsLuaStream << "\tStringParameters = {\n\t\t";

	for (unsigned int i = 0; i < stringParameterCount; i++)
	{
		std::wstring value = StringUtils::SanitizeLuaString(m_CarData->GetStringData(ExporterStringData_Count + i)->Value);

		if (i != 0)
		{
			paramsLuaStream << ",\n\t\t";
		}

		std::string escaped_lua_string = "";
		for (size_t j = 0; j < value.length(); ++j)
		{
			wchar_t c = value[j];
			if (c >= 0xD800 && c <= 0xDBFF && j + 1 < value.length()) { // High Surrogate
				wchar_t l = value[++j]; // Low Surrogate
				unsigned int cp = 0x10000 + ((c - 0xD800) << 10) + (l - 0xDC00);
				char buf[32];
				sprintf_s(buf, "\\u{%X}", cp);
				escaped_lua_string += buf;
			}
			else if (c > 127) { // Standard non-ASCII (Unicode BMP)
				char buf[32];
				sprintf_s(buf, "\\u{%X}", c);
				escaped_lua_string += buf;
			}
			else { // Standard safe ASCII character
				escaped_lua_string += (char)c;
			}
		}

		paramsLuaStream << StringConverter::to_utf8string(m_ExportCustomParamsGroup.StringParams[i].LuaName) << " = \"" << escaped_lua_string << "\"";
	}
	paramsLuaStream << "\n\t},";

	paramsLuaStream << "\n\n\tBoolParameters = {\n\t\t";
	for (unsigned int i = 0; i < boolParameterCount; i++)
	{
		bool value = m_CarData->GetBoolData(ExporterBoolData_Count + i)->Value;

		if (i != 0)
		{
			paramsLuaStream << ",\n\t\t";
		}
		paramsLuaStream << StringConverter::to_utf8string(m_ExportCustomParamsGroup.BoolParams[i].LuaName) << " = " << (value ? "true" : "false");
	}
	paramsLuaStream << "\n\t}";
	paramsLuaStream << "\n}\n";

	m_LuaFiles.push_back(paramsLuaStream.str());
}

bool AuExpManager::LoadLuaResource()
{
	HRSRC   hRes;              // handle/ptr to res. info.
	HGLOBAL hResourceLoaded;  // handle to loaded resource
	hRes = FindResource(m_Module, MAKEINTRESOURCE(IDR_LUA_FILE), TEXT("BINARY"));

	if (!hRes)
	{
		return false;
	}

	unsigned int size = SizeofResource(m_Module, hRes);
	//size++; // Null terminator
	//m_LuaFileLength = size;
	//m_LuaFile.reserve(m_LuaFileLength);

	hResourceLoaded = LoadResource(m_Module, hRes);
	//m_LuaFile = (char*)LockResource(hResourceLoaded);
	m_LuaFiles.emplace_back((char*)LockResource(hResourceLoaded), size);

	UnlockResource(hResourceLoaded);
	return true;
}

bool AuExpManager::LoadLuaFiles(const std::wstring& fileNames, const std::wstring& path)
{
	std::vector<std::wstring> splitFileNames = StringUtils::SplitByCharW(fileNames, L',');
	if (splitFileNames.size() == 0)
	{
		return false;
	}

	for (const std::wstring& fileName : splitFileNames)
	{
		std::wstring trimmedFileName = StringUtils::Trim(fileName);
		if (trimmedFileName.empty())
		{
			continue;
		}
		if (trimmedFileName == L"*")
		{
			if (!LoadLuaResource())
			{
				return false;
			}
			continue;
		}
		if (!LoadLuaFile(trimmedFileName, path))
		{
			return false;
		}
	}

	return true;
}

bool AuExpManager::LoadLuaFile(const std::wstring& filename, const std::wstring& path)
{
	std::wstring sanitizedName = FileUtils::SanitizeFileNameWithExtension(filename, L".lua");

	std::wstring fullFilePath = path + L'\\' + sanitizedName;
	std::ifstream file(fullFilePath.c_str(), std::ifstream::in | std::ifstream::binary);

	if (!file.is_open())
		return false;

	std::stringstream tempLuaFile;
	tempLuaFile << file.rdbuf();
	//m_LuaFile = tempLuaFile.str();
	m_LuaFiles.push_back(tempLuaFile.str());

	file.close();

	return true;
}

bool AuExpManager::LoadDataResource()
{
	HRSRC   hRes;              // handle/ptr to res. info.
	HGLOBAL hResourceLoaded;  // handle to loaded resource
	hRes = FindResource(m_Module, MAKEINTRESOURCE(IDR_DATASET_FILE), TEXT("BINARY"));

	if (!hRes)
	{
		return false;
	}

	size_t size = SizeofResource(m_Module, hRes);

	hResourceLoaded = LoadResource(m_Module, hRes);
	char* dataA = (char*)LockResource(hResourceLoaded);

	// Resource data is not guaranteed to be NUL-terminated, so use the
	// known resource size instead of strlen()
	std::wstring dataW(size, L'\0');
	int result = MultiByteToWideChar(CP_UTF8, 0, dataA, static_cast<int>(size), &dataW[0], static_cast<int>(dataW.size()));

	if (result <= 0)
	{
		Logger::GetLogger()->Log(L"[ExportManager] Failed to convert dataset resource to wide char");
		return false;
	}
	dataW.resize(result);

	json jsonData;
	if (!JSONFileManager::TryParseJSONData(dataW, &jsonData))
	{
		return false;
	}
	return LoadDataJSON(jsonData);
}

bool AuExpManager::LoadDataFiles(const std::wstring& fileNames, const std::wstring& path)
{
	std::vector<std::wstring> splitFileNames = StringUtils::SplitByCharW(fileNames, L',');
	if (splitFileNames.size() == 0)
	{
		return false;
	}

	for (const std::wstring& fileName : splitFileNames)
	{
		std::wstring trimmedFileName = StringUtils::Trim(fileName);
		if (trimmedFileName.empty())
		{
			continue;
		}
		if (trimmedFileName == L"*")
		{
			if (!LoadDataResource())
			{
				return false;
			}
			continue;
		}
		if (!LoadDataFile(trimmedFileName, path))
		{
			return false;
		}
	}

	return true;
}

bool AuExpManager::LoadDataFile(const std::wstring& filename, const std::wstring& path)
{
	json jsonData;
	if (!JSONFileManager::TryParseJSONFile(filename, path, &jsonData))
	{
		return false;
	}

	return LoadDataJSON(jsonData);
}

bool AuExpManager::LoadDataEntryFromJSON(const std::string& entryKey, const json& entryValue)
{
	if (!entryValue.is_object()) // Verify inner object
	{
		AddError(L"Dataset entry '" + StringConverter::to_wstring(entryKey) + L"' is not a valid JSON object");
		return false;
	}

	std::wstring luaName = StringConverter::to_wstring(entryKey);

	// Validate Translation field
	if (!(entryValue.contains("Translation") && entryValue["Translation"].is_string()))
	{
		AddError(L"Dataset entry '" + luaName + L"' missing required 'Translation' string field");
		return false;
	}
	auto& translationValue = entryValue["Translation"].get<std::string>(); // Inner object search by key
	std::wstring translation = StringConverter::to_wstring(translationValue);
	if (translation.empty())
	{
		AddError(L"Dataset entry '" + luaName + L"' has an empty 'Translation' field");
		return false;
	}

	// Validate DataType field
	if (!(entryValue.contains("DataType") && entryValue["DataType"].is_string()))
	{
		AddError(L"Dataset entry '" + luaName + L"' missing required 'DataType' string field");
		return false;
	}
	auto& dataTypeValue = entryValue["DataType"].get<std::string>(); // Inner object search by key
	std::wstring dataTypeString = StringConverter::to_wstring(dataTypeValue);
	CSVDataType dataType = ParseDataType(dataTypeString);
	if (dataType == CSVDataType::UNKNOWN)
	{
		AddError(L"Dataset entry '" + luaName + L"' has unknown data type '" + dataTypeString + L"'");
		return false;
	}

	// Validate optional Precision field if present
	if (entryValue.contains("Precision") && !entryValue["Precision"].is_number_integer())
	{
		AddError(L"Dataset entry '" + luaName + L"' has non-integer 'Precision' value");
		return false;
	}
	int precision = -1; // default: use 6 decimal places
	if (entryValue.contains("Precision") && entryValue["Precision"].is_number_integer())
	{
		precision = entryValue["Precision"].get<int>();
		if (precision < 0 || precision > 20)
		{
			AddWarning(L"Dataset entry '" + luaName + L"' has out-of-range Precision value '" + std::to_wstring(precision) + L"' (valid: 0-20), ignoring");
			precision = -1;
		}
	}

	bool doNotTranslate = false;
	if (entryValue.contains("DoNotTranslate") && !entryValue["DoNotTranslate"].is_boolean())
	{
		AddWarning(L"Dataset entry '" + luaName + L"' has non-boolean 'DoNotTranslate' value, ignoring");
	}
	else if (entryValue.contains("DoNotTranslate"))
	{
		doNotTranslate = entryValue["DoNotTranslate"].get<bool>();
	}

	m_LuaData.emplace_back(translation, luaName, dataType, doNotTranslate);
	m_LuaData.back().Precision = precision;
	return true;
}

bool AuExpManager::LoadDataEntriesFromJSON(const json& arrayObject)
{
	if (!arrayObject.is_object()) // Verify object
	{
		return false;
	}

	for (const auto& entryPair : arrayObject.items()) // Iterate over every item in the object, old implementation only took the first one
	{
		auto& entryKey = entryPair.key(); // Outer object key
		auto& entryValue = entryPair.value(); // Inner object
		if(!LoadDataEntryFromJSON(entryKey, entryValue))
		{
			return false;
		}
	}
	return true;
}

bool AuExpManager::LoadDataJSON(const json& jsonData)
{
	for (const auto& items : jsonData.items()) // Data, etc.
	{
		//auto& key = items.key();
		auto& value = items.value();

		bool isObject = value.is_object();

		if (!value.is_structured()) // Data, etc. as array or object
		{
			return false;
		}

		if (isObject)
		{
			if (value.contains("Translation") && value.contains("DataType"))
			{
				if (!LoadDataEntryFromJSON(items.key(), value))
				{
					return false;
				}
				continue;
			}
			if (!LoadDataEntriesFromJSON(value))
			{
				return false;
			}
		}
		else
		{
			for (const auto& arrayObject : value) // Object in array
			{
				if (!LoadDataEntriesFromJSON(arrayObject))
				{
					return false;
				}
			}
		}
	}
	return true;
}

bool AuExpManager::LoadTranslationResource()
{
	HRSRC   hRes;              // handle/ptr to res. info.
	HGLOBAL hResourceLoaded;  // handle to loaded resource
	hRes = FindResource(m_Module, MAKEINTRESOURCE(IDR_TRANSLATIONS_FILE), TEXT("BINARY"));

	if (!hRes)
	{
		return false;
	}

	size_t size = SizeofResource(m_Module, hRes);

	hResourceLoaded = LoadResource(m_Module, hRes);
	char* dataA = (char*)LockResource(hResourceLoaded);

	// Resource data is not guaranteed to be NUL-terminated, so use the
	// known resource size instead of strlen()
	std::wstring dataW(size, L'\0');
	int result = MultiByteToWideChar(CP_UTF8, 0, dataA, static_cast<int>(size), &dataW[0], static_cast<int>(dataW.size()));

	if (result <= 0)
	{
		Logger::GetLogger()->Log(L"[ExportManager] Failed to convert translations resource to wide char");
		return false;
	}
	dataW.resize(result);

	json jsonData;
	if (!JSONFileManager::TryParseJSONData(dataW, &jsonData))
	{
		return false;
	}
	return LoadTranslationJSON(jsonData);
}

bool AuExpManager::LoadTranslationFiles(const std::wstring& fileNames, const std::wstring& path)
{
	std::vector<std::wstring> splitFileNames = StringUtils::SplitByCharW(fileNames, L',');
	if (splitFileNames.size() == 0)
	{
		return false;
	}

	for (const std::wstring& fileName : splitFileNames)
	{
		std::wstring trimmedFileName = StringUtils::Trim(fileName);
		if (trimmedFileName.empty())
		{
			continue;
		}
		if (trimmedFileName == L"*")
		{
			if (!LoadTranslationResource())
			{
				return false;
			}
			continue;
		}
		if (!LoadTranslationFile(trimmedFileName, path))
		{
			return false;
		}
	}

	return true;
}

bool AuExpManager::LoadTranslationFile(const std::wstring& filename, const std::wstring& path)
{
	json jsonData;
	if (!JSONFileManager::TryParseJSONFile(filename, path, &jsonData))
	{
		return false;
	}

	return LoadTranslationJSON(jsonData);
}

bool AuExpManager::LoadTranslationJSON(const json& jsonData)
{
	for (const auto& items : jsonData.items()) // Translations, etc.
	{
		const auto& value = items.value();

		if (value.is_string())
		{
			auto& key = items.key();
			std::wstring keyWString = StringConverter::to_wstring(key);
			auto& valueString = value.get<std::string>();
			std::wstring valueWString = StringConverter::to_wstring(valueString);

			m_Translations.emplace(keyWString, valueWString);
			continue;
		}

		if (!value.is_object())
		{
			return false;
		}

		for (const auto& translationPair : value.items())
		{
			auto& key = translationPair.key();
			auto& value = translationPair.value();
			if (!value.is_string())
			{
				return false;
			}
			std::wstring keyWString = StringConverter::to_wstring(key);
			auto& valueString = value.get<std::string>();
			std::wstring valueWString = StringConverter::to_wstring(valueString);

			m_Translations.emplace(keyWString, valueWString);
		}
	}
	return true;
}

void AuExpManager::EndExport()
{
	m_IsExportInProcess = true;

	//PopulateExportDataHeader();

	ExportInternal();

	m_IsExportInProcess = false;
}

void AuExpManager::ExportInternal()
{
	m_LuaFiles.clear();

	BuildSingleFile();

	ExportPrefs::TryWriteToFile(m_CarData, m_Locale);
	ExportCustomParamsManager::TrySaveParamsGroup(m_ExportCustomParamsGroup, APPDATA_EXPORTER_PREFS_DIR);

	// Record export in manifest
	ExportManifestEntry manifestEntry;
	manifestEntry.CarName = GetCarName();
	manifestEntry.FilePath = m_ExportDirectory + L"\\" + m_FileName + L"." + m_OutputFormat;
	manifestEntry.ExporterVersion = std::to_wstring(BUILD_DATE_INT);
	manifestEntry.Locale = m_Locale;
	manifestEntry.OutputFormat = m_OutputFormat;

	// Generate ISO 8601 timestamp
	time_t rawTime = time(nullptr);
	std::tm tm;
	localtime_s(&tm, &rawTime);
	wchar_t timestamp[64];
	wcsftime(timestamp, 64, L"%Y-%m-%dT%H:%M:%S", &tm);
	manifestEntry.Timestamp = timestamp;

	ExportManifest::AddEntry(manifestEntry);

	ReportErrors();

	if (m_AutoOpenFolder)
	{
		ShellExecuteW(nullptr, L"open", m_ExportDirectory.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	}
}


void AuExpManager::BuildSingleFile()
{
	if (m_OutputFormat == L"json")
	{
		JsonManager jsonManager(m_ExportDirectory + L"\\" + m_FileName + L".json", true, m_RequireSameCSVHeader);
		jsonManager.Save(m_LuaData);
	}
	else if (m_OutputFormat == L"jsonl")
	{
		JsonLinesManager jsonLinesManager(m_ExportDirectory + L"\\" + m_FileName + L".jsonl", m_RequireSameCSVHeader);
		jsonLinesManager.Save(m_LuaData);
	}
	else if (m_OutputFormat == L"xml")
	{
		XmlManager xmlManager(m_ExportDirectory + L"\\" + m_FileName + L".xml", true, m_RequireSameCSVHeader);
		xmlManager.Save(m_LuaData);
	}
	else
	{
		// Default: CSV
		CSVManager csvManager(m_ExportDirectory + L"\\" + m_FileName + L".csv", m_Delimiter, m_RequireSameCSVHeader);
		csvManager.Save(m_LuaData);
	}
}


void AuExpManager::AddImage(const AuCarExpTexture* texture)
{
	if (!texture)
	{
		return;
	}

	//only add unique textures
	for (size_t i = 0; i < m_AllImages.size(); i++)
	{
		if (m_AllImages[i] == texture)
		{
			return;
		}
	}

	m_AllImages.push_back(texture);
}

void AuExpManager::SaveImages()
{
	for (size_t i = 0; i < m_AllImages.size(); i++)
	{
		AuExpImage::SaveImageFile(m_AllImages[i], m_ExportDirectory.c_str());
	}
}

const wchar_t* AuExpManager::GetExportDirectory()
{
	static std::wstring result;
	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		result = path + APPDATA_EXPORTER_DIR + L"\\Exports";
		return result.c_str();
	}
	else
	{
		result = L"";
		return result.c_str();
	}
}

void AuExpManager::AddLuaFloatData(const AuCarExpArray<AuCarExpLuaFloatData>& Data)
{
	for (size_t i = 0; i < Data.GetCount(); i++)
	{
		m_LuaFloatData[Data[static_cast<unsigned int>(i)].ValueName] = Data[static_cast<unsigned int>(i)].Value;
	}
}

void AuExpManager::AddLuaStringData(const AuCarExpArray<AuCarExpLuaStringData>& Data)
{
	for (size_t i = 0; i < Data.GetCount(); i++)
	{
		m_LuaStringData[Data[static_cast<unsigned int>(i)].ValueName] = Data[static_cast<unsigned int>(i)].Buffer;
	}
}

bool AuExpManager::TryGetFloatData(const std::wstring& key, float* retValue)
{
	if (m_LuaFloatData.find(key) == m_LuaFloatData.end())
	{
		return false;
	}

	*retValue = m_LuaFloatData[key];
	return true;
}

bool AuExpManager::TryGetFloatDataString(const std::wstring& key, std::wstring* retValue)
{
	float val = 0.0f;
	if (AuExpManager::GetInstance()->TryGetFloatData(key, &val))
	{
		wchar_t valStr[64];
		valStr[63] = '\0';

		swprintf_s(valStr, 63, L"%f", val);
		*retValue = valStr;

		return true;
	}

	return false;
}

bool AuExpManager::TryGetStringData(const std::wstring& key, std::wstring& value)
{
	if (m_LuaStringData.find(key) == m_LuaStringData.end())
	{
		return false;
	}

	value = m_LuaStringData[key];
	return true;
}

void AuExpManager::AddLuaFiles(const AuCarExpArray<AuCarLuaDataFile>& data)
{
	size_t fileCount = data.GetCount();

	for (size_t i = 0; i < fileCount; i++)
	{
		// Sanitize the file name so a Lua script cannot write outside the export directory
		std::wstring fileName = data[static_cast<unsigned int>(i)].FileName;
		FileUtils::SanitizeFileNameIllegalCharacters(&fileName, s_IllegalCharacters);
		if (fileName.empty())
		{
			AddWarning(L"Lua file export was skipped because its file name was invalid");
			continue;
		}

		std::ofstream file(m_ExportDirectory + L"\\" + fileName, std::ios::trunc | std::ios::binary);
		if (!file.is_open())
		{
			AddError(L"Failed to open Lua file for writing: " + fileName);
			continue;
		}
		file.write(data[static_cast<unsigned int>(i)].Buffer, data[static_cast<unsigned int>(i)].BufferSize);
		file.close();
	}
}

void AuExpManager::GetTranslation(std::wstring* ret)
{
	if (m_Translations.find(*ret) == m_Translations.end())
		return;

	*ret = m_Translations[*ret];
}



